// Chapter 6, The Net. April to May 1934, and after.
import {branch,F,I,B,R,RH,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,car,parked,thing,prop,law,mission,giver} from './_story_kit.js';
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
  st('escort',{key:'boyle',at:on('commerce_mine','drive_diner',.35),inVehicle:true,objective:'The chief is grazed and in shock. Put him in the back and go',checkpoint:true,failIf:[{dead:'boyle'},{vehicleDestroyed:'mud_ford'}],heat:3,music:'chase'}),
  st('escape',{heatBelow:1,objective:'Fourteen hours of back roads. Lose them all'}),
  talk(`boyle: That's Mrs. Barrow, is it?
   bonnie: Miss Parker. Hold still, this'll sting.
   boyle: You do that well.
   bonnie: I've had the practice. Clyde, give him a shirt. He can't go home to his wife like that.`,{music:'blues'}),
  st('buy',{item:'blue_plate',count:4,at:'drive_diner',objective:'Get four suppers from the Sixty-Six Diner. The chief will have the pork chop',hour:19}),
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
 news:{headline:'CHIEF FREED, CONSTABLE BURIED',body:'Constable Cal Abbott, 60, was laid to rest by the lead miners he had policed for ten years. Chief Percy Boyle, released after fourteen hours, was asked by reporters for any message. He had one, and gave it.'}}),

mission(C,'st_31_trails_end','The Last Page','6 May 1934','st_30_mud',{
 giver:giver('Emma Parker','woman_town','parker_house','emma_parker'),
 blurb:'A new car the colour of sand, a poem in its last draft, and two hours in a field with everyone who ever loved them.',
 setup:{hour:13,weather:'clear',heat:0,character:'clyde',teleport:'dallas_mansion'},
 stages:[
  st('sneak',{at:R('dallas_mansion',18,4),detectors:['gardener'],objective:'There is a tan Ford V8 in the drive on Swiss Avenue. Get to it without the gardener noticing',spawn:[parked('tan_ford','ford_v8_sedan','dallas_mansion',18,{color:0xb9a98a,locked:true}),ped('gardener','worker',F('dallas_mansion',-8,8),{name:'Gardener',behavior:'work',essential:true})],say:`bonnie: That one. That's a car for going to see your mother in.`}),
  st('minigame',{game:'hotwire',opts:{difficulty:2},objective:'Start her'}),
  st('enter',{vehicle:'tan_ford',objective:'Take the wheel'}),
  go('west_dallas_scrap','Change the plates at the scrapyard',{inVehicle:true,checkpoint:true,say:`clyde: Twenty-three hundred miles on her. She's a baby.
   bonnie: Does she have a name?
   clyde: She's a Ford.
   bonnie: Hello, Ford.`}),
  use('@tully','Trade plates','Tully has a set from Arkansas',{hold:2,spawn:[who('tully','Tully Banks','worker',F('west_dallas_scrap',3,3),'tully_banks')],say:`tully: Man was here. Big, quiet. Didn't ask me anything. Bought a hubcap, stood there a while, and left it on the counter.
   clyde: What'd you tell him?
   tully: Nothing. He thanked me for it.`}),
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
  talk(`clyde: Four on Emma's street. Three on ours. None on the river road.
   bonnie: That's kind of them. Leaving us one.
   clyde: That's what I don't like about it.`),
  pick('The river road is empty. Somebody has been careful to leave it empty. And the mothers are still behind their curtains, with a car on each end of the street.',[
   ['river','Take the river road. If he wanted you here, he would have you','river',{st_took_river:true}],
   ['long','Go the long way, by the cement works and the rows','rows',{st_took_long:true}],
   ['decoy','They know every car but this one. Drive it past Emma\'s gate, and lead them all away','decoy',{st_took_decoy:true}]]),
  label('decoy'),
  go(R('parker_house',-10),'Past Emma\'s gate, at a walk. Then sound the horn, and let them see who it is',{inVehicle:true,music:'tension',checkpoint:true,spawn:[parked('watch_car','ford_police','parker_house',-45,{driver:'watch_man'}),ped('watch_man','deputy',R('parker_house',-47,4),{name:'Deputy',behavior:'drive',faction:'police'})],say:`bonnie: That's Mama at the window. Clyde, she's got her HAT on.
   clyde: She's been sat there in it since dinner time.`}),
  st('lose',{key:'watch_car',distance:220,heat:3,music:'chase',objective:'All seven cars have pulled out after you. Take them well out of West Dallas, and then be somewhere else',failIf:[{vehicleDestroyed:'tan_ford'}],say:`clyde: Twenty-three hundred miles, and nobody ever asked her a question.
   bonnie: ASK HER!`}),
  st('escape',{heatBelow:1,objective:'Lose the last of them. Mama is on the road by now, doing fifteen miles an hour'}),jump('field'),
  label('river'),go('hoover_camp','Follow the river road',{inVehicle:true,music:'tension'}),
  talk(`bonnie: There's a gray car under the bridge.
   clyde: I see it.
   bonnie: There's nobody in it. ...There's a rabbit's lettuce on the hood, Clyde. He's left us lettuce.`),jump('field'),
  label('rows'),go('cement_works','Go round by the cement works',{inVehicle:true}),
  talk(`bonnie: You brought me up here in a stolen Model A. You said it was all lit up like a jukebox.
   clyde: You wanted to live over there.
   bonnie: I still do. On Thursdays.`),
  label('field'),
  go('sharecropper_row','Meet the families beyond Sharecropper Row',{inVehicle:true,checkpoint:true,hour:17.5}),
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
  st('minigame',{game:'poem',opts:{theme:'last_page',lines:6},objective:'Finish the last verse, then give it to Mama',checkpoint:true}),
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
  st('minigame',{game:'sax',opts:{song:'levee_blues',difficulty:1},objective:'Henry has brought the old saxophone. One tune',music:'romance'}),
  go(R('sharecropper_row',60),'Two hours. That was two hours',{inVehicle:true,music:'sorrow',radius:16}),
  cut('',[shot('sharecropper_row',[-6,1.6,10],'@emma',7,`emma: She waved till the bend. She never does that. She always says it's bad luck to look back.`,{to:[0,2,6],fov:32})])],
 rewards:{money:0,sympathy:2,fame:0,items:{red_beans:2},unlock:{flags:{st_last_visit:true}}},medals:[{id:'ghost',text:'Nobody saw the tan Ford go',test:'stealth'},{id:'gleam',text:'Keep the new car new',test:'vehicleHealth>70'}]}),

