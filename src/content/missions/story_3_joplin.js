// Chapter 3, Brothers. March to May 1933.
import {branch,F,I,B,R,RH,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,car,parked,thing,prop,law,mission,giver} from './_story_kit.js';
const C='3. Brothers';
const BUCK=(at,x)=>ped('buck','buck',at,{name:'Buck Barrow',faction:'gang',behavior:'follow',essential:true,...x}),BLANCHE=(at,x)=>ped('blanche','blanche',at,{name:'Blanche Barrow',faction:'gang',behavior:'follow',essential:true,...x}),WD=(at,x)=>ped('wd_jones','wd_jones',at,{name:'W.D. Jones',faction:'gang',behavior:'follow',essential:true,...x});
export default [
mission(C,'st_13_full_pardon','A Full Pardon','22 March 1933','st_12_red_lamp',{
 giver:giver('Cumie Barrow','woman_town','barrow_station','cumie_barrow'),
 blurb:'Clyde\'s older brother Buck has been pardoned and let out of prison. He has promised his wife Blanche that he will never steal again. Clyde wants to see him.',
 setup:{hour:10,weather:'clear',heat:0,character:'clyde',teleport:'barrow_station'},
 stages:[
  talk(`cumie: Buck is out of prison, Clyde. The Governor has pardoned him. He wants to buy a farm and live an honest life with Blanche.
   clyde: I'm glad, Mama. I haven't seen him for years. I'd like to visit him.
   cumie: Then visit him. But please don't ask him to come with you. If he's caught with you, he goes straight back to prison.`,{spawn:[who('cumie','Cumie Barrow','woman_town',F('barrow_station',2,2),'cumie_barrow')]}),
  cut('22 March 1933',[
   shot('cattle_ranch',[-22,3,28],'cattle_ranch',5,`buck: Clyde! There's my little brother! Everybody in prison was talking about you!
    clyde: It's good to see you, Buck. You've put on weight.
    buck: That's from sitting in a cell for so long.`,{to:[9,0,-8]}),
   shot('@blanche',[.8,1.5,1.7],'@blanche',5,`blanche: How do you do. I'm Blanche, Buck's wife. I've read about both of you in the newspapers.
    bonnie: I'm Bonnie. I hope that we can be friends. I like your boots.
    blanche: Thank you. They're riding boots. I used to have a horse.`,{near:'cattle_ranch',fov:32})],
   {music:'town',teleport:'cattle_ranch',spawn:[BUCK(F('cattle_ranch',2,12)),BLANCHE(F('cattle_ranch',5,12)),WD(F('cattle_ranch',-6,12)),ped('ranch_hand','worker',F('cattle_ranch',9,14),{name:'Ranch hand',behavior:'work'}),parked('buck_car','ford_model_a','cattle_ranch',-12),parked('clyde_ford','ford_v8_b400','cattle_ranch',12)]}),
  talk(`buck: Is that your Ford, Clyde? My Marmon is faster than that.
   clyde: No car in Texas is faster than this one.
   blanche: Buck, we came here to talk to your brother, not to race him.
   buck: Just one race, honey! I haven't driven for more than a year!`),
  st('race',{checkpoints:way('cattle_ranch','ghost_town',[.2,.4,.6,.8,.97]),laps:1,rivals:['ford_v8_sedan'],timeLimit:260,objective:'Race Buck to the ghost town. The loser cooks supper',inVehicle:true,checkpoint:true,music:'chase',onFail:{flags:{st_buck_won:true}},say:`bonnie: Your brother is a terrible driver, Clyde!
   clyde: I know! He taught me how to drive!`}),
  ...branch([['st_buck_won',talk(`buck: I won, Clyde! You're cooking supper!
   clyde: You drove straight through a cotton field!
   buck: You didn't say that I had to stay on the road!`)]],[talk(`buck: All right, you won. That Ford is faster than I thought.
   clyde: Then you're cooking supper.
   buck: I can only cook beans.`)]),
  cut('',[shot('ghost_town',[-20,5,26],'ghost_town',5,`buck: Nobody has lived in this town for years. We can talk here. What did you want to ask me, Clyde?
    clyde: I've missed you, Buck. Will you and Blanche come and stay with us for a while?
    buck: Only for two weeks. We'll drink beer and play cards, and then I'll buy my forty acres and start my farm.
    buck: I won't rob anybody with you, Clyde.`,{to:[8,0,-6],lookUp:3})]),

  swap('bonnie',{objective:'Bonnie: look for Blanche'}),
  use('@blanche','Sit down beside Blanche','Blanche is sitting alone on the steps of the church',{hold:1}),
  talk(`blanche: Buck once escaped from prison, and I asked him to go back and finish his sentence, so that we could live without hiding.
    blanche: He did it for me. He knocked at the prison gate, at Christmas.
   bonnie: He must love you very much.
   blanche: He does. But he loves his brother too, and I'm afraid that he'll do whatever Clyde asks.
   blanche: So please tell me, Bonnie. If we stay with you, will there be shooting?`),
  talk(`blanche: Buck says no, but he only wants to calm me. If you told me the truth, I'd be grateful to you as long as I live.`),
  pick('Blanche is waiting for an answer. What does Bonnie tell her?',[
   ['promise','Lie: "No, I promise. We\'ll only play cards and rest."','',{st_blanche_promised:true}],
   ['truth','Tell the truth: "Yes, the police will find us sooner or later. Go home, Blanche."','',{st_blanche_told:true}]]),
  jump('told','st_blanche_told'),
  talk(`blanche: That's good to hear. Then I'll come, and I'll bring my best tablecloth.`),jump('go'),
  label('told'),talk(`blanche: Thank you for telling me the truth, Bonnie. Nobody else has.
   blanche: But Buck wants to go with his brother, and I won't leave Buck. So I'm coming too.`),
  label('go'),
  cut('',[shot('ghost_town',[-26,6,30],'@tuttle',5,`wd_jones: Clyde! A man in a Model T is coming! He has something big with three legs on the back seat!
    tuttle: Buck Barrow? I'm Lemuel Tuttle, from the Cimarron Sentinel.
    tuttle: The Governor wants a photograph in the newspaper of a prisoner whom she has pardoned.`,{lookUp:2,fov:36}),
   shot('@buck',[.8,1.5,1.6],'@buck',5,`buck: That's me. Where do you want me to stand?
    blanche: Buck, if he photographs you together with Clyde, everybody will know that you're with your brother, and they'll put you back in prison!`,{near:'ghost_town',fov:30})],{music:'town',spawn:[ped('tuttle','man_town',F('ghost_town',3,22),{name:'Lemuel Tuttle, of the Sentinel',behavior:'work',essential:true}),parked('tuttle_car','ford_model_t','ghost_town',-34,{locked:true}),prop('tripod','crate',F('ghost_town',3,20)),thing('c1','canned_beans',F('ghost_town',-8,5),'Jar of peaches'),thing('c2','canned_beans',F('ghost_town',9,9),'Tin of crackers'),thing('c3','coca_cola',F('ghost_town',2,-6),'Bottle of sarsaparilla'),{...thing('c4','bar',F('ghost_town',-3,8),'Rifle, leaning against the church'),quest:true}],place:[act('buck',F('ghost_town',0,6),'tuttle'),act('blanche',F('ghost_town',1.5,6),'tuttle')]}),
  swap('clyde',{checkpoint:true}),
  pick('Mr. Tuttle must not photograph anything that shows that Clyde and Bonnie are here. While his head is under the camera cloth, he only sees what is in front of the camera.',[
   ['trust','While he is under the cloth, carry everything suspicious out of the picture. Stand still when he looks up','hide',{st_pardon_shown:true}],
   ['draw','Stand behind the camera and help him, so that you are not in the picture','flash',{st_held_flash:true}]]),
  label('hide'),st('collect',{keys:['c1','c2','c3','c4'],objective:'Take the four things out of the picture while Mr. Tuttle is under the cloth',timeLimit:50,music:'tension',onFail:{flags:{st_plate_noted:true,st_plates_counted:true}},say:`tuttle: Are you ready? One, two... Wait. Wasn't there a rifle against that wall?
   buck: I don't see any rifle, Mr. Tuttle.
   tuttle: Then I must have imagined it. It's very hot today.
   blanche: Please hurry, Mr. Tuttle. My husband doesn't like to be photographed.`}),
  ...branch([['st_plates_counted',talk(`tuttle: I've got it! It's a very good picture. Who does the Ford belong to?
   buck: What Ford?
   tuttle: The one behind you. You can see half of it in the picture. You can even read the number plate.
   blanche: It was standing there when we came, Mr. Tuttle. We don't know whose it is.`)]],[talk(`tuttle: I've got it! Just the two of you, and the empty town behind you. It's a very good picture.
   buck: Can you send me one? The only photographs I have of myself were taken in prison.`)]),jump('farewell'),
  label('flash'),talk(`clyde: Shall I hold that lamp for you, Mr. Tuttle?
   tuttle: Yes, please, young man! Hold it as high as you can!
   clyde: Is this high enough, sir?`,{with:'tuttle'}),
  use('@clyde_ford','Take off the brake of the Ford','Your Ford is in the picture, and its number plate can be read. While Mr. Tuttle counts to ten under the cloth, roll it behind the wall, and be back with the lamp before he finishes',{hold:4,timeLimit:26,music:'tension',onFail:{flags:{st_plate_noted:true}},say:`tuttle: Eight, nine... Did something move behind that wall?
   clyde: I didn't see anything, sir. Maybe it was the wind.
   tuttle: Yes, it's very windy here.`}),
  ...branch([['st_plate_noted',talk(`tuttle: And ten! Oh dear. You moved the lamp, young man. Your arm is in the picture, and there's a car as well.
   bonnie: Can you take another one?
   tuttle: No, miss. That was my last plate. We'll have to print this one.`)]],[talk(`tuttle: And ten! That's a very good picture. You held the lamp very still, young man. What do you do for a living?
   clyde: I repair cars, sir.`)]),
  label('farewell'),
  talk(`tuttle: It will be in the newspaper in about two weeks. What shall I write about you, Mr. Barrow? What will you do now?
   buck: I'm going to be a farmer.
   tuttle: Very good. And are these people your neighbours?
   bonnie: No, we've only stopped here to rest.
   blanche: Please write that he went back to prison by his own choice and finished his sentence. Nobody ever writes that.`),
  label('north'),
  go('commerce_mine','Drive to Joplin, Missouri, with Buck and Blanche',{inVehicle:true,checkpoint:true,say:`buck: Joplin, here we come! They'll allow beer again on the seventh of April, and we'll be there for it!
   blanche: Two weeks, Buck. You promised me. Then we go home.`}),
  talk(`bonnie: Good afternoon, Officer! We've just moved here, and we're lost. Where is Thirty-Fourth Street, please?
   patrol: It's the second street on the left, after the church. Welcome to Joplin, ma'am.
   blanche: Thank you, Officer. We've heard that it's a quiet town.
   patrol: It is, ma'am. What do you have in that long case?
   buck: A trombone, Officer.
   clyde: Bonnie, why did you ask a policeman the way to our hiding place?
   bonnie: Because he was already looking at our cars. Now he thinks that we're an ordinary family.`,{with:'patrol',objective:'A policeman is looking at your two cars from Texas. Stop next to him and ask him the way, so that he does not become suspicious',spawn:[ped('patrol','deputy',R('joplin_station',0,4),{name:'Patrolman',behavior:'guard',faction:'civilian'})]}),
  cut('',[shot('joplin_hideout',[-15,4,22],'joplin_hideout',6,`blanche: It has a real kitchen, Buck, and curtains! It's a real home!
    clyde: There's a garage for both cars, and from upstairs we can see everybody who comes up the street.
    bonnie: I like it too, Clyde. We'll have two weeks without running.`,{to:[6,0,-6],lookUp:4})],{music:'romance'})],
 rewards:{money:5,sympathy:1,fame:0,items:{},unlock:{safehouses:['joplin_hideout'],flags:{gang_buck:true,gang_blanche:true}}},medals:[{id:'first',text:'Win the race against Buck, and finish in fifteen minutes',test:'time<900'},{id:'polish',text:'Do not damage the Ford',test:'vehicleHealth>70'}]}),

mission(C,'st_14_house_rules','House Rules','7 April 1933','st_13_full_pardon',{
 giver:giver('Blanche Barrow','blanche','joplin_hideout'),
 blurb:'The five of you have rented an apartment in Joplin, where nobody knows you. Today beer is legal again after thirteen years. Blanche has made rules for the house.',
 setup:{hour:17.5,weather:'clear',heat:0,character:'bonnie',teleport:'joplin_hideout'},
 stages:[
  cut('7 April 1933',[
   shot('joplin_hideout',[4,1.7,9],'joplin_hideout',4,`blanche: I've written down three rules. First, no guns on my tablecloth. Second, whoever cooks doesn't have to wash the dishes.
    blanche: Third, we close the curtains at night, and nobody tells the neighbours his real name.`,{lookUp:4,to:[-1,0,-1]}),
   shot('@buck',[.8,1.5,1.7],'@buck',4,`buck: Can I put my feet on the table, honey?
    blanche: No, Buck. And you can start by helping me with supper.`,{near:'joplin_hideout',fov:34})],
   {music:'town',spawn:[BUCK(I('joplin_hideout',2,1),{behavior:'sit'}),BLANCHE(I('joplin_hideout',-2,-1),{behavior:'work'}),WD(I('joplin_hideout',0,3),{behavior:'idle'}),who('ada','Ada Pruitt','woman_town',F('joplin_hideout',12,9),'ada_pruitt')]}),
  st('collect',{keys:['w1','w2','w3'],timeLimit:40,onFail:{flags:{st_shirts_counted:true}},objective:'Take the shirts off the washing line before Mrs. Pruitt, the neighbour, comes down the stairs. She must not see how many people live here',spawn:[thing('w1','bandana',B('joplin_hideout',-4,4),'Shirts'),thing('w2','bandana',B('joplin_hideout',0,5),'Shirts'),thing('w3','bandana',B('joplin_hideout',4,4),'A shirt with bullet holes')]}),
  ...branch([['st_shirts_counted',talk(`ada: That's a lot of shirts for one married couple. And what are those holes in this one?
   bonnie: Moths, Mrs. Pruitt.
   ada: All in a straight line?
   bonnie: Yes, isn't that strange? I'll mend it tonight.`,{with:'ada'})]],[talk(`ada: You've taken your washing in already! You're a tidy girl. The last people left it out for days.
   bonnie: Thank you, Mrs. Pruitt. Have a nice evening.
   ada: Why does a young couple need five men's shirts?
   bonnie: My husband works in a garage, Mrs. Pruitt. He needs a clean one every day.`,{with:'ada'})]),
  pick('Mrs. Pruitt is lonely, and she is curious about you.',[
   ['tea','Invite her for coffee, so that she likes you and stops asking questions','',{st_ada_friend:true},{sympathy:3}],
   ['short','Be polite, but go inside quickly','',{st_ada_cold:true}]]),
  go('joplin_saloon','Buy beer. Go to the House of Lords, the bar in the middle of town, and stand in line',{checkpoint:true,music:'speakeasy'}),
  talk(`ruby: Be patient, everybody! We sold every bottle this morning, but the truck is bringing more!
    ruby: You've waited for thirteen years, so you can wait for one more minute!
   stan: Let's drink to President Roosevelt, who gave us our beer back!
   ruby: Come to the front, honey. You're the only lady here, so you get the first case.`,{spawn:[who('ruby','Ruby Lamar','woman_town',I('joplin_saloon',0,-3),'ruby_lamar'),who('stan','Big Stan Kowalski','worker',I('joplin_saloon',3,1),'stan_kowalski'),thing('case1','moonshine',I('joplin_saloon',-2,-2),'Case of beer')]}),
  talk(`maddox: Good evening, ma'am. I'm Orrin Maddox, the chief of police. May I buy you a drink?
   bonnie: That's very kind of you, Chief. I've never had a drink with a policeman.
   maddox: Tonight everybody is allowed to. Would you like to dance?`,{with:'maddox',spawn:[who('maddox','Chief Orrin Maddox','deputy',I('joplin_saloon',-3,2),'orrin_maddox',{faction:'civilian'})]}),
  pick('The chief of police does not know who Bonnie is. Clyde is standing at the door and has heard everything.',[
   ['dance','"Yes, Chief, I\'d love to." Dance with him, and find out what the police know','dance',{st_danced_maddox:true},{fame:1,opinions:{orrin_maddox:8}}],
   ['stan','"I\'m sorry, Chief. I\'ve promised to arm-wrestle with Big Stan."','stan',{st_wrestled_stan:true},{opinions:{stan_kowalski:6}}]]),
  label('dance'),swap('clyde'),
  st('minigame',{game:'sax',opts:{song:'hot_house_two_step',tempo:104},objective:'The band needs a saxophone player. Play with them, and watch the chief of police',say:`ruby: You by the door! Ruby says that you play the saxophone! Come up here, we need you!`}),
  swap('bonnie'),
  talk(`maddox: Your husband plays well, ma'am. But he looks worried.
   bonnie: He's always nervous when he plays for people, Chief.
   maddox: One of my men wants to search a house on Thirty-Fourth Street, because the curtains are always closed.
    maddox: He thinks that they're selling alcohol.
   bonnie: And will you search it, Chief?
   maddox: In a week or so, when I have the papers from the judge. There's no hurry.`),jump('case'),
  label('stan'),st('minigame',{game:'arm_wrestle',opts:{opponent:'Big Stan',difficulty:3},objective:'Big Stan will carry the case to your car if you beat him at arm-wrestling'}),
  label('case'),
  st('collect',{keys:['case1'],objective:'Take the case of beer'}),
  go('joplin_hideout','Bring the beer home',{say:`bonnie: I stood in line, and I paid for it, Blanche. This time nobody stole anything.`}),
  swap('clyde',{checkpoint:true}),
  use(I('joplin_hideout',-3,2),'Clean the rifle','Clean Clyde\'s new rifle at the table',{hold:3}),
  cut('',[shot('joplin_hideout',[-8,1.8,14],'joplin_hideout',2.5,'',{lookUp:4,fov:40}),
   shot('@blanche',[.7,1.5,1.5],'@blanche',4,`blanche: Clyde! What was the first rule?
    clyde: No guns on the tablecloth. I'm sorry, Blanche. I didn't know that it was loaded.
    blanche: You shot eight holes in the ceiling! The whole street must have heard that!`,{near:'joplin_hideout',fov:32})],{flash:'gunburst'}),
  st('wait',{seconds:10,objective:'Turn off the lights and listen for people in the street',music:'tension'}),
  jump('friend','st_ada_friend'),
  talk(`ada: What was that noise? Are you all right in there? Shall I call the police?`),
  st('hold_up',{key:'patrolman',objective:'A policeman is looking for the place where the shots came from. Stop him at the garage, and do not hurt him',spawn:[ped('patrolman','deputy',F('joplin_hideout',-8,10),{name:'Patrolman Dill',faction:'civilian'})],failIf:[{dead:'patrolman'}]}),
  talk(`clyde: That was my car, Officer. The engine makes a loud bang when I start it.
   patrolman: I heard eight bangs, one after the other.
   clyde: It has eight cylinders, Officer. I'll have it repaired tomorrow.`),jump('calm'),
  label('friend'),talk(`ada: Was that your husband's car again? It frightened me to death!
   bonnie: I'm so sorry, Mrs. Pruitt! He's taking it to a garage tomorrow!
   ada: I hope so! Good night!`),
  label('calm'),
  cut('',[shot('@buck',[1.4,1.4,2],'@clyde',6,`buck: I'm buying forty acres for my farm, Clyde. The land next to it is for sale too. You could be my neighbour.
    clyde: I can't, Buck. The police would find me on the first morning.
    buck: I know. But I'd like that so much.`,{near:'joplin_hideout',fov:32}),
   shot('@blanche',[-.7,1.4,1.5],'@bonnie',6,`blanche: You could show me how to write a poem, Bonnie, and I could show you how to bake.
    bonnie: I'd like that, Blanche. I haven't had a friend for a long time.`,{near:'joplin_hideout',fov:32})],{music:'romance'}),
  use(I('joplin_hideout',1,2),'Dance','Dance to the radio',{hold:2,say:`bonnie: Take your shoes off, everybody, or Mrs. Pruitt will hear us dancing.`})],
 rewards:{money:0,sympathy:2,fame:0,items:{coca_cola:2},unlock:{weapons:['bar'],flags:{st_home:true}}},medals:[{id:'quiet',text:'Harm nobody',test:'noKills'}]}),

mission(C,'st_15_the_cigar','The Cigar','11 April 1933','st_14_house_rules',{
 blurb:'The rent for the apartment is due, and there is no money left. There is a jewelry store in the next town.',
 setup:{hour:11.5,weather:'clear',heat:0,character:'bonnie',teleport:'joplin_hideout',companions:['wd_jones']},
 stages:[
  talk(`clyde: We owe fifty dollars for the apartment, and I have six.
   buck: I won't rob anybody, Clyde, I promised Blanche.
    buck: But I noticed that the jeweler in Neosho closes for lunch every day and eats it in the back room.
   blanche: Buck! You're helping him!
   buck: I only told him when the man has lunch, honey.`,{spawn:[BUCK(F('joplin_hideout',2,5)),BLANCHE(F('joplin_hideout',4,5))]}),
  use('@ring_clerk','Try on a ring','Bonnie: go into the jewelry store in Neosho as a customer and find out where the owner keeps his keys',{hold:2,spawn:[who('ring_clerk','Septimus Clore','banker',I('joplin_jeweler',0,-2),'septimus_clore',{behavior:'work'}),thing('keys','lockpick',I('joplin_jeweler',4,-4),'Ring of keys')]}),
  talk(`ring_clerk: Good morning, miss. Are you looking for an engagement ring?
   bonnie: Yes, please. My boyfriend hasn't asked me yet, but I want to know what they cost.
   ring_clerk: Then I'll show you our small diamonds. They're in the safe. One moment, please.`,{with:'ring_clerk'}),
  pick('The jeweler goes to the back to fetch the rings. His keys are hanging on the wall.',[
   ['keys','Take the keys, and come back when he is having lunch','lunch',{st_jeweler_keys:true}],
   ['now','Call Clyde, and rob the store now with a gun','front',{st_jeweler_front:true}]]),
  label('lunch'),st('collect',{keys:['keys'],objective:'Take the keys while he is not looking'}),
  go(B('joplin_jeweler',0,5),'The store is closed for lunch. Go to the back door',{checkpoint:true}),
  go(I('joplin_jeweler',-2,-1),'The jeweler is eating in the next room and listening to baseball on the radio. Go to the safe, and only move when the crowd on the radio is loud',{onFoot:true,radius:4,failIf:[{kills:1}],say:`Radio announcer: He hits the ball, and it's a long one! It's going, it's going...
   ring_clerk: Yes! Run! Run!
   clyde: He's listening to the game. He won't hear us.`}),
  st('minigame',{game:'safecrack',opts:{difficulty:2},objective:'Open the safe'}),jump('out'),
  label('front'),st('rob',{at:'joplin_jeweler',min:40,timeLimit:90,objective:'Take the money for the rent and leave before he can telephone the police. Do not hurt him',onFail:{heat:1.5},failIf:[{kills:1}],checkpoint:true,onDone:{places:{joplin_jeweler:{guarded:true}},opinions:{septimus_clore:-15}}}),
  label('out'),
  go('joplin_quarry','Drive to the quarry for a picnic with the others',{inVehicle:true,checkpoint:true,music:'romance'}),
  cut('',[shot('joplin_quarry',[-14,2.4,20],'joplin_quarry',5,`wd_jones: This camera was in the car, Bonnie. There are eight pictures left in it.
    bonnie: Then let's take some, W.D.! I want pictures of all of us together.`,{to:[6,0,-5]})],{spawn:[parked('photo_ford','ford_v8_b400','joplin_quarry',6),thing('cigar','cigar',F('joplin_quarry',4,8),'Buck\'s cigar'),thing('prop_gun','shotgun',F('joplin_quarry',6,9),'Shotgun, not loaded')],place:[act('wd_jones',F('joplin_quarry',-3,10),'bonnie')]}),
  st('photograph',{key:'clyde',objective:'First picture: Clyde with his car',say:`clyde: Make sure that the whole car is in the picture, W.D.`}),
  st('collect',{keys:['prop_gun'],objective:'Second picture: take the shotgun, and pretend that you are robbing Clyde'}),
  st('minigame',{game:'photo',opts:{subject:'holdup',difficulty:1},objective:'Point the shotgun at Clyde, and hold still for the picture'}),
  st('collect',{keys:['cigar'],objective:'Third picture: borrow Buck\'s cigar'}),
  pick('Bonnie is standing in front of the car with a pistol, and W.D. has the camera. How does she pose?',[
   ['cigar','With the cigar in her mouth, looking dangerous','',{st_pose_cigar:true},{fame:4}],
   ['rose','Once with the cigar for fun, and once with a rose, for her mother','',{st_pose_rose:true},{sympathy:2}],
   ['laugh','Try to look dangerous with the cigar, and start laughing','',{st_pose_laugh:true},{sympathy:1}]]),
  st('minigame',{game:'photo',opts:{subject:'bonnie',difficulty:1},objective:'Hold still for the picture'}),
cut('',[shot('@bonnie',[-2,1.3,4],'@bonnie',4,`wd_jones: That's the best one, Bonnie! You look like a real gangster!
    bonnie: Don't show it to anybody, W.D.! My mother would be horrified!`,{near:'joplin_quarry',fov:36}),
   shot('joplin_quarry',[-30,10,38],'joplin_quarry',5,`blanche: Did you hear that whistle? What does it mean?
    buck: This is a quarry, honey. They blow a whistle before... Everybody run! They're going to blow up the rock!`,{lookUp:6,fov:40})],{music:'tension',spawn:[BUCK(F('joplin_quarry',-6,12)),BLANCHE(F('joplin_quarry',-8,12))]}),
  st('collect',{keys:['the_camera','gun_bag','hamper'],timeLimit:35,checkpoint:true,music:'chase',objective:'The workers are going to blow up the rock behind you. Take the camera and the guns, and run',onFail:{flags:{st_picnic_buried:true}},spawn:[{...thing('the_camera','camera_film',F('joplin_quarry',-3,10),'The camera'),quest:true},{...thing('gun_bag','satchel',F('joplin_quarry',12,16),'Bag of guns'),quest:true},{...thing('hamper','sandwich',F('joplin_quarry',-13,17),'Lunch'),quest:true}],say:`bonnie: I need the camera!
   clyde: Leave it! Take the guns!
   buck: Forget both of them! Run!`}),
  st('enter',{vehicle:'photo_ford',objective:'Hide behind something',timeLimit:25}),
  ...branch([['st_picnic_buried',talk(`wd_jones: I saved the camera, Bonnie. It isn't broken.
   blanche: And I lost my potato salad.
   buck: I'm glad that we're all alive, honey. You can make another one.`)]]),
  cut('',[shot('joplin_quarry',[10,3,14],'joplin_quarry',4,`buck: Clyde, you're white from head to foot!
    clyde: It's the dust from the rock. We're all white.
    bonnie: Let's take a picture of all of us like this, before we wash!`,{fov:40}),
   shot('joplin_quarry',[-24,7,30],'joplin_quarry',6,`clyde: The camera has a timer. I'll set it, and then I'll run and stand with you.
    blanche: Take it without me, please. If the police ever find that picture, I want to be able to say that I wasn't there.`,{to:[0,4,6]})],{flash:'gunburst',grade:'newsreel',music:'romance'}),
  use(R('joplin_quarry',6,3),'Set the timer','Set the timer of the camera, and then run',{hold:1}),
  go(F('joplin_quarry',-3,10),'You have ten seconds. Stand with the others',{onFoot:true,radius:3,timeLimit:10,onFail:{flags:{st_last_blurred:true}}}),
  ...branch([['st_last_blurred',talk(`wd_jones: You moved, Clyde! We'll only see four people and a gray cloud.
   clyde: That's all right. The police already have enough pictures of me.`)]]),
    talk(`bonnie: What shall we do with the pictures?
   clyde: We'll send them to our mothers. I want them to see that we can still laugh.
   blanche: I'll take the film to the drugstore on Friday, so that they can develop it.`)],
 rewards:{money:48,sympathy:1,fame:3,items:{cigar:1,camera_film:1},unlock:{flags:{st_photos_taken:true}}},medals:[{id:'polite',text:'Do not hurt anybody',test:'noKills'},{id:'unseen',text:'Do not let the alarm be raised',test:'stealth'}],
 epilogue:'Friday was the fourteenth of April. The police came on Thursday.'}),

mission(C,'st_16_thirteenth_of_april','The Thirteenth of April','13 April 1933','st_15_the_cigar',{
 blurb:'You are leaving Joplin tomorrow. The police chief\'s men think that somebody in your house is selling alcohol, and this afternoon they come to look.',
 setup:{hour:15.8,weather:'clear',heat:0,character:'clyde',teleport:'joplin_hideout',weapons:{shotgun:20,colt45:28}},
 stages:[
  st('collect',{keys:['pk_guitar','pk_shells','pk_cloth'],objective:'Load the car for tomorrow: the guitar, the bullets and Blanche\'s tablecloth',music:'town',spawn:[{...thing('pk_guitar','guitar',I('joplin_hideout',-3,2),'Guitar'),quest:true},{...thing('pk_shells','ammo_shell',I('joplin_hideout',3,3),'Bullets'),quest:true},{...thing('pk_cloth','dress_cloth',I('joplin_hideout',-1,-3),'Blanche\'s tablecloth'),quest:true},parked('getaway','ford_v8_sedan','joplin_hideout',2,{locked:false}),BUCK(I('joplin_hideout',1,2)),BLANCHE(I('joplin_hideout',-2,-2),{behavior:'sit'}),WD(F('joplin_hideout',-3,1))],say:`buck: Our two weeks are over, Clyde. Tomorrow Blanche and I are going home, and I'll look for my farm.
   clyde: I'll miss you, Buck. You'll be bored without us.
   buck: I hope so. I promised Blanche that I'd be bored for the rest of my life.`}),
  talk(`blanche: Look, Bonnie, I'm going to win this game! That never happens!
   bonnie: And tomorrow you're going home, Blanche. It's your lucky week.`),
  cut('',[shot('joplin_hideout',[-22,2,26],'joplin_hideout',3,'',{to:[4,0,-6],lookUp:3}),
   shot('@dunmore',[.8,1.5,1.7],'@dunmore',4,`dunmore: They're probably only selling alcohol, Art. Block the driveway with your car, so that they can't leave. I'll talk to them.`,{near:'joplin_hideout',fov:34}),
   shot('@clyde',[-.6,1.5,1.3],'@clyde',3,`clyde: The police are here! Close the garage door!`,{near:'joplin_hideout',fov:26})],
   {music:'tension',spawn:[parked('block','ford_police','joplin_hideout',-3,{locked:false}),ped('dunmore','deputy',F('joplin_hideout',-2,13),{name:'Constable Wiley Dunmore',faction:'police',behavior:'scripted'}),ped('lyle','deputy',F('joplin_hideout',4,15),{name:'Detective Arthur Lyle',faction:'police',behavior:'scripted'})]}),
  cut('',[shot('joplin_hideout',[-6,1.4,10],'joplin_hideout',2.6,`dunmore: Police! Don't close that door!`,{fov:40}),
   shot('@blanche',[.6,1.5,1.4],'@blanche',4,`blanche: You said that there would be no shooting! You promised me, Buck!`,{near:'joplin_hideout',fov:28})],{flash:'gunburst',music:'shootout',place:[act('dunmore',F('joplin_hideout',-2,8),null,'die_back'),act('lyle',F('joplin_hideout',5,14),null,'die_back')]}),
  st('defend',{at:F('joplin_hideout',0,1),seconds:45,heat:3,checkpoint:true,objective:'Three policemen are behind the cars. Keep them away while the others come down the stairs',waves:[{delay:2,spawn:[law('w_a',R('joplin_hideout',-22,4),{count:2,spread:5})]},{delay:24,spawn:[law('w_b',R('joplin_hideout',28,4),{count:2,spread:5,weapon:'shotgun'})]}],failIf:[{character:'dead'}]}),
  st('deliver',{vehicle:'block',at:R('joplin_hideout',-48),objective:'A police car is blocking the driveway. Take off its brake, and push it down the hill',timeLimit:50,onFail:{heat:4},say:`buck: Help me push, W.D.!
   wd_jones: I've been hit, Buck! I'm bleeding!`}),
  swap('bonnie',{objective:'Bonnie: get into the car. There is no time to pack'}),
  pick('Bonnie can only carry one thing. What does she take from the table?',[
   ['poem','The poem','',{st_saved_poem:true}],
   ['film','The film with the photographs','',{st_saved_wrong_roll:true}],
   ['blanche_bag','Blanche\'s Bible, with her marriage licence inside','',{st_saved_blanche_bag:true}]]),
  st('enter',{vehicle:'getaway',objective:'Get in the car',timeLimit:45}),
  cut('',[shot('@blanche',[-5,1.6,-7],'@blanche',4,`blanche: Snowball! Where are you? Come back!
    buck: Blanche! Leave the dog! Get in the car!`,{near:'joplin_hideout',fov:40,to:[2,0,2]})],{place:[act('blanche',R('joplin_hideout',55),null,'run')]}),
  swap('clyde'),
  st('rescue',{key:'blanche',at:R('joplin_quarry',-30),objective:'Blanche is running down the street after her dog. Drive up to her, so that she can get in',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'getaway'}],say:`buck: There she is! Get in, Blanche!
   blanche: The dog is gone, Buck. And they were shooting at us!`}),
  st('lose',{key:'chaser',distance:180,objective:'Get away from the police, and leave Missouri',spawn:[parked('chaser','hudson_police','joplin_quarry',-85,{driver:'chaser_man'}),ped('chaser_man','deputy',R('joplin_quarry',-87,4),{behavior:'drive',faction:'police'})]}),
  use('@wd_jones','Look for the wound','W.D. is bleeding. Stop at the cave and look at his wound',{hold:4,timeLimit:80,onFail:{flags:{st_wd_fainted:true}},music:'sorrow',spawn:[prop('lamp','barrel',F('ozark_mine_cave',3,3))],teleport:'ozark_mine_cave',say:`wd_jones: Is it bad, Bonnie?
   bonnie: No, W.D. The bullet went in at the front and came out at the back. I'll put a bandage on it.
   wd_jones: Then I won't die?
   bonnie: No. You won't die.`}),
  talk(`buck: I only wanted to stop the shooting. But I had a shotgun in my hand when I came down the stairs, and they all saw it.
   clyde: Two of those policemen are dead, Buck. They'll say that you did it too.
   buck: I was a free man for three weeks. That's all I had.
   blanche: Our marriage licence and Buck's pardon are still in that apartment. The police know our names now.`),
  ...branch([['st_plate_noted',talk(`bonnie: One of those policemen knew the number of our car. How could he know that?
   clyde: From the newspaper. Buck's photograph was printed this week, and our car was in it, with the number plate.
   buck: I only let that man take the picture because I was proud to be free. And that's how they found us.`)],['st_danced_maddox',talk(`bonnie: The chief of police told me about it, when I danced with him. He said that they wanted to search the house in a week or so.
   clyde: He told you that? Why didn't you tell me, Bonnie?
   bonnie: I wanted to. Then we had such a nice evening, and I forgot. I'm so sorry, Clyde.`)]]),
  jump('bible','st_saved_blanche_bag'),jump('fin'),
  label('bible'),talk(`bonnie: I saved this for you, Blanche. It's your Bible, and your marriage licence is inside it.
   blanche: Thank you, Bonnie. That's all we have left.`),
  label('fin'),
  cut('',[shot('ozark_mine_cave',[-10,2,16],'ozark_mine_cave',6,`bonnie: I left the camera and all my pictures there, Clyde. The police will find them.
    clyde: They're only pictures, Bonnie. We're alive.`,{to:[0,2,5],fov:36})])],
 rewards:{money:0,sympathy:-8,fame:30,items:{bandage:1},unlock:{flags:{st_joplin:true}}},medals:[{id:'fast',text:'Leave Joplin in under ten minutes',test:'time<600'},{id:'whole',text:'Do not wreck the Ford',test:'vehicleHealth>70'}],
 news:{headline:'TWO OFFICERS DIE IN JOPLIN GARAGE',body:'Constable Wiley Dunmore and Detective Arthur Lyle were shot dead when they came to search an apartment. The Barrow gang escaped. They left behind a guitar, poems and a camera with photographs of themselves.'}}),

