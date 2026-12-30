// Chapter 3, Brothers. March to May 1933.
import {branch,F,I,B,R,RH,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,car,parked,thing,prop,law,mission,giver} from './_story_kit.js';
const C='3. Brothers';
const BUCK=(at,x)=>ped('buck','buck',at,{name:'Buck Barrow',faction:'gang',behavior:'follow',essential:true,...x}),BLANCHE=(at,x)=>ped('blanche','blanche',at,{name:'Blanche Barrow',faction:'gang',behavior:'follow',essential:true,...x}),WD=(at,x)=>ped('wd_jones','wd_jones',at,{name:'W.D. Jones',faction:'gang',behavior:'follow',essential:true,...x});
export default [
mission(C,'st_13_full_pardon','A Full Pardon','22 March 1933','st_12_red_lamp',{
 giver:giver('Cumie Barrow','woman_town','barrow_station','cumie_barrow'),
 blurb:'Buck has a pardon from the Governor, a wife who says grace, and every reason in the world not to go and see his little brother.',
 setup:{hour:10,weather:'clear',heat:0,character:'clyde',teleport:'barrow_station'},
 stages:[
  talk(`cumie: He's out. Signed by Governor Ferguson her own self. He's going to farm.
   clyde: That's good, Mama.
   cumie: I'm telling you so you'll know what it is you're asking him for.`,{spawn:[who('cumie','Cumie Barrow','woman_town',F('barrow_station',2,2),'cumie_barrow')]}),
  cut('22 March 1933',[
   shot('cattle_ranch',[-22,3,28],'cattle_ranch',5,`buck: There he is! There's my famous baby brother! Lord, Bud, you got SHORT!
    clyde: You got fat.
    buck: That's state cooking.`,{to:[9,0,-8]}),
   shot('@blanche',[.8,1.5,1.7],'@blanche',5,`blanche: How do you do. I'm Blanche. I've heard a great deal about you, mostly from the pulpit.
    bonnie: I like your boots.
    blanche: They're riding boots. I had a horse.`,{near:'cattle_ranch',fov:32})],
   {music:'town',teleport:'cattle_ranch',spawn:[BUCK(F('cattle_ranch',2,12)),BLANCHE(F('cattle_ranch',5,12)),WD(F('cattle_ranch',-6,12)),ped('ranch_hand','worker',F('cattle_ranch',9,14),{name:'Ranch hand',behavior:'work'}),parked('buck_car','ford_model_a','cattle_ranch',-12),parked('clyde_ford','ford_v8_b400','cattle_ranch',12)]}),
  talk(`buck: That the V8? Marmon'd eat it alive.
   clyde: There isn't a Marmon in the state that'd catch me.
   blanche: Is this going to be a conversation or a race?
   buck: Honey, I've been in prison.`),
  st('race',{checkpoints:way('cattle_ranch','ghost_town',[.2,.4,.6,.8,.97]),laps:1,rivals:['ford_v8_sedan'],timeLimit:260,objective:'Race Buck to the ghost town. The loser cooks',inVehicle:true,checkpoint:true,music:'chase',onFail:{flags:{st_buck_won:true}},say:`bonnie: Your brother drives like a man falling down stairs!
   clyde: He taught me!`}),
  ...branch([['st_buck_won',talk(`buck: What've you got under that hood, Bud, mice?
   clyde: You cut across a man's cotton.
   buck: It was a short cut. It had cotton on it.`)]],[talk(`buck: I had something in my eye.
   clyde: What?
   buck: Your dust.`)]),
  cut('',[shot('ghost_town',[-20,5,26],'ghost_town',5,`buck: Whole town, and nobody home. You could be mayor, Bud.
    clyde: You could be a farmer.
    buck: I could. I got forty acres picked out. I just want one trip first. Two weeks. Cards, beer, my brother. Then I'm done.`,{to:[8,0,-6],lookUp:3})]),

  swap('bonnie',{objective:'Bonnie: go and find Blanche'}),
  use('@blanche','Sit down beside her','She is sitting on the steps of a church with no roof',{hold:1}),
  talk(`blanche: He walked back in, you know. He'd escaped. We were married, nobody was looking for him, and I asked him to go back and finish his time, so we'd be clean. And he did it. He walked up and knocked on the gate at Christmas.
   bonnie: That's the most romantic thing I ever heard.
   blanche: It's the most frightening. A man who'd do that for me would do the other thing for his brother.
   blanche: So I'm asking you. Is there going to be shooting?`),
  talk(`blanche: Buck will say no, to be kind. Clyde won't say. I'd take it as a favour if one person would just tell me, and I'd owe it to her as long as I lived.`),
  pick('She has very good eyes, and both of them are on you.',[
   ['promise','"No. I promise. It\'s only cards and laundry."','',{st_blanche_promised:true}],
   ['truth','"There\'s always shooting, honey. Go home."','',{st_blanche_told:true}]]),
  jump('told','st_blanche_told'),
  talk(`blanche: Then I'll bring the good tablecloth.`),jump('go'),
  label('told'),talk(`blanche: Thank you. That's the first true thing anybody's told me since Tuesday.
   blanche: I can't go home. He's not there.`),
  label('go'),
  cut('',[shot('ghost_town',[-26,6,30],'@tuttle',5,`wd_jones: Mr. Clyde! There's a Model T coming up our dust! He's got a coffin on the back seat, only it's got three legs!
    tuttle: Buck Barrow? Lemuel Tuttle, Cimarron Sentinel! The Governor's office wants the state to see what a pardon looks like! Don't move a muscle!`,{lookUp:2,fov:36}),
   shot('@buck',[.8,1.5,1.6],'@buck',5,`buck: That's me. That's what one looks like.
    blanche: He's going to put you in the newspaper, Buck. He's going to put you in the newspaper with your BROTHER behind you.`,{near:'ghost_town',fov:30})],{music:'town',spawn:[ped('tuttle','man_town',F('ghost_town',3,22),{name:'Lemuel Tuttle, of the Sentinel',behavior:'work',essential:true}),parked('tuttle_car','ford_model_t','ghost_town',-34,{locked:true}),prop('tripod','crate',F('ghost_town',3,20)),thing('c1','canned_beans',F('ghost_town',-8,5),'Jar of peaches, 1911'),thing('c2','canned_beans',F('ghost_town',9,9),'Tin of crackers'),thing('c3','coca_cola',F('ghost_town',2,-6),'Bottle of sarsaparilla'),{...thing('c4','bar',F('ghost_town',-3,8),'Browning rifle, leaning on the church'),quest:true}],place:[act('buck',F('ghost_town',0,6),'tuttle'),act('blanche',F('ghost_town',1.5,6),'tuttle')]}),
  swap('clyde',{checkpoint:true}),
  pick('Lunch is laid for five, there is a machine gun against the church wall, and Mr. Tuttle is getting under his black cloth. While he is under it he sees only what is in front of the glass.',[
   ['trust','Stay out of it. Clear the picture while his head is under the cloth, and freeze when it comes out','hide',{st_pardon_shown:true}],
   ['draw','Go round behind the camera and be his assistant. Nobody ever photographs the man who holds the flash','flash',{st_held_flash:true}]]),
  label('hide'),st('collect',{keys:['c1','c2','c3','c4'],objective:'Four things too many. Take them out of the picture while he is under the cloth',timeLimit:50,music:'tension',onFail:{flags:{st_plate_noted:true,st_plates_counted:true}},say:`tuttle: Ready? One! ...No. No, there was a rifle there a minute ago.
   buck: Where?
   tuttle: There. ...There WAS. Heat's bad today.
   blanche: He sees things, Buck, poor man. Smile.`}),
  ...branch([['st_plates_counted',talk(`tuttle: Got it! Oh, that's a dandy. "Free Man At Rest." Who does the car belong to?
   buck: What car?
   tuttle: The V8 behind you. The back half of it. You can read the number like print.
   blanche: ...That came with the town.`)]],[talk(`tuttle: Got it! "Free Man At Rest." Just the two of you and all that nothing. It's the emptiest picture I ever took. I believe it's my best.
   buck: Can I have one? I never had one took that didn't have a number under it.`)]),jump('farewell'),
  label('flash'),talk(`clyde: You want that held?
   tuttle: Oh, would you? Up high. Higher. You're not very tall, are you?
   clyde: No sir.`,{with:'tuttle'}),
  use('@clyde_ford','Take off the hand brake','The V8 is in the picture, number and all. He is under the cloth and counting out loud. Let her roll back behind the wall before he gets to ten, and be holding the flash again when he does',{hold:4,timeLimit:26,music:'tension',onFail:{flags:{st_plate_noted:true}},say:`tuttle: ...eight... nine... Did that wall just get wider?
   clyde: It's the glass. Everything's upside down in there, ain't it?
   tuttle: It IS. You know, people never think of that.`}),
  ...branch([['st_plate_noted',talk(`tuttle: And TEN. Oh, lovely. You moved, assistant. There's an elbow in it, and a motor car.
   bonnie: Whose elbow?
   tuttle: ...His.`)]],[talk(`tuttle: And TEN. Lovely. You've a gift for standing still, young man. What do you do?
   clyde: I move about, mostly.`)]),
  label('farewell'),
  talk(`tuttle: It'll run in a week or so, when there's a hole in the page. What shall I put? "Buck Barrow is going to..."?
   buck: Farm.
   tuttle: Farm. And these are your neighbours?
   bonnie: We're only passing.
   blanche: Put that he's sorry. Put that he went back and finished it. Nobody ever puts that.`),
  label('north'),
  go('commerce_mine','Drive the convoy north to the Ozarks',{inVehicle:true,checkpoint:true,say:`buck: Joplin! Beer's legal the seventh of April! I timed my pardon!
   blanche: He's told everyone that. He told the warden.`}),
  talk(`bonnie: Officer! Officer, we're all turned round. Which is Thirty-Fourth Street?
   patrol: Second left past the church, ma'am. New in town?
   blanche: It's for the schools.
   patrol: You'll like it. It's quiet. ...Is that a rifle case?
   buck: Trombone.
   clyde: (When the window is up.) You asked a policeman the way to the hideout.
   bonnie: Now he's sure he doesn't need to wonder.`,{with:'patrol',objective:'There is a patrolman on the corner by the depot, looking at two cars with Texas plates. Pull up beside him before he can start to wonder',spawn:[ped('patrol','deputy',R('joplin_station',0,4),{name:'Patrolman',behavior:'guard',faction:'civilian'})]}),
  cut('',[shot('joplin_hideout',[-15,4,22],'joplin_hideout',6,`blanche: It has a proper kitchen. Buck, it has a window with a CURTAIN.
    clyde: It has two garage doors and you can see the road from upstairs.
    bonnie: That's Clyde saying it's pretty.`,{to:[6,0,-6],lookUp:4})],{music:'romance'})],
 rewards:{money:5,sympathy:1,fame:0,items:{},unlock:{safehouses:['joplin_hideout'],flags:{gang_buck:true,gang_blanche:true}}},medals:[{id:'first',text:'Beat Buck to the ghost town and finish in fifteen minutes',test:'time<900'},{id:'polish',text:'Keep the V8 handsome',test:'vehicleHealth>70'}]}),

mission(C,'st_14_house_rules','House Rules','7 April 1933','st_13_full_pardon',{
 giver:giver('Blanche Barrow','blanche','joplin_hideout'),
 blurb:'Two weeks in a real apartment. Blanche has pinned a list to the icebox. Beer has been legal since midnight.',
 setup:{hour:17.5,weather:'clear',heat:0,character:'bonnie',teleport:'joplin_hideout'},
 stages:[
  cut('7 April 1933',[
   shot('joplin_hideout',[4,1.7,9],'joplin_hideout',4,`blanche: One. No guns on the tablecloth. Two. Whoever cooks does not wash. Three. Curtains shut after dark, and nobody gives his right name to the laundry.`,{lookUp:4,to:[-1,0,-1]}),
   shot('@buck',[.8,1.5,1.7],'@buck',4,`buck: What if I want to put my feet on the guns and the guns on a chair?
    blanche: Then you'll want to sleep on the chair.`,{near:'joplin_hideout',fov:34})],
   {music:'town',spawn:[BUCK(I('joplin_hideout',2,1),{behavior:'sit'}),BLANCHE(I('joplin_hideout',-2,-1),{behavior:'work'}),WD(I('joplin_hideout',0,3),{behavior:'idle'}),who('ada','Ada Pruitt','woman_town',F('joplin_hideout',12,9),'ada_pruitt')]}),
  st('collect',{keys:['w1','w2','w3'],timeLimit:40,onFail:{flags:{st_shirts_counted:true}},objective:'Chore one: take the washing in before the dew. Mrs. Pruitt is coming down the outside stair, and she counts shirts',spawn:[thing('w1','bandana',B('joplin_hideout',-4,4),'Shirts'),thing('w2','bandana',B('joplin_hideout',0,5),'More shirts'),thing('w3','bandana',B('joplin_hideout',4,4),'A shirt with a hole in it')]}),
  ...branch([['st_shirts_counted',talk(`ada: That's a deal of shirts for a young couple. And that one's got a hole.
   bonnie: Moths, Mrs. Pruitt.
   ada: In a row?
   bonnie: They're very well brought up.`,{with:'ada'})]],[talk(`ada: You were quick. My last tenant left his out three days, and he was a deacon.
   bonnie: I like a clear line, Mrs. Pruitt.
   ada: What do five men's shirts dry like, for a young couple?
   bonnie: ...He's very hard on his clothes.`,{with:'ada'})]),
  pick('Mrs. Pruitt has lived alone nine years and notices things for pleasure.',[
   ['tea','Ask her up for coffee. Lonely people talk less when they are listened to','',{st_ada_friend:true},{sympathy:3}],
   ['short','Be polite and short, and carry the basket in','',{st_ada_cold:true}]]),
  go('joplin_saloon','Chore two: beer. Go down to the House of Lords and get in line',{checkpoint:true,music:'speakeasy'}),
  talk(`ruby: Legal since midnight, and we were dry by breakfast! Here comes the truck, boys! Thirteen years, you can wait one more minute!
   stan: To President Roosevelt, and whoever drives the truck!
   ruby: Honey, you're the only lady in the line. That makes you first.`,{spawn:[who('ruby','Ruby Lamar','woman_town',I('joplin_saloon',0,-3),'ruby_lamar'),who('stan','Big Stan Kowalski','worker',I('joplin_saloon',3,1),'stan_kowalski'),thing('case1','moonshine',I('joplin_saloon',-2,-2),'Case of legal beer')]}),
  talk(`maddox: Orrin Maddox, ma'am. I'm the chief of police. I've arrested most of this line, one time and another, and tonight I'm buying.
   bonnie: Why, Chief. I've never been bought a drink by the law.
   maddox: Nor has anybody else. Do you dance?`,{with:'maddox',spawn:[who('maddox','Chief Orrin Maddox','deputy',I('joplin_saloon',-3,2),'orrin_maddox',{faction:'civilian'})]}),
  pick('Clyde is by the door with his hat down. He has gone the colour of the foam.',[
   ['dance','"I\'d be honoured, Chief." Put your slippers where your mouth is','dance',{st_danced_maddox:true},{fame:1,opinions:{orrin_maddox:8}}],
   ['stan','"I\'m promised to Big Stan. We\'re going to wrestle."','stan',{st_wrestled_stan:true},{opinions:{stan_kowalski:6}}]]),
  label('dance'),swap('clyde'),
  st('minigame',{game:'sax',opts:{song:'hot_house_two_step',tempo:104},objective:'The band is a man short, and nobody looks at a saxophone player. Play, and watch his hands',say:`ruby: You! With the face! Can you blow that thing? Then blow it!`}),
  swap('bonnie'),
  talk(`maddox: Your husband plays well. Is he always that pale?
   bonnie: He's musical.
   maddox: There's a flat out on Thirty-Fourth where they never open the curtains. My sergeant says bootleggers. I said, it's LEGAL now, Harry, let the poor devils sleep.
   bonnie: ...That was kind of you, Chief.
   maddox: Oh, we'll go and look. In a week or so. When the paperwork's done.`),jump('case'),
  label('stan'),st('minigame',{game:'arm_wrestle',opts:{opponent:'Big Stan',difficulty:3},objective:'Big Stan will carry the case to the car if you beat him. He has never met Bonnie Parker'}),
  label('case'),
  st('collect',{keys:['case1'],objective:'Take the beer'}),
  go('joplin_hideout','Bring it home',{say:`bonnie: Mama, I would like it noted that I stood in a line and paid.`}),
  swap('clyde',{checkpoint:true}),
  use(I('joplin_hideout',-3,2),'Clean the BAR','Chore three: clean the new rifle. Mind the table',{hold:3}),
  cut('',[shot('joplin_hideout',[-8,1.8,14],'joplin_hideout',2.5,'',{lookUp:4,fov:40}),
   shot('@blanche',[.7,1.5,1.5],'@blanche',4,`blanche: Rule ONE!
    clyde: It wasn't on the tablecloth.
    blanche: It went through the ceiling, Clyde! It went through the MOON!`,{near:'joplin_hideout',fov:32})],{flash:'gunburst'}),
  st('wait',{seconds:10,objective:'Lights out. Listen for the street',music:'tension'}),
  jump('friend','st_ada_friend'),
  talk(`ada: Hello? HELLO in there? I've a mind to telephone!`),
  st('hold_up',{key:'patrolman',objective:'A patrolman has come to look. Meet him in the dark by the garage. Do not hurt him',spawn:[ped('patrolman','deputy',F('joplin_hideout',-8,10),{name:'Patrolman Dill',faction:'civilian'})],failIf:[{dead:'patrolman'}]}),
  talk(`clyde: Car backfired, Officer. Eight cylinders. She does that.
   patrolman: It backfired eight times.
   clyde: That's how you know it's all eight.`),jump('calm'),
  label('friend'),talk(`ada: Mrs. Callahan? Was that your husband's motor again?
   bonnie: I'm so sorry, Mrs. Pruitt! He's taking it to a man tomorrow!
   ada: You tell him to take it to a different man.`),
  label('calm'),
  cut('',[shot('@buck',[1.4,1.4,2],'@clyde',6,`buck: You ever think about it? The forty acres. You could have the next forty.
    clyde: They'd come over the hill the first morning.
    buck: Then we'd have had a morning.`,{near:'joplin_hideout',fov:32}),
   shot('@blanche',[-.7,1.4,1.5],'@bonnie',6,`blanche: You could teach me the poems and I could teach you to make biscuits.
    bonnie: Blanche, I believe that's the first fair offer I've had all year.`,{near:'joplin_hideout',fov:32})],{music:'romance'}),
  use(I('joplin_hideout',1,2),'Dance','There is a radio, and beer, and a floor',{hold:2,say:`bonnie: Shoes off. Rule four.`})],
 rewards:{money:0,sympathy:2,fame:0,items:{coca_cola:2},unlock:{weapons:['bar'],flags:{st_home:true}}},medals:[{id:'quiet',text:'Harm nobody',test:'noKills'}]}),

mission(C,'st_15_the_cigar','The Cigar','11 April 1933','st_14_house_rules',{
 blurb:'The rent is due, there is a jeweller on the hill, and Bonnie has found a camera with a roll in it.',
 setup:{hour:11.5,weather:'clear',heat:0,character:'bonnie',teleport:'joplin_hideout',companions:['wd_jones']},
 stages:[
  talk(`clyde: Rent's fifty dollars.
   buck: I'm not here. I'm retired. I'll only say that the jeweller up the hill shuts for lunch and eats it in the back.
   blanche: Buck!
   buck: I said I was retired, honey, I didn't say I was blind.`,{spawn:[BUCK(F('joplin_hideout',2,5)),BLANCHE(F('joplin_hideout',4,5))]}),
  use('@ring_clerk','Try on a ring','Bonnie: go up to Neosho Milling Jewelers as a customer. See where he keeps the keys',{hold:2,spawn:[who('ring_clerk','Septimus Clore','banker',I('joplin_jeweler',0,-2),'septimus_clore',{behavior:'work'}),thing('keys','lockpick',I('joplin_jeweler',4,-4),'Ring of keys')]}),
  talk(`ring_clerk: For the engagement?
   bonnie: He hasn't asked. I'm letting it be known.
   ring_clerk: Then the small diamond. It says hope, without saying hurry.`,{with:'ring_clerk'}),
  pick('Mr. Clore goes to fetch a velvet tray. The keys are on the hook.',[
   ['keys','Take the keys and come back at lunch','lunch',{st_jeweler_keys:true}],
   ['now','Whistle for Clyde. Do it now, politely','front',{st_jeweler_front:true}]]),
  label('lunch'),st('collect',{keys:['keys'],objective:'Take the keys'}),
  go(B('joplin_jeweler',0,5),'He is turning the card in the door to LUNCH. Come round to the back',{checkpoint:true}),
  go(I('joplin_jeweler',-2,-1),'Mr. Clore eats his lunch in the next room with the ball game on. When the crowd cheers, he cheers. Get to the safe',{onFoot:true,radius:4,failIf:[{kills:1}],say:`Radio announcer: ...and it's a long, long fly ball...
   ring_clerk: Go ON! Go on, you beauty!
   clyde: (Turning the dial.) I never cared for baseball till today.`}),
  st('minigame',{game:'safecrack',opts:{difficulty:2},objective:'Open the safe'}),jump('out'),
  label('front'),st('rob',{at:'joplin_jeweler',min:40,timeLimit:90,objective:'Take the rent, no more than frightens him, and be round the corner before he gets his hand to the telephone',onFail:{heat:1.5},failIf:[{kills:1}],checkpoint:true,onDone:{places:{joplin_jeweler:{guarded:true}},opinions:{septimus_clore:-15}}}),
  label('out'),
  go('joplin_quarry','Drive out to the quarry road for a picnic',{inVehicle:true,checkpoint:true,music:'romance'}),
  cut('',[shot('joplin_quarry',[-14,2.4,20],'joplin_quarry',5,`wd_jones: It's got eight pictures in it, Miss Bonnie.
    bonnie: Then nobody blink till nine.`,{to:[6,0,-5]})],{spawn:[parked('photo_ford','ford_v8_b400','joplin_quarry',6),thing('cigar','cigar',F('joplin_quarry',4,8),'Buck\'s cigar'),thing('prop_gun','shotgun',F('joplin_quarry',6,9),'Shotgun, unloaded')],place:[act('wd_jones',F('joplin_quarry',-3,10),'bonnie')]}),
  st('photograph',{key:'clyde',objective:'First: Clyde, being modest with a car',say:`clyde: Get the radiator in. Never mind me, get the radiator.`}),
  st('collect',{keys:['prop_gun'],objective:'Second: borrow the shotgun and hold Clyde up'}),
  st('minigame',{game:'photo',opts:{subject:'holdup',difficulty:1},objective:'"Reach for it, Barrow!" Hold still, both of you'}),
  st('collect',{keys:['cigar'],objective:'Third: borrow Buck\'s cigar'}),
  pick('Foot on the bumper, pistol on the hip. W.D. has the camera.',[
   ['cigar','Scowl like a woman who has had policemen for breakfast','',{st_pose_cigar:true},{fame:4}],
   ['rose','One with the cigar, for Buck. Then one with a wild rose, for Mama','',{st_pose_rose:true},{sympathy:2}],
   ['laugh','Try to scowl. Fail. Try again','',{st_pose_laugh:true},{sympathy:1}]]),
  st('minigame',{game:'photo',opts:{subject:'bonnie',difficulty:1},objective:'Hold it... hold it...'}),
cut('',[shot('@bonnie',[-2,1.3,4],'@bonnie',4,`wd_jones: That's the one! You look like you'd eat a policeman!
    bonnie: Burn it. Mama'd die.`,{near:'joplin_quarry',fov:36}),
   shot('joplin_quarry',[-30,10,38],'joplin_quarry',5,`blanche: That's a pretty whistle. Is it somebody's dinner?
    buck: It's no time for dinner, honey. ...Clyde. What does a quarry blow a whistle FOR?`,{lookUp:6,fov:40})],{music:'tension',spawn:[BUCK(F('joplin_quarry',-6,12)),BLANCHE(F('joplin_quarry',-8,12))]}),
  st('collect',{keys:['the_camera','gun_bag','hamper'],timeLimit:35,checkpoint:true,music:'chase',objective:'They are blasting. You are having a picnic on it. Get the camera, the guns and the lunch, in whatever order you love them',onFail:{flags:{st_picnic_buried:true}},spawn:[{...thing('the_camera','camera_film',F('joplin_quarry',-3,10),'The camera'),quest:true},{...thing('gun_bag','satchel',F('joplin_quarry',12,16),'Bag of guns'),quest:true},{...thing('hamper','sandwich',F('joplin_quarry',-13,17),'Lunch'),quest:true}],say:`bonnie: The CAMERA!
   clyde: The guns!
   buck: The CHICKEN!`}),
  st('enter',{vehicle:'photo_ford',objective:'Under something! In something! Behind something!',timeLimit:25}),
  ...branch([['st_picnic_buried',talk(`wd_jones: I got the camera, Miss Bonnie.
   blanche: There was a potato salad.
   buck: There's still a potato salad. It's just got Missouri on it.`)]]),
  cut('',[shot('joplin_quarry',[10,3,14],'joplin_quarry',4,`buck: Bud. You're white as a preacher's collar.
    clyde: We all are. Look at us.
    bonnie: We look like ghosts. Quick, quick, before it blows off!`,{fov:40}),
   shot('joplin_quarry',[-24,7,30],'joplin_quarry',6,`clyde: Last one. All of us. Set it on the fender and run.
    blanche: I'm not in it. Somebody ought to be able to say she wasn't there.`,{to:[0,4,6]})],{flash:'gunburst',grade:'newsreel',music:'romance'}),
  use(R('joplin_quarry',6,3),'Set the timer','Somebody has to press it, and then somebody has to run',{hold:1}),
  go(F('joplin_quarry',-3,10),'Ten seconds. Get into the picture',{onFoot:true,radius:3,timeLimit:10,onFail:{flags:{st_last_blurred:true}}}),
  ...branch([['st_last_blurred',talk(`wd_jones: You're a smear, Mr. Clyde. There's four of us and a smear.
   clyde: That's the best likeness anybody's had.`)]]),
    talk(`bonnie: What'll we do with them?
   clyde: Send them to Mama. So she's got something of us laughing.
   blanche: I'll take the roll to the drugstore Friday.`)],
 rewards:{money:48,sympathy:1,fame:3,items:{cigar:1,camera_film:1},unlock:{flags:{st_photos_taken:true}}},medals:[{id:'polite',text:'A polite robbery: nobody hurt',test:'noKills'},{id:'unseen',text:'Never raise the alarm',test:'stealth'}],
 epilogue:'Friday was the fourteenth. They did not have a Friday.'}),

mission(C,'st_16_thirteenth_of_april','The Thirteenth of April','13 April 1933','st_15_the_cigar',{
 blurb:'Four in the afternoon. Bonnie is in her slippers writing a poem, Blanche is playing solitaire, and two police cars are turning into the drive.',
 setup:{hour:15.8,weather:'clear',heat:0,character:'clyde',teleport:'joplin_hideout',weapons:{shotgun:20,colt45:28}},
 stages:[
  st('collect',{keys:['pk_guitar','pk_shells','pk_cloth'],objective:'They leave tomorrow. Start loading the car: the guitar, the shells, and Blanche\'s good tablecloth, which rides in front',music:'town',spawn:[{...thing('pk_guitar','guitar',I('joplin_hideout',-3,2),'Guitar, on loan'),quest:true},{...thing('pk_shells','ammo_shell',I('joplin_hideout',3,3),'Shells, in a flour sack'),quest:true},{...thing('pk_cloth','dress_cloth',I('joplin_hideout',-1,-3),'The good tablecloth'),quest:true},parked('getaway','ford_v8_sedan','joplin_hideout',2,{locked:false}),BUCK(I('joplin_hideout',1,2)),BLANCHE(I('joplin_hideout',-2,-2),{behavior:'sit'}),WD(F('joplin_hideout',-3,1))],say:`buck: Tomorrow I'm a farmer.
   clyde: You'll be back in a month. You'll be bored.
   buck: I'm counting on it. I'm going to be so bored, Bud.`}),
  talk(`blanche: Red ten on the black jack. There. It's coming out. It never comes out.
   bonnie: Don't look at it, you'll scare it.`),
  cut('',[shot('joplin_hideout',[-22,2,26],'joplin_hideout',3,'',{to:[4,0,-6],lookUp:3}),
   shot('@dunmore',[.8,1.5,1.7],'@dunmore',4,`dunmore: Bootleggers, like as not. Block the drive with yours, Art, and I'll knock.`,{near:'joplin_hideout',fov:34}),
   shot('@clyde',[-.6,1.5,1.3],'@clyde',3,`clyde: Oh Lord. It's the law.`,{near:'joplin_hideout',fov:26})],
   {music:'tension',spawn:[parked('block','ford_police','joplin_hideout',-3,{locked:false}),ped('dunmore','deputy',F('joplin_hideout',-2,13),{name:'Constable Wiley Dunmore',faction:'police',behavior:'scripted'}),ped('lyle','deputy',F('joplin_hideout',4,15),{name:'Detective Arthur Lyle',faction:'police',behavior:'scripted'})]}),
  cut('',[shot('joplin_hideout',[-6,1.4,10],'joplin_hideout',2.6,`dunmore: Hold that door-`,{fov:40}),
   shot('@blanche',[.6,1.5,1.4],'@blanche',4,`blanche: You promised. You PROMISED!`,{near:'joplin_hideout',fov:28})],{flash:'gunburst',music:'shootout',place:[act('dunmore',F('joplin_hideout',-2,8),null,'die_back'),act('lyle',F('joplin_hideout',5,14),null,'die_back')]}),
  st('defend',{at:F('joplin_hideout',0,1),seconds:45,heat:3,checkpoint:true,objective:'Hold them off the stairs while the others get down. Three officers are behind the cars',waves:[{delay:2,spawn:[law('w_a',R('joplin_hideout',-22,4),{count:2,spread:5})]},{delay:24,spawn:[law('w_b',R('joplin_hideout',28,4),{count:2,spread:5,weapon:'shotgun'})]}],failIf:[{character:'dead'}]}),
  st('deliver',{vehicle:'block',at:R('joplin_hideout',-48),objective:'The police car is blocking the drive. Take her brake off, all hands to the fender, and let the hill have her',timeLimit:50,onFail:{heat:4},say:`buck: Push, Dub! PUSH!
   wd_jones: I'm hit! I been hit, Buck!`}),
  swap('bonnie',{objective:'Bonnie: there is no time for the purse, the poems or the photographs'}),
  pick('One hand free. Three things on the table.',[
   ['poem','The poem','',{st_saved_poem:true}],
   ['film','The roll of film. It is the wrong roll','',{st_saved_wrong_roll:true}],
   ['blanche_bag','Blanche\'s Bible and marriage licence','',{st_saved_blanche_bag:true}]]),
  st('enter',{vehicle:'getaway',objective:'Get in the car',timeLimit:45}),
  cut('',[shot('@blanche',[-5,1.6,-7],'@blanche',4,`blanche: Snowball! SNOWBALL! Here, boy!
    buck: Blanche! Leave the damn dog!`,{near:'joplin_hideout',fov:40,to:[2,0,2]})],{place:[act('blanche',R('joplin_hideout',55),null,'run')]}),
  swap('clyde'),
  st('rescue',{key:'blanche',at:R('joplin_quarry',-30),objective:'Blanche has run straight down the street after her dog. Pull up beside her',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'getaway'}],say:`buck: There she is! Lord, look at her go! Get in, baby!
   blanche: I've still got my cards. Why have I got my cards?`}),
  st('lose',{key:'chaser',distance:180,objective:'Lose the pursuit in the hills, and get out of Missouri',spawn:[parked('chaser','hudson_police','joplin_quarry',-85,{driver:'chaser_man'}),ped('chaser_man','deputy',R('joplin_quarry',-87,4),{behavior:'drive',faction:'police'})]}),
  use('@wd_jones','Find the hole on the other side','Stop by the cave. W.D. is bleeding, it is dark under the rock, and somebody has to hold the lamp steady',{hold:4,timeLimit:80,onFail:{flags:{st_wd_fainted:true}},music:'sorrow',spawn:[prop('lamp','barrel',F('ozark_mine_cave',3,3))],teleport:'ozark_mine_cave',say:`wd_jones: Is it bad?
   bonnie: It went clean through. It was in too much of a hurry to stay.
   wd_jones: That's good, ain't it?
   bonnie: That's the best kind, Dub.`}),
  talk(`buck: I went out there to stop it. I went out there and I had a shotgun in my hand. How'd I have a shotgun?
   clyde: Two of them are dead, Buck.
   buck: Three weeks. I was a free man three weeks.
   blanche: The licence. The pardon. Our names, Buck. It's all on the dresser with our NAMES on.`),
  ...branch([['st_plate_noted',talk(`bonnie: One of them said our number. Through the door. He said it like he was reading it.
   clyde: It was in the paper. Buck being a farmer, and our back bumper behind him.
   buck: Blanche cut it out. She had it in the Bible. ...Then it was my picture that did it.`)],['st_danced_maddox',talk(`bonnie: A week or so, the chief said. When the paperwork's done. I thought he was making conversation.
   clyde: He told you that? When?
   bonnie: ...I was going to say. You played so nicely, and then we had the beer.`)]]),
  jump('bible','st_saved_blanche_bag'),jump('fin'),
  label('bible'),talk(`bonnie: Not all of it. Here. It's got a bullet through Leviticus.
   blanche: ...Well. Nobody reads Leviticus.`),
  label('fin'),
  cut('',[shot('ozark_mine_cave',[-10,2,16],'ozark_mine_cave',6,`bonnie: The camera. I left the camera on the windowsill.
    clyde: It's only pictures.`,{to:[0,2,5],fov:36})])],
 rewards:{money:0,sympathy:-8,fame:30,items:{bandage:1},unlock:{flags:{st_joplin:true}}},medals:[{id:'fast',text:'Out of Joplin in under ten minutes',test:'time<600'},{id:'whole',text:'Bring the Ford through',test:'vehicleHealth>70'}],
 news:{headline:'TWO OFFICERS DIE IN JOPLIN GARAGE',body:'Constable Wiley Dunmore, a farmer who took the badge to pay his taxes, and Detective Arthur Lyle were killed within a minute of knocking. In the flat above, police found a half-cooked supper, a guitar, and a camera.'}}),