mission(C,'st_32_black_lake','A House with a Porch','21 May 1934','st_31_trails_end',{
 giver:giver('John Cole','farmer','gibsland_store','john_cole'),
 blurb:'Ten quiet days in Louisiana. A roof that nearly keeps the rain out, a stove, a lake. In Gibsland people have begun to finish each other\'s sentences.',
 setup:{hour:8,weather:'clear',heat:0,character:'bonnie',companions:['henry_methvin'],teleport:'cole_house'},
 stages:[
  cut('May 1934',[
   shot('cole_house',[-15,3,21],'cole_house',6,`bonnie: It had stood empty since John Cole's people died in it. I put bluebonnets in a coffee can. You never saw a man look at a coffee can the way he looked at that one.`,{to:[6,0,-6],lookUp:2})],{music:'romance',spawn:[parked('tan_ford','ford_v8_sedan','cole_house',8,{color:0xb9a98a}),thing('broom','rope',B('cole_house',3,4),'Broom'),thing('shutter','crowbar',F('cole_house',-7,5),'Hammer and nails')]}),
  st('collect',{keys:['broom','shutter'],objective:'Housekeeping. Real housekeeping'}),
  use(F('cole_house',-3,1),'Mend the shutter','Nail up the shutter. Clyde is no use at it',{hold:3,say:`clyde: I could build you an engine.
   bonnie: Could you build me a shelf?
   clyde: ...What's it need to do?`}),
  st('minigame',{game:'fishing',opts:{difficulty:2},objective:'Catch supper from the lake'}),
  swap('clyde',{checkpoint:true}),
  go('methvin_farm','Take a mess of fish to Henry\'s people',{inVehicle:true,spawn:[who('ivy','Ivy Methvin','farmer',F('methvin_farm',2,5),'ivy_methvin'),who('ava','Ava Methvin','woman_town',F('methvin_farm',-2,4),'ava_methvin'),parked('ivy_truck','truck_flatbed','methvin_farm',8)]}),
  talk(`ivy: That's a lot of fish.
   clyde: There's a lot of lake.
   ivy: You planning on staying, Mr. Barrow?
   clyde: I'd like to buy the place. I'd put in a pump.
   ivy: ...Well. A pump'd be a fine thing.
   ava: Ivy. Your hands.`,{with:'ivy'}),
  use('@ivy_truck','Fix the truck','Ivy\'s truck has a bad front hub. Fix it for him',{hold:4,say:`clyde: That wheel'll leave you on the side of the road some morning.
   ivy: I expect it will.`}),
  cut('A smokehouse, after midnight',[
   shot('gibsland_church',[-9,2,13],'@hamer',5,`kern: He wants it in writing. A full pardon for the boy in Texas.
    hamer: He has it.
    ivy_c: And nobody'd know it was us.
    hamer: Everybody will know it was you, Mr. Methvin.`,{fov:34}),
   shot('@ivy_c',[.8,1.4,1.5],'@ivy_c',5,`ivy_c: He fixed my truck. This morning. He got down in the dirt in his good trousers.
    ivy_c: He's my boy, Sheriff. Henry's my BOY.`,{near:'gibsland_church',fov:28,to:[0,0,-.2]})],{grade:'noir',hour:0.5,teleport:'gibsland_church',music:'tension',spawn:[ped('hamer','hamer',F('gibsland_church',0,4),{name:'Frank Hamer',faction:'civilian',essential:true}),who('kern','Sheriff Amos Kern','deputy',F('gibsland_church',3,4),'amos_kern',{faction:'civilian'}),ped('ivy_c','farmer',F('gibsland_church',-2,5),{name:'Ivy Methvin',essential:true})]}),
  ...branch([['st_took_decoy',talk(`kern: What'll they be driving?
   hamer: Tan Ford V8. Arkansas plates. They showed it to the whole of West Dallas, to get their mothers out from under a watch.
   kern: That was foolish.
   hamer: No. It wasn't foolish.`)]]),
  swap('bonnie',{grade:'color',hour:10,checkpoint:true}),
  go('gibsland_cafe','Go into Gibsland for coffee and the papers',{limp:true,spawn:[who('rosa','Rosa Canfield','waitress',I('gibsland_cafe',0,-2),'rosa_canfield',{behavior:'work'}),who('odessa','Sister Odessa','woman_town',F('gibsland_cafe',6,5),'sister_odessa')]}),
  st('buy',{item:'coffee',count:2,at:'gibsland_cafe',objective:'Two coffees',say:`rosa: You're the lady from the Cole place. With the husband who tips.`}),
  use('@odessa','Sit by Sister Odessa','The old woman on the bench has patted the seat beside her',{hold:1}),
  talk(`odessa: My grandson cuts timber for the sheriff's cousin. He says there's four strangers at the hotel in Arcadia who fish all day and don't own a pole.
   bonnie: Why are you telling me?
   odessa: You carried my basket. I don't know your name, child, and I don't mean to learn it. I'm only an old woman talking about fishing.`,{with:'odessa'}),
  pick('Four strangers with no poles.',[
   ['tell','Tell Clyde everything','told',{st_warned_clyde:true}],
   ['shelf','He is putting up a shelf. Tell him tomorrow','shelf',{st_kept_quiet:true}]]),
  label('told'),st('survive',{seconds:24,objective:'Lie up in the pines above the road, the two of you, with the field glasses. See who goes by',teleport:on('cole_house','methvin_farm',.45),music:'tension',checkpoint:true,spawn:[carOn('ivy_pass','truck_flatbed','cole_house','methvin_farm',.3,{driver:'ivy_d'}),ped('ivy_d','farmer',on('cole_house','methvin_farm',.28),{name:'Ivy Methvin',behavior:'drive',essential:true,resident:'ivy_methvin'})],say:`clyde: Mail. Log truck. A dog.
   bonnie: That's Ivy. That's the second time he's been by.
   clyde: He'll be trying out the hub.
   bonnie: He always waves.
   clyde: He had both hands on the wheel. I would, with that hub.`}),
  talk(`clyde: Then we go.
   bonnie: Where?
   clyde: ...I don't know. I always knew before.
   bonnie: You've put up a shelf.
   clyde: It's level. I used a glass of water.
   bonnie: One more week, then. One more week, and then wherever you like.`),jump('shreve'),
  label('shelf'),talk(`clyde: Look. It's level. I used a glass of water.
   bonnie: It's the best shelf I ever saw.
   clyde: You all right?
   bonnie: I'm just looking at it.`),
  label('shreve'),
  go(R('shreveport_docks',-20),'Drive Henry to the docks for sandwiches and a clean shirt',{inVehicle:true,checkpoint:true,music:'town'}),
  st('follow',{key:'henry_w',path:[F('shreveport_docks',-8,8),F('shreveport_docks',-22,14),F('shreveport_docks',-40,20)],min:3,max:45,objective:'Henry has gone in for the sandwiches. Watch him',spawn:[ped('henry_w','henry_methvin',F('shreveport_docks',0,6),{name:'Henry Methvin',faction:'gang',behavior:'scripted',essential:true}),parked('patrol','ford_police','shreveport_docks',12)]}),
  cut('',[shot('shreveport_docks',[-12,2.4,17],'@henry_w',4,`clyde: Police car. Go round the block, he'll wait.`,{fov:36}),
   shot('@henry_w',[.8,1.5,1.5],'@henry_w',5,`henry_w: Mr. Barrow never did look back for me but the once. I counted on it. I counted on him looking.`,{near:'shreveport_docks',fov:28})],{music:'sorrow'}),
  ...branch([['st_henry_welcomed',talk(`henry_w: He'd said, everybody goes. In the fog. He never even asked my name first.`,{with:'henry_w'})]],[talk(`henry_w: He'd said I owed him. Well. I expect this is me not paying.`,{with:'henry_w'})]),
  st('escape',{heatBelow:1,heat:1,objective:'Shake the patrol car'}),
  go(R('shreveport_docks',0,3),'Go back for Henry',{inVehicle:true}),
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
  cut('',[shot('cole_house',[5,1.6,8],'cole_house',7,`bonnie: Leave the door open. You can hear the frogs.
    clyde: They sound like a flat tyre.
    bonnie: Clyde. If we'd met some other way.
    clyde: I'd have come in for a cup of something.`,{hour:22,fov:34,to:[0,2,8],lookUp:2})],{hour:22,music:'romance'})],
 rewards:{money:0,sympathy:3,fame:0,items:{},unlock:{safehouses:['cole_house'],flags:{st_black_lake:true}}},medals:[{id:'peace',text:'Ten quiet days: nobody hurt',test:'noKills'},{id:'shelf',text:'Take no damage',test:'noDamage'}]}),

