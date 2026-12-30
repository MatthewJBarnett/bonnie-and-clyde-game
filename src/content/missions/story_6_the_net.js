// Chapter 6, The Net. April to May 1934, and after.
import {branch,F,I,B,R,RH,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,car,parked,thing,prop,law,mission,giver,dayOf} from './_story_kit.js';
const C='6. The Net';
const HENRY=(at,x)=>ped('henry_methvin','henry_methvin',at,{name:'Henry Methvin',faction:'gang',behavior:'follow',essential:true,...x});
export default [
mission(C,'st_30_mud','Tell the Public','6 April 1934','st_29_easter',{
 blurb:'A rainy lane by the lead mine, a Ford up to its hubs, and a chief of police who will need a clean shirt.',
 setup:{hour:6.5,weather:'rain',heat:0,character:'clyde',companions:['henry_methvin'],teleport:'commerce_mine',weapons:{bar:60,colt45:28}},
 stages:[
  cut('6 April 1934',[
   shot('commerce_mine',[-20,5,26],'commerce_mine',5,`bonnie: We slept in the car, in the rain, on a lane that goes to a hole in the ground. I want that put in the poem.`,{to:[7,0,-6],lookUp:3}),
   shot('@clyde',[.8,1.4,1.5],'@clyde',4,`clyde: Two men went by and looked in the window.
    henry_methvin: Looked how?
    clyde: Looked.`,{near:'commerce_mine',fov:30})],{music:'tension',spawn:[parked('mud_ford','ford_v8_sedan','commerce_mine',-25,{color:0x141414}),prop('planks','crate',B('commerce_mine',6,5)),thing('p1','rope',B('commerce_mine',4,5),'Coil of cable'),thing('p2','crowbar',F('commerce_mine',-9,6),'Pit prop')]}),
  st('enter',{vehicle:'mud_ford',objective:'Back out, quick'}),
  use('@mud_ford','Push','It has gone in to the axles',{hold:5,say:`henry_methvin: It's going down, not out.
   bonnie: Shall I get out and be lighter?
   clyde: You weigh ninety pounds.
   bonnie: Eighty-five. I've been on the outlaw diet.`}),
  st('collect',{keys:['p1','p2'],objective:'Find something at the mine to put under the wheels',checkpoint:true}),
  st('hold_up',{key:'trucker',objective:'There is a truck coming down the lane. Ask him to pull you out. Ask firmly',spawn:[ped('trucker','worker',R('commerce_mine',12,3),{name:'Mine trucker',behavior:'idle'}),parked('ore_truck','truck_flatbed','commerce_mine',16)],failIf:[{dead:'trucker'}]}),
  use('@mud_ford','Hook on the cable','Tie the cable to the bumper',{hold:3}),
  cut('',[shot('commerce_mine',[-12,1.7,16],'@boyle',4,`abbott: Chief, that's not a drunk.
    boyle: No, Cal. I don't believe it is.`,{fov:34})],{spawn:[ped('abbott','deputy',R('commerce_mine',-48,4),{name:'Constable Cal Abbott',faction:'civilian',essential:true,behavior:'scripted'}),ped('boyle','deputy',R('commerce_mine',-50,5),{name:'Chief Percy Boyle',faction:'civilian',essential:true,behavior:'scripted'})]}),
  pick('The constable is sixty, a widower, and his hand is going to his belt because that is where hands go.',[
   ['call','"Mister, DON\'T! Leave it!"','',{st_abbott_warned:true},{sympathy:1}],
   ['duck','Get in front of Bonnie','',{st_abbott_shielded:true}]]),
  cut('',[shot('commerce_mine',[-26,8,30],'commerce_mine',3,'',{lookUp:2}),
   shot('@boyle',[.8,1.4,1.5],'@boyle',4,`boyle: You've killed Cal. He was only- he raised a boy on his own. You've killed Cal.`,{near:'commerce_mine',fov:28})],{flash:'gunburst',music:'sorrow',place:[act('abbott',R('commerce_mine',-46,4),null,'die_back'),act('boyle',R('commerce_mine',-49,5),null,'hands_up')]}),
st('enter',{vehicle:'mud_ford',objective:'The cable has pulled her free. Put the chief in the back, and go',spawn:[ped('boyle','deputy',R('commerce_mine',-46,4),{name:'Chief Percy Boyle',faction:'civilian',essential:true,behavior:'follow'})]}),
    go(R('commerce_mine',45),'That is the mine whistle, and it is not noon. The whole shift has come up, and they are standing in the lane with their hats off',{inVehicle:true,radius:12,checkpoint:true,music:null,failIf:[{kills:1}],spawn:[ped('miner','worker',R('commerce_mine',50,3),{name:'Miner',count:6,spread:9,behavior:'idle',faction:'civilian'}),ped('foreman','worker',R('commerce_mine',47,1),{name:'Shift boss',behavior:'idle',faction:'civilian',essential:true})],say:`boyle: That's for Cal. He knew every one of their children by name.
   henry_methvin: They're not moving, Mr. Barrow.
   bonnie: Slow, Clyde. Slower than that.`}),
  pick('The shift boss has laid his hand flat on the hood. He is looking through the glass at the chief, and then he is looking at you.',[
   ['hats','Stop. Take off your hat, and wait','hats',{st_hat_off:true},{sympathy:3}],
   ['through','Keep rolling. They will step aside. People do','through',{st_drove_through:true},{sympathy:-5,heat:2}]]),
  label('hats'),talk(`foreman: Percy. Is that you in there?
   boyle: It's me, Tom. Let them by. There's a girl in the car, and there's been enough.
   foreman: He was sixty years old.
   clyde: Yes sir.
   foreman: Don't you sir me. ...Open up, boys. Let them by. Don't anybody look at them.`),jump('lane'),
  label('through'),st('race',{checkpoints:[R('commerce_mine',75),R('commerce_mine',110)],laps:1,rivals:[],inVehicle:true,timeLimit:45,objective:'Lunch pails, stones, lamps. Do not stop, and do not hit anybody',music:'chase',failIf:[{kills:1}],say:`boyle: You might have WAITED! They only wanted to stand there!`}),
  label('lane'),
  st('escort',{key:'boyle',at:on('commerce_mine','drive_diner',.35),inVehicle:true,objective:'The chief is grazed and in shock. Put him in the back and go',checkpoint:true,failIf:[{dead:'boyle'},{vehicleDestroyed:'mud_ford'}],heat:2,music:'chase'}),
  talk(`clyde: They'll have the bridges by now. Which ones, Chief?
   boyle: I'm not going to help you, Barrow.
   clyde: No sir. I wouldn't.
   bonnie: ...Clyde. Watch his neck. He's an honest man, it goes red.`),
  pick('First fork. The smelter road, or down by the river? The chief is studying the ceiling with all his might. When the headlamps touched the river sign, his collar moved.',[
   ['river','The river. He does not want us to see that he likes it','fork_two',{st_read_boyle:true}],
   ['smelter','The smelter road. He is hoping for the river','fork_one_wrong',{st_misread_boyle:true}]],{timeLimit:16,checkpoint:true}),
  label('fork_one_wrong'),st('lose',{key:'smelter_block',distance:160,heat:2,music:'chase',objective:'Two cars across the smelter road, and the chief has shut his eyes. Turn her round',failIf:[{dead:'boyle'}],spawn:[carOn('smelter_block','ford_police','commerce_mine','drive_diner',.47,{driver:'smelter_man'}),ped('smelter_man','deputy',on('commerce_mine','drive_diner',.48),{name:'Deputy',behavior:'drive',faction:'police'})],say:`boyle: I never said a word!
   bonnie: Your ears did, Chief. I only read them backwards.`}),
  label('fork_two'),
  pick('Second fork. A church, or a covered bridge. "Pretty church," says the chief, to nobody. He has not said a pleasant thing all day.',[
   ['church','He is sending us to the church. Take the bridge','fork_done',{st_read_boyle_twice:true}],
   ['bridge','He really does like the church. Take the church','fork_two_wrong',{st_church_supper:true}]],{timeLimit:16}),
  label('fork_two_wrong'),use('@ladies_0','Take four plates, and say thank you','It is a church, and forty men with rifles are having breakfast on its lawn. A lady has stepped into the road with a tray. She will not have it said that anybody went by hungry',{hold:2,heat:0,inVehicle:false,failIf:[{dead:'boyle'}],spawn:[ped('ladies','woman_town',on('commerce_mine','drive_diner',.68),{name:'Lady of the church, with eggs',count:2,spread:7,behavior:'work',faction:'civilian',essential:true}),ped('posse_cook','farmer',on('commerce_mine','drive_diner',.7),{name:'Man with a rifle and a plate',behavior:'guard',faction:'civilian',essential:true})],say:`ladies_0: Have you eaten?
   bonnie: No ma'am. It's very kind of you.
   ladies_0: And the gentleman in the back? He looks poorly.
   boyle: I'm... I'm his uncle.
   posse_cook: You folks see a black Ford?
   clyde: Which way was it going?
   posse_cook: I wish I knew.
   boyle: (When they are round the bend.) ...That was a good egg.`}),
  label('fork_done'),
  ...branch([['st_read_boyle_twice',talk(`boyle: How'd you know?
   bonnie: I waited tables. You've got a face like a menu, Chief.`,{heat:0})]]),
  talk(`boyle: That's Mrs. Barrow, is it?
   bonnie: Miss Parker. Hold still, this'll sting.
   boyle: I've been a policeman thirty years. You know which ones got clean away? The dull ones. The ones who never wrote to anybody.
   boyle: You do that well.
   bonnie: I've had the practice. Clyde, give him a shirt. He can't go home to his wife like that.`,{music:'blues'}),
  st('buy',{item:'blue_plate',count:4,at:'drive_diner',objective:'Get four breakfasts from the Sixty-Six Diner. The chief will have the pork chop. He has had that kind of morning'}),
  talk(`boyle: What do I tell them? When you let me go. They'll all want to know what you're like.
   clyde: Tell them we're sorry about the old man.
   boyle: Are you?
   clyde: Every one of them. It doesn't weigh anything, does it? I've tried handing it to people.`,{with:'boyle'}),
  swap('bonnie'),
  pick('"And you, Miss? What should I tell the public?"',[
   ['cigar','"Tell them I don\'t smoke cigars."','',{st_tell_cigar:true},{sympathy:3}],
   ['laugh','"Tell them I didn\'t laugh. At Grapevine. Tell them that."','',{st_tell_laugh:true},{sympathy:4}],
   ['mother','"Tell my mother I\'m eating."','',{st_tell_mother:true},{sympathy:3}]]),
  st('deliver',{ped:'boyle',at:R('stringtown_dance',-30,3),objective:'Let him out near the platform, with a clean shirt, a new tie and his bus fare',onDone:{money:-10}}),
  cut('',[shot('stringtown_dance',[-15,3,20],'@boyle2',6,`boyle2: You ought to give yourselves up, you know. Both of you. It's no life.
    bonnie: No. But it's got a middle and an end, Chief. Most people's only has a middle.`,{fov:34})],{spawn:[ped('boyle2','deputy',R('stringtown_dance',-32,4),{name:'Chief Percy Boyle',faction:'civilian',essential:true})]})],
 rewards:{money:0,sympathy:-6,fame:14,items:{},unlock:{flags:{st_boyle:true}}},medals:[{id:'chief',text:'Bring the chief through unhurt, and kill nobody',test:'noKills'},{id:'mud',text:'Finish in under fifteen minutes',test:'time<900'}],
 news:{headline:'CHIEF FREED, CONSTABLE BURIED',body:'Constable Cal Abbott, 60, is to be laid to rest by the lead miners he had policed for ten years. Chief Percy Boyle, released with a clean shirt and his bus fare, was asked by reporters for any message. He had one, and gave it.'}}),

mission(C,'st_31_trails_end','The Last Page','6 May 1934','st_30_mud',{
 giver:giver('Emma Parker','woman_town','parker_house','emma_parker'),
 blurb:'A new car the colour of sand, a poem with no last line, and an evening in a field with everyone who ever loved them.',
 setup:{hour:16,weather:'clear',heat:0,character:'clyde',teleport:'dallas_mansion'},
 stages:[
  talk(`gardener: Help you?
   bonnie: Are those your roses? I had to stop. I made him stop.
   gardener: They're HER roses. I just do all the work. ...Which one do you like?
   bonnie: That one. That's nobody's idea of a rose. It's only trying.
   gardener: (Cutting it.) That's what I say. She wants it out. Here. ...Is your husband admiring the car?
   bonnie: He's never seen one so clean.`,{with:'gardener',objective:'There is a tan Ford V8 in the drive on Swiss Avenue, and a gardener ten feet from it. One of you talks to the gardener',music:'romance',spawn:[parked('tan_ford','ford_v8_sedan','dallas_mansion',18,{color:0xb9a98a,locked:true}),ped('gardener','worker',F('dallas_mansion',-8,8),{name:'Gardener',behavior:'work',essential:true})]}),
  st('minigame',{game:'hotwire',opts:{difficulty:2},objective:'Start her'}),
  st('enter',{vehicle:'tan_ford',objective:'Take the wheel'}),
  go('west_dallas_scrap','Change the plates at the scrapyard',{inVehicle:true,checkpoint:true,say:`clyde: Twenty-three hundred miles on her. She's a baby.
   bonnie: Does she have a name?
   clyde: She's a Ford.
   bonnie: Hello, Ford.`}),
  use('@tully','Trade plates','Tully has a set from Arkansas',{hold:2,spawn:[who('tully','Tully Banks','worker',F('west_dallas_scrap',3,3),'tully_banks')],say:`tully: Man was here. Big, quiet. Didn't ask me anything. Bought a hubcap, stood there a while, and left it on the counter.
   clyde: What'd he ask you?
   tully: One thing. He asked had I ever seen you walk anywhere.
   clyde: What'd you tell him?
   tully: I said I never had. He thanked me for it.
   clyde: Well. Here's one he hasn't got written down.
   bonnie: Hello, Ford. You're a secret.`}),
  ...branch([['st_trail_west',talk(`tully: Had dust in his cuffs. Kansas dust, or Cimarron. He'd been a long way to look at nothing.
   bonnie: I wrote him a verse.
   tully: He had it folded in his hatband.`)],['st_trail_north',talk(`tully: He asked me did I know anything about a goat.
   bonnie: What did you say?
   tully: I said in what connection.`)]]),
  ...branch([['st_ray_confronted',talk(`tully: And you're in the paper. Raymond Hamilton's written the governor a letter, with his thumbprint on it, to say he's a gentleman bandit and you're a cheap one.
   clyde: He spell it right?
   tully: Most of it.`)],['st_ray_let_go',talk(`tully: They picked Raymond up. Said he never fired a shot. Somebody asked him about you, and he said you always paid your debts.
   clyde: ...He say that?
   tully: In the paper.`)]]),
  st('photograph',{at:R('west_dallas_church',0,4),objective:'Look over the district from the church. Count the parked cars with men in them'}),
  talk(`tully: (He has walked over, wiping his hands.) If it's your mothers you're looking at, they'll be out by the laundry van, five o'clock. Nell fixed it. All seven of those fellas send her their shirts.`),
  talk(`clyde: Four on Emma's street. Three on ours. None on the river road.
   bonnie: That's kind of them. Leaving us one.
   clyde: That's what I don't like about it.`),
  pick('The river road is empty. Somebody has been careful to leave it empty. The mothers may get out by the laundry van, or they may not.',[
   ['river','Take the river road. If he wanted you here, he would have you','river',{st_took_river:true}],
   ['long','Go the long way, by the cement works and the rows','rows',{st_took_long:true}],
   ['decoy','They know every car but this one. Drive it past Emma\'s gate, and lead them all away','decoy',{st_took_decoy:true}]]),
  label('decoy'),
  go(R('parker_house',-10),'Past Emma\'s gate, at a walk. Then sound the horn, and let them see who it is',{inVehicle:true,music:'tension',checkpoint:true,spawn:[parked('watch_car','ford_police','parker_house',-45,{driver:'watch_man'}),ped('watch_man','deputy',R('parker_house',-47,4),{name:'Deputy',behavior:'drive',faction:'police'})],say:`bonnie: That's Mama at the window. Clyde, she's got her HAT on.
   clyde: She's been sat there in it since dinner time.`}),
  st('lose',{key:'watch_car',distance:220,heat:3,music:'chase',objective:'All seven cars have pulled out after you. Take them well out of West Dallas, and then be somewhere else. Mama is on the road by now, doing fifteen miles an hour',failIf:[{vehicleDestroyed:'tan_ford'}],say:`clyde: Twenty-three hundred miles, and nobody ever asked her a question.
   bonnie: ASK HER!`}),
  jump('field'),
  label('river'),go('hoover_camp','Follow the river road',{inVehicle:true,music:'tension'}),
  talk(`bonnie: There's a gray car under the bridge.
   clyde: I see it.
   bonnie: There's nobody in it. ...There's a rabbit's lettuce on the hood, Clyde. He's left us lettuce.`),jump('field'),
  label('rows'),go('cement_works','Go round by the cement works',{inVehicle:true}),
  talk(`bonnie: You brought me up here in a stolen Model A. You said it was all lit up like a jukebox.
   clyde: You wanted to live over there.
   bonnie: I still do. On Thursdays.`),
  label('field'),
  go('sharecropper_row','Meet the families beyond Sharecropper Row',{inVehicle:true,checkpoint:true}),
  swap('bonnie'),
  cut('6 May 1934',[
   shot('sharecropper_row',[-20,4,28],'sharecropper_row',5,'',{to:[8,0,-6]}),
   shot('@emma',[1,1.4,1.8],'@emma',4,`emma: You've done your hair.
    bonnie: You've done yours.`,{near:'sharecropper_row',fov:32})],{music:'romance',spawn:[who('emma','Emma Parker','woman_town',F('sharecropper_row',4,14),'emma_parker'),who('cumie','Cumie Barrow','woman_town',F('sharecropper_row',-4,14),'cumie_barrow'),who('henry_b','Henry Barrow','farmer',F('sharecropper_row',-6,15),'henry_barrow'),ped('billie','woman_town',F('sharecropper_row',6,16),{name:'Billie Jean',essential:true}),prop('fire','campfire',F('sharecropper_row',0,16)),parked('fams','ford_model_a','sharecropper_row',14)],place:[act('bonnie',F('sharecropper_row',3,16),'emma','sit'),act('clyde',F('sharecropper_row',-3,16),'cumie','sit')]}),
  ...branch([['st_took_decoy',talk(`cumie: Seven cars, and they went out of that street like it was burning. Henry drove us here the front way. He signalled at every corner.
   henry_b: It's the law.
   emma: I waved to the one with the puncture.`)]]),
  ...branch([['st_farmer_fed',talk(`Tenant farmer: Evening, folks. Don't get up. I'm only going to stand down there by the road with my rabbit gun, and if anybody comes I'm going to be very stupid at them.
   emma: Who's that?
   bonnie: We had him to supper once.`)]]),
  st('photograph',{key:'cumie',objective:'Take their picture. All of them. Get everyone in'}),
  talk(`bonnie: I want a word off everybody. For the last verse. The one that won't go out of your head. Write it on anything.
   henry_b: How's it spelled?
   bonnie: However you like, Mr. Barrow.`),
  st('collect',{keys:['w_emma','w_cumie','w_henry','w_billie','w_clyde'],checkpoint:true,weather:'cloudy',objective:'Five words, on five scraps, and here comes the wind across the cotton. Everybody up! Catch them before they get to the river',spawn:[['w_emma','A hymn sheet. Emma wrote "supper"',14,22],['w_cumie','The back of a letter to the Governor. Cumie wrote "both"',-13,25],['w_henry','A bill for gasoline. Henry wrote "gate"',-18,18],['w_billie','A gum wrapper. Billie Jean wrote "remember when"',18,30],['w_clyde','A road map, folded very small. He has not let anybody see',2,36]].map(([k,l,r,o])=>({...thing(k,'poem_sheet',F('sharecropper_row',r,o),l),quest:true})),say:`billie: It's gone over the ditch! Mama, stand on it!
   emma: I am nearly fifty years old!
   cumie: Mine's in the fire. No! No, it isn't, I've got it!`}),
  talk(`bonnie: Supper. Both. Gate. "Remember when", that's two, Billie. ...Clyde, yours only says "Bonnie".
   clyde: You said the one that won't go out.
   bonnie: ...I can't rhyme that with anything.
   clyde: No. I never could either.`),
  st('minigame',{game:'poem',opts:{theme:'last_page',lines:4,words:['supper','both','gate','remember']},objective:'Five words, one verse. Finish it, then give it to Mama'}),
  ...branch([['st_lied_emma',[pick('She has never said another word about Houston, and the company that did not exist. It is a lovely evening. It would be a pity to spoil it.',[
   ['leave_it','Leave it lie. Give her the poem','',{st_houston_left:true}],
   ['truth_now','"I knew, Mama. When I took the good coat. I knew what it was, and I looked you in the face and said cosmetics."','',{st_emma_truth:true},{sympathy:-3}]]),
   ...branch([['st_emma_truth',talk(`emma: You might have let me have tonight.
   bonnie: I know it.
   emma: I sat by that telephone a week, Bonnie. I had the operator looking for a building.
   bonnie: I know it, Mama. I won't do it again. Whatever it is, from now on, I'll tell you. Even if I can't say it.
   emma: ...I'm going to sit in the car a while.`)]])]]]),
  use('@emma','Give Mama the poem','Put it in her hand',{hold:2}),
  talk(`emma: I haven't got my glasses.
   bonnie: You've got them on.
   emma: ...Then I'll read it another time.
   bonnie: Mama. When it happens-
   emma: Don't.
   bonnie: When it happens, don't let them take me to a parlour. Bring me home. Let me lie in the front room one night with you and Billie sitting by. It'll be long enough till the next one.`),
  pick('"And after?" says Emma. She is looking at the fire. "Where do I put you?"',[
   ['together','"With him, Mama."','',{st_burial_together:true}],
   ['home','"Wherever you can walk to."','',{st_burial_home:true}],
   ['joke','"Somewhere with a view of a filling station."','',{st_burial_joke:true}]]),
  swap('clyde'),
  use('@cumie','Sit with your mother','Cumie has moved over to make room',{hold:1}),
  talk(`cumie: I pray for you both, by name. I used to pray you'd get away. Then I prayed you'd get caught.
   clyde: What do you pray now?
   cumie: That it's quick, son. God forgive me. That it's quick and that it's together.
   clyde: I'd say amen to that.`),
  ...branch([['st_emma_truth',talk(`henry_b: I brought the old saxophone, son. I thought we might have a tune.
   clyde: Not tonight, Pop. She's only just stopped.`)]],[st('minigame',{game:'sax',opts:{song:'levee_blues',difficulty:1},objective:'Henry has brought the old saxophone. One tune',music:'romance'})]),
  go(R('sharecropper_row',60),'It is time. Nobody has said so. Henry has started folding the blanket',{inVehicle:true,music:'sorrow',radius:16}),
  cut('',[shot('sharecropper_row',[-6,1.6,10],'@emma',7,`emma: She waved till the bend. She never does that. She always says it's bad luck to look back.`,{to:[0,2,6],fov:32})])],
 rewards:{money:0,sympathy:2,fame:0,items:{red_beans:2},unlock:{flags:{st_last_visit:true}}},medals:[{id:'ghost',text:'Nobody saw the tan Ford go',test:'stealth'},{id:'gleam',text:'Keep the new car new',test:'vehicleHealth>70'}]}),

mission(C,'st_32_black_lake','A House with a Porch','21 May 1934','st_31_trails_end',{
 giver:giver('John Cole','farmer','gibsland_store','john_cole'),
 blurb:'Ten quiet days in Louisiana. A roof that nearly keeps the rain out, a stove, a lake. In Gibsland people have begun to finish each other\'s sentences.',
 setup:{hour:9,weather:'cloudy',heat:0,character:'bonnie',companions:['henry_methvin'],teleport:'cole_house'},
 stages:[
  cut('21 May 1934',[
   shot('cole_house',[-15,3,21],'cole_house',6,`bonnie: It had stood empty since John Cole's people died in it. I put bluebonnets in a coffee can. You never saw a man look at a coffee can the way he looked at that one.`,{to:[6,0,-6],lookUp:2}),
   shot('@clyde',[1,1.5,2],'@clyde',5,`clyde: There's daylight coming through that roof.
    bonnie: It's pretty.
    clyde: There's rain coming over that lake.
    bonnie: ...It's less pretty.`,{near:'cole_house',fov:34})],{music:'romance',spawn:[parked('tan_ford','ford_v8_sedan','cole_house',8,{color:0xb9a98a}),thing('broom','rope',B('cole_house',3,4),'Broom'),thing('shutter','crowbar',F('cole_house',-7,5),'Hammer and nails')]}),
  st('collect',{keys:['broom','shutter','sh1','sh2','sh3','sh4'],timeLimit:110,checkpoint:true,objective:'The rain is half way across the lake. Find hammer, nails, a broom to stand on the wrong way up, and enough shingles to keep one bed dry. Anybody with two hands',onFail:{flags:{st_roof_leaks:true}},onDone:{flags:{st_roof_whole:true}},spawn:[['sh1','Shingles, off the hen house',B('cole_house',-9,9)],['sh2','Shingles, holding up a table',I('cole_house',-3,2)],['sh3','A tin sign for snuff',R('cole_house',26,6)],['sh4','The lid of a flour bin',B('cole_house',8,12)]].map(([k,l,at])=>({...thing(k,'lumber_load',at,l),quest:true})),say:`henry_methvin: This one says SNUFF, Miss Bonnie.
   bonnie: Then we'll be the only roof in Louisiana with something to say!`}),
  use({...F('cole_house',0,-3),layer:'roof'},'Hammer','Up on the roof, all of you who can stand on a slope. Nail down what you have got',{hold:4,timeLimit:50,weather:'cloudy',onFail:{flags:{st_roof_leaks:true,st_roof_whole:false}},say:`clyde: I could build you an engine.
   bonnie: Could you build me a shelf?
   clyde: ...What's it need to do?`}),
  st('photograph',{at:R('cole_house',85,3),objective:'You can see the whole road from up here. It is a nice view. Look at it properly',music:'tension',spawn:[parked('ivy_truck','truck_flatbed','cole_house',84,{driver:'ivy'}),who('ivy','Ivy Methvin','farmer',R('cole_house',83,3),'ivy_methvin',{behavior:'drive'}),who('ava','Ava Methvin','woman_town',R('cole_house',86,3),'ava_methvin')],say:`bonnie: That's Henry's daddy. That's the second time he's been by.
   clyde: He'll be looking at the lake.
   bonnie: He always waves.
   clyde: He's got both hands on the wheel. I would, with that hub. ...Hold on. There it goes.`}),
  st('collect',{keys:['loose_wheel'],timeLimit:38,objective:'The front wheel has left Ivy\'s truck, and it is coming down the hill by itself, past the gate, on its way to the lake. Somebody STOP it',music:'town',onFail:{flags:{st_wheel_swam:true}},spawn:[{...thing('loose_wheel','tyre_new',B('cole_house',4,30),'One truck wheel, making up its mind'),quest:true}]}),
  ...branch([['st_wheel_swam',talk(`bonnie: It's in the lake, Clyde.
   clyde: I can see it's in the lake.
   bonnie: Are you going in, or shall I?
   clyde: ...There's a fish on it.`)]],[talk(`henry_methvin: I got it! It got me, but I got it!`)]),
  swap('clyde'),
  use('@ivy_truck','Get down in the dirt and mend the hub','Everybody lift. Clyde needs the axle this high off the ground, for as long as it takes, and he is in his good trousers',{hold:6,say:`clyde: That wheel'll leave you on the side of the road some morning.
   ivy: I expect it will.`}),
  talk(`ivy: You planning on staying, Mr. Barrow?
   clyde: I'd like to buy the place. I'd put in a pump.
   ivy: ...Well. A pump'd be a fine thing.
   ava: Ivy. Your hands.
   bonnie: Come in and get dry, Mrs. Methvin. We've got a roof.
   ava: No. No, thank you. We only came to- we were only passing.`,{with:'ivy'}),
  swap('bonnie',{checkpoint:true}),
  cut('',[shot('cole_house',[-9,2,13],'cole_house',4,`bonnie: Here it comes!`,{to:[3,0,-4],lookUp:3})],{weather:'rain',music:'romance'}),
  ...branch([['st_roof_leaks',[
   st('collect',{keys:['pt1','pt2','pt3','pt4','pt5'],timeLimit:60,objective:'It is raining in the kitchen, on the bed, on the stove and on the poems. Pots! Cans! Hats! Under every drip',onFail:{flags:{st_wet_bed:true}},spawn:[['pt1','stew_pot','The stew pot, for the big one',-3,-2],['pt2','coffee_tin','The coffee can. Mind the flowers',2,1],['pt3','tin_cup','A tin cup, for the one over the bed',4,-3],['pt4','fedora','Clyde\'s hat',-4,3],['pt5','milk_can','The milk can, from the porch',0,5]].map(([k,i,l,r,o])=>({...thing(k,i,I('cole_house',r,o),l),quest:true})),say:`henry_methvin: It's coming in under SNUFF!`}),
   talk(`bonnie: Listen. Stop. Everybody stand still and listen. ...It's a tune.
   clyde: The can's flat.
   bonnie: The can's the ALTO.`)]]],
   [talk(`bonnie: Listen to that.
   clyde: To what?
   bonnie: It's out THERE. It's all of it out there, and we're in here.
   clyde: ...I never mended a thing before that I didn't have to drive away in.`)]),
  go('gibsland_cafe','It has blown over. Go into Gibsland for coffee and the papers',{limp:true,weather:'clear',checkpoint:true,spawn:[who('rosa','Rosa Canfield','waitress',I('gibsland_cafe',0,-2),'rosa_canfield',{behavior:'work'}),who('odessa','Sister Odessa','woman_town',F('gibsland_cafe',6,5),'sister_odessa')]}),
  st('buy',{item:'coffee',count:2,at:'gibsland_cafe',objective:'Two coffees',say:`rosa: You're the lady from the Cole place. With the husband who tips.`}),
  talk(`odessa: Sit down, child. That's it. My grandson cuts timber for the sheriff's cousin. He says there's four strangers at the hotel in Arcadia who fish all day and don't own a pole.
   bonnie: Why are you telling me?
   odessa: You carried my basket. I don't know your name, and I don't mean to learn it. I'm only an old woman talking about fishing. But don't you carry that home by yourself, now. A thing like that wants two.`,{with:'odessa',objective:'The old woman on the bench has patted the seat beside her'}),
  pick('Four strangers with no poles. Clyde is over the road, buying screws. For a shelf.',[
   ['tell','Tell him everything','told',{st_warned_clyde:true}],
   ['shelf','He is choosing the screws one by one. Tell him another day','shelf',{st_kept_quiet:true}]]),
  label('told'),
  use('@fisher','Ask him what they are biting on','There is one by the bridge on the way home. Now he has a pole. Stop, and be a neighbour',{hold:1.5,music:'tension',checkpoint:true,spawn:[ped('fisher','man_town',on('gibsland_cafe','cole_house',.5),{name:'Man with a new fishing pole',behavior:'sit',essential:true})],say:`fisher: Biting on? ...Oh. Fish food, ma'am.
   bonnie: You've got no hook on it.
   fisher: No ma'am. I guess I don't like to hurt them.
   bonnie: That's a kind thing to say.
   fisher: ...You go on home, ma'am. You go on a long way home.`}),
  talk(`clyde: Then we go.
   bonnie: Where?
   clyde: ...I don't know. I always knew before.
   bonnie: You bought eight screws.
   clyde: It'll be level. I'll use a glass of water.
   bonnie: Till the end of the week, then. Till the end of the week, and then wherever you like.`),jump('shreve'),
  label('shelf'),talk(`clyde: Brass. They don't rust.
   bonnie: What'll we put on it?
   clyde: You all right?
   bonnie: I'm thinking what to put on it.`),
  label('shreve'),
  go(R('shreveport_docks',-20),'Drive Henry to the docks for sandwiches and a clean shirt',{inVehicle:true,checkpoint:true,music:'town'}),
  st('follow',{key:'henry_w',path:[F('shreveport_docks',-8,8),F('shreveport_docks',-22,14),F('shreveport_docks',-40,20)],min:3,max:45,objective:'Henry has gone in for the sandwiches. Watch him',spawn:[ped('henry_w','henry_methvin',F('shreveport_docks',0,6),{name:'Henry Methvin',faction:'gang',behavior:'scripted',essential:true}),parked('patrol','ford_police','shreveport_docks',12)]}),
  cut('',[shot('shreveport_docks',[-12,2.4,17],'@henry_w',4,`clyde: Police car. Go round the block, he'll wait.`,{fov:36}),
   shot('@henry_w',[.8,1.5,1.5],'@henry_w',5,`henry_w: Mr. Barrow never did look back for me but the once. I counted on it. I counted on him looking.`,{near:'shreveport_docks',fov:28})],{music:'sorrow'}),
  ...branch([['st_henry_welcomed',talk(`henry_w: He'd said, everybody goes. In the fog. He never even asked my name first.`,{with:'henry_w'})]],[talk(`henry_w: He'd said I owed him. Well. I expect this is me not paying.`,{with:'henry_w'})]),
  st('race',{checkpoints:[R('shreveport_docks',60),R('shreveport_docks',90),R('shreveport_docks',40),R('shreveport_docks',4)],laps:1,rivals:[],inVehicle:true,timeLimit:75,remove:['henry_w'],objective:'Once round the block, like people with nowhere to be, and back at the door before he comes out of it',music:'tension',onFail:{flags:{st_block_slow:true}}}),
  talk(`bonnie: He's gone. The sandwiches are on the counter. He'd paid.
   clyde: He knows where to go. If we're split up, we meet at his daddy's. Wednesday morning, on the Sailes road.`),
  pick('He paid for the sandwiches. Henry never pays for anything.',[
   ['say','"Clyde. He paid."','',{st_doubted_henry:true}],
   ['trust','"He\'s only a boy. He\'ll be there."','',{st_trusted_henry:true}]]),
  jump('doubt','st_doubted_henry'),talk(`clyde: Yes. He'll be there.`),jump('eve'),
  label('doubt'),talk(`clyde: I went back for Raymond.
   bonnie: I know you did.`),...branch([['st_back_for_buck',talk(`clyde: I went back for Buck. It wasn't any use and I'd do it again tonight. I'm not leaving a boy standing in a road.
   bonnie: Even if?
   clyde: Even if.`)]],[talk(`clyde: I didn't go back for Buck. I hear about it every night. I'm not leaving another one standing in a road.
   bonnie: Even if?
   clyde: Even if.`)]),
  label('eve'),
  cut('Meanwhile, a smokehouse',[
   shot('gibsland_church',[-9,2,13],'@hamer',5,`kern: He wants it in writing. A full pardon for the boy in Texas.
    hamer: He has it.
    ivy_c: And nobody'd know it was us.
    hamer: Everybody will know it was you, Mr. Methvin.`,{fov:34}),
   shot('@ivy_c',[.8,1.4,1.5],'@ivy_c',6,`ivy_c: He mended my truck. This morning. He got down in the dirt in his good trousers.
    hamer: Which wheel?
    ivy_c: ...The front. The front left.
    hamer: Then that's the one that will be off.
    ivy_c: He's my boy, Sheriff. Henry's my BOY.`,{near:'gibsland_church',fov:28,to:[0,0,-.2]})],{grade:'noir',teleport:'gibsland_church',music:'tension',spawn:[ped('hamer','hamer',F('gibsland_church',0,4),{name:'Frank Hamer',faction:'civilian',essential:true}),who('kern','Sheriff Amos Kern','deputy',F('gibsland_church',3,4),'amos_kern',{faction:'civilian'}),who('ivy_c','Ivy Methvin','farmer',F('gibsland_church',-2,5),'ivy_methvin')]}),
  ...branch([['st_took_decoy',talk(`kern: What'll they be driving?
   hamer: Tan Ford V8. Arkansas plates. They showed it to the whole of West Dallas, to get their mothers out from under a watch.
   kern: That was foolish.
   hamer: No. It wasn't foolish.`)]]),
  use(I('cole_house',2,-4),'Put up the shelf','Home. Eight brass screws, a plank, and a glass of water to see if it is level',{hold:3,grade:'color',teleport:'cole_house',music:'romance',say:`clyde: Look. It's level.
   bonnie: It's the best shelf I ever saw.`}),
  pick('One shelf, and one thing to put on it.',[
   ['can','The coffee can, with the bluebonnets','',{st_shelf_flowers:true}],
   ['poem','The poems','',{st_shelf_poems:true}],
   ['gun','His pistol. Up there, out of the way','',{st_shelf_pistol:true}]]),
  ...branch([['st_roof_leaks',talk(`clyde: I'll do that roof properly. There's a man in Gibsland has shingles.
   bonnie: Leave the one that says SNUFF.`)]],[talk(`clyde: Not a drop. Not one drop, did you see?
   bonnie: I saw. I'd put it on the sign. Barrow. Roofs.`)]),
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
  cut('',[shot('cole_house',[-7,1.7,10],'@ava_n',5,`ava_n: I won't come in.
    bonnie: Mrs. Methvin? You're wet through.
    ava_n: I got as far as your gate, and I turned round, and I got as far as the road, and I turned round.`,{fov:34}),
   shot('@ava_n',[.7,1.5,1.4],'@ava_n',7,`ava_n: My boy said you never asked his name. In that fog. He said you only said, everybody goes. ...Did you tell your mother that you'd be home some time?
    clyde: Yes ma'am.
    ava_n: So did he. That's all it is. That's all it ever was.`,{near:'cole_house',fov:28,to:[0,0,-.2]})],{music:'tension',weather:'rain',spawn:[who('ava_n','Ava Methvin','woman_town',F('cole_house',0,4),'ava_methvin')],place:[act('ava_n',F('cole_house',0,4),'bonnie'),act('bonnie',F('cole_house',0,1),'ava_n')]}),
  pick('She is looking at the front left wheel of the tan Ford, and not at you. "I wouldn\'t come Wednesday," she says, "if it was me."',[
   ['thank','"It\'s kind of you to walk so far, ma\'am. Mind the step, it\'s new." Let her go home','',{st_ava_came:true}],
   ['ask','Bring her a chair. Ask her nothing. Wait','',{st_ava_came:true,st_way_out:true}]]),
  ...branch([['st_way_out',talk(`ava_n: There's six of them. They go up in the pines tonight, and they'll lie there till you come. He's to have the wheel off, and you're to stop, because you always do.
   clyde: And if we don't come?
   ava_n: Then they'll know that somebody walked over here in the rain. It isn't you they'd hang for it.
   bonnie: Drink that. It's the good cup. ...What's the law going to do to you if we do come, and it all goes just the way they want it?
   ava_n: Why, nothing.
   bonnie: Clyde. Come outside a minute.`,{with:'ava_n'})]],[talk(`ava_n: No. Well. I said it. Nobody can say I never said it.
   clyde: What did she mean?
   bonnie: ...She meant what she said.`)]),
  label('no_knock'),
  cut('',[shot('cole_house',[5,1.6,8],'cole_house',7,`bonnie: Leave the door open. You can hear the frogs.
    clyde: They sound like a flat tyre.
    bonnie: Clyde. If we'd met some other way.
    clyde: I'd have come in for a cup of something.`,{fov:34,to:[0,2,8],lookUp:2})],{music:'romance'})],
 rewards:{money:0,sympathy:3,fame:0,items:{},unlock:{safehouses:['cole_house'],flags:{st_black_lake:true}}},medals:[{id:'peace',text:'A quiet day: nobody hurt',test:'noKills'},{id:'shelf',text:'Take no damage',test:'noDamage'}]}),

mission(C,'st_33_sailes_road','Sailes Road','23 May 1934','st_32_black_lake',{
 requires:{missions:['st_32_black_lake'],flags:{st_way_out:false,st_ford_gone:false},afterDay:dayOf('23 May 1934')},
 blurb:'Wednesday.',
 setup:{hour:8,weather:'clear',heat:0,character:'bonnie',teleport:'cole_house'},
 stages:[
  cut('Wednesday, 23 May 1934',[
   shot('cole_house',[-16,5,24],'cole_house',5,'',{to:[6,-2,-6],lookUp:2}),
   shot('@bonnie',[.7,1.4,1.4],'@clyde',5,`clyde: You're up.
    bonnie: I've been up. I watched it get light. It does it a bit at a time, did you know that? You can't catch it at it.`,{near:'cole_house',fov:30})],{music:'romance',spawn:[parked('tan_ford','ford_v8_sedan','cole_house',8,{color:0xb9a98a}),thing('sax','satchel',I('cole_house',-3,-2),'Saxophone case'),thing('sheets','road_map',I('cole_house',3,-1),'Sheet music'),thing('magazine','road_map',I('cole_house',2,2),'Movie magazine')]}),
  pick('What does she wear?',[
   ['red','The red dress','',{st_wore_red:true}],
   ['blue','The blue one, from the day she got out of jail','',{st_wore_blue:true}]]),
  jump('shoes','st_gift_shoes'),talk(`bonnie: Bring the typewriter. I might want it.`),jump('pack'),
  label('shoes'),talk(`bonnie: Red shoes. Size three. They hurt like sin, and I'm wearing them anyway.`),
  label('pack'),
  st('collect',{keys:['sax','sheets','magazine'],objective:'Put your things in the car'}),
  use('@tan_ford','Put a flower on the dash','The coffee can has one bluebonnet left',{hold:1}),
  st('enter',{vehicle:'tan_ford',objective:'Get in. Clyde drives in his socks',seat:1}),
  go('gibsland_cafe','Breakfast at Rosa\'s',{inVehicle:true,checkpoint:true,say:`bonnie: You've got your shoes off.
   clyde: I can feel her better.
   bonnie: You'll be buried in your socks.
   clyde: They're good socks.`}),
  cut('',[shot('@rosa',[1,1.5,1.8],'@rosa',4,`rosa: Two to go? Fried bologna's fresh. You two are out early.
    bonnie: We're meeting somebody.`,{near:'gibsland_cafe',fov:34})],{music:'town',spawn:[who('rosa','Rosa Canfield','waitress',I('gibsland_cafe',0,-2),'rosa_canfield',{behavior:'work'}),ped('regular','farmer',I('gibsland_cafe',-3,2),{name:'Man at the counter',behavior:'sit',essential:true}),ped('kid_mother','woman_town',F('gibsland_cafe',5,6),{name:'Young mother',essential:true})]}),
  st('buy',{item:'sandwich',count:2,at:'gibsland_cafe',objective:'Two sandwiches and a coffee'}),
  pick('There is change from a dollar, and a minute to spare.',[
   ['tip','Leave it all for Rosa','',{st_tipped_rosa:true},{sympathy:1}],
   ['ride','Ask the young mother if she needs a ride somewhere','',{st_offered_ride:true},{sympathy:1}],
   ['window','Sit at the table by the window a minute longer','',{st_sat_window:true}]]),
  jump('ride','st_offered_ride'),jump('sit','st_sat_window'),
  talk(`rosa: Honey, this is sixty cents!
   bonnie: I used to do your job. It's the feet, isn't it?
   rosa: It's ALWAYS the feet.`),jump('leave'),
  label('ride'),talk(`kid_mother: That's kind. We're only going to the church. Which way are you headed?
   bonnie: Sailes.
   kid_mother: Oh, no, then. That's the other way.`),jump('leave'),
  label('sit'),talk(`clyde: What are you looking at?
   bonnie: Nothing. A street. A dog. That man can't fold his newspaper.
   clyde: You want to go?
   bonnie: In a second. He's nearly got it.`),
  label('leave'),
  swap('clyde',{checkpoint:true}),
  st('enter',{vehicle:'tan_ford',objective:'Drive to the Sailes road'}),
  go(on('gibsland_cafe','ambush_site',.45),'South, through the pines. There is no hurry',{inVehicle:true,music:'finale',radius:16,say:`bonnie: Tell me the garage again.
   clyde: Two bays. No, three. A pit, so I'm not on my back. And a sign.
   bonnie: What's the sign say?
   clyde: Barrow and Wife.
   bonnie: ...Not Parker?
   clyde: You can paint it yourself.`}),
  ...branch([['st_kept_quiet',talk(`bonnie: I should have told you something, the day of the shelf. An old lady said there were four men at Arcadia. Fishing, with no poles.
   clyde: She told me too.
   bonnie: You never said!
   clyde: You were looking at the shelf.`)],['st_warned_clyde',talk(`bonnie: The end of the week, you said.
   clyde: It's only Wednesday.
   bonnie: And then wherever I like.
   clyde: Say where.
   bonnie: ...I'm thinking. Keep driving, I'm thinking.`)]]),
  ...branch([['st_ava_came',talk(`bonnie: She said not to come.
   clyde: I know what she said.
   bonnie: Even if?
   clyde: There's a boy stood in that road. ...It might be only a wheel.`)]]),
  jump('last_tease','st_first_tease'),jump('last_cup','st_first_cup'),
  talk(`bonnie: What do you do, when you're not driving?
   clyde: You asked me that before.
   bonnie: I'm asking again. You never answered.
   clyde: I look at you, mostly.`),jump('road'),
  label('last_tease'),talk(`bonnie: Roll that window up. You're letting Christmas out.
   clyde: It's May.
   bonnie: I know what it is.`),jump('road'),
  label('last_cup'),talk(`clyde: You never said a word, that first night. You just gave me the good cup.
   bonnie: It wasn't the good one. The good one was chipped.
   clyde: Well. I never knew that.`),
  label('road'),
  st('wait',{seconds:6,objective:'',say:`bonnie: Want half of this?`}),
  go(on('gibsland_cafe','ambush_site',.88),'Look for Henry',{inVehicle:true,radius:18}),
  cut('',[shot('ambush_site',[-18,2.2,24],'@ivy',4,`bonnie: That's Ivy's truck. He's got the wheel off.`,{fov:34}),
   shot('ambush_site',[9,2.4,-11],'ambush_site',3,'',{fov:40})],{music:null,spawn:[who('ivy','Ivy Methvin','farmer',R('ambush_site',-4,4),'ivy_methvin',{behavior:'scripted'}),parked('ivy_truck','truck_flatbed','ambush_site',0,{locked:true})]}),
  pick('The hub you mended is lying in the grass. Your foot is over the pedal.',[
   ['slow','Slow down and see if he needs help','slow',{st_last_slow:true}],
   ['on','Keep going','go',{st_last_on:true}]],{timeLimit:20}),
  label('slow'),talk(`clyde: Morning, Ivy. That wheel?`),jump('end'),
  label('go'),talk(`bonnie: Clyde. We can't just pass him.
   clyde: No.
   clyde: ...No, we can't.`),
  label('end'),
  go(R('ambush_site',2),'',{inVehicle:true,radius:12}),
  cut('',[shot('@bonnie',[-.9,1.3,.8],'@bonnie',4,'',{near:'ambush_site',fov:24}),
   shot('@clyde',[.9,1.3,.8],'@clyde',3,'',{near:'ambush_site',fov:24}),
   shot('ambush_site',[0,14,30],'ambush_site',5,'',{lookUp:16,to:[0,10,6]})],{ambient:'birds',music:null}),
  cut('',[shot('ambush_site',[0,40,50],'ambush_site',7,'',{lookUp:30,to:[0,22,14]})],{flash:'white',fade:'white',silence:true}),
  // Afterwards
  cut('The same noon',[
   shot('gibsland_store',[-14,3,20],'gibsland_store',6,`Newspaper: It was over in sixteen seconds. By noon there were ten thousand people in a village of two thousand. They took the glass. They took the shells out of the trees.`,{to:[6,0,-4]}),
   shot('@purvis',[.8,1.5,1.6],'@purvis',6,`purvis: They telephoned for help from the next parish and I said I would come. I'd met her. I don't believe I told them that.
    purvis: She'd asked me to do her hair.`,{near:'gibsland_store',fov:28})],{music:'sorrow',grade:'newsreel',teleport:'gibsland_store',spawn:[ped('purvis','banker',F('gibsland_store',2,4),{name:'Dell Purvis, undertaker',essential:true})]}),
  ...branch([['st_wore_red',talk(`purvis: It was a red dress. You could tell it had been her good one.`)],['st_wore_blue',talk(`purvis: It was a blue dress, an old one. It had been let out and taken in. Somebody'd been careful of it.`)]]),
  jump('ub','st_undertaker_paid'),talk(`purvis: They put us out on a bridge in the rain, that time. I was sore about it for a year. I did her hair the best I knew.`),jump('hm'),
  label('ub'),talk(`purvis: He gave us five dollars for the fare. Sophie never would spend it. It's in the Bible.`),
  label('hm'),
  cut('',[shot('ambush_site',[-7,1.7,10],'@hamer_e',7,`Reporter: Captain Hamer! How does it feel?
    hamer_e: I hated to bust the cap on a woman.
    Reporter: Is that all?
    hamer_e: I'd read her poems.`,{fov:30,to:[1,0,-2]})],{grade:'noir',teleport:'ambush_site',spawn:[ped('hamer_e','hamer',R('ambush_site',-2,3),{name:'Frank Hamer',faction:'civilian',essential:true})]}),
  ...branch([['st_tell_laugh',talk(`Newspaper: Chief Percy Boyle, asked again if he had anything to add, said: "Only what I said before. She told me she never laughed. I believed her. You can print that as often as you like."`)],['st_tell_mother',talk(`Emma Parker: That police chief telephoned. Before anybody else did. He said, Mrs. Parker, she told me to tell you she was eating. He said, I ought to have rung you in April, and I didn't, and I'm ashamed.`)],['st_tell_cigar',talk(`Newspaper: Chief Percy Boyle wishes it known, once more, that she did not smoke cigars.`)]]),
  jump('b_together','st_burial_together'),jump('b_joke','st_burial_joke'),
  cut('West Dallas',[shot('parker_house',[-13,3,19],'@emma',8,`emma: She said, wherever you can walk to. There's a place a mile and a quarter from this step. I've just been and paced it. I could do that Sundays.`,{to:[4,0,-4],fov:34})],{grade:'color',teleport:'parker_house',spawn:[who('emma','Emma Parker','woman_town',F('parker_house',0,3),'emma_parker')]}),jump('blanche'),
  label('b_together'),cut('West Dallas',[shot('parker_house',[-13,3,19],'@emma',8,`emma: She asked me to lay her with him. I heard her ask. I want it written down that I heard her.
    emma: He had her two years. Look what he did with them. He can't have her any more.`,{to:[4,0,-4],fov:34})],{grade:'color',teleport:'parker_house',spawn:[who('emma','Emma Parker','woman_town',F('parker_house',0,3),'emma_parker')]}),jump('blanche'),
  label('b_joke'),cut('West Dallas',[shot('parker_house',[-13,3,19],'@emma',8,`emma: They telephoned to ask me where. I told them, and I'd put the receiver down before I thought. There's a filling station right across the road from that gate. I've had to sit down on the step.`,{to:[4,0,-4],fov:34})],{grade:'color',teleport:'parker_house',spawn:[who('emma','Emma Parker','woman_town',F('parker_house',0,3),'emma_parker')]}),
  label('blanche'),
  cut('',[shot('barrow_station',[-11,2.4,16],'@cumie',6,`cumie: Henry's gone out to the stone yard. He had the one cut in November, for both of them, because it was cheaper. There's just room.`,{fov:34}),
   shot('eastham_farm',[-30,6,40],'eastham_farm',7,`Letter: Dear Mother Barrow. They let me hear it on the radio. I sat down and dealt the cards. Red ten on the black jack. I don't know why I'm telling you. Blanche.`,{to:[10,0,-8],lookUp:4})],{music:'sorrow',teleport:'barrow_station',spawn:[who('cumie','Cumie Barrow','woman_town',F('barrow_station',1,3),'cumie_barrow')]}),
  jump('dep','st_deputy_home'),jump('last'),
  label('dep'),talk(`Telegram: MRS EMMA PARKER WEST DALLAS. YOUR DAUGHTER ONCE STOPPED A CAR SO THAT I COULD TELEPHONE MY WIFE. THOUGHT YOU SHOULD HAVE THAT FROM SOMEBODY. RESPECTFULLY JOE NANCE DEPUTY.`),
  label('last'),
  jump('e_poem','st_opal_poem'),jump('e_photo','st_burned_negatives'),
  st('ending',{id:'the_road',text:'Bonnie Parker was twenty-three and Clyde Barrow was twenty-five. Nine peace officers and several civilians were killed by the gang, and each of them had a kitchen, too. The two were buried in separate cemeteries, on opposite sides of the river. Opal Reeves ran the interview on page one with the last line restored: "She did not laugh. She asked me to say that she had."'}),jump('fin'),
  label('e_poem'),
  st('ending',{id:'the_poem',text:'Bonnie Parker was twenty-three and Clyde Barrow was twenty-five. Nine peace officers and several civilians were killed by the gang, and nobody wrote verses for them. The two were buried in separate cemeteries, on opposite sides of the river. Opal Reeves printed the poem on page one, without the cigar. It scanned.'}),jump('fin'),
  label('e_photo'),
  st('ending',{id:'the_photograph',text:'Bonnie Parker was twenty-three and Clyde Barrow was twenty-five. Nine peace officers and several civilians were killed by the gang, and their photographs were printed once, and small. The two were buried in separate cemeteries, on opposite sides of the river. The picture with the cigar ran in every paper in the country. It is still running.'}),
  label('fin'),
  ...branch([['st_ava_came',talk(`Newspaper, page nine: Mrs. Ava Methvin told the inquest that she had walked over to the Cole house on the Monday night, in the rain, and had been given a kind answer. She was not asked what she had said.`,{music:null})]],[talk(`Newspaper, page nine: Mrs. Ava Methvin told the inquest that she had walked as far as the gate of the Cole house on the Monday night, in the rain, and stood there some time, and gone home again. She was not asked why.`,{music:null})])],
 rewards:{money:0,sympathy:10,fame:50,items:{},unlock:{flags:{st_story_complete:true}}},medals:[{id:'slowly',text:'Nobody else hurt on the last day',test:'noKills'}],
 epilogue:'The story is over. The roads are still there: you can go on driving them, in any year before this one.',
 news:{headline:'BARROW AND PARKER SLAIN IN LOUISIANA',body:'Two years, thirteen graves. Six officers waited two nights in the pines at Sailes. A half-eaten sandwich was found on the seat.'}}),
];