mission(C,'st_17_developed','Developed','17 April 1933','st_16_thirteenth_of_april',{
 blurb:'The papers have the photographs. All of them. They are in glass frames in the lobby of the Palace, and Bonnie wants a word with whoever wrote the caption.',
 setup:{hour:20,weather:'rain',heat:0,character:'bonnie',solo:true,disarm:true,teleport:'dallas_station'},
 stages:[
  cut('17 April 1933',[
   shot('dallas_station',[-12,2,18],'dallas_station',4,`Newsboy: Cigar-smoking gun moll! See her picture! Bonnie and Clyde!`,{to:[4,0,-4]}),
   shot('@bonnie',[.5,1.4,1.3],'@bonnie',5,`bonnie: Four years of piano. Spelling champion of Cement City. And that's what they'll put on the stone.`,{near:'dallas_station',fov:28,to:[0,0,-.2]})],{music:'blues',spawn:[thing('paper','road_map',F('dallas_station',5,8),'Evening paper'),ped('newsboy','man_town',F('dallas_station',3,8),{name:'News-seller',behavior:'work',essential:true})]}),
  st('collect',{keys:['paper'],objective:'Take a paper'}),
  go('dallas_theatre','Walk to the Palace. They say it is on the newsreel too',{say:`bonnie: Collar up. Chin down. Nobody looks at a girl alone in the rain. They're embarrassed to.`}),
  cut('Palace Movie House',[
   shot('dallas_theatre',[5,3,11],'dallas_theatre',5,`Newsreel: From Joplin, Missouri! These snapshots show the love birds of crime at play! That's Clyde Barrow, killer! And his cigar-chewing consort!`,{lookUp:5}),
   shot('@bonnie',[.8,1.3,1.5],'@bonnie',4,`woman_row: Why, she's nothing but a little bit of a thing.
    man_row: So's a rattlesnake.`,{near:'dallas_theatre',fov:28})],{grade:'newsreel',music:'newsreel',spawn:[ped('woman_row','woman_town',I('dallas_theatre',3,2),{name:'Woman in the next row',behavior:'sit',essential:true}),ped('man_row','man_town',I('dallas_theatre',4,2),{name:'Her husband',behavior:'sit',essential:true})]}),
  st('collect',{keys:['lf1','lf2','lf3','lf4','lf5'],timeLimit:55,checkpoint:true,grade:'color',disarm:true,music:'tension',objective:'The management has hung her in the lobby, five times, in five frames, with a cigar. The usher is selling peppermints up the aisle. Take yourself down before the lights come up',onFail:{flags:{st_seen_palace:true}},spawn:[ped('usher','worker',I('dallas_theatre',-3,5),{name:'Usher',behavior:'wander',essential:true}),...[[-4,6,'By the ticket window: "KILLER\'S MOLL"'],[4,6,'By the stairs: "SHE SMOKES, HE KILLS"'],[-5,3,'By the peppermints: "LOVE BIRDS OF CRIME"'],[5,3,'By the ladies\' room: "WOULD YOU KNOW HER?"'],[0,8,'Outside, under the lamps: "HERE ALL WEEK"']].map(([r,o,l],i)=>({...thing('lf'+(i+1),'wanted_poster',i===4?F('dallas_theatre',2,2):I('dallas_theatre',r,o),l),quest:true}))]}),
  ...branch([['st_seen_palace',[talk(`woman_row: Harold. HAROLD. It's her. She was next to my HANDBAG.
   man_row: Don't point, Mildred!
   woman_row: ...She said excuse me.
   usher: Miss? Miss! Those are the property of the Palace!
   bonnie: They're the property of my FACE!`),go(R('dallas_theatre',-60),'The whole back row is standing on its seats. Out, under the awnings, and do not drop the frames',{onFoot:true,timeLimit:45,music:'chase',onFail:{heat:1}})]]],[talk(`usher: Peppermints, miss? ...Say. Where'd the gun moll go?
   bonnie: I expect she wasn't comfortable.`)]),
  go(B('dallas_paper',0,4),'Find the back stairs of the Dallas Dispatch'),
  st('minigame',{game:'lockpick',opts:{difficulty:2},objective:'Pick the lock on the pressroom door'}),
  st('collect',{keys:['nr_mop','nr_bin1','nr_bin2'],objective:'There is a mop by the door, and a night editor with his feet up. Nobody in the world looks at the woman who empties the wastebaskets. Work your way down to the desk marked REEVES',spawn:[ped('night_editor','banker',I('dallas_paper',-3,1),{name:'Night editor',behavior:'wander',essential:true}),who('opal','Opal Reeves','woman_town',I('dallas_paper',4,-4),'opal_reeves'),thing('negs','camera_film',I('dallas_paper',4,-5),'Envelope of negatives'),{...thing('nr_mop','laundry_bag',I('dallas_paper',-4,4),'Mop and apron'),quest:true},{...thing('nr_bin1','newspaper',I('dallas_paper',-1,0),'Wastebasket. Eleven tries at one headline'),quest:true},{...thing('nr_bin2','newspaper',I('dallas_paper',3,-3),'Wastebasket, by the desk marked REEVES'),quest:true}],say:`night_editor: Mind the wire basket. That's tomorrow.
   bonnie: Yes sir. Does it get any better?`}),
  cut('',[shot('@opal',[1,1.4,1.7],'@opal',4,`opal: If you're the cleaning lady you're early. If you're who I think you are, there's a chair.`,{near:'dallas_paper',fov:32}),
   shot('@bonnie',[-.7,1.4,1.4],'@bonnie',5,`bonnie: I don't smoke cigars.
    opal: No?
    bonnie: It was Buck's. It was a joke. You've made me a joke to my own mother.
    opal: Honey, I've made you the most famous woman in Texas. I didn't say it was a kindness.`,{near:'dallas_paper',fov:30})],{music:'tension'}),
  ...branch([['st_pose_rose',talk(`opal: There was another one on the roll. You had a rose in your teeth. I put it up for page one.
   opal: The editor said roses don't sell.`)],['st_pose_laugh',talk(`opal: There's one where you're laughing so hard the cigar's falling out. I showed that to the editor.
   opal: He said it frightened him more than the other one.`)]],[talk(`opal: You did that scowl awfully well.
   bonnie: I was Juliet at Cement City High. I can do anybody.`)]),
  talk(`opal: Every paper in the country has prints. Prints go brown. The negatives are in that envelope. They're the only thing in the world that'd know you across a shop counter in ten years' time.
   bonnie: Who says I'll be in a shop in ten years' time?
   opal: Nobody. ...What do you want to be, honey? Known, or let alone? You'll only get the one.`),
  pick('Opal turns her typewriter to face you. It is an invitation, and it is also a trap.',[
   ['poem','Give her the poem. Let them print that','poem',{st_opal_poem:true},{sympathy:6}],
   ['interview','Make her write it down: name, age, what it is like','talk',{st_opal_interview:true},{sympathy:3,fame:6}],
   ['negatives','Take the negatives and burn them','burn',{st_burned_negatives:true},{fame:-2}]]),
  label('poem'),st('minigame',{game:'poem',opts:{theme:'outlaws',lines:6},objective:'Type a clean copy'}),
  talk(`opal: You know what this is? It's a suicide note with a rhyme scheme.
   bonnie: It scans, though.
   opal: ...It scans.`),jump('away'),
  label('talk'),talk(`opal: Do you get frightened?
   bonnie: Only of the quiet.
   opal: Would you do it over?
   bonnie: Put down that I laughed.
   opal: You didn't laugh.
   bonnie: No. But put it down.`),jump('away'),
  label('burn'),st('collect',{keys:['negs'],objective:'Take the envelope'}),
  use(B('dallas_paper',5,5),'Light the match','Burn them in the alley',{hold:3,say:`opal: Every paper in the country already has prints, you know.
   bonnie: I know it. I only wanted to burn something.`}),
  label('away'),
  talk(`opal: The night editor's dialling. He's got the front door and the back stairs. You've got as long as it takes him to spell Parker.
   bonnie: Which other way is there?
   opal: How are you at lifting?`),
  st('collect',{keys:['bd1','bd2','bd3','bd4'],timeLimit:60,checkpoint:true,heat:0,music:'chase',objective:'The late edition goes out by the loading dock, and they are a boy short. Cap on, chin down. Throw four bundles of your own face up into the truck before the night editor finds the light',onFail:{flags:{st_dock_seen:true}},spawn:[parked('news_truck','truck_mail','dallas_paper',14,{locked:false}),ped('dock_boss','worker',R('dallas_paper',11,5),{name:'Dock foreman',behavior:'work',essential:true}),...[0,1,2,3].map(i=>({...thing('bd'+(i+1),'newspaper',B('dallas_paper',i*3-5,3),'Bundle of the late edition, still warm'),quest:true}))],say:`dock_boss: You're new. You're SMALL. Get your back under it!
   bonnie: I've carried plates.
   dock_boss: What's in it tonight, anyhow?
   bonnie: Some girl.`}),
  ...branch([['st_dock_seen',talk(`Night editor: STOP THAT GIRL! She's- that's- P, A, R-
   dock_boss: That's no girl, that's my new boy. He's quick. ...Hey. HEY, that's my TRUCK!`)]],[talk(`dock_boss: Good lad. You ride on the tail and kick them off at the corners. One at the gym, one at the station.
   bonnie: Yes sir.`)]),
  st('enter',{vehicle:'news_truck',objective:'Out of downtown in the paper truck, sitting on eleven thousand copies of yourself',onDone:{}}),
  go('dallas_boxing','Deliver the papers. Clyde is waiting behind the boxing gym',{inVehicle:true,checkpoint:true,failIf:[{vehicleDestroyed:'news_truck'}],say:`Newsboy: Which one's the headline?
   bonnie: The one that isn't true.`}),
  cut('',[shot('@clyde',[1.1,1.5,1.8],'@clyde',6,`clyde: Did you get them to take it back?
    bonnie: They don't take things back. I delivered them for them.
    clyde: ...It is a good picture, though.
    bonnie: Clyde Barrow.
    clyde: Dub's right. You look hungry.`,{near:'dallas_boxing',fov:32})],{music:'romance',place:[act('clyde',F('dallas_boxing',4,6),'bonnie')]})],
 rewards:{money:0,sympathy:2,fame:15,items:{},unlock:{flags:{st_famous:true}}},medals:[{id:'phantom',text:'Never seen by anyone who mattered',test:'stealth'},{id:'gentle',text:'Harm nobody',test:'noKills'}],
 news:{headline:'"I DO NOT SMOKE CIGARS"',body:'A small woman in a wet coat called at this newspaper on Monday night to correct an error. She left before it could be established how she had got in.'}}),