mission(C,'st_17_developed','Developed','17 April 1933','st_16_thirteenth_of_april',{
 blurb:'The police found the camera in Joplin. Now every newspaper prints the picture of Bonnie with a cigar. Bonnie is angry and goes to the newspaper in Dallas.',
 setup:{hour:20,weather:'rain',heat:0,character:'bonnie',solo:true,disarm:true,teleport:'dallas_station'},
 stages:[
  cut('17 April 1933',[
   shot('dallas_station',[-12,2,18],'dallas_station',4,`Newsboy: Newspaper! See Bonnie Parker, the gangster woman who smokes cigars! Bonnie and Clyde, with pictures!`,{to:[4,0,-4]}),
   shot('@bonnie',[.5,1.4,1.3],'@bonnie',5,`bonnie: I don't even smoke cigars! That was a joke. And now my mother will see this.`,{near:'dallas_station',fov:28,to:[0,0,-.2]})],{music:'blues',spawn:[thing('paper','road_map',F('dallas_station',5,8),'Newspaper'),ped('newsboy','man_town',F('dallas_station',3,8),{name:'News-seller',behavior:'work',essential:true})]}),
  st('collect',{keys:['paper'],objective:'Take a newspaper'}),
  go('dallas_theatre','Walk to the Palace cinema, where they are showing the pictures too',{say:`bonnie: Nobody will recognise me in this rain, if I keep my hat down.`}),
  cut('Palace Movie House',[
   shot('dallas_theatre',[5,3,11],'dallas_theatre',5,`Newsreel: The police in Joplin, Missouri, have found these pictures of the criminals Bonnie and Clyde!
    Newsreel: This is Clyde Barrow, the killer, and this is his girlfriend with her cigar!`,{lookUp:5}),
   shot('@bonnie',[.8,1.3,1.5],'@bonnie',4,`woman_row: She's so small! She doesn't look dangerous at all.
    man_row: She helped to kill two policemen, Mildred. Of course she's dangerous.`,{near:'dallas_theatre',fov:28})],{grade:'newsreel',music:'newsreel',spawn:[ped('woman_row','woman_town',I('dallas_theatre',3,2),{name:'Woman in the next row',behavior:'sit',essential:true}),ped('man_row','man_town',I('dallas_theatre',4,2),{name:'Her husband',behavior:'sit',essential:true})]}),
  st('collect',{keys:['lf1','lf2','lf3','lf4','lf5'],timeLimit:55,checkpoint:true,grade:'color',disarm:true,music:'tension',objective:'The cinema has put up five big pictures of Bonnie. Take them all down before the film ends, and do not let the usher see you',onFail:{flags:{st_seen_palace:true}},spawn:[ped('usher','worker',I('dallas_theatre',-3,5),{name:'Usher',behavior:'wander',essential:true}),...[[-4,6,'Picture at the ticket window'],[4,6,'Picture at the stairs'],[-5,3,'Picture at the candy counter'],[5,3,'Picture at the ladies\' room'],[0,8,'Picture outside the door']].map(([r,o,l],i)=>({...thing('lf'+(i+1),'wanted_poster',i===4?F('dallas_theatre',2,2):I('dallas_theatre',r,o),l),quest:true}))]}),
  ...branch([['st_seen_palace',[talk(`woman_row: Harold, that's her! That's Bonnie Parker! She was sitting right next to me!
   man_row: Be quiet, Mildred! She may have a gun!
   woman_row: She was very polite.
   usher: Miss! Put those pictures back! They belong to the cinema!
   bonnie: It's my face! Nobody asked me!`),go(R('dallas_theatre',-60),'The people in the cinema have recognised you. Run away with the pictures',{onFoot:true,timeLimit:45,music:'chase',onFail:{heat:1}})]]],[talk(`usher: Would you like some peppermints, miss? Wait, where are all the pictures of Bonnie Parker?
   bonnie: I'm sorry, I didn't notice any pictures.`)]),
  go(B('dallas_paper',0,4),'Go to the back door of the Dallas Dispatch, the newspaper'),
  st('minigame',{game:'lockpick',opts:{difficulty:2},objective:'Pick the lock of the back door'}),
  st('collect',{keys:['nr_mop','nr_bin1','nr_bin2'],objective:'The editor who works at night must not recognise you. Take the mop, and pretend that you are the cleaning lady. Empty the wastebaskets until you reach the desk of Opal Reeves, the reporter',spawn:[ped('night_editor','banker',I('dallas_paper',-3,1),{name:'Night editor',behavior:'wander',essential:true}),who('opal','Opal Reeves','woman_town',I('dallas_paper',4,-4),'opal_reeves'),thing('negs','camera_film',I('dallas_paper',4,-5),'Envelope with the negatives'),{...thing('nr_mop','laundry_bag',I('dallas_paper',-4,4),'Mop and apron'),quest:true},{...thing('nr_bin1','newspaper',I('dallas_paper',-1,0),'Wastebasket'),quest:true},{...thing('nr_bin2','newspaper',I('dallas_paper',3,-3),'Wastebasket next to Opal Reeves\'s desk'),quest:true}],say:`night_editor: Don't throw away the papers in that wire basket, please. They're for tomorrow's newspaper.
   bonnie: No, sir. I'll be careful.`}),
  cut('',[shot('@opal',[1,1.4,1.7],'@opal',4,`opal: You're not the cleaning lady. You're Bonnie Parker. Sit down. I'm Opal Reeves, and I won't call the police.`,{near:'dallas_paper',fov:32}),
   shot('@bonnie',[-.7,1.4,1.4],'@bonnie',5,`bonnie: I came because of that picture. I don't smoke cigars, Miss Reeves.
    opal: You had one in your mouth.
    bonnie: It was Buck's. It was a joke, for my friends. Now my mother thinks that I'm like that.
    opal: I wrote what my editor wanted. I'm sorry about your mother. But that picture has made you famous all over America.`,{near:'dallas_paper',fov:30})],{music:'tension'}),
  ...branch([['st_pose_rose',talk(`opal: There was another picture, with a rose. I wanted to print that one instead.
   opal: My editor said that nobody buys a newspaper because of a rose.`)],['st_pose_laugh',talk(`opal: There was another picture where you're laughing, because the cigar is falling out of your mouth. I wanted to print that one instead.
   opal: My editor said that people want to be afraid of you.`)]],[talk(`opal: You look very dangerous in that picture. Where did you learn that?
   bonnie: I was in all the school plays. I was only acting.`)]),
  talk(`opal: Every newspaper has a copy of that picture, but the copies are bad.
    opal: Only these negatives show your face clearly. With them, anybody could still recognise you in ten years' time.
   bonnie: I don't think that I'll be alive in ten years.
   opal: But if you are, do you want to be famous, or do you want to live somewhere in peace? You can't have both.`),
  pick('Opal is ready to write down what Bonnie says. The negatives are lying on her desk.',[
   ['poem','Give Opal a poem, and ask her to print it','poem',{st_opal_poem:true},{sympathy:6}],
   ['interview','Give Opal an interview about your life','talk',{st_opal_interview:true},{sympathy:3,fame:6}],
   ['negatives','Take the negatives and burn them, so that nobody has a clear picture of your face','burn',{st_burned_negatives:true},{fame:-2}]]),
  label('poem'),st('minigame',{game:'poem',opts:{theme:'outlaws',lines:6},objective:'Type your poem on Opal\'s typewriter'}),
  talk(`opal: In this poem you say that you and Clyde will be killed, Bonnie. Do you want people to read that?
   bonnie: It's true. Everybody else writes about us. I want them to read what I think.
   opal: It's a good poem. I'll print it.`),jump('away'),
  label('talk'),talk(`opal: Are you afraid, Bonnie?
   bonnie: Yes. Most of all at night, when I hear a car.
   opal: If you could start again, would you go with Clyde a second time?
   bonnie: Yes. But I'd try to stop him from stealing the first car.
   opal: May I print that?
   bonnie: Yes. But print that I don't smoke cigars, too.`),jump('away'),
  label('burn'),st('collect',{keys:['negs'],objective:'Take the envelope with the negatives'}),
  use(B('dallas_paper',5,5),'Light a match','Burn the negatives in the alley',{hold:3,say:`opal: The newspapers still have their copies, you know.
   bonnie: I know. But nobody will make any new ones.`}),
  label('away'),
  talk(`opal: The editor has recognised you, and he's calling the police! He's watching the front door and the back stairs!
   bonnie: Then how do I get out of here?
   opal: Through the loading dock. They need a boy to load the newspapers. Put this cap on.`),
  st('collect',{keys:['bd1','bd2','bd3','bd4'],timeLimit:60,checkpoint:true,heat:0,music:'chase',objective:'Pretend that you are the new delivery boy. Load four bundles of newspapers onto the truck before the editor finds you',onFail:{flags:{st_dock_seen:true}},spawn:[parked('news_truck','truck_mail','dallas_paper',14,{locked:false}),ped('dock_boss','worker',R('dallas_paper',11,5),{name:'Dock foreman',behavior:'work',essential:true}),...[0,1,2,3].map(i=>({...thing('bd'+(i+1),'newspaper',B('dallas_paper',i*3-5,3),'Bundle of newspapers'),quest:true}))],say:`dock_boss: Are you the new boy? You're very small. Can you lift these?
   bonnie: Yes, sir. I'm stronger than I look.
   dock_boss: Then hurry up. The truck has to leave in five minutes.
   bonnie: Yes, sir.`}),
  ...branch([['st_dock_seen',talk(`Night editor: Stop that girl! That's Bonnie Parker!
   dock_boss: That's not a girl, that's my new delivery boy! Hey! Come back with my truck!`)]],[talk(`dock_boss: Well done, boy. You're coming with the truck. Drop one bundle at the boxing gym and one at the station.
   bonnie: Yes, sir.`)]),
  st('enter',{vehicle:'news_truck',objective:'Drive the newspaper truck out of downtown',onDone:{}}),
  go('dallas_boxing','Deliver the newspapers. Clyde is waiting for you behind the boxing gym',{inVehicle:true,checkpoint:true,failIf:[{vehicleDestroyed:'news_truck'}],say:`Newsboy: Is there anything new about Bonnie and Clyde in it?
   bonnie: Yes. But don't believe all of it.`}),
  cut('',[shot('@clyde',[1.1,1.5,1.8],'@clyde',6,`clyde: Did they promise to write that you don't smoke cigars?
    bonnie: The reporter did. We'll see if her editor prints it.
    clyde: I like that picture of you, Bonnie.
    bonnie: Clyde! My mother has seen it!
    clyde: I know, and I'm sorry. I'll buy her some flowers.`,{near:'dallas_boxing',fov:32})],{music:'romance',place:[act('clyde',F('dallas_boxing',4,6),'bonnie')]})],
 rewards:{money:0,sympathy:2,fame:15,items:{},unlock:{flags:{st_famous:true}}},medals:[{id:'phantom',text:'Do not be recognised',test:'stealth'},{id:'gentle',text:'Harm nobody',test:'noKills'}],
 news:{headline:'"I DO NOT SMOKE CIGARS"',body:'Bonnie Parker came to this newspaper on Monday night to correct a mistake. She says that she does not smoke cigars, and that the picture was a joke.'}}),

