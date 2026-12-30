// The other road. Four short chapters that almost nobody will see: how they are opened, and why, is in docs/STORY_SECRET.md. Do not mention them anywhere the player can read.
// Rules here: nobody is shot, by anybody. No fight can be won. Before the Ford goes down the hill every mistake leads back to st_33_sailes_road (st_way_out:false). After it, the checkpoint is the only mercy.
import {branch,F,I,B,R,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,parked,thing,prop,mission,dayOf} from './_story_kit.js';
const C='6. The Net',q=(...a)=>({...thing(...a),quest:true}),LOST={st_way_out:false};
const HAMER=(at,x)=>ped('hamer','hamer',at,{name:'Frank Hamer',faction:'civilian',essential:true,...x});
const open=(after,date,flags)=>({requires:{missions:[after],flags,afterDay:dayOf(date)}});
export default [
// ---------------------------------------------------------------- Tuesday
mission(C,'st_34_the_wheel','What They Drive','22 May 1934','st_32_black_lake',{...open('st_32_black_lake','22 May 1934',{st_way_out:true}),
 blurb:'They cannot stay away on Wednesday, or Ivy Methvin hangs for it. They cannot come. Bonnie has been thinking about what it is that Frank Hamer always asks.',
 setup:{hour:21,weather:'cloudy',heat:0,character:'bonnie',disarm:true,teleport:'cole_house'},
 stages:[
  cut('22 May 1934',[
   shot('cole_house',[-12,2.6,17],'cole_house',5,`clyde: If we don't come, it was Ava told us. If we do come, we're dead by breakfast.
    bonnie: What does he always ask? That man. What's the first thing he ever asks anybody?`,{to:[4,0,-4],lookUp:2}),
   shot('@clyde',[.7,1.5,1.4],'@clyde',5,`clyde: What do they drive.
    bonnie: He's never once asked what we look like, honey. ...So let him have what we drive.`,{near:'cole_house',fov:28,to:[0,0,-.2]})],
   {music:'tension',spawn:[parked('tan_ford','ford_v8_sedan','cole_house',8,{color:0xb9a98a})],place:[act('clyde',F('cole_house',1,3),'bonnie'),act('bonnie',F('cole_house',-1,3),'clyde')]}),
  go(R('gibsland_store',-60),'There is one man who has to be asked, and he has to be asked in person. Drive to Gibsland with the lamps out',{inVehicle:true,checkpoint:true}),
  st('sneak',{at:B('gibsland_store',4,6),radius:4,onFoot:true,limp:true,detectors:['night_a','night_b','night_c'],timeLimit:150,music:'tension',checkpoint:true,objective:'Mr. Purvis lives behind the feed store, over his work. Three strangers are playing cards on the hotel porch, and none of them is looking at his cards',failIf:[{detected:true}],onFail:{flags:{st_lamp_up:true}},
   spawn:[ped('night_a','man_town',F('gibsland_store',-14,9),{name:'Stranger with a hand of cards',behavior:'guard',essential:true}),ped('night_b','man_town',F('gibsland_store',13,8),{name:'Stranger, stretching his legs',behavior:'wander',essential:true}),ped('night_c','man_town',B('gibsland_store',-9,10),{name:'Stranger with a new fishing pole',behavior:'wander',essential:true}),ped('purvis_n','banker',B('gibsland_store',5,7),{name:'Dell Purvis, undertaker',behavior:'idle',essential:true})]}),
  ...branch([['st_lamp_up',[talk(`night_a: Who's there? ...Something went round the back of the feed store.
   night_c: Cat.
   night_a: With a stick?
   clyde: (Whispers.) Into the wagon shed. Under the hearse. NOW.`),go(B('gibsland_store',5,9),'Mr. Purvis keeps his hearse in the wagon shed, and his shutters do not quite meet. You have as long as it takes a man to finish a hand of cards',{onFoot:true,radius:3,timeLimit:30,checkpoint:true,music:'tension',onFail:{flags:LOST}})]]]),
  jump('ask','st_way_out'),jump('too_late'),
  label('ask'),talk(`purvis_n: Miss Parker. I... You said not to rush.
   bonnie: I've come to ask you to keep a lid down.
   purvis_n: Whose?
   clyde: Ours. There won't be a lot in there, Mr. Purvis. There'll be what they find.
   purvis_n: I won't put a man in the ground under another man's name. I won't do that for anyone.
   bonnie: No. There won't be any man.
   purvis_n: ...What I'm asked to look at, I'll look at. What I'm asked to say, I'll say the once. "Not fit to be seen, and the families want it closed." There isn't a lie in it.
   purvis_n: He gave me five dollars. We never spent it. Sophie put it in the Bible, at Ruth.`,{with:'purvis_n'}),
  go('gibsland_church','Sister Odessa is sitting up at Mount Zion. She does not seem to be waiting for anybody',{checkpoint:true,spawn:[who('odessa','Sister Odessa','woman_town',F('gibsland_church',3,4),'sister_odessa'),parked('choir_truck','truck_flatbed','gibsland_church',12,{color:0x2f4a3a,locked:true})]}),
  talk(`odessa: Two suits of clothes. They were my second husband's, and mine. They've been to a great many funerals, and nobody ever looked at them once.
   bonnie: What do we owe you?
   odessa: I've got a truck going to Shreveport Wednesday, with robes in it. It goes by the bayou camp about ten, and it stops, because the radiator's bad. I'm not asking you a thing. What are you fixing to be?
   clyde: Nobody, ma'am.
   odessa: That's hard work, son. Folks think it's just laying down. You'll have to get up and do it every day.`,{with:'odessa'}),
  go(on('gibsland_cafe','ambush_site',.7),'The Sailes road, from the top. Coast the last half mile',{inVehicle:true,checkpoint:true}),
  swap('clyde'),
  st('photograph',{at:R('ambush_site',2),timeLimit:90,objective:'Six men are lying along the bank for the second night, and the mosquitoes are bad. Somebody slaps his neck. Look for the end of a cigar',music:null,onFail:{flags:{st_count_wrong:true}},spawn:[HAMER(R('ambush_site',4,14),{behavior:'guard'}),ped('bank','deputy',R('ambush_site',8,14),{name:'Man in the pines',count:5,spread:12,behavior:'guard',faction:'civilian',essential:true})],say:`bank_0: What if they don't come?
   hamer: Then we'll have been bitten.
   bank_1: They say she's only little.
   hamer: ...Keep your voice down.`}),
  st('race',{checkpoints:[on('gibsland_cafe','ambush_site',.74),on('gibsland_cafe','ambush_site',.8),on('gibsland_cafe','ambush_site',.86)],laps:1,rivals:[],onFoot:true,timeLimit:75,checkpoint:true,music:'tension',objective:'Walk the grade, in the ditch, in your socks. Where does it bend? Where would a car go, if nobody was telling it? Be back out of there before the moon is',say:`clyde: It's straight as a pew from the big pine. Then there's the truck. Then it drops, and there's the bayou.
   bonnie: How deep?
   clyde: Nobody ever got a mule back out of it.`}),
  jump('count','st_way_out'),jump('too_late'),
  label('count'),...branch([['st_count_wrong',talk(`bonnie: Five.
   clyde: She said six.
   bonnie: Then there's one of them who doesn't slap.`)]],[talk(`bonnie: Six. And one of them hasn't moved in an hour.
   clyde: That's him.`)]),
  go('cole_house','Home, while there is one',{inVehicle:true,checkpoint:true}),
  swap('bonnie'),
  st('collect',{keys:['lv_sax','lv_poems','lv_guns','lv_hat','lv_camera'],objective:'Hamer will open that car, or what is left of it, and he counts things. Everything that is you has to be in it. Carry it out',music:'sorrow',spawn:[q('lv_sax','saxophone_alto',I('cole_house',-3,-2),'The saxophone'),q('lv_poems','notebook',I('cole_house',3,-1),'The poems. All of them'),q('lv_guns','bar',I('cole_house',-4,3),'Every gun in the house'),q('lv_hat','fedora',F('cole_house',2,2),'His hat. There is a birthday written inside it'),q('lv_camera','camera',I('cole_house',2,3),'The Kodak')]}),
  ...branch([['st_gift_shoes',talk(`bonnie: And the red shoes. She'd never leave those. She'd be buried in those.
   clyde: You keep saying "she".
   bonnie: I'm practising.`)]],[talk(`bonnie: And the typewriter. She'd never leave that.
   clyde: You keep saying "she".
   bonnie: I'm practising.`)]),
  pick('It is all on the back seat. One thing is so small that nobody could ever miss it.',[
   ['one_poem','Keep back one poem','held',{st_held_back:true}],
   ['reed','Keep back the reed of the saxophone','held',{st_held_back:true}],
   ['nothing','Shut the door of the car','shut',{}]]),
  label('held'),talk(`clyde: He writes down what we eat, Bonnie. He knows the rabbit. You think he won't know what's not there?
   bonnie: It's four lines.
   clyde: I know it. I know what it is.`),
  pick('He is holding the car door open.',[
   ['back','Put it back','shut',{st_held_back:false}],
   ['keep','"No. Not all of it. I can\'t be nobody at all."','cannot',{...LOST}]]),
  label('cannot'),talk(`clyde: ...No. All right.
   bonnie: I'm sorry.
   clyde: I'm not. I'd have missed you.
   bonnie: What'll we do Wednesday?
   clyde: Go and see about that boy. It might be only a wheel.`,{music:'romance'}),jump('end'),
  label('shut'),
  use('@tan_ford','Put a hand on the hood','She has never let him down. Say so',{hold:3,music:'sorrow',say:`clyde: Twenty-three hundred miles, when I got her. She's never been sick a day.
   bonnie: Say goodbye to the lady.
   clyde: ...I don't know how to go anywhere, Bonnie. Without one. I never have.
   bonnie: You walked up to my front door once.`}),
  jump('end'),
  label('too_late'),
  talk(`clyde: That's a man with a lamp. That's three men with a lamp. Get down.
   bonnie: Did they see?
   clyde: They saw somebody. It'll be all over town by breakfast that somebody was about. ...That's it, then. It only worked if nobody was thinking.
   bonnie: What'll we do?
   clyde: Go and see about that boy. It might be only a wheel.`,{music:'sorrow'}),
  label('end')],
 rewards:{money:0,sympathy:0,fame:0,items:{},unlock:{flags:{st_tuesday:true}}},medals:[{id:'none',text:'Nobody hurt',test:'noKills'}],
 epilogue:'The coffee can stayed on the shelf. The shelf was level.'}),

// ---------------------------------------------------------------- Wednesday, before and after a quarter past nine
mission(C,'st_35_sixteen_seconds','Sixteen Seconds','23 May 1934','st_34_the_wheel',{...open('st_34_the_wheel','23 May 1934',{st_way_out:true}),
 blurb:'Wednesday. They have to be seen at breakfast, and never again.',
 setup:{hour:6.5,weather:'fog',heat:0,character:'bonnie',disarm:true,teleport:'cole_house'},
 stages:[
  talk(`clyde: Coats. Hats. Something to hold them up.
   bonnie: What do you use for a Clyde?
   clyde: Not much of anything. A sack of chaff and a bad temper.`,{music:'tension',spawn:[parked('tan_ford','ford_v8_sedan','cole_house',8,{color:0xb9a98a})]}),
  st('collect',{keys:['sf_chaff','sf_broom','sf_coat','sf_dress','sf_gas','sf_rope'],timeLimit:140,checkpoint:true,objective:'Two people to be made, out of what a farm has lying about, before the fog lifts off the yard and anybody on the road can see you doing it',onFail:{flags:{st_straw_late:true}},spawn:[q('sf_chaff','horse_oats',B('cole_house',-10,12),'Two sacks of chaff'),q('sf_broom','rope',B('cole_house',8,8),'The broom, for a backbone'),q('sf_coat','suit',I('cole_house',-3,1),'His good coat'),q('sf_dress','dress_red',I('cole_house',3,2),'Her good dress'),q('sf_gas','jerrycan',R('cole_house',22,8),'Ten gallons, and a rag'),q('sf_rope','twine',B('cole_house',0,20),'The clothes-line')]}),
  ...branch([['st_straw_late',talk(`clyde: There's a wagon gone by. He looked right at us. He waved.
   bonnie: What did you do?
   clyde: I waved HIS hand.`)]]),
  talk(`bonnie: Her hat's crooked.
   clyde: Leave it. It's always crooked.
   bonnie: ...They look so young.`),
  go('gibsland_cafe','Put a blanket over them. Go and have breakfast, so that somebody can say you did',{inVehicle:true,checkpoint:true,weather:'clear',spawn:[who('rosa','Rosa Canfield','waitress',I('gibsland_cafe',0,-2),'rosa_canfield',{behavior:'work'}),ped('counter_man','man_town',I('gibsland_cafe',-3,2),{name:'Man with a new fishing pole',behavior:'sit',essential:true})]}),
  st('buy',{item:'sandwich',count:2,at:'gibsland_cafe',objective:'Two sandwiches, to go. Let him get a good look',say:`rosa: Fried bologna's fresh. You two are out early.
   bonnie: We're meeting somebody.
   rosa: Will I see you tomorrow?`}),
  pick('Rosa is waiting for an answer, with her pencil behind her ear. The man at the counter has stopped chewing.',[
   ['sure','"Same as always."','',{st_rosa_same:true}],
   ['bye','Take her hand over the counter. "You\'ve been good to us, Rosa."','rosa_knows',{}],
   ['tip','Say nothing. Leave her the whole dollar, and the thirty cents','',{st_rosa_tip:true}]],{timeLimit:14}),
  jump('hill'),
  label('rosa_knows'),talk(`rosa: Honey, that sounds like a goodbye.
   counter_man: ...You folks going somewhere?
   clyde: Only to work.`),
  label('hill'),
  go(on('gibsland_cafe','ambush_site',.62),'The Sailes road. Stop short of the big pine, where the bank hides you',{inVehicle:true,checkpoint:true,music:null}),
  talk(`clyde: Ivy's to get under that truck when he hears me. If he's slow, I can't stop her. I can't stop her for anybody.
   bonnie: Then somebody's got to be where they can see him.
   clyde: You can't run, Bonnie.
   bonnie: I'm not going to run. I'm going to lie down in some leaves and whistle. I've got one good leg, and I can whistle on either.`),
  st('sneak',{at:R('ambush_site',-26,17),radius:4,onFoot:true,limp:true,detectors:['hamer','bank_0','bank_1','bank_2','bank_3','bank_4'],timeLimit:210,checkpoint:true,music:'tension',objective:'Go round behind six men who have not slept for two nights, on one leg, over dry pine needles, to where you can see Ivy\'s boots. When a truck passes on the road, move. When it is quiet, be a log',failIf:[{detected:true}],onFail:{flags:{st_hill_heard:true}},spawn:[who('ivy','Ivy Methvin','farmer',R('ambush_site',-4,4),'ivy_methvin',{behavior:'scripted'}),parked('ivy_truck','truck_flatbed','ambush_site',0,{locked:true}),HAMER(R('ambush_site',4,14),{behavior:'guard'}),ped('bank','deputy',R('ambush_site',8,14),{name:'Man in the pines',count:5,spread:14,behavior:'guard',faction:'civilian',essential:true})],say:`bank_2: What was that?
   hamer: Armadillo.
   bank_2: Sounded like it had a limp.
   hamer: ...`}),
  ...branch([['st_hill_heard',[talk(`bank_3: There! By the stump!
   hamer: Go and look.
   bank_3: ...In the dark? There's snakes.
   hamer: Then wait until it's light, and look.`,{music:'tension'}),go(R('ambush_site',-22,20),'You have until it is light, which is now. Behind the stump, on your elbows, to the next one',{onFoot:true,radius:3,timeLimit:26,checkpoint:true,onFail:{flags:LOST}})]]]),
  jump('placed','st_way_out'),jump('lost'),
  label('placed'),
  st('photograph',{key:'log_truck',timeLimit:45,objective:'Something is coming up the road from the other side. It is not anybody. It is a man with a load of pulpwood and his boy beside him',onFail:{flags:{st_never_saw_logs:true}},spawn:[carOn('log_truck','truck_flatbed','ambush_site','gibsland_cafe',.12,{driver:'log_man',flip:true}),ped('log_man','worker',on('ambush_site','gibsland_cafe',.11),{name:'Log hauler',behavior:'drive',essential:true})]}),
  pick('One whistle, and Clyde lets her go. Ivy has seen the logs too, and has stood up. The six rifles have come up together, and are waiting to see what it is.',[
   ['now','Whistle now, while they are all looking the wrong way','too_soon',{...LOST}],
   ['pass','Wait until the boy has gone by. Wait until Ivy is down on his knees again','clear',{}],
   ['call','Call out to the driver','too_soon',{...LOST}]],{timeLimit:9}),
  label('too_soon'),talk(`bonnie: (The whistle does not come. There is a child on that truck, eating an apple.)
   bonnie: ...I can't. I can't do it with him there.
   clyde: (Far off.) Bonnie? Was that it?
   hamer: Hold still. Somebody's on the hill.`,{music:'sorrow'}),jump('lost'),
  label('clear'),
  swap('clyde',{checkpoint:true}),
  st('interact',{at:on('gibsland_cafe','ambush_site',.66),prompt:'Tie the wheel. Pull out the hand throttle. Light the rag',hold:4,timeLimit:16,music:null,objective:'One whistle. It is a very bad bobwhite. Three things to do, in the right order, and she is already rolling',failMessage:'She has gone by herself, with the wheel untied.',say:`clyde: Go on, then, lady. Straight as you can.`}),
  go(on('gibsland_cafe','ambush_site',.7),'Off the running board, into the ditch, and flat, before the big pine',{onFoot:true,radius:7,timeLimit:12,failMessage:'He could not let go of the wheel.'}),
  cut('',[
   shot('ambush_site',[-18,2.2,24],'@ivy',4,`ivy: (He looks up. He sees two hats behind the glass. He goes down under his truck with his arms over his head, and he is crying.)`,{fov:34}),
   shot('ambush_site',[0,14,30],'ambush_site',5,'',{lookUp:16,to:[0,10,6]})],{ambient:'birds',music:null}),
  cut('',[shot('ambush_site',[0,40,50],'ambush_site',7,'',{lookUp:30,to:[0,22,14]})],{flash:'white',fade:'white',silence:true}),
  cut('',[
   shot('ambush_site',[9,2.4,-11],'ambush_site',6,`bank_1: She's still going! She's still ROLLING!
    bank_3: Look at it burn. Lord God, look at it burn.`,{fov:40,to:[2,0,-4]}),
   shot('@bonnie',[.5,.8,1.1],'@bonnie',6,`bonnie: Sixteen. I counted. I thought I ought to.
    bonnie: ...That was my good hat.`,{near:'ambush_site',fov:26,to:[0,0,-.15]})],{music:null}),
  // The guns in the fire keep everybody back for as long as it takes. It is not long.
  st('sneak',{at:R('ambush_site',-70,34),radius:6,onFoot:true,limp:true,timeLimit:170,detectors:['hamer','bank_0','bank_1','bank_2','bank_3','bank_4'],checkpoint:true,music:'tension',weather:'fog',objective:'The guns are going off in the fire by themselves, and six men are lying on their faces. All but one. He is standing up, and he is not looking at the car. Get to the water while there is smoke',failIf:[{detected:true}],failMessage:'"Mr. Barrow," said somebody quietly, among the trees. "Miss Parker."',say:`hamer: Where was the other fella? The one who runs back for people.
   bank_0: What, sir?
   hamer: Nothing. Keep your head down.`}),
  st('rescue',{key:'bonnie',at:'bayou_camp',onFoot:true,timeLimit:420,checkpoint:true,music:'sorrow',objective:'Two miles of black water, and she cannot walk it. Carry her. Leave the sandwiches',failMessage:'They have put dogs on the bank.',say:`bonnie: What state are we in?
   clyde: Louisiana. Up to here.
   bonnie: Did you leave your shoes in it?
   clyde: I left everything in it. I've got socks.
   bonnie: They're good socks.`}),
  st('survive',{seconds:45,objective:'Under eleven choir robes, on a flat truck, with a bad radiator. Somebody has stopped it. Do not cough, and do not get up',music:null,checkpoint:true,failIf:[{distance:{key:'odessa',m:9}}],failMessage:'A robe sat up.',teleport:'bayou_camp',spawn:[who('odessa','Sister Odessa','woman_town',R('bayou_camp',4,3),'sister_odessa'),who('kern','Sheriff Amos Kern','deputy',R('bayou_camp',7,3),'amos_kern',{faction:'civilian'}),parked('choir_truck','truck_flatbed','bayou_camp',3,{color:0x2f4a3a,locked:true})],say:`kern: You'll want to go round, Sister. There's a thing back there not fit to look at.
   odessa: Was it quick?
   kern: Sixteen seconds. ...They'd had their breakfast. She'd her hat on. I don't believe I'll eat today.
   odessa: Then I'll sing something, Sheriff, if it's all the same to you. For whoever wants it.
   kern: Your robes are dripping.
   odessa: They're clean.
   kern: ...Go on, then. Go on home.`}),
  cut('',[shot('ambush_site',[-7,1.7,10],'@hamer_e',7,`Reporter: Captain Hamer! Where are the bodies?
    hamer_e: In the bayou. In the car.
    Reporter: Did you see them?
    hamer_e: I saw what they drove.`,{fov:30,to:[1,0,-2]}),
   shot('@hamer_e',[.7,1.6,1.5],'@hamer_e',7,`kern_e: We got the saxophone up. And the notebook, what's left. Two shoes of his, on the floor, by the pedals.
    hamer_e: Laced?
    kern_e: ...Yes. Laced. Why?
    hamer_e: No reason. He drove in his socks.`,{near:'ambush_site',fov:26,to:[0,0,-.2]})],{grade:'noir',music:'tension',teleport:'ambush_site',spawn:[ped('hamer_e','hamer',R('ambush_site',-2,3),{name:'Frank Hamer',faction:'civilian',essential:true}),who('kern_e','Sheriff Amos Kern','deputy',R('ambush_site',1,4),'amos_kern',{faction:'civilian'})]}),
  use(R('gibsland_church',-30,3),'Say it out loud','Dark. A ditch by the Shreveport road. There is something they have not yet done',{hold:3,grade:'color',teleport:R('gibsland_church',-32,4),music:'sorrow',onDone:{flags:{st_ford_gone:true}},say:`bonnie: Say who you are.
   clyde: I don't know yet.
   bonnie: No. That's right. That's just right.`}),
  jump('end'),
  label('lost'),
  talk(`clyde: It's gone eight. They'll be awake, all of them. They're looking right at it.
   bonnie: Then we'll have to go and be us.
   clyde: You could stop here. You could stop here, and I'd go and see about the boy.
   bonnie: Move over.
   clyde: Bonnie-
   bonnie: I know what's in it. Move over.`,{music:'sorrow'}),
  label('end')],
 rewards:{money:0,sympathy:0,fame:0,items:{},unlock:{flags:{st_wednesday:true}}},medals:[{id:'none',text:'Nobody hurt, on either side of the road',test:'noKills'},{id:'leaves',text:'Only an armadillo',test:'stealth'}]}),

// ---------------------------------------------------------------- Saturday. "They always go home."
mission(C,'st_36_red_beans_again','Wherever You Can Walk To','26 May 1934','st_35_sixteen_seconds',{...open('st_35_sixteen_seconds','26 May 1934',{st_way_out:true,st_ford_gone:true}),
 blurb:'Twenty thousand people have come to Dallas to look at two shut boxes. The only freight north goes from behind Union Terminal, and the only way there goes past Emma\'s gate.',
 setup:{hour:15,weather:'heat',heat:0,character:'bonnie',disarm:true,teleport:'hoover_camp'},
 stages:[
  cut('26 May 1934',[
   shot('hoover_camp',[-12,2.4,18],'hoover_camp',5,`Newsboy: Death car lost in bayou! Undertaker's oath! "Not fit to be seen"! Get your picture of the cigar girl!`,{to:[4,0,-4]}),
   shot('@pie_man',[.9,1.5,1.7],'@pie_man',7,`pie_man: The five-ten, behind the Terminal. It slows for the bad switch. I've ridden it nine times. You go up on the left foot.
    pie_man: You won't recall me. There was a slice of pie.
    bonnie: Apple.
    pie_man: Apple. ...I never did know what to say to you.`,{near:'hoover_camp',fov:32})],
   {music:'blues',outfit:{clyde:'work_clothes',bonnie:'cotton_dress_old'},spawn:[ped('pie_man','hobo',F('hoover_camp',2,5),{name:'Man by the fire',behavior:'idle',essential:true}),q('beans_pot','red_beans',F('hoover_camp',-3,7),'A pot of red beans, with a cloth on it')]}),
  talk(`clyde: We could go round by the cement works.
   pie_man: They've a man at the cement works. They've a man everywhere there's a way round. There's nobody looking at the front. The whole town's in the front.
   bonnie: He'll be there. He'll be sat in that gray car with the window down. "They always go home."
   clyde: Then we don't go home. We go past it.
   bonnie: ...Mama doesn't know, Clyde.`),
  st('collect',{keys:['beans_pot'],objective:'There are other people in that street today with a covered dish. Take the pot'}),
  st('sneak',{at:B('parker_house',3,5),radius:3.5,onFoot:true,detectors:['st_det','st_opal','st_teller'],timeLimit:260,checkpoint:true,music:'tension',objective:'Up the back lane, with your head down, like the hired girl from the church. Set it on the step. Do not knock. Do not look in at the window',failIf:[{detected:true}],failMessage:'"I know that walk," somebody said.',
   spawn:[ped('st_det','deputy',B('parker_house',-9,9),{name:'Detective, off his feet',behavior:'guard',faction:'civilian',essential:true}),who('st_opal','Opal Reeves','woman_town',F('parker_house',-8,9),'opal_reeves',{behavior:'wander'}),who('st_teller','Capt. Roy Teller','deputy',R('parker_house',-20,4),'roy_teller',{behavior:'wander',faction:'civilian'}),ped('mourn','woman_town',F('parker_house',4,14),{name:'Somebody come to look',count:7,spread:14,behavior:'idle'}),who('emma','Emma Parker','woman_town',F('parker_house',0,2),'emma_parker'),who('cumie','Cumie Barrow','woman_town',F('parker_house',2,3),'cumie_barrow')]}),
  st('plant',{item:'red_beans',at:B('parker_house',2,3),objective:'Set it down. Quietly. The third board is the loud one'}),
  st('race',{checkpoints:[R('parker_house',44,4),R('parker_house',24,5)],laps:1,rivals:[],onFoot:true,limp:false,timeLimit:80,checkpoint:true,objective:'Into the street, in among the people. He looks for a limp, and he looks for two. Walk apart. Put the bad foot down as if it were the other one',failMessage:'The door of the gray car has opened.',spawn:[HAMER(R('parker_house',6,-5),{behavior:'sit'}),parked('gray_car','ford_v8_sedan','parker_house',4,{color:0x6d7072,left:true,locked:true}),ped('hawker','man_town',R('parker_house',30,6),{name:'Man selling pieces of a car',behavior:'work',essential:true}),who('dunning','Sgt. Walt Dunning','deputy',R('parker_house',18,2),'walt_dunning',{behavior:'work',faction:'civilian'})],say:`hawker: Genuine glass from the death car! Ten cents! That's her blood on it, miss!
   bonnie: ...Is it?
   hawker: Would I lie to you?`}),
  talk(`dunning: Keep to the walk, please. Keep to the... 
   dunning: Go home before dark, miss. That's the only advice I...
   dunning: No. I beg your pardon. I took you for somebody. Not home. Move along.`,{with:'dunning'}),
  pick('Ten steps to the gate. Emma is on the porch, in the good coat, in that heat. She is looking straight at you, the way you look at a street.',[
   ['turn','Turn your head','turned',{st_turned_head:true,st_story_complete:true}],
   ['walk','Walk','walked',{st_walked_past:true}]],{timeLimit:12,music:null}),
  label('walked'),
  st('goto',{at:R('parker_house',-22,5),onFoot:true,radius:4,timeLimit:40,checkpoint:true,music:null,objective:'Walk. Whatever you hear, walk',failMessage:'She stopped. She only stopped for a second.',say:`emma: Cumie. Come here. There's a pot on my back step, and I never put it there.
   cumie: What's in it?
   emma: You look.
   cumie: ...
   cumie: HENRY! HENRY BARROW! I BELIEVE I'LL PUT ON SOME RED BEANS!
   Somebody come to look: Listen to her. She's gone out of her mind, poor soul.
   emma: (Laughing, or something like it.) Yes. Yes, I expect she has.`}),
  cut('',[
   shot('@hamer',[1,1.5,1.9],'@hamer',7,`Somebody come to look: They never came, then? Not even like this? I heard they always came home.
    hamer: Yes.
    hamer: That's how I'll know.`,{near:'parker_house',fov:28,to:[0,0,-.25]}),
   shot('@clyde',[.7,1.5,1.4],'@bonnie',6,`clyde: Don't turn round.
    bonnie: I'm not.
    clyde: You're crying.
    bonnie: I'm walking, aren't I?`,{near:'dallas_boxing',fov:28})],{music:'sorrow',teleport:'dallas_boxing'}),
  go(F('dallas_station',18,30),'The five-ten. It slows for the bad switch, and that is all it does. On the left foot',{onFoot:true,radius:7,timeLimit:150,train:{roll:['dallas_station','stringtown_dance']},music:'chase',checkpoint:true,failMessage:'There is another at midnight. There are two detectives on it.',say:`clyde: Give me your hand.
   bonnie: I've got two!
   clyde: Give me the both of them!`}),
  cut('',[shot('dallas_station',[-16,3,22],'dallas_station',6,`bonnie: Which way's this one go?
    clyde: I didn't ask.
    bonnie: What'll you miss?
    clyde: Everybody. ...What'll you?
    bonnie: Being asked.`,{to:[-10,6,10]})],{music:'romance'}),jump('end'),
  // The one thing Frank Hamer ever really knew about them.
  label('turned'),
  cut('',[
   shot('@emma',[.7,1.5,1.5],'@emma',4,`emma: Bonnie?`,{near:'parker_house',fov:26}),
   shot('@hamer',[1,1.6,1.8],'@hamer',7,`hamer: Miss Parker. Mr. Barrow. I'd take it kindly if you'd let your mother go inside.
    bonnie: Could I have a minute?
    hamer: Yes ma'am. You can have a minute.`,{near:'parker_house',fov:28,to:[0,0,-.2]})],{music:'sorrow'}),
  st('ending',{id:'the_porch',text:'They were tried in the fall, under their own names. Texas had never before put a woman in the chair, and there were letters about it, for and against. Bonnie Parker was twenty-four and Clyde Barrow was twenty-six. Emma had her at home for one night first, in the front room. Captain Hamer had asked it of the Governor. He gave no reason. He had written on a card once that they always went home.'}),
  label('end')],
 rewards:{money:0,sympathy:0,fame:0,items:{},unlock:{flags:{}}},medals:[{id:'none',text:'Nobody hurt',test:'noKills'}]}),

// ---------------------------------------------------------------- Outside the calendar, like 1930
mission(C,'st_37_two_cups','Two Cups','Another spring','st_36_red_beans_again',{...open('st_36_red_beans_again','',{st_walked_past:true}),
 blurb:'A lunch counter with six stools, on a road that goes to a lake. There is a garage next door. It has three bays, and no name on the sign.',
 setup:{hour:9,weather:'rain',heat:0,character:'bonnie',disarm:true,teleport:'state_line_store'},
 stages:[
  cut('',[
   shot('state_line_store',[-14,3,20],'state_line_store',6,`bonnie: People ask what it's short for. I say it isn't short for anything.`,{to:[5,0,-5]}),
   shot('@bonnie',[.9,1.5,1.7],'@bonnie',5,`bonnie: I can hold six tables in my head. We've only got the four.`,{near:'state_line_store',fov:32})],
   {music:'blues',outfit:{bonnie:'cotton_dress_old',clyde:'boiler_suit'},spawn:[ped('trooper','deputy',I('state_line_store',2,1),{name:'State trooper, on his dinner',faction:'civilian',behavior:'sit',essential:true}),ped('salesman','man_town',I('state_line_store',-1,2),{name:'Man who travels in brushes',behavior:'sit',essential:true}),ped('boy','drifter',I('state_line_store',-3,3),{name:'Boy by the window',behavior:'sit',essential:true}),q('pot2','coffee_tin',I('state_line_store',0,-2),'Coffee pot')],place:[act('bonnie',I('state_line_store',0,-1),'trooper')]}),
  st('collect',{keys:['pot2'],objective:'The breakfast rush. There are three of them. Get the pot'}),
  use('@trooper','Fill his cup','See to the policeman',{hold:1.2,say:`trooper: You ever been in pictures, ma'am?
   bonnie: No.`}),
  talk(`Radio announcer: ...thirteen years ago this week, when the most vicious pair in the history of crime met their end in a Louisiana bayou...
   salesman: My brother-in-law saw that car. She smoked cigars, you know. Big black ones. She'd laugh while she did it.
   trooper: That so?
   salesman: Ask anybody. You'd have been about the age, ma'am. You remember her?`,{with:'salesman'}),
  pick('He is holding out his cup. It is only a cup.',[
   ['no','"No."','',{st_said_no:true}],
   ['before','"That was before my time. Do you want cream?"','',{st_said_cream:true}],
   ['pour','Pour','',{st_said_nothing:true}]],{timeLimit:20}),
  talk(`salesman: Well. Nobody misses them.
   trooper: Nine of them were policemen. My training sergeant came up with one, down in Joplin. Farmer. He took the badge to pay his taxes.
   bonnie: ...Wiley Dunmore.
   trooper: How's that?
   bonnie: It was in the paper.`),
  use(I('state_line_store',-3,-3),'Seal thirteen envelopes','Friday. There is a tin under the counter, and thirteen envelopes with no name on the back. They go in thirteen different mailboxes. It is not enough. It was never going to be',{hold:3,music:'sorrow',say:`bonnie: Edna. Mrs. Cobb. Mrs. Jessup. Miss Tolland, she's married now, he was nice about it. Mrs. Priddy puts hers in the church box. She told a newspaper that she knew just who it was from, and it could go on coming.`}),
  pick('The boy by the window has been counting the same seven cents for an hour. Now there is a slice of pie inside his coat, and the trooper is looking at the empty plate.',[
   ['pay','"That one\'s mine, Officer. I bought it for him."','',{}],
   ['cup','Bring the boy a cup of something, to go with it','',{}]]),
  talk(`boy: ...Why'd you do that?
   bonnie: You'd better have it hot. Which way are you headed?
   boy: I don't know. Home, I guess.
   bonnie: Can you?
   boy: Can I what?
   bonnie: Go home.
   boy: ...Yes ma'am. I guess I can.
   bonnie: Then there's a bus at noon.`,{with:'boy'}),
  go(F('state_line_store',14,8),'Take him his coffee. He will be on his back under something',{onFoot:true,music:'romance',spawn:[parked('old_truck','ford_model_t','state_line_store',14,{locked:true}),q('leaf','groceries',F('state_line_store',10,14),'A head of lettuce, on the gatepost')]}),
  talk(`clyde: What's that say, on the radio?
   bonnie: Somebody died.
   clyde: Anybody we know?
   bonnie: I don't believe we did.`),
  st('collect',{keys:['leaf'],objective:'There is something on the gatepost that was not there when you opened up',music:null}),
  talk(`clyde: That's a lettuce.
   bonnie: Yes.
   clyde: Who'd leave a lettuce?
   bonnie: ...Somebody with a gray car, I should think. Somebody who was passing. He'd have been retired some time.
   clyde: How long do you reckon he's known?
   bonnie: He was hired to make it stop, honey. And it stopped.
   clyde: ...Do we go?
   bonnie: Where? It's Friday. There's eleven for lunch.`),
  use(I('state_line_store',0,-3),'Stir the chocolate','It has come on to rain. Make something hot',{hold:3,music:'romance'}),
  cut('',[
   shot('@clyde',[-.4,1.55,2.1],'@clyde',5,`bonnie: Wipe your feet.
    clyde: It smells like Christmas in here.
    bonnie: Shut the door, then.`,{near:'state_line_store',fov:32,to:[0,0,-.4]}),
   shot('state_line_store',[-10,2.4,15],'state_line_store',9,'',{fov:36,to:[-8,3,12],lookUp:2})],{place:[act('clyde',I('state_line_store',-1,0),'bonnie'),act('bonnie',I('state_line_store',0,-3),'clyde')]}),
  st('ending',{id:'nobody',text:'Emma Parker died in 1944, and Cumie Barrow in 1942. Two people read of it in a newspaper, a week late, a long way off. Nine peace officers and several civilians had been killed by the gang, and nothing that was ever done afterwards came to as much as one of them. There are two graves in Dallas, on opposite sides of the river, with very little in them. Nobody has written any poems. The garage does a fair price on hubs.'})],
 rewards:{money:0,sympathy:0,fame:0,items:{},unlock:{flags:{st_story_complete:true,st_nobody:true}}},medals:[{id:'quiet',text:'Nothing happened today',test:'noKills'}],
 epilogue:'The story is over. The roads are still there: you can go on driving them, in any year before this one.'}),
];