mission(C,'st_18_undertaker','Mr. Purvis, Undertaker','27 April 1933','st_17_developed',{
 giver:giver('Remy Thibodeaux','man_town','shreveport_docks','remy_thibodeaux'),
 blurb:'Steal a car in Louisiana and its owner may simply give chase. With his fiancee. In her car.',
 setup:{hour:12.5,weather:'clear',heat:0,character:'clyde',teleport:'gibsland_store',companions:['wd_jones','buck','blanche']},
 stages:[
  talk(`remy: Black Chevrolet, corner by the feed store. The man leaves the key because everybody knows him.
   clyde: That's a poor reason.
   remy: Cher, in Gibsland it's the only one there is.
   buck: Dub, go get it. We'll be right behind you.
   blanche: He's still got a hole in him, Buck.
   wd_jones: It's only a little one.`,{spawn:[who('remy','Remy Thibodeaux','man_town',F('gibsland_store',-6,8),'remy_thibodeaux'),parked('gang_ford','ford_v8_sedan','gibsland_store',-14),parked('chevy','chevrolet_confederate','gibsland_store',16),parked('sophies','ford_model_a','gibsland_cafe',8)]}),
  st('chase',{key:'chevy',distance:260,path:way('gibsland_store','shreveport_docks',[.2,.4,.6,.8,.97]),objective:'W.D. has taken off like a scalded cat, the wrong way. Follow him',inVehicle:true,music:'chase',say:`buck: That's west! Dub! That's WEST!
   clyde: He can't hear you.
   buck: I know it, but I feel better.`}),
  talk(`bonnie: Clyde, there's a Model A behind us with its horn going.
   clyde: That's no policeman.
   bonnie: It's a man in shirtsleeves and a lady in a hat. She's LEANING OUT.`),
  st('lose',{key:'purvis_car',distance:140,objective:'Shake off the car\'s owner. He is persistent',spawn:[carOn('purvis_car','ford_model_a','gibsland_store','shreveport_docks',.3,{driver:'purvis'}),ped('purvis','banker',on('gibsland_store','shreveport_docks',.28),{name:'Dell Purvis',behavior:'drive',faction:'civilian',essential:true}),ped('sophie','woman_town',on('gibsland_store','shreveport_docks',.29),{name:'Sophie Lane',essential:true})],failIf:[{dead:'purvis'},{dead:'sophie'}]}),
  st('hold_up',{key:'purvis',objective:'He has broken down in the road and he is still shaking his fist. Go back for them',checkpoint:true,failIf:[{dead:'purvis'},{dead:'sophie'}]}),
  st('escort',{key:'purvis',at:on('shreveport_docks','kilgore_field',.5),inVehicle:true,objective:'Seven people in a Ford. Drive',weather:'cloudy',failIf:[{vehicleDestroyed:'gang_ford'}],say:`sophie: You've got your elbow in my ribs, whoever you are.
   bonnie: I'm Bonnie Parker.
   sophie: Oh! ...You're littler than your picture.`}),
  talk(`bonnie: What do you do, Mr. Purvis? When you're not chasing people?
   purvis: I'm- well. I'm an undertaker.
   buck: HA! I'd be polite to that fella, Bud. He gets the last word on everybody.
   bonnie: Oh, that's grand. Then when the law gets us you can fix us up. Would you? I'd want my hair done.
   purvis: ...I'd do my very best, Miss Parker. And if a family asks me to keep the lid down, I keep it down. You'd be surprised. Nobody ever asks an undertaker twice.
   clyde: Do me a favour and don't rush.`),
  st('minigame',{game:'dice',opts:{stake:0,opponent:'Sophie Lane'},objective:'Sophie has dice in her purse. The undertaker is shocked'}),
  go(R('kilgore_field',-60),'A constable has stepped into the road with a lantern. Slow down. Everybody smile',{inVehicle:true,checkpoint:true,music:'tension',spawn:[ped('constable','deputy',R('kilgore_field',-56,3),{name:'Constable',faction:'civilian',behavior:'guard'})]}),
  pick('"That\'s a deal of people for one Ford," he says, and lifts the lantern. Clyde has a pistol under his hat.',[
   ['funeral','"It\'s a funeral party, Officer. Ask the undertaker."','funeral',{st_purvis_covered:true}],
   ['wedding','"They\'re getting married, and we\'re late. Kiss her, Dell!"','wedding',{st_sophie_kissed:true}],
   ['gun','Lift the hat','gun',{st_constable_robbed:true},{sympathy:-2}]]),
  label('funeral'),talk(`purvis: Dell Purvis. Purvis and Son, of Gibsland. We're... we're taking Aunt Clara home.
   constable: Where's Aunt Clara?
   purvis: She's gone ahead.
   constable: I'm sorry for your loss. You buried my mother-in-law, Mr. Purvis. You did her beautifully. We didn't know her.
   buck: She was so YOUNG!`),jump('waved'),
  label('wedding'),talk(`sophie: Dell. The man's waiting.
   purvis: Sophie, not in front of- mmf.
   constable: ...All right. All right! That's plenty! Go on, before you need the preacher for something else.
   sophie: I've asked him to do that since Easter.`),jump('waved'),
  label('gun'),st('hold_up',{key:'constable',objective:'Take his pistol and his lantern. Do not frighten the lady',failIf:[{dead:'constable'}]}),
  talk(`sophie: You needn't have done that. Dell was going to say something clever.
   purvis: I was. I very nearly had it.`),
  label('waved'),
  pick('Clyde has been quiet for ten miles. The undertaker has begun, without meaning to, to look at everybody\'s collar.',[
   ['money','Let them out by a farmhouse with five dollars for the fare','kind',{st_undertaker_paid:true},{money:-5,sympathy:5}],
   ['walk','Let them out on a bridge in the rain','cold',{st_undertaker_walked:true},{sympathy:-2}]]),
  label('kind'),st('deliver',{ped:'purvis',at:R('kilgore_field',-20,3),objective:'Set them down where there is a lit window'}),
  talk(`sophie: I'll have a story to tell our children.
   purvis: We're not married yet, Sophie.
   sophie: Well, hurry UP, Dell. You've seen how it goes.`),jump('w'),
  label('cold'),st('deliver',{ped:'purvis',at:R('kilgore_field',-50,3),objective:'Set them down',weather:'rain'}),
  talk(`purvis: You're just leaving us here?
   clyde: You wanted your car. It's nine miles that way.`),
  label('w'),
  st('rescue',{key:'wd_lost',at:R('kilgore_saloon',0,3),objective:'W.D. is still out there somewhere. Look for the Chevrolet by the dance hall',checkpoint:true,spawn:[ped('wd_lost','wd_jones',on('shreveport_docks','kilgore_field',.75),{name:'W.D. Jones',faction:'gang',essential:true})],say:`wd_lost: I thought you were behind me!
   clyde: We were behind you. We were behind you shouting.`}),
  cut('',[shot('kilgore_saloon',[-14,3,20],'kilgore_saloon',5,'',{to:[5,0,-4],lookUp:3}),
   shot('@bonnie',[.8,1.4,1.5],'@bonnie',6,`bonnie: He had such clean hands. Did you see? He looked at each of us when he got out. Just a second. Like a tailor.`,{near:'kilgore_saloon',fov:28,to:[0,0,-.2]})],{music:'blues'})],
 rewards:{money:12,sympathy:3,fame:8,items:{},unlock:{flags:{st_undertaker:true}}},medals:[{id:'manners',text:'Harm nobody',test:'noKills'},{id:'tourer',text:'Keep the car in one piece',test:'vehicleHealth>70'}],
 news:{headline:'GIBSLAND COUPLE TAKEN FOR A RIDE',body:'Mr. Dell Purvis, who prepares the dead of Bienville Parish, and Miss Sophie Lane report that the Barrow gang were "mostly civil". Miss Lane is up eighty cents.'}}),
];
