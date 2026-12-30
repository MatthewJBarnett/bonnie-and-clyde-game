// Chapter 4, The Bridge. June to November 1933.
import {branch,F,I,B,R,RH,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,car,parked,thing,prop,law,mission,giver} from './_story_kit.js';
const C='4. The Bridge';
const BUCK=(at,x)=>ped('buck','buck',at,{name:'Buck Barrow',faction:'gang',behavior:'follow',essential:true,...x}),BLANCHE=(at,x)=>ped('blanche','blanche',at,{name:'Blanche Barrow',faction:'gang',behavior:'follow',essential:true,...x}),WD=(at,x)=>ped('wd_jones','wd_jones',at,{name:'W.D. Jones',faction:'gang',behavior:'follow',essential:true,...x});
export default [
mission(C,'st_19_wellington','The Bridge That Wasn\'t There','10 June 1933','st_18_undertaker',{
 giver:giver('W.D. Jones','wd_jones','cattle_ranch'),
 blurb:'Late to meet Buck, seventy miles an hour, and somebody has moved the detour sign.',
 setup:{hour:21.5,weather:'clear',heat:0,character:'clyde',companions:['wd_jones'],teleport:'grapevine_bank',weapons:{colt45:28,shotgun:12}},
 stages:[
  st('enter',{vehicle:'bridge_ford',objective:'Buck is waiting north of the river. Get in',spawn:[parked('bridge_ford','ford_v8_b400','grapevine_bank',10)]}),
  st('race',{checkpoints:way('grapevine_bank','red_river_bridge',[.2,.4,.6,.8,.93]),laps:1,rivals:[],timeLimit:200,objective:'Make up the time. Head for the Wellington bridge',inVehicle:true,music:'explore',say:`bonnie: Read me the sign.
   clyde: What sign?
   bonnie: Any sign. I want to know what state I'm asleep in.
   wd_jones: Mr. Clyde, that one said de-
   clyde: Said what?
   wd_jones: De-something.`}),
  cut('10 June 1933',[
   shot('red_river_bridge',[-26,7,30],'red_river_bridge',3,`bonnie: Clyde, there's no-`,{to:[4,0,4]}),
   shot('@bridge_ford',[-6,2,-9],'@bridge_ford',2.6,'',{near:'red_river_bridge',to:[2,-1,3]}),
   shot('red_river_bridge',[12,1.2,14],'red_river_bridge',4,'',{to:[0,4,8],lookUp:-3})],{flash:'crash',music:null,teleport:'red_river_bridge',place:[act('bonnie',F('red_river_bridge',2,16),null,'die_back')]}),
  st('wait',{seconds:5,objective:'Get your breath',music:'sorrow',say:`wd_jones: Mr. Clyde! She's under it! She's under the dash!
   clyde: BONNIE!`}),
  use('@wreck','Lift the door off her','The battery has split. The acid is on her leg. Get her out',{hold:5,timeLimit:60,spawn:[car('wreck','ford_v8_b400',F('red_river_bridge',4,18),1.1,{locked:true}),ped('pritch','farmer',F('red_river_bridge',-8,14),{name:'Tom Pritchard',essential:true}),ped('pritch_son','farmer',F('red_river_bridge',-10,15),{name:'His son-in-law',essential:true})],say:`bonnie: Clyde. Clyde, shoot me. It's burning, please, please-
   clyde: Pull! PULL, damn you!
   pritch: I got it, son. I got this side.`}),
  st('rescue',{key:'bonnie',at:'pritchard_farm',objective:'Carry her up to the farmhouse',checkpoint:true,onFoot:true,weather:'clear',say:`clyde: Talk to me. What state are we in?
   bonnie: ...Which one's hot?`}),
  cut('',[shot('pritchard_farm',[-9,2,13],'pritchard_farm',4,`mrs_pritch: Lay her here. Lord, Lord. That's bone.`,{to:[3,0,-4]}),
   shot('@mrs_pritch',[.8,1.5,1.6],'@mrs_pritch',5,`mrs_pritch: Baking soda, and salve. Hold her hand, whoever you are. She needs a doctor.
    clyde: No doctor.
    mrs_pritch: Mister, I wasn't asking.`,{near:'pritchard_farm',fov:32})],{spawn:[who('mrs_pritch','Cora Pritchard','woman_town',I('pritchard_farm',1,-1),'cora_pritchard'),thing('soda','salve',I('pritchard_farm',-4,-3),'Baking soda'),thing('cloth','bandage',B('pritchard_farm',3,5),'Sheets on the line')],place:[act('bonnie',I('pritchard_farm',0,0),null,'sleep')]}),
  st('collect',{keys:['soda','cloth'],objective:'Fetch the soda and tear up a sheet',timeLimit:120}),
  use('@bonnie','Dress the burn','Do it yourself. Gently',{hold:5}),
  talk(`wd_jones: Mr. Clyde, the son-in-law's gone. He went out the window. There's a car not where it was.`),
  pick('There is a law car coming up the lane, slowly, with its lights on. They think it is a road accident.',[
   ['bluff','Meet them on the porch with your hat in your hand','bluff',{st_bridge_bluff:true}],
   ['hide','Wait behind the smokehouse and take them from the side','hide',{st_bridge_hide:true}]]),
  label('bluff'),go(F('pritchard_farm',0,8),'Walk out to meet them',{onFoot:true,spawn:[parked('law_car','ford_police','pritchard_farm',14)]}),jump('take'),
  label('hide'),st('sneak',{at:F('pritchard_farm',12,10),detectors:['pritch'],objective:'Get behind the smokehouse',spawn:[parked('law_car2','ford_police','pritchard_farm',14)]}),
  label('take'),
  st('hold_up',{key:'sheriff_cory',objective:'Take their guns. Nobody else gets hurt tonight',checkpoint:true,spawn:[ped('sheriff_cory','deputy',F('pritchard_farm',4,14),{name:'Sheriff Dick Cory',faction:'civilian'}),ped('marshal_hardin','deputy',F('pritchard_farm',7,15),{name:'Marshal Paul Hardin',faction:'civilian'})],failIf:[{dead:'sheriff_cory'},{dead:'marshal_hardin'}]}),
  st('steal',{vehicle:'their_car',objective:'Put Bonnie across the officers\' laps in the back of their own car',spawn:[parked('their_car','ford_police','pritchard_farm',22,{locked:false})]}),
  go(R('enid_armory',-60),'Drive north to the meeting place. Every bump is hers',{inVehicle:true,checkpoint:true,failIf:[{vehicleDestroyed:'their_car'}],music:'tension',say:`sheriff_cory: She's burning up, Barrow. She needs a hospital.
   clyde: I know what she needs.
   bonnie: You've got a nice lap, Sheriff. What's your name?
   sheriff_cory: Dick Cory, miss.
   bonnie: Hold my head, Dick Cory.`}),
  pick('Buck is out of his car, with a gun. "What do we do with them, Bud?"',[
   ['gentle','"They held her head. Tie them where they\'ll be found."','',{st_cory_gentle:true},{sympathy:4}],
   ['wire','"Use the fence wire." Do not look at their faces','',{st_cory_wire:true},{sympathy:-2}]],{spawn:[BUCK(R('enid_armory',-64,3)),BLANCHE(R('enid_armory',-66,3)),ped('cory','deputy',R('enid_armory',-58,5),{name:'Sheriff Dick Cory',faction:'civilian',essential:true})]}),
  use('@cory','Tie him to the tree','Tie them to a tree by the road',{hold:3}),
  cut('',[shot('@bonnie',[.8,1.3,1.4],'@bonnie',5,`bonnie: Is my leg still there?
    clyde: It's there.
    bonnie: Is it pretty?
    clyde: It's the prettiest leg in whatever state this is.`,{near:'enid_armory',fov:28}),
   shot('enid_armory',[-26,10,34],'enid_armory',5,'',{to:[-6,4,8]})],{music:'sorrow'})],
 rewards:{money:0,sympathy:0,fame:12,items:{salve:1},unlock:{flags:{st_bonnie_burned:true}}},medals:[{id:'mercy',text:'Kill nobody',test:'noKills'},{id:'hurry',text:'Reach Buck in under thirteen minutes',test:'time<780'}],
 epilogue:'The burn went to the bone. Bonnie never walked properly again. When she could not hop, Clyde carried her.'}),

mission(C,'st_20_burn_salve','Burn Salve','15 June 1933','st_19_wellington',{
 blurb:'A cabin in the pines, six days of fever, and two people in the world who might help. There is time to fetch one of them.',
 setup:{hour:4.5,weather:'rain',heat:0,character:'bonnie',teleport:'ozark_cabin'},
 stages:[
  cut('15 June 1933',[
   shot('ozark_cabin',[-13,2.4,18],'ozark_cabin',4,'',{to:[5,0,-4]}),
   shot('@bonnie',[.5,1.6,1.1],'@bonnie',5,`bonnie: The ceiling had fourteen boards. Then it had water in it. Then there was somebody up there writing.`,{near:'ozark_cabin',fov:34,to:[0,.5,0]})],
   {grade:'sepia',music:'sorrow',spawn:[BUCK(F('ozark_cabin',-4,5)),BLANCHE(I('ozark_cabin',2,0),{behavior:'work'}),WD(F('ozark_cabin',4,5))],place:[act('bonnie',I('ozark_cabin',0,-1),null,'sleep')]}),
  st('minigame',{game:'poem',opts:{theme:'fever',lines:4,scramble:true},objective:'The words will not stay still. Catch them'}),
  use('@blanche','Take her hand','Somebody is singing a hymn, flat',{hold:2,say:`blanche: I only know the alto.
   bonnie: Is it bad?
   blanche: I was brought up not to lie to sick people.
   bonnie: Then sing.`}),
  swap('clyde',{grade:'color',checkpoint:true}),
  talk(`buck: She's got to have something, Bud. She's screaming when she's asleep.
   clyde: There's Doc Finch in Joplin. Main Street Drugs. He doesn't ask.
   blanche: There's her sister. She's asking for her sister.
   clyde: I can't be in two places.`),
  pick('Fuel for one trip.',[
   ['doctor','Joplin. Doc Finch and his black bag','doc',{st_fetched_doc:true}],
   ['sister','West Dallas. Bring her Billie Jean','sis',{st_fetched_sister:true}]]),
  label('doc'),
  go('platte_doctor','Drive to Main Street Drugs',{checkpoint:true,spawn:[who('finch','Doc Hollis Finch','doctor',I('platte_doctor',1,-2),'hollis_finch'),ped('beat','deputy',R('platte_doctor',14,4),{name:'Patrolman',behavior:'wander',faction:'police'})]}),
  st('sneak',{at:I('platte_doctor',0,-1),detectors:['beat'],objective:'Get in without the patrolman seeing your face'}),
  talk(`finch: Third-degree? How large? Show me with your hands. ...Son. That's not a burn, that's an injury to the whole girl.
   clyde: Will you come?
   finch: I'm fifty-seven, and my heart is eighty. Get behind that curtain. NOW.`,{with:'finch'}),
  go(I('platte_doctor',-5,-5),'The patrolman is at the door with a cough. Behind the curtain, quick',{onFoot:true,radius:3,timeLimit:12,onFail:{flags:{st_seen_at_finch:true}},music:'tension'}),
  ...branch([['st_seen_at_finch',[talk(`beat: Evening, Doc. It's my chest. ...Who's that fella?
   finch: That's a very infectious fella. I'd step back. I'd step back into the street.
   beat: He looks like-
   finch: They all look like that, at the end.`),st('escape',{heatBelow:1,heat:1,objective:'He is counting to ten outside, and then he is going to think. Go out by the alley'})]]],
   [st('survive',{seconds:14,objective:'Do not breathe. Do not knock anything over. There are nine hundred bottles in here',say:`beat: Evening, Doc. It's my chest.
   finch: Castor oil. Two spoons, in front of me.
   beat: For my CHEST?
   finch: You won't dare cough. ...There. Good night, Officer. Walk quickly.`})]),
  st('escort',{key:'finch',at:'ozark_cabin',objective:'Get the doctor to the cabin before the fever gets there first. Mind his heart',inVehicle:true,checkpoint:true,timeLimit:190,failIf:[{dead:'finch'}],onFail:{flags:{st_help_late:true}},onDone:{opinions:{hollis_finch:8}},say:`finch: Is it necessary to go SIDEWAYS?
   clyde: She's screaming, Doc.
   finch: Then go sideways.`}),
  jump('nurse'),
  label('sis'),
  go(R('parker_house',-50),'Drive to West Dallas and stop a street short',{checkpoint:true,inVehicle:true,spawn:[ped('watch','deputy',R('parker_house',16,4),{name:'Plain-clothes man',behavior:'guard',faction:'police'}),who('emma','Emma Parker','woman_town',I('parker_house',1,1),'emma_parker'),ped('billie','woman_town',B('parker_house',3,4),{name:'Billie Jean',essential:true})]}),
  st('sneak',{at:B('parker_house',2,3),detectors:['watch'],objective:'Come in through the yards. They are watching the front'}),
  talk(`emma: Is she alive?
   clyde: Yes ma'am. She wants Billie.
   emma: She'll want me.
   clyde: She said not to let you see it.
   emma: ...Billie Jean, get your coat. Clyde Barrow, look at me. I washed your cup.`,{with:'emma'}),
  st('escort',{key:'billie',at:'ozark_cabin',objective:'Bring Billie Jean to her sister, clear across three states, before the fever breaks or she does',inVehicle:true,checkpoint:true,timeLimit:330,failIf:[{dead:'billie'}],onFail:{flags:{st_help_late:true}},say:`billie: Does she look the same?
   clyde: She looks like her. She's just further off.`}),
  label('nurse'),
  ...branch([['st_help_late',talk(`blanche: She stopped asking for anybody an hour ago. I liked it better when she was asking.
   clyde: I came as fast as I could.
   blanche: I know it. I timed the hymns.`)]]),
  jump('nurse_doc','st_fetched_doc'),
  talk(`billie: Bonnie? It's me. You look awful.
   bonnie: ...You've got my hat on.
   billie: You left it.
   bonnie: It suits you. Damn you.`),jump('bills'),
  label('nurse_doc'),talk(`finch: She'll keep the leg. She won't thank you for it. Change this twice a day, and boil everything, and stay in one place.
   clyde: How long?
   finch: Three months.
   clyde: Doc, I couldn't promise you three days.`),
  label('bills'),
  talk(`wd_jones: Mr. Clyde. Me and Buck did a store. For the rent. It was only a store.
   buck: There was a marshal came over the hill. Ira Samms. Somebody'd told him it was two other fellas.
   clyde: Is he dead?
   buck: I used to know how many days I'd been a farmer.`,{music:'sorrow'}),
  ...branch([['st_returned_rattle',talk(`wd_jones: Do we take something back? Like the rattle?
   clyde: No, Dub. There isn't anything to take back.`)]],[talk(`wd_jones: I keep hearing that rattle, Mr. Clyde. We burned it and I keep hearing it.`)]),
  st('defend',{at:'ozark_cabin',seconds:28,heat:2,objective:'Cars on the mountain road. Hold the lane',checkpoint:true,waves:[{delay:3,spawn:[law('hill',R('ozark_cabin',55,2),{count:3,spread:8,weapon:'rifle'})]}],music:'shootout'}),
  st('rescue',{key:'bonnie',at:R('ozark_cabin',12,3),timeLimit:90,objective:'One of you carry her, on the mattress, down to the car. Everybody else keep the lane shut',spawn:[parked('sick_ford','ford_v8_sedan','ozark_cabin',12),law('ridge',R('ozark_cabin',-60,3),{count:2,spread:6,weapon:'rifle'})],say:`blanche: Not by the arms! By the CORNERS!
   bonnie: Is it morning? Who's knocking?
   clyde: Nobody, honey. It's hail.`}),
  st('escape',{heatBelow:1,objective:'Drive like there is a sleeping child in the back',failIf:[{character:'dead'}]}),
  cut('',[shot('fayetteville_store',[-12,3,18],'fayetteville_store',5,`Radio announcer: ...Marshal Ira Samms, who had held the post for five weeks and kept a dairy cow...`,{to:[4,0,-4]}),
   shot('@bonnie',[.7,1.4,1.3],'@bonnie',4,`bonnie: Turn it off. I want to hear the car.`,{near:'fayetteville_store',fov:28})])],
 rewards:{money:10,sympathy:-2,fame:4,items:{bandage:2,salve:2},unlock:{flags:{st_nursed:true}}},medals:[{id:'quiet',text:'Nobody saw you come or go',test:'stealth'},{id:'smooth',text:'A smooth ride',test:'vehicleHealth>70'}]}),

mission(C,'st_21_enid_armory','Too Many Guns','7 July 1933','st_20_burn_salve',{
 giver:giver('Buck Barrow','buck','enid_airfield'),
 blurb:'The National Guard keeps its rifles behind a padlock and a crossword puzzle. Blanche will not be a part of this. She will just hold the list.',
 setup:{hour:22.5,weather:'cloudy',heat:0,character:'clyde',companions:['buck','wd_jones'],teleport:'enid_airfield',weapons:{revolver:12}},
 stages:[
  talk(`buck: One sergeant. He does the crossword till eleven and then he does the snoring.
   blanche: What's a six-letter word for idiots?
   buck: Barrow.
   blanche: That's six. Yes.`,{spawn:[BLANCHE(F('enid_airfield',4,6),{behavior:'idle'}),parked('v8','ford_v8_b400','enid_airfield',8),who('wes','Wes Tolliver','man_town',F('enid_airfield',-6,8),'wes_tolliver')]}),
  pick('How will they carry it all?',[
   ['truck','Hire Wes Tolliver\'s flatbed. He will want paying','truck',{st_armory_truck:true},{money:-8}],
   ['ford','Take the Ford and be choosy','ford',{st_armory_ford:true}]]),
  label('truck'),talk(`wes: Eight dollars and you never met me.
   clyde: Met who?
   wes: ...You're good at this.`),
  st('enter',{vehicle:'flatbed',objective:'Take the flatbed',spawn:[parked('flatbed','truck_flatbed','enid_airfield',22)]}),jump('ride'),
  label('ford'),st('enter',{vehicle:'v8',objective:'Take the Ford'}),
  label('ride'),
  go(R('enid_armory',-35),'Drive to the armory. Lights off for the last stretch',{inVehicle:true,checkpoint:true}),
  use(B('enid_armory',8,4),'Cut the telephone wire','Cut the line at the back wall',{hold:3}),
  st('sneak',{at:B('enid_armory',0,3),detectors:['sentry'],objective:'Pass the sentry to the back door',spawn:[ped('sentry','guard',F('enid_armory',14,-6),{name:'Sentry',behavior:'wander',faction:'guard',weapon:'rifle'}),ped('sergeant','guard',I('enid_armory',4,3),{name:'Sergeant Pettibone',behavior:'sit',faction:'civilian',essential:true})],failIf:[{kills:1}],say:`wd_jones: Mr. Buck, you're stepping on my hand.
   buck: That's not your hand, that's a hose.
   wd_jones: Then who's stepping on my hand?`}),
  st('minigame',{game:'lockpick',opts:{difficulty:3},objective:'Open the padlock'}),
  st('hold_up',{key:'sergeant',objective:'Wake the sergeant politely',failIf:[{dead:'sergeant'}]}),
  talk(`sergeant: Is this a drill?
   clyde: Yes, Sergeant.
   sergeant: Am I doing all right?
   clyde: You're doing fine. What's in the cage?
   sergeant: Oh, you don't want to- well. Everything.`,{with:'sergeant'}),
  st('collect',{keys:['bar1','bar2','colts','ammo1','ammo2','glasses'],objective:'Load up. The sergeant will hold the door',timeLimit:150,checkpoint:true,spawn:[thing('bar1','bar',I('enid_armory',-8,-6),'Browning rifle'),thing('bar2','bar',I('enid_armory',-6,-6),'Another Browning rifle'),thing('colts','colt45',I('enid_armory',-9,0),'Crate of forty-six pistols'),thing('ammo1','satchel',I('enid_armory',7,-7),'Ammunition'),thing('ammo2','satchel',I('enid_armory',2,-8),'More ammunition'),thing('glasses','flashlight',I('enid_armory',9,-2),'Field glasses')]}),
  pick('Two crates still on the floor. The sentry is coming round again.',[
   ['leave','Leave them. Enough is enough','',{st_left_crates:true}],
   ['greedy','Go back for the crates','greed',{st_greedy:true}]]),
  jump('off'),
  label('greed'),st('collect',{keys:['g1','g2'],objective:'Two more. Quick',timeLimit:45,spawn:[thing('g1','satchel',I('enid_armory',-2,-8),'Crate'),thing('g2','vest',I('enid_armory',5,-8),'Steel vests')]}),
use(on('enid_armory','kansas_grain',.4),'Heave the crates off','The sentry has blown his whistle, and the back springs have gone flat. Somebody unload what you went back for. Everybody else, keep the road shut',{hold:12,heat:2,music:'chase',checkpoint:true,onDone:{sympathy:1,places:{enid_armory:{guarded:true}}},spawn:[parked('guard_truck','truck_flatbed','enid_armory',-20),ped('militia','guard',on('enid_armory','kansas_grain',.33),{name:'Guardsman',count:3,spread:9,behavior:'hostile',weapon:'rifle'})],say:`buck: We stole them. We carried them. We're THROWING THEM AWAY.
   clyde: Lift.
   wd_jones: Mr. Clyde, there's a man in the bushes who'll have to carry them all back.`}),
  st('escape',{heatBelow:1,objective:'Lighter now. Lose them on the flat'}),
    label('off'),
  go(R('kansas_grain',-30),'Get the load across the plain to the grain elevator',{inVehicle:true,checkpoint:true}),
  cut('',[shot('kansas_grain',[-14,3,20],'kansas_grain',5,`blanche: Forty-six pistols.
    buck: Yes.
    blanche: There are five of us, Buck. How many hands does he think we have?`,{to:[4,0,-4],lookUp:3}),
   shot('@bonnie',[.8,1.3,1.5],'@bonnie',5,`bonnie: I can't sit down. There's a machine gun where my feet go.
    wd_jones: I'm on a box of something that says DO NOT SIT.`,{near:'kansas_grain',fov:34})],{music:'town',spawn:[parked('bonnie_car','ford_v8_sedan','kansas_grain',-30)]}),
  st('minigame',{game:'shooting_gallery',opts:{weapon:'bar',difficulty:2},objective:'Try the Browning on the old water tank'}),
  talk(`clyde: Buck. You and Blanche could go. Now. I'd give you the car.
   buck: She asked me that this morning.
   clyde: What'd you say?
   buck: I said after the weekend.`)],
 rewards:{money:0,sympathy:-1,fame:8,items:{vest:1},unlock:{weapons:['bar'],flags:{st_armed:true}}},medals:[{id:'drill',text:'Only a drill: nobody hurt',test:'noKills'},{id:'ghost',text:'In and out unseen',test:'stealth'}],
 news:{headline:'GUARD ARMORY EMPTIED',body:'Sergeant Pettibone told his superiors that the men were "very well drilled". An inquiry has been opened into the padlock.'}}),

mission(C,'st_22_red_crown','The Red Crown','18 July 1933','st_21_enid_armory',{
 blurb:'Two brick cabins, two garages, a locked door between. Five people check in as three and pay in small change.',
 setup:{hour:21,weather:'heat',heat:0,character:'bonnie',teleport:'red_crown',weapons:{colt45:28}},
 stages:[
  cut('18 July 1933',[
   shot('red_crown',[-20,4,28],'red_crown',5,`blanche: Three guests. Four dollars. Here you are.
    clerk: ...That's all in nickels, ma'am.
    blanche: My husband services the gum machines.`,{to:[8,0,-8],lookUp:2}),
   shot('@blanche',[.8,1.5,1.5],'@blanche',4,`blanche: I ordered five suppers. For three people. I could hear myself doing it.`,{near:'red_crown',fov:30})],
   {music:'tension',spawn:[ped('clerk','man_town',F('red_crown',12,4),{name:'Mr. Houser, the manager',behavior:'work',essential:true}),BLANCHE(F('red_crown',3,6)),BUCK(I('red_crown',3,0),{behavior:'sit'}),WD(I('red_crown',-3,-1),{behavior:'idle'}),parked('rc_ford','ford_v8_sedan','red_crown',4)]}),
  talk(`bonnie: We always stay one night. That's the rule. One night, Clyde.
   clyde: You can't sit up. We're staying till you can sit up.
   buck: It's got a real shower bath, Bonnie. Dub's been in it an hour. He's grown.`),
  use('@wd_jones','Change the dressing','W.D. has the scissors. Do not look at it',{hold:4,limp:true}),
  jump('doc_line','st_fetched_doc'),
  talk(`wd_jones: Miss Billie said boil it first.
   bonnie: Miss Billie's back home in my hat.`),jump('shop'),
  label('doc_line'),talk(`wd_jones: The Doc said boil it first.
   bonnie: The Doc said stay in one place three months. What's this, five weeks and nine places?`),
  label('shop'),
  go('platte_store','Bonnie: you want to see one shop like a person. Walk across to Slim\'s Castle, slowly',{onFoot:true,limp:true,checkpoint:true,hour:11,spawn:[who('slim','Slim Dawkins','man_town',I('platte_store',0,-2),'slim_dawkins'),ped('captain_bax','ranger',I('platte_store',4,2),{name:'Captain Baxter Coyle, Highway Patrol',faction:'civilian',behavior:'sit',essential:true}),thing('gauze','bandage',I('platte_store',-3,-2),'Gauze and tape'),thing('salve2','salve',I('platte_store',-4,-1),'Burn salve')]}),
  st('collect',{keys:['gauze','salve2'],objective:'Gauze, tape, salve'}),
  talk(`slim: Somebody hurt, miss?
   bonnie: I spilled a coffee pot.
   slim: That's a deal of gauze.
   bonnie: It was a deal of coffee.`,{with:'slim'}),
  pick('The man at the counter has not turned a page of his newspaper since you came in. He wears very clean boots.',[
   ['warn','Go back and tell Clyde tonight, whatever he says','',{st_warned_crown:true}],
   ['slim','Quietly ask Slim who he is','',{st_asked_slim:true},{sympathy:1}]]),
  jump('slimline','st_asked_slim'),jump('home'),
  label('slimline'),talk(`slim: Don't turn round. He asked me what kind of tyres you've got.
   slim: I sold a lady a pound of peaches once and she looked just as tired as you. Go on home. Go out by the kitchen.`),
  label('home'),
  go('red_crown','Get back to the cabins',{onFoot:true,limp:true}),
  jump('warned','st_warned_crown'),
  talk(`bonnie: There's a man with clean boots.
   clyde: We go at first light, then.
   buck: First light? I just paid for tomorrow. In nickels.`),jump('night'),
  label('warned'),talk(`bonnie: There's a man over there who doesn't turn his pages.
   clyde: You're sure?
   bonnie: I waited tables four years. I know what a man looks like when he isn't reading.
   clyde: Dub. Put the car round facing out. Sleep in your boots.`),
  label('night'),
  swap('clyde',{hour:1,checkpoint:true,weapons:{bar:120}}),
  cut('One in the morning',[
   shot('red_crown',[-26,8,34],'red_crown',4,'',{to:[6,-3,-6],lookUp:1}),
   shot('@coyle',[.8,1.6,1.8],'@coyle',4,`coyle: You in there! Come out! I need to talk to the boys!
    blanche: The boys aren't here! ...Just a minute! We're dressing!`,{near:'red_crown',fov:34})],
   {music:'tension',spawn:[ped('coyle','ranger',R('red_crown',-10,4),{name:'Captain Baxter Coyle',faction:'police',behavior:'scripted',essential:true}),parked('armored','bank_car','red_crown',14,{locked:true})]}),
  ...branch([['st_warned_crown',st('defend',{at:F('red_crown',0,2),seconds:36,heat:4,music:'shootout',objective:'Everybody slept in their boots, and the car is facing out. Put the Browning through the armoured car\'s horn before the rest get up the drive',waves:[{delay:1,spawn:[law('rc_w',R('red_crown',-20,5),{count:3,spread:7,weapon:'thompson'})]}],say:`wd_jones: I got them on already, Mr. Clyde!
   clyde: Good boy, Dub! Get the doors!`})]],
   [use(I('red_crown',-2,1),'Get your boots. Get the keys. Get everybody up','Nobody is dressed, the car is nose to the wall, and they are already shooting',{hold:4,heat:4,music:'shootout',spawn:[law('rc_early',R('red_crown',-16,5),{count:2,spread:5,weapon:'thompson'})],say:`buck: Where's my other shoe? Blanche! Where's my SHOE?
   clyde: Bonnie said clean boots! She SAID it!`}),
   st('defend',{at:F('red_crown',0,2),seconds:58,heat:4,objective:'Break the line. The armoured car is blocking the garage: put the Browning through its horn',waves:[{delay:1,spawn:[law('rc_a',R('red_crown',-20,5),{count:3,spread:7,weapon:'thompson'})]},{delay:26,spawn:[law('rc_b',R('red_crown',26,5),{count:3,spread:7,weapon:'rifle'})]}]})]),
  cut('',[shot('red_crown',[7,1.5,11],'@buck',4,`blanche: BUCK! Somebody help me! He's- there's so much of it- somebody HELP me!`,{fov:34}),
   shot('@clyde',[-.6,1.5,1.3],'@clyde',3,`clyde: Get him up. Get him UP!`,{near:'red_crown',fov:26})],{music:'sorrow',place:[act('buck',F('red_crown',4,4),null,'die_back'),act('blanche',F('red_crown',5,4),'buck','cower')]}),
  st('rescue',{key:'buck',at:R('red_crown',4,2),objective:'Get Buck to the car. Blanche cannot lift him alone',timeLimit:75,checkpoint:true}),
  st('escape',{heatBelow:1,objective:'Get off the highway and into the hills',failIf:[{vehicleDestroyed:'rc_ford'}],music:'chase'}),
  cut('',[shot('dexfield_park',[-20,3,24],'dexfield_park',5,`blanche: There's glass in my eyes. Is it daylight? Bonnie, is it daylight yet?
    bonnie: Not yet, honey.
    blanche: It feels like daylight.`,{to:[6,0,-5]}),
   shot('@clyde',[.8,1.4,1.5],'@clyde',5,`wd_jones: Mr. Clyde, I can see- I can see INTO him.
    clyde: Put a hat on it. Put a hat on it, Dub, and don't you tell her.`,{near:'dexfield_park',fov:28})],{music:'sorrow',teleport:'dexfield_park',hour:5})],
 rewards:{money:0,sympathy:0,fame:18,items:{bandage:2},unlock:{flags:{st_buck_wounded:true}}},medals:[{id:'coins',text:'Keep the car running',test:'vehicleHealth>70'},{id:'aim',text:'Make the shots count',test:'accuracy>60'}],
 news:{headline:'GANG BLASTS OUT OF TOURIST COURT',body:'Officers with a steel-plated car and shields were driven back when the car\'s own horn was struck and began to blow, which the rest took for the signal to stop.'}}),

mission(C,'st_23_dexfield_park','Dexfield Park','24 July 1933','st_22_red_crown',{
 blurb:'Five days in an abandoned amusement park, feeding a dying man fried chicken. On the sixth morning the birds stop.',
 setup:{hour:17,weather:'clear',heat:0,character:'clyde',teleport:'dexfield_park',weapons:{bar:100,colt45:42}},
 stages:[
  cut('23 July 1933',[
   shot('dexfield_park',[-24,5,30],'dexfield_park',5,`clyde: There was a dance floor once, and a Ferris wheel. You could still see where the horses went round.`,{to:[9,0,-7]}),
   shot('@buck',[.8,1.2,1.5],'@blanche',5,`buck: Baby, did I leave my boots at the prison?
    blanche: They're on your feet, Daddy.
    buck: Well, that's good service.`,{near:'dexfield_park',fov:30})],
   {music:'sorrow',spawn:[BUCK(F('dexfield_park',3,8),{behavior:'sit'}),BLANCHE(F('dexfield_park',4,9),{behavior:'sit'}),WD(F('dexfield_park',-5,7),{behavior:'idle'}),parked('park_ford','ford_v8_sedan','dexfield_park',6),parked('park_ford2','ford_v8_b400','dexfield_park',18),prop('fire','campfire',F('dexfield_park',0,10)),thing('water','coca_cola',B('dexfield_park',-12,14),'Bucket at the spring')]}),
  st('collect',{keys:['water'],objective:'Fetch cold water from the spring for Buck\'s head'}),
  use('@buck','Pour the water','Clean the wound. There is peroxide, and nothing else',{hold:4,say:`buck: You remember the turkeys, Bud? When we stole them turkeys?
   clyde: You told the judge I was the one asleep.
   buck: You WERE the one asleep.`}),
  go('iowa_farm','Go to the Feller farm road for ice and five suppers',{checkpoint:true,spawn:[ped('feller','farmer',F('iowa_farm',3,5),{name:'Marvin Feller',essential:true}),thing('supper','blue_plate',F('iowa_farm',5,4),'Five chicken dinners, wrapped')]}),
  talk(`feller: Five dinners, five plates. You'll bring the plates back?
   clyde: Yes sir.
   feller: You brought them yesterday. My wife said, whoever they are, they wash up.`,{with:'feller'}),
  st('collect',{keys:['supper'],objective:'Take the dinners'}),
  go('dexfield_park','Take the food back before dark',{hour:19.5}),
  jump('promise','st_blanche_promised'),
  talk(`blanche: Bonnie told me in March. Always shooting, she said, go home. I've been thinking how kind that was.
   bonnie: You didn't go.
   blanche: No. But I was told.`),jump('ev'),
  label('promise'),talk(`blanche: You said cards and laundry.
   bonnie: I know what I said.
   blanche: I'm not angry. I just want you to know that I remember it.`),
  label('ev'),
  use('@bonnie','Sit up with her','Everyone has a turn to sleep. Nobody is sleeping',{hold:2,hour:23,music:'romance',say:`bonnie: He won't get up again, will he?
   clyde: Mama has to see him. I promised Mama. If one of us was dying I'd bring him home.
   bonnie: Then bring him home.`}),
  st('photograph',{at:F('dexfield_park',-20,24),objective:'Dawn. Something flashed in the trees. Look through the field glasses',hour:5.2,music:'tension',checkpoint:true}),
  cut('24 July 1933',[
   shot('dexfield_park',[-40,9,46],'dexfield_park',4,`bonnie: Clyde? The birds have stopped.`,{to:[4,0,-4]}),
   shot('dexfield_park',[14,1.4,16],'dexfield_park',3,`wd_jones: There's a hundred of them. There's a hundred and they've brought SANDWICHES.`,{fov:44})],{music:'shootout'}),
  st('defend',{at:F('dexfield_park',2,8),seconds:40,heat:5,objective:'Cover them to the cars',waves:[{delay:1,spawn:[law('dx_a',F('dexfield_park',-28,30),{count:4,spread:10,weapon:'rifle'})]},{delay:18,spawn:[law('dx_b',F('dexfield_park',30,26),{count:3,spread:9,weapon:'shotgun'})]}]}),
  st('destroy',{keys:['park_ford'],objective:'Both cars are shot to pieces. Fire the tank and use the smoke',checkpoint:true}),
  talk(`buck: Take Blanche. Go on, take her. I'm just going to lie down.
   blanche: I'm not going anywhere, Buck Barrow. I'm holding your hat.
   buck: See, Bud? That's a wife.`),
  pick('Bonnie is hit in the side. Buck cannot walk. The river is ninety yards off.',[
   ['bonnie','Take Bonnie to the river','river',{st_left_buck:true}],
   ['buck','Try once more for Buck','again',{st_back_for_buck:true}]]),
  label('again'),go(F('dexfield_park',6,12),'Go back into it',{onFoot:true,timeLimit:40}),
  talk(`clyde: Come on. Up. Come ON.
   buck: Clyde. Clyde. You were always the one could run.
   buck: Go on and show me.`),
  label('river'),
  st('rescue',{key:'bonnie',at:F('iowa_farm',-10,20),objective:'Carry Bonnie through the water and up through the corn to the Feller farm',checkpoint:true,timeLimit:260,onFoot:true,weather:'fog',music:'chase'}),
  st('hold_up',{key:'feller2',objective:'A man and his dog in the yard. The pistol has river water in it, but he does not know that',spawn:[ped('feller2','farmer',F('iowa_farm',0,8),{name:'Marvin Feller',behavior:'idle'}),parked('feller_car','plymouth','iowa_farm',6)],failIf:[{dead:'feller2'}]}),
  talk(`feller: It's you. It's the plates.
   clyde: I'm sorry, Mr. Feller. I need your car.
   feller: Back her out easy. She's all we've got.
   clyde: I'll leave her where you'll get her.`),
  st('enter',{vehicle:'feller_car',objective:'Take the Plymouth'}),
  st('escape',{heatBelow:1,objective:'Drive'}),
  cut('',[shot('dexfield_park',[6,1.5,10],'@blanche',6,`blanche: Don't die, Daddy. Don't die.
    Photographer: Miss! Over here, miss! Look this way!
    blanche: Is that a gun? I can't see. Is it a gun?`,{fov:32}),
   shot('dallas_hospital',[-14,4,22],'dallas_hospital',6,`Newspaper: MARVIN IVAN BARROW, 30, died in hospital on Saturday with his mother beside him. His widow, partly blinded, was given ten years.`,{to:[4,0,-4],lookUp:5})],{music:'sorrow',grade:'newsreel',spawn:[ped('ph','man_town',F('dexfield_park',8,14),{name:'Photographer',essential:true})]})],
 rewards:{money:0,sympathy:3,fame:14,items:{bandage:1},unlock:{flags:{st_buck_dead:true,gang_buck:false,gang_blanche:false}}},medals:[{id:'carry',text:'Finish in under fifteen minutes',test:'time<900'},{id:'plates',text:'Nobody at the farm hurt',test:'noKills'}],
 epilogue:'Cumie Barrow reached her son before the end. Clyde had not been able to keep the promise himself.'}),

mission(C,'st_24_cumies_birthday','Cumie\'s Birthday','22 November 1933','st_23_dexfield_park',{
 giver:giver('Henry Barrow','farmer','barrow_station','henry_barrow'),
 blurb:'W.D. has gone. Buck is under a stone with room for another name. Clyde has a cake on the back seat, and nobody in Dallas can keep a secret.',
 setup:{hour:15,weather:'cloudy',heat:0,character:'bonnie',teleport:'white_rock'},
 stages:[
  cut('21 November 1933',[
   shot('white_rock',[-14,3,20],'white_rock',5,`Letter: Dear Mr. Clyde. I told them I was tied up the whole time. I hope that is all right. I am seventeen now. W.D.`,{to:[5,0,-4]}),
   shot('@clyde',[1,1.5,1.7],'@bonnie',5,`clyde: He did right.
    bonnie: You told him to say it.
    clyde: He still did right.`,{near:'white_rock',fov:32})],{music:'blues',spawn:[parked('cake_ford','ford_v8_sedan','white_rock',8)]}),
  go('dallas_cafe','Fetch the birthday cake. Marco will not take money for it',{checkpoint:true,limp:true,spawn:[who('marco','Marco Bellini','man_town',I('dallas_cafe',-2,-3),'marco_bellini',{behavior:'work'}),thing('cake','pie',I('dallas_cafe',-1,-2),'Birthday cake'),who('dunning','Sgt. Walt Dunning','deputy',I('dallas_cafe',3,2),'walt_dunning',{behavior:'sit',faction:'civilian'})]}),
  talk(`marco: Madonna. Bonnie. You used to run between these tables.
   bonnie: I still could, if they'd hold still.`,{with:'marco'}),
  st('collect',{keys:['cake'],objective:'Take the cake'}),
  talk(`dunning: Don't get up on my account, Miss Parker.
   bonnie: Sergeant. Are you going to stand up?
   dunning: I'm on my dinner. It's got nine minutes left in it. I've no idea who you are until then.
   dunning: They know about tonight. They don't know where. The new sheriff's borrowed two machine guns. I told you once to go home before dark.`,{with:'dunning'}),
  pick('Nine minutes.',[
   ['thank','"You\'re the only one who ever told me anything for free."','',{st_dunning_thanked:true}],
   ['cancel','Tell Clyde to call it off','',{st_tried_cancel:true}]]),
  jump('argue','st_tried_cancel'),jump('road'),
  label('argue'),talk(`clyde: I missed Buck. I was twelve states away and I read it in a paper with a pie advertisement on the back.
   clyde: She's fifty-nine. She's going to blow out a candle.`),
  label('road'),
  go(R('west_dallas_store',0),'Over the viaduct before the sergeant finishes his pie. The cake is on Bonnie\'s knees',{inVehicle:true,checkpoint:true,music:'tension',timeLimit:105,onFail:{flags:{st_nine_minutes_up:true},heat:2},say:`bonnie: He'll eat slow. I know him. He used to make one cup last till six.
   clyde: Mind the candle.
   bonnie: I'm minding the candle. Mind the STREETCAR.`}),
  ...branch([['st_nine_minutes_up',[talk(`bonnie: He's on the steps, Clyde. He's looking at his watch. He's putting his hat on.
   clyde: He said nine.
   bonnie: He did. He's blowing the whistle now. ...He's the only one of them I'd have been sorry not to hear it from.`),st('escape',{heatBelow:1,objective:'A fair start is a fair start. Lose them, and keep the cake level',music:'chase'})]]],[talk(`bonnie: Nine minutes. He ordered another coffee. I saw him do it.`)]),
  go('cotton_gin','Drive out to the gin road',{inVehicle:true,checkpoint:true,hour:18.4}),
  cut('',[shot('cotton_gin',[-13,2.2,18],'@cumie',5,`cumie: You shouldn't have come.
    clyde: Happy birthday, Mama.
    cumie: You shouldn't have come. Give me that. Is that a candle? Oh, son.`,{fov:36}),
   shot('@henry_b',[1,1.5,1.7],'@henry_b',4,`henry_b: I got the one stone for the both of you. It was cheaper. ...I didn't mean that how it came out.
    clyde: I know it, Pop. What's it say?
    henry_b: Gone but not forgotten. I left you room.`,{near:'cotton_gin',fov:30})],{music:'romance',spawn:[who('cumie','Cumie Barrow','woman_town',R('cotton_gin',-3,4),'cumie_barrow'),who('henry_b','Henry Barrow','farmer',R('cotton_gin',-5,4),'henry_barrow'),who('emma','Emma Parker','woman_town',R('cotton_gin',-1,5),'emma_parker'),parked('fam','ford_model_a','cotton_gin',-12)],place:[act('clyde',R('cotton_gin',0,2),'cumie')]}),
  use('@cumie','Light the candle','One candle. The wind keeps trying',{hold:3}),
  use('@emma','Show Mama you can walk','Emma is looking at your leg. Walk to her',{hold:1,say:`emma: You've got thin again.
   bonnie: It's the exercise.
   emma: Come home and be fat.`}),
  ...branch([['st_back_for_buck',talk(`cumie: Blanche told me you went back in for him. With all of them shooting.
   clyde: It didn't do him any good.
   cumie: It did me some.`)]],[talk(`clyde: I left him, Mama. I had Bonnie, and I left him lying there.
   cumie: You had two arms, son. I never had more than two arms myself, and I had seven of you.`)]),
  pick('Cumie has a letter from Blanche, in prison. She cannot read it aloud.',[
   ['read','Read it for her','blanche',{st_read_blanche:true}],
   ['keep','"Save it, Mrs. Barrow. Read it when it\'s quiet."','late',{}]]),
  label('blanche'),talk(`Letter: Dear Mother Barrow. They have taken the left eye. I am learning to sew by feel. I still have the cards. I got it to come out, Tuesday, and there was nobody to tell.
   Letter: Tell Bonnie I am not angry. Tell her I have the alto.`),
  label('late'),
  talk(`cumie: Same time tomorrow? Just for an hour.
   bonnie: Clyde. Never the same place twice.
   clyde: ...Just for an hour, Mama.`),
  go('cotton_gin','The next evening. The same road',{hour:18.6,teleport:'sharecropper_row',inVehicle:true,checkpoint:true,music:'tension',spawn:[parked('cake_ford2','ford_v8_sedan','sharecropper_row',8)],say:`clyde: Something's wrong.
   bonnie: What?
   clyde: No dogs.`}),
  cut('',[shot('cotton_gin',[-9,1.2,14],'cotton_gin',2.4,`Voice in the dark: HALT!`,{fov:44})],{flash:'gunburst',music:'chase'}),
  swap('clyde'),
  st('lose',{key:'ambusher_0',distance:220,objective:'Both of you are hit in the legs. Do not stop',heat:4,spawn:[law('ambusher',R('cotton_gin',10,14),{count:4,spread:8,weapon:'thompson',name:'Sheriff\'s man'})],failIf:[{character:'dead'}],say:`bonnie: Your mother's back there!
   clyde: They're shooting past her! They're shooting PAST her!`}),
  st('steal',{vehicle:'lawyers_car',objective:'The Ford is dying. Flag down the car ahead',spawn:[carOn('lawyers_car','ford_v8_sedan','cotton_gin','huntsville_diner',.4,{locked:false})]}),
  st('escape',{heatBelow:1,objective:'Get clear'}),
  cut('',[shot('juke_joint',[-11,2,15],'juke_joint',5,`bonnie: Same bullet. Look. It went through your knees and then it came and got mine.
    clyde: We do everything together.
    bonnie: Don't make me laugh, it hurts all the way up.`,{to:[3,0,-3],fov:36}),
   shot('@clyde',[.7,1.4,1.3],'@clyde',5,`clyde: They fired on my mother. I've been running since I was seventeen. I'm through just running.
    clyde: I'm going to open that door.`,{near:'juke_joint',fov:26,to:[0,0,-.2]})],{music:'sorrow'})],
 rewards:{money:5,sympathy:4,fame:10,items:{pie:1},unlock:{flags:{st_vow:true,gang_wd_jones:false}}},medals:[{id:'family',text:'Harm nobody in front of your mother',test:'noKills'},{id:'cake',text:'Finish in under sixteen minutes',test:'time<960'}],
 news:{headline:'SHERIFF\'S TRAP FAILS',body:'Four officers fired more than a hundred rounds at a range of twenty-five yards. "They are not human," said one. Mrs. Barrow and Mrs. Parker, who were standing nearby, asked to be taken home.'}}),
];