mission(C,'st_18_undertaker','Mr. Purvis, Undertaker','27 April 1933','st_17_developed',{
 giver:giver('Remy Thibodeaux','man_town','shreveport_docks','remy_thibodeaux'),
 blurb:'You need a new car. In Ruston, Louisiana, you steal one from an undertaker, and he follows you.',
 setup:{hour:12.5,weather:'clear',heat:0,character:'clyde',teleport:'gibsland_store',companions:['wd_jones','buck','blanche']},
 stages:[
  talk(`remy: I know where you can get a car. A black Chevrolet is standing at the corner next to the feed store. The owner always leaves the key in it.
   clyde: Why does he do that?
   remy: Because everybody knows him here, and nobody has ever stolen from him.
   buck: W.D., go and get that car. We'll drive behind you.
   blanche: He was shot two weeks ago, Buck. He should rest.
   wd_jones: It doesn't hurt much any more, Blanche. I can do it.`,{spawn:[who('remy','Remy Thibodeaux','man_town',F('gibsland_store',-6,8),'remy_thibodeaux'),parked('gang_ford','ford_v8_sedan','gibsland_store',-14),parked('chevy','chevrolet_confederate','gibsland_store',16),parked('sophies','ford_model_a','gibsland_cafe',8)]}),
  st('chase',{key:'chevy',distance:260,path:way('gibsland_store','shreveport_docks',[.2,.4,.6,.8,.97]),objective:'W.D. has driven off in the wrong direction. Follow him',inVehicle:true,music:'chase',say:`buck: W.D.! You're going the wrong way! Turn round!
   clyde: He can't hear you, Buck. He's too far away.
   buck: If we lose him, he won't know where to find us!`}),
  talk(`bonnie: Clyde, there's a car behind us, and the driver keeps sounding his horn.
   clyde: Is it the police?
   bonnie: No. It's a man and a woman. I think that it's their car we stole!`),
  st('lose',{key:'purvis_car',distance:140,objective:'The owner of the car is chasing you. Get away from him',spawn:[carOn('purvis_car','ford_model_a','gibsland_store','shreveport_docks',.3,{driver:'purvis'}),ped('purvis','banker',on('gibsland_store','shreveport_docks',.28),{name:'Dell Purvis',behavior:'drive',faction:'civilian',essential:true}),ped('sophie','woman_town',on('gibsland_store','shreveport_docks',.29),{name:'Sophie Lane',essential:true})],failIf:[{dead:'purvis'},{dead:'sophie'}]}),
  st('hold_up',{key:'purvis',objective:'The owner\'s second car has broken down. If he reaches a telephone, he will call the police. Go back, and take him and his girlfriend with you',checkpoint:true,failIf:[{dead:'purvis'},{dead:'sophie'}]}),
  st('escort',{key:'purvis',at:on('shreveport_docks','kilgore_field',.5),inVehicle:true,objective:'Drive on with all seven people in the car',weather:'cloudy',failIf:[{vehicleDestroyed:'gang_ford'}],say:`sophie: It's very crowded in here. Who are you people?
   bonnie: I'm Bonnie Parker, and this is Clyde Barrow.
   sophie: The ones from the newspaper? Oh, Dell, we've been kidnapped by Bonnie and Clyde!`}),
  talk(`bonnie: Don't be afraid. We won't hurt you. What do you do for a living, Mr. Purvis?
   purvis: I'm an undertaker, miss. In Gibsland.
   buck: Then be nice to him, Clyde! One day he might have to bury us!
   bonnie: If you do, Mr. Purvis, will you make me look pretty?
   purvis: I'd do my best, Miss Parker.
    purvis: And if a family doesn't want anybody to look into the coffin, I keep it closed, and I don't ask why. People trust me with that.
   clyde: Let's talk about something else, please.`),
  st('minigame',{game:'dice',opts:{stake:0,opponent:'Sophie Lane'},objective:'Sophie has dice with her. Play against her'}),
  go(R('kilgore_field',-60),'A policeman with a lantern is standing in the road. Stop the car, and behave like an ordinary family',{inVehicle:true,checkpoint:true,music:'tension',spawn:[ped('constable','deputy',R('kilgore_field',-56,3),{name:'Constable',faction:'civilian',behavior:'guard'})]}),
  pick('The policeman lifts his lantern and asks, "Why are there seven of you in this car?" Clyde has a pistol under his hat.',[
   ['funeral','"We\'re going to a funeral, Officer. This gentleman is the undertaker."','funeral',{st_purvis_covered:true}],
   ['wedding','"These two are getting married tonight, and we\'re late. Kiss her, Dell!"','wedding',{st_sophie_kissed:true}],
   ['gun','Point the pistol at him','gun',{st_constable_robbed:true},{sympathy:-2}]]),
  label('funeral'),talk(`purvis: I'm Dell Purvis, the undertaker from Gibsland, Officer. We're on our way to a funeral.
   constable: Whose funeral is it?
   purvis: It's... my Aunt Clara's.
   constable: I'm sorry, Mr. Purvis. You buried my wife's mother last year, and we were very grateful to you. Drive on.
   buck: Thank you, Officer. We loved Aunt Clara very much.`),jump('waved'),
  label('wedding'),talk(`sophie: You heard them, Dell. Kiss me.
   purvis: In front of everybody, Sophie?
   constable: All right, all right, I believe you! Go on, or you'll miss your own wedding!
   sophie: That was the best kiss you've ever given me, Dell.`),jump('waved'),
  label('gun'),st('hold_up',{key:'constable',objective:'Take the policeman\'s pistol and lantern, and do not hurt him',failIf:[{dead:'constable'}]}),
  talk(`sophie: You didn't have to point a gun at him! Dell could have talked to him!
   purvis: I would have told him that we were going to a funeral, Mr. Barrow.`),
  label('waved'),
  pick('It is late, and Clyde wants to let Dell and Sophie go. Where does he leave them?',[
   ['money','At a farmhouse where somebody is at home, with five dollars for the journey back','kind',{st_undertaker_paid:true},{money:-5,sympathy:5}],
   ['walk','On a bridge in the rain, far from any house','cold',{st_undertaker_walked:true},{sympathy:-2}]]),
  label('kind'),st('deliver',{ped:'purvis',at:R('kilgore_field',-20,3),objective:'Drive to a house with a light in the window, and let them out'}),
  talk(`sophie: Thank you for the money, Mr. Barrow. We'll tell our children about this day.
   purvis: We're not married yet, Sophie.
   sophie: Then ask me, Dell! We could have been killed today!`),jump('w'),
  label('cold'),st('deliver',{ped:'purvis',at:R('kilgore_field',-50,3),objective:'Let them out on the bridge',weather:'rain'}),
  talk(`purvis: You can't leave us here! It's raining, and there isn't a house for miles!
   clyde: Your car broke down nine miles from here, on this road. You can walk back to it.`),
  label('w'),
  st('rescue',{key:'wd_lost',at:R('kilgore_saloon',0,3),objective:'Look for W.D. and the Chevrolet near the dance hall',checkpoint:true,spawn:[ped('wd_lost','wd_jones',on('shreveport_docks','kilgore_field',.75),{name:'W.D. Jones',faction:'gang',essential:true})],say:`wd_lost: I'm sorry, Clyde! I got lost! I thought that you were behind me!
   clyde: We were. You turned the wrong way, and we shouted, but you didn't hear us.`}),
  cut('',[shot('kilgore_saloon',[-14,3,20],'kilgore_saloon',5,'',{to:[5,0,-4],lookUp:3}),
   shot('@bonnie',[.8,1.4,1.5],'@bonnie',6,`bonnie: Did you see how that undertaker looked at us when he got out? I think he was wondering what we'd look like dead. I didn't like it, Clyde.`,{near:'kilgore_saloon',fov:28,to:[0,0,-.2]})],{music:'blues'})],
 rewards:{money:12,sympathy:3,fame:8,items:{},unlock:{flags:{st_undertaker:true}}},medals:[{id:'manners',text:'Harm nobody',test:'noKills'},{id:'tourer',text:'Do not wreck the car',test:'vehicleHealth>70'}],
 news:{headline:'GIBSLAND COUPLE TAKEN FOR A RIDE',body:'Mr. Dell Purvis, an undertaker, and Miss Sophie Lane were kidnapped by the Barrow gang on Thursday and set free the same night. They say that they were not harmed.'}}),
];