mission(C,'st_33_sailes_road','Sailes Road','23 May 1934','st_32_black_lake',{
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
   clyde: You were looking at the shelf.`)],['st_warned_clyde',talk(`bonnie: That was one more week.
   clyde: So it was.
   bonnie: Wherever I like, you said.
   clyde: Say where.
   bonnie: ...I'm thinking. Keep driving, I'm thinking.`)]]),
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
  cut('Afterwards',[
   shot('gibsland_store',[-14,3,20],'gibsland_store',6,`Newspaper: It was over in sixteen seconds. By noon there were ten thousand people in a village of two thousand. They took the glass. They took the shells out of the trees.`,{to:[6,0,-4]}),
   shot('@purvis',[.8,1.5,1.6],'@purvis',6,`purvis: They telephoned for help from the next parish and I said I would come. I'd met her. I don't believe I told them that.
    purvis: She'd asked me to do her hair.`,{near:'gibsland_store',fov:28})],{music:'sorrow',grade:'newsreel',hour:16,teleport:'gibsland_store',spawn:[ped('purvis','banker',F('gibsland_store',2,4),{name:'Dell Purvis, undertaker',essential:true})]}),
  ...branch([['st_wore_red',talk(`purvis: It was a red dress. You could tell it had been her good one.`)],['st_wore_blue',talk(`purvis: It was a blue dress, an old one. It had been let out and taken in. Somebody'd been careful of it.`)]]),
  jump('ub','st_undertaker_paid'),talk(`purvis: They put us out on a bridge in the rain, that time. I was sore about it for a year. I did her hair the best I knew.`),jump('hm'),
  label('ub'),talk(`purvis: He gave us five dollars for the fare. Sophie never would spend it. It's in the Bible.`),
  label('hm'),
  cut('',[shot('ambush_site',[-7,1.7,10],'@hamer_e',7,`Reporter: Captain Hamer! How does it feel?
    hamer_e: I hated to bust the cap on a woman.
    Reporter: Is that all?
    hamer_e: I'd read her poems.`,{fov:30,to:[1,0,-2]})],{grade:'noir',teleport:'ambush_site',spawn:[ped('hamer_e','hamer',R('ambush_site',-2,3),{name:'Frank Hamer',faction:'civilian',essential:true})]}),
  ...branch([['st_tell_laugh',talk(`Newspaper: Chief Percy Boyle, asked again if he had anything to add, said: "Only what I said before. She told me she never laughed. I believed her. You can print that as often as you like."`)],['st_tell_mother',talk(`Emma Parker: That police chief came to see me. He took his hat off at the gate. He said, she's eating, Mrs. Parker. He'd promised to tell me, and he was a month late, and he told me anyway.`)],['st_tell_cigar',talk(`Newspaper: Chief Percy Boyle wishes it known, once more, that she did not smoke cigars.`)]]),
  jump('b_together','st_burial_together'),jump('b_joke','st_burial_joke'),
  cut('Dallas, 26 May 1934',[shot('parker_house',[-13,3,19],'@emma',8,`emma: She said, wherever you can walk to. I walk there Sundays. It's a mile and a quarter.`,{to:[4,0,-4],fov:34})],{grade:'color',hour:10,teleport:'parker_house',spawn:[who('emma','Emma Parker','woman_town',F('parker_house',0,3),'emma_parker')]}),jump('blanche'),
  label('b_together'),cut('Dallas, 26 May 1934',[shot('parker_house',[-13,3,19],'@emma',8,`emma: She asked me to lay her with him. I heard her ask. I want it written down that I heard her.
    emma: He had her two years. Look what he did with them. He can't have her any more.`,{to:[4,0,-4],fov:34})],{grade:'color',hour:10,teleport:'parker_house',spawn:[who('emma','Emma Parker','woman_town',F('parker_house',0,3),'emma_parker')]}),jump('blanche'),
  label('b_joke'),cut('Dallas, 26 May 1934',[shot('parker_house',[-13,3,19],'@emma',8,`emma: There's a filling station across the road from the gate. I didn't choose it for that. I got all the way home before I thought of it, and then I had to sit down on the step.`,{to:[4,0,-4],fov:34})],{grade:'color',hour:10,teleport:'parker_house',spawn:[who('emma','Emma Parker','woman_town',F('parker_house',0,3),'emma_parker')]}),
  label('blanche'),
  cut('',[shot('barrow_station',[-11,2.4,16],'@cumie',6,`cumie: Henry had the stone finished. There was just room.`,{fov:34}),
   shot('eastham_farm',[-30,6,40],'eastham_farm',7,`Letter: Dear Mother Barrow. They let me hear it on the radio. I sat down and dealt the cards. Red ten on the black jack. I don't know why I'm telling you. Blanche.`,{to:[10,0,-8],lookUp:4})],{music:'sorrow',teleport:'barrow_station',spawn:[who('cumie','Cumie Barrow','woman_town',F('barrow_station',1,3),'cumie_barrow')]}),
  jump('dep','st_deputy_home'),jump('last'),
  label('dep'),talk(`Letter: To Mrs. Parker, West Dallas. Your daughter once stopped a car so that I could telephone my wife. I thought you should have that from somebody. Respectfully, Joe Nance, Deputy.`),
  label('last'),
  jump('e_poem','st_opal_poem'),jump('e_photo','st_burned_negatives'),
  st('ending',{id:'the_road',text:'Bonnie Parker was twenty-three and Clyde Barrow was twenty-five. Nine peace officers and several civilians were killed by the gang, and each of them had a kitchen, too. The two were buried in separate cemeteries, on opposite sides of the river. Opal Reeves ran the interview on page one with the last line restored: "She did not laugh. She asked me to say that she had."'}),jump('fin'),
  label('e_poem'),
  st('ending',{id:'the_poem',text:'Bonnie Parker was twenty-three and Clyde Barrow was twenty-five. Nine peace officers and several civilians were killed by the gang, and nobody wrote verses for them. The two were buried in separate cemeteries, on opposite sides of the river. Opal Reeves printed the poem on page one, without the cigar. It scanned.'}),jump('fin'),
  label('e_photo'),
  st('ending',{id:'the_photograph',text:'Bonnie Parker was twenty-three and Clyde Barrow was twenty-five. Nine peace officers and several civilians were killed by the gang, and their photographs were printed once, and small. The two were buried in separate cemeteries, on opposite sides of the river. The picture with the cigar ran in every paper in the country. It is still running.'}),
  label('fin')],
 rewards:{money:0,sympathy:10,fame:50,items:{},unlock:{flags:{st_story_complete:true}}},medals:[{id:'slowly',text:'Nobody else hurt on the last day',test:'noKills'}],
 epilogue:'The story is over. The roads are still there: you can go on driving them, in any year before this one.',
 news:{headline:'BARROW AND PARKER SLAIN IN LOUISIANA',body:'Two years, thirteen graves. Six officers waited two nights in the pines at Sailes. A half-eaten sandwich was found on the seat.'}}),
];
