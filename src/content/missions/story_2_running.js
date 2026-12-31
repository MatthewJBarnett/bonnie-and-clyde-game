// Chapter 2, Running. August 1932 to January 1933.
import {branch,F,I,B,R,RH,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,car,parked,thing,prop,law,mission,giver} from './_story_kit.js';
const C='2. Running';
export default [
mission(C,'st_07_aunt_nettie','Peach Ice Cream','14 August 1932','st_06_stringtown',{
 blurb:'Clyde and Bonnie need a place to rest. Bonnie\'s aunt Nettie has a farm far from Dallas, and she does not know that they are wanted.',
 setup:{hour:9,weather:'heat',heat:0,character:'clyde',teleport:'boise_store',weapons:{shotgun:12,revolver:18}},
 stages:[
  cut('14 August 1932',[
   shot('dust_farm',[-24,3,30],'dust_farm',5,`nettie: Bonnie says that you two are newly married. Then welcome to the family, Clyde.`,{to:[10,0,-6]}),
   shot('@nettie',[.8,1.5,1.7],'@bonnie',5,`nettie: You look thin, Bonnie. Do you get enough to eat?
    clyde: Mostly we eat out of cans, ma'am. We've been travelling a lot.
    nettie: Then today you'll have a proper meal, and peach ice cream afterwards. But I need sugar and a block of ice from the store.`,{near:'dust_farm',fov:34})],
   {music:'town',teleport:'dust_farm',spawn:[who('nettie','Aunt Nettie','woman_town',F('dust_farm',2,3),null),parked('aunt_car','ford_v8_b400','boise_store',12)],place:[act('bonnie',F('dust_farm',0,5),'nettie'),act('clyde',F('dust_farm',-2,6),'nettie')]}),
  st('buy',{teleport:'boise_store',item:'groceries',count:1,at:'boise_store',objective:'Buy sugar and ice at the store in Boise City',spawn:[who('hattie','Hattie Yoder','woman_town',I('boise_store',0,-2),'hattie_yoder')],say:`hattie: You're not from here. We don't see many cars from Texas.`}),
  st('enter',{vehicle:'aunt_car',objective:'Drive back quickly, before the ice melts'}),
  go('dust_farm','Bring the ice to Aunt Nettie\'s farm',{inVehicle:true,timeLimit:150,checkpoint:true,onFail:{flags:{st_ice_melted:true}},say:`clyde: Why did you tell your aunt that we're married?
   bonnie: Because she wouldn't let us sleep in her house if we weren't.`}),
  ...branch([['st_ice_melted',talk(`nettie: Most of this ice has melted, Clyde!
   clyde: It's a hundred and four degrees out there, ma'am. I drove as fast as I could.
   nettie: There's enough left if you're quick. Turn the handle of the ice cream machine until it gets stiff.`)]]),
  st('minigame',{game:'arm_wrestle',opts:{opponent:'The ice cream freezer',difficulty:1},objective:'Turn the handle until the ice cream is ready'}),
  cut('',[shot('@nance',[-3,1.6,6],'@nance',4,`nance: Good morning. I'm Deputy Nance. Who does that Ford belong to? The police in Dallas are looking for one just like it.`,{near:'dust_farm',fov:36,to:[1.4,0,-1.5]}),
   shot('@bonnie',[.7,1.5,1.5],'@bonnie',4,`bonnie: It's my husband's, Deputy. He's getting dressed. Would you like some ice cream while you wait for him?`,{near:'dust_farm',fov:30})],
   {music:'tension',spawn:[ped('nance','deputy',F('dust_farm',-5,12),{name:'Deputy Joe Nance',faction:'civilian',essential:true})]}),
  swap('bonnie',{objective:'Talk to the deputy, so that Clyde can leave the house by the back door'}),
  pick('Deputy Nance is waiting for Clyde. What does Bonnie talk to him about?',[
   ['flirt','Tease him about his moustache','',{st_nance_teased:true}],
   ['peaches','Ask him how the farmers here live with the drought','',{st_nance_listened:true},{sympathy:1}]]),
  swap('clyde'),
  st('hold_up',{key:'nance',objective:'Point your gun at the deputy from behind. Do not hurt him',failIf:[{dead:'nance'}],say:`clyde: Put your hands up, please, Deputy, and give me your belt with the gun.
   nance: You're Clyde Barrow. I should have known it.`}),
  talk(`nettie: Clyde Barrow! Is that who you've brought into my house, Bonnie?
   bonnie: I'm sorry, Aunt Nettie. I should have told you the truth.
   nettie: Get out, both of you! And don't you hurt that man!`),
  st('escort',{key:'nance',at:R('boise_church',0,2),objective:'Take the deputy with you, so that he cannot call for help. Put him in the car',inVehicle:true,checkpoint:true,weather:'duststorm',failIf:[{dead:'nance'},{vehicleDestroyed:'aunt_car'}],say:`nance: That's a dust storm coming. In a minute you won't be able to see the road. Close the windows.
   clyde: I can't see anything any more!
   nance: Follow the fence on your left, one post after the other. It runs along the road.`}),
  st('minigame',{game:'race',opts:{mode:'blind',difficulty:1},objective:'Follow the fence posts through the storm'}),
  talk(`nance: Turn right at the church. You could have left me out there in the storm, Barrow. Why didn't you?
   clyde: You would have died. And you didn't have to help me find the road.
   nance: I'm sitting in the same car.
   Radio announcer: We have sad news from Boise City.
    Radio announcer: Deputy Joe Nance, who was kidnapped this morning by Clyde Barrow, has been found shot dead beside the road.
   nance: But I'm alive! My wife Dorothy will hear that and think that I'm dead!
   bonnie: Clyde, we have to find a telephone, so that he can call her.`),
  pick('Deputy Nance wants to tell his wife that he is alive. How do you let him go?',[
   ['fare','Drive him to a telephone, and give him money for the bus home','fare',{st_deputy_home:true},{money:-3,sympathy:6}],
   ['tie','Tie him up loosely near the church, where people will find him this evening','tied',{st_deputy_tied:true},{sympathy:1}]]),
  label('fare'),go('relief_camp','Drive him to the camp, where the nurse has a telephone',{inVehicle:true}),
  talk(`nance: They'll ask me which way you went, and I'll have to tell them.
   clyde: Tell them the truth, Deputy. It doesn't matter. We'll be far away by then.
   nance: Thank you for the money, and for letting me call Dorothy.
   nance: Let me give you some advice. Sell that car. People don't remember your face, but everybody remembers a new Ford V8.`),jump('done'),
  label('tied'),go('boise_church','Stop behind the church',{inVehicle:true}),
  use('@nance','Tie his hands','Tie his hands, but not too tightly',{hold:2,say:`nance: I'll have this knot open in ten minutes.
   clyde: That's all we need. Thank you for your help in the storm, Deputy.`}),
  label('done'),
  cut('',[shot('boise_store',[-14,5,22],'boise_store',5,`bonnie: I liked Deputy Nance. We kidnapped him, and he still helped us.
    clyde: Your aunt will never let us visit her again.
    bonnie: I know. Now there's nobody left in my family who I haven't lied to.`,{to:[6,0,-4]})],{music:'explore'})],
 rewards:{money:0,sympathy:3,fame:8,items:{sandwich:2},unlock:{flags:{st_aunt:true}}},medals:[{id:'softly',text:'Nobody hurt',test:'noKills'},{id:'car',text:'Do not damage the Ford',test:'vehicleHealth>70'}],
 news:{headline:'DEPUTY BACK FROM THE DEAD',body:'Deputy Joe Nance, who had been reported murdered, telephoned his wife on Sunday. He said that Clyde Barrow and Bonnie Parker had treated him well.'}}),

mission(C,'st_08_birthday','Twenty-Two','1 October 1932','st_07_aunt_nettie',{
 blurb:'Today Bonnie is twenty-two. She and Clyde have been sleeping in the car for weeks, and Clyde wants to give her a good day.',
 setup:{hour:8,weather:'fog',heat:0,character:'clyde',teleport:'ozark_cabin'},
 stages:[
  cut('1 October 1932',[
   shot('ozark_cabin',[-16,3,22],'ozark_cabin',5,`clyde: We've slept in this car for nineteen nights, Bonnie. You haven't complained once.`,{to:[6,0,-5]}),
   shot('@bonnie',[.6,1.2,1.4],'@bonnie',4,`bonnie: What day is it today?
    clyde: It's Saturday.
    bonnie: Is that all? Just Saturday?
    clyde: As far as I know. I'll go and catch us some breakfast.`,{near:'ozark_cabin',fov:32})],{music:'romance',spawn:[parked('home_ford','ford_v8_sedan','ozark_cabin',10)]}),
  st('minigame',{game:'fishing',opts:{difficulty:1},objective:'Catch a fish for breakfast'}),
  talk(`bonnie: You caught a fish! That's better than cold beans.
   clyde: I'll clean it, and you make the fire.
   bonnie: I'll wash first. The water is so cold, Clyde!`),
  pick('Clyde knows very well that it is Bonnie\'s birthday. What will he give her?',[
   ['typewriter','A typewriter, because she writes her poems with a pencil','type',{st_gift_typewriter:true}],
   ['shoes','Red shoes, because she lost hers in the mud','shoes',{st_gift_shoes:true}]]),
  label('type'),go('fayetteville_store','Drive to Brown\'s Grocery. There is a typewriter in the office',{checkpoint:true}),
  st('sneak',{at:I('fayetteville_store',3,-5),detectors:['brown'],objective:'Get into the office behind the store',spawn:[ped('brown','man_town',I('fayetteville_store',-2,-2),{name:'Mr. Brown',behavior:'work',essential:true}),thing('gift_t','typewriter',I('fayetteville_store',3,-6),'Portable typewriter')],failIf:[{kills:1}]}),
  st('collect',{keys:['gift_t'],objective:'Take the typewriter, and leave ten dollars on the desk for it',onDone:{money:-10}}),jump('spa'),
  label('shoes'),go('fayetteville_store','Drive to Brown\'s Grocery, where they sell shoes',{checkpoint:true}),
  use('@clerk','Ask about the red shoes','Buy the red shoes in the window',{hold:1,spawn:[ped('clerk','woman_town',I('fayetteville_store',0,-2),{name:'Shop girl',behavior:'work',essential:true}),thing('gift_s','flowers',I('fayetteville_store',2,-3),'Red shoes, size three')]}),
  talk(`clerk: These are size three. Are they for a child?
   clyde: No, ma'am. They're for my girl. She's very small, and it's her birthday.`,{with:'clerk'}),
  st('collect',{keys:['gift_s'],objective:'Take the shoes and pay for them',onDone:{money:-6}}),
  label('spa'),
  go('hot_springs','Pick up Bonnie and drive her to the hotel at Hot Springs',{inVehicle:true,checkpoint:true,weather:'clear',say:`bonnie: Where are we going, Clyde?
   clyde: To a hotel. I want you to have a hot bath and sleep in a real bed.
   bonnie: In a hotel? Somebody will recognise us!
   clyde: It's full of rich people. Nobody there will expect us.`}),
  swap('bonnie'),
  cut('',[shot('hot_springs',[-16,4,26],'hot_springs',5,`bonnie: This place is much too expensive for us, Clyde!
    clyde: I've saved some money for today. Go in.`,{to:[8,0,-8],lookUp:4})],{spawn:[ped('matron','woman_town',I('hot_springs',0,-3),{name:'Matron Fairweather',behavior:'work',essential:true}),ped('colonel','banker',I('hot_springs',-4,1),{name:'Colonel Beauregard Hale',behavior:'sit',essential:true})]}),
  pick('The hotel manager looks at Bonnie\'s dirty dress and asks for her name.',[
   ['actress','"I\'m Vivian Lamarr, the film actress. Please don\'t tell anybody that I\'m here."','',{st_vivian:true}],
   ['bride','"I\'m Mrs. Jack Sale. My husband and I have just got married."','',{st_honeymoon:true}],
   ['honest','"It doesn\'t matter who I am. I need a bath, and I can pay for it."','',{st_paid_bath:true},{sympathy:2,money:-1}]]),
  st('wait',{seconds:12,objective:'Enjoy the hot bath',music:'romance',say:`bonnie: This is the best hour I've had all year. Don't let anybody hurry me.`}),
  st('minigame',{game:'poker',opts:{stake:5,opponent:'Colonel Hale',difficulty:1},objective:'Colonel Hale thinks that women cannot play poker. Beat him'}),
  talk(`colonel: You've won all my money, young lady! You look a little like that Bonnie Parker in the newspapers.
   bonnie: People tell me that. But I'm told that she's taller.
   colonel: She's a dangerous woman, they say. She smokes cigars.
   bonnie: I don't smoke at all, Colonel.`,{with:'colonel'}),
  ...branch([['st_vivian',[talk(`matron: Miss Lamarr! I told the other guests that you're here. They're all waiting in the music room for you to perform!
   bonnie: To perform? What do they want me to do?
   matron: Something from one of your films, please!
   bonnie: Clyde, you have to help me! You play the saxophone, and I'll recite one of my poems.`),
  st('minigame',{game:'sax',opts:{song:'sheets_and_sky',tempo:66},objective:'Play the saxophone while Bonnie recites for the guests'}),
  talk(`colonel: Wonderful! I saw you in "The Desert Bride", Miss Lamarr!
   bonnie: Thank you, Colonel. I'm glad that you remember it.`)]],
   ['st_honeymoon',[talk(`Hotel photographer: Please smile, Mr. and Mrs. Sale! This picture is for our wedding page!
   clyde: What do you mean, wedding page?
   Hotel photographer: In the newspaper, sir! It will be printed on Saturday, and all your friends will see it!`),
  st('collect',{keys:['plate_glass'],objective:'If that photograph is printed, the police will know that you were here. Take the photographic plate from his desk',timeLimit:45,onFail:{flags:{st_bridal_page:true},fame:4},spawn:[{...thing('plate_glass','camera_film',I('hot_springs',4,4),'Photographic plate'),quest:true}]})]]],
   [talk(`Laundress: Sit down, dear. I've washed and dried your dress. I didn't ask who you are, and I won't.
   bonnie: Thank you. You're the first person in weeks who has been kind to me for no reason.
   Laundress: Then listen. A detective is outside, looking at your car. Leave by the back door, through the coal cellar.`),
  go(B('hot_springs',-6,8),'Leave the hotel through the coal cellar',{onFoot:true})]),
  jump('dressed','st_paid_bath'),
  cut('',[shot('@matron',[.8,1.5,1.7],'@matron',5,`bonnie: Where is my dress?
    matron: It was very dirty, madam, so we're washing it.
    bonnie: Clyde, look at the man at the desk! He's holding our wanted poster, and he's looking at you.`,{near:'hot_springs',fov:32})],{music:'tension',spawn:[ped('teasdale','guard',I('hot_springs',2,5),{name:'Mr. Teasdale, house detective',behavior:'wander',faction:'civilian'})]}),
  st('collect',{keys:['wet_dress'],objective:'The police are coming, and you are both wearing bathrobes. Get Bonnie\'s dress from the washing line behind the hotel',checkpoint:true,spawn:[{...thing('wet_dress','bandana',B('hot_springs',6,8),'Bonnie\'s dress'),quest:true}]}),
  st('sneak',{at:R('hot_springs',14,4),detectors:['teasdale'],radius:8,objective:'Run to the car',failIf:[{detected:true}],onFail:{flags:{st_robe_run:true},heat:1}}),
  ...branch([['st_robe_run',[talk(`teasdale: Stop! You haven't paid, and those are our bathrobes!
   bonnie: Send us the bill!`),st('enter',{vehicle:'any',timeLimit:30,objective:'Get away in a car. Any car will do',music:'chase',onFail:{fame:3}})]]],[talk(`clyde: I've robbed stores and banks, but I've never had to escape in a bathrobe.
   bonnie: Don't laugh, Clyde, drive! And don't turn round. I'm putting my dress on.`)]),
  label('dressed'),
  st('escort',{key:'clyde',at:'stringtown_dance',objective:'Clyde wants to stop at one more place',inVehicle:true,checkpoint:true,say:`clyde: I wanted to give you your present here. But I can't. That deputy was standing right there when Raymond shot him.
   bonnie: Is this where they had the dance, in August?
   clyde: Yes. He told us to drive carefully, and then he was dead.
   bonnie: Then let's stay for a minute, Clyde, and think of him. You can give me my present afterwards.`}),
  cut('',[shot('@bonnie',[1.1,1.4,1.7],'@clyde',5,`clyde: This is for you. I'm sorry that I couldn't wrap it.`,{near:'stringtown_dance',fov:30}),
   shot('@bonnie',[-.5,1.45,1.3],'@bonnie',5,`bonnie: You knew that it's my birthday! You said that it was only Saturday!
    clyde: I've known it for weeks. I wanted to surprise you.
    bonnie: Nobody could have given me anything better, Clyde.`,{near:'stringtown_dance',fov:26,to:[0,0,-.2]}),
   shot('stringtown_dance',[-26,9,34],'stringtown_dance',6,'',{to:[-6,4,8]})],{music:'romance',place:[act('bonnie',F('stringtown_dance',-1,8),'clyde','dance'),act('clyde',F('stringtown_dance',0,8),'bonnie','dance')]}),
  st('minigame',{game:'poem',opts:{theme:'birthday',lines:4},objective:'Write four lines about today'}),
  talk(`clyde: What did you write?
   bonnie: I'll read it to you when it's finished.`)],
 rewards:{money:6,sympathy:2,fame:0,items:{bandage:2},unlock:{safehouses:['ozark_cabin'],flags:{st_birthday:true}}},medals:[{id:'gent',text:'Do not shoot at anybody',test:'noKills'},{id:'unseen',text:'Do not attract attention',test:'stealth'}]}),

mission(C,'st_09_cotton_rows','The Cotton Rows','12 November 1932','st_08_birthday',{
 blurb:'Raymond has been caught, and he will be sent to Eastham, the prison farm where Clyde was. Clyde has never told Bonnie what happened to him there. Tonight he does.',
 setup:{hour:5,weather:'fog',heat:0,character:'clyde',teleport:'huntsville_diner'},
 stages:[
  cut('12 November 1932',[
   shot('huntsville_diner',[-9,2,13],'huntsville_diner',4,`Radio announcer: Raymond Hamilton, nineteen, has been arrested at a skating rink in Michigan.
    Radio announcer: He has been sentenced to two hundred and sixty-three years in prison.`,{to:[3,0,-2]}),
   shot('@bonnie',[.8,1.4,1.5],'@clyde',5,`bonnie: They'll send Raymond to the Eastham prison farm, won't they? That's where you were.
    clyde: Yes.
    bonnie: You've been driving there at night, Clyde. You go down that road, and before you reach the gate you always turn round. Why?
    clyde: I want to go back there, and every time I'm too afraid.`,{near:'huntsville_diner',fov:32})],{music:'sorrow',spawn:[parked('night_ford','ford_v8_b400','huntsville_diner',12)]}),
  st('enter',{vehicle:'night_ford',objective:'Drive to the prison farm'}),
  go(R('eastham_farm',-80),'This time, do not turn round',{inVehicle:true,checkpoint:true}),
  cut('What Clyde remembers',[
   shot('eastham_farm',[-50,9,60],'eastham_farm',5,`clyde: They woke us before it was light, and we had to run two miles to the cotton field. The guards rode behind us on horses, with whips.`,{to:[20,-4,-10],lookUp:2}),
   shot('@capn',[1.4,2,3],'@capn',4,`capn: Every man picks two hundred pounds of cotton today! If you pick less, Barrow, you'll be whipped!`,{near:'eastham_farm',fov:36})],
   {grade:'sepia',weather:'fog',teleport:'eastham_farm',outfit:{clyde:'convict'},spawn:[ped('capn','guard',F('eastham_farm',10,34),{name:'Captain of the line',faction:'civilian',essential:true}),ped('con','worker',F('eastham_farm',-6,46),{name:'Convict',count:4,spread:16,behavior:'work',essential:true}),ped('old_aubrey','worker',F('eastham_farm',2,50),{name:'Aubrey, a lifer',essential:true}),ped('fell_boy','drifter',F('eastham_farm',-14,58),{name:'New boy',behavior:'cower',essential:true}),thing('sack','satchel',F('eastham_farm',-18,40),'Full cotton sack'),thing('sack2','satchel',F('eastham_farm',0,62),'Full cotton sack'),thing('sack3','satchel',F('eastham_farm',16,54),'Full cotton sack'),thing('water','coca_cola',F('eastham_farm',22,36),'Tin cup of water')]}),
  st('collect',{keys:['sack','sack2','sack3'],objective:'Fill your sacks with cotton before the whistle blows',timeLimit:150,disarm:true}),
  talk(`old_aubrey: Never look the captain in the face, son. Look at his hat. If you look at his face, he hits you.
   clyde: How long have you been here, Aubrey?
   old_aubrey: So long that I've stopped counting. I'm in for life. I'll never get out of here.`,{with:'old_aubrey'}),
  pick('A new prisoner, still a boy, has collapsed in the heat. Only the captain has water, and he does not allow anybody to help.',[
   ['water','Bring the boy some water','water',{st_gave_water:true}],
   ['sack','Put some of your own cotton in the boy\'s sack, so that he is not whipped','cotton',{st_gave_cotton:true}]]),
  label('water'),st('collect',{keys:['water'],objective:'Take the captain\'s cup of water'}),
  st('sneak',{at:{spawn:'fell_boy'},detectors:['capn'],objective:'Bring the water to the boy without being seen',failIf:[{detected:true}],onFail:{flags:{st_took_the_bat:true}}}),
  use('@fell_boy','Hold his head up','Give the boy the water',{hold:2,say:`fell_boy: They'll whip you if they see you helping me.
   clyde: They whip us anyway. Drink.`}),
  ...branch([['st_took_the_bat',cut('',[shot('@capn',[1.2,1.6,2.4],'@capn',5,`capn: Barrow! Put that cup down and come here! Everybody else, stop working and watch what happens to a man who disobeys me!`,{near:'eastham_farm',fov:32}),shot('eastham_farm',[-30,12,50],'eastham_farm',4,`old_aubrey: Look at his hat, son. Just keep looking at his hat.`,{lookUp:1})],{flash:'white',music:'sorrow'})]]),
  jump('night'),
  label('cotton'),use('@fell_boy','Fill the boy\'s sack','Give the boy some of your cotton',{hold:3,say:`fell_boy: But that's yours. Now you don't have enough.
   clyde: You need it more than I do. I know what the whip feels like.`}),
  label('night'),
  cut('',[shot('eastham_farm',[5,1.5,9],'@old_aubrey',5,`old_aubrey: There's one prisoner who hurts the young ones at night, when the guards aren't looking. He has hurt you too, Clyde. I know that.
    old_aubrey: If somebody kills that man tonight, I'll say that I did it. I'm in for life, so they can't do any more to me. But you'll get out one day.`,{fov:30,to:[-1,0,-2]}),
   shot('@clyde',[.5,1.5,1.2],'@clyde',5,`clyde: I never asked Aubrey to do that for me. He said that somebody should get out of there alive.`,{near:'eastham_farm',fov:26})],{music:'tension'}),
  st('sneak',{at:B('eastham_farm',-10,10),detectors:['tank_guard'],objective:'It is night, and the man who hurts Clyde is in the washroom. Cross the yard to him without being seen',spawn:[ped('tank_guard','guard',F('eastham_farm',0,6),{behavior:'wander',faction:'civilian',essential:true})]}),
  cut('',[shot('eastham_farm',[0,16,34],'eastham_farm',4,`clyde: I killed that man, Bonnie, with a piece of pipe. Aubrey told the guards that he had done it, and they believed him.`,{to:[0,6,6]}),
   shot('@clyde',[-.7,1.2,1.6],'@clyde',6,`clyde: I was twenty-one. I went in there for stealing cars, and I came out as somebody who had killed a man.`,{near:'eastham_farm',fov:28,to:[0,.2,-.4]})],{music:'sorrow'}),
  cut('Now',[shot('@clyde',[1.2,1.4,1.7],'@bonnie',6,`bonnie: You never told me.
    clyde: I was afraid that you'd leave me if you knew.
    bonnie: I'm not leaving you, Clyde. But what do you want to do now? Why do you keep coming back here?
    clyde: I want to break into that prison and let the others out. Aubrey, and Raymond, and all of them.`,{near:'eastham_culvert',fov:32})],{grade:'color',weather:'fog',teleport:'eastham_culvert',outfit:{clyde:'default'}}),
  swap('bonnie',{checkpoint:true}),
  st('sneak',{at:'eastham_culvert',detectors:['rider_0','rider_1'],objective:'If Clyde wants to free the prisoners, he must know how the prison is guarded. Bonnie: watch the guards, and find out where the prisoners cross the ditch on their way to work',music:'tension',spawn:[ped('rider','guard',R('eastham_culvert',26),{behavior:'wander',count:2,spread:22})],failIf:[{detected:true}]}),
  st('photograph',{at:F('eastham_farm',0,30),objective:'Photograph the gate and the watchtower'}),
  go('huntsville_diner','Go back to the diner before the guards change',{inVehicle:true}),
  talk(`bonnie: There are two guards on horses, and one of them falls asleep. Every morning the prisoners cross the ditch at the same place.
    bonnie: And when there's fog, the guards in the tower can't see that place at all.
   clyde: Then that's where we'll do it, on a morning with fog. How do you remember all that?
   bonnie: I'm a waitress, Clyde. I can remember what six tables have ordered.`)],
 rewards:{money:0,sympathy:0,fame:0,items:{camera_film:1},unlock:{flags:{st_eastham_plan:true}}},medals:[{id:'shadow',text:'Never be seen',test:'stealth'},{id:'nohurt',text:'Take no damage',test:'noDamage'}],
 epilogue:'The State of Texas investigated its prison farms several times in these years, because of the beatings.'}),

mission(C,'st_10_red_beans','Red Beans','10 December 1932','st_09_cotton_rows',{
 giver:giver('Pastor Eli Greer','preacher','west_dallas_church','eli_greer'),
 blurb:'Bonnie and Clyde want to see their families before Christmas. The police are watching both houses and listening to the telephone.',
 setup:{hour:16.5,weather:'cloudy',heat:0,character:'bonnie',teleport:'west_dallas_church'},
 stages:[
  talk(`greer: Your mother sits in my church every Sunday and hopes that you'll come through the door, Bonnie.
   bonnie: I'd love to see her, Pastor. But there are police cars on both sides of her house.
   greer: And they listen when she makes a telephone call. How can I tell her where to meet you?
   clyde: We do it with a bottle. We write down where we'll be, and I throw it into my father's yard.
    clyde: Then my mother says on the telephone that she's cooking red beans. That means that everybody is coming.`,{spawn:[who('greer','Pastor Eli Greer','preacher',F('west_dallas_church',2,3),'eli_greer'),parked('note_car','ford_v8_sedan','west_dallas_church',10),thing('bottle','coca_cola',F('west_dallas_church',-5,4),'Empty bottle')]}),
  st('collect',{keys:['bottle'],objective:'Pick up the empty bottle'}),
  pick('Bonnie writes where the families should come tonight. The police might find the bottle. What does she write?',[
   ['axle','"Where Papa broke the axle in 1924." Only the family knows where that is','',{st_note_axle:true}],
   ['hymn','"Hymn 212, third verse." Pastor Greer\'s hymn book tells them the place','',{st_note_hymn:true}],
   ['plain','"Sharecropper Row, third dirt road, at dark." Everybody can understand it, and so can the police','',{st_note_plain:true}]]),
  st('enter',{vehicle:'note_car',seat:1,objective:'Get in the car. Clyde drives, and Bonnie throws the bottle'}),
  use(R('barrow_station',0),'Throw the bottle','Drive slowly past the Barrow gas station and throw the bottle into the yard',{hold:.4,inVehicle:true,radius:14,checkpoint:true,spawn:[who('cumie','Cumie Barrow','woman_town',F('barrow_station',1,2),'cumie_barrow'),ped('stake','deputy',R('barrow_station',-45,5),{name:'Plain-clothes man',faction:'civilian',essential:true}),parked('stake_car','ford_police','barrow_station',-50)],say:`clyde: Don't throw it so hard, Bonnie. Last time you broke my father's window.
   bonnie: I'll be careful.`}),
  talk(`cumie: Henry! I'm going to cook red beans tonight! Tell everybody that I'm cooking red beans!
   stake: Red beans? I like those too, Mrs. Barrow.
   cumie: These are only for the family, Deputy.`,{with:'cumie'}),
  ...branch([['st_note_plain',talk(`bonnie: Clyde, one of the policemen has found the bottle! He's reading my message!
   clyde: What did you write?
   bonnie: I wrote down the road, with its name.
   clyde: Then he knows where our families are going. We have to lead him somewhere else. Hold on!`)],['st_note_hymn',talk(`stake: There's a message in this bottle, Mrs. Barrow. "Hymn 212, third verse." What does that mean?
   cumie: That's from our church, Deputy. Somebody must have dropped it.`)]],[talk(`stake: There's a message in this bottle, Mrs. Barrow. "Where Papa broke the axle in 1924." Where is that?
   cumie: I have no idea, Deputy. Children throw things into our yard all the time.`)]),
  st('lose',{key:'tail_car',distance:120,objective:'One of the policemen is following you. Get rid of him before you meet the families',music:'chase',spawn:[parked('tail_car','ford_model_a','barrow_station',-65,{driver:'tail_man'}),ped('tail_man','deputy',R('barrow_station',-66,5),{name:'Detective',faction:'police',behavior:'drive'})],failIf:[{kills:1}]}),
  cut('',[shot('sharecropper_row',[-18,4,26],'sharecropper_row',5,`emma: Bonnie! I drove out here in the dark, and I was afraid the whole way that you wouldn't come.`,{to:[8,0,-6]}),
   shot('@emma',[1,1.5,2],'@bonnie',5,`bonnie: I'm here, Mama. I'm so glad to see you.
    emma: Let me look at you. You're thin, and there's a hole in your stocking. Come here, I'll mend it.`,{near:'sharecropper_row',fov:32})],
   {music:'romance',teleport:'sharecropper_row',spawn:[who('emma','Emma Parker','woman_town',F('sharecropper_row',3,12),'emma_parker'),ped('billie','woman_town',F('sharecropper_row',5,13),{name:'Billie Jean',essential:true}),who('henry_b','Henry Barrow','farmer',F('sharecropper_row',-4,12),'henry_barrow'),prop('fire','campfire',F('sharecropper_row',0,14)),thing('beans','red_beans',F('sharecropper_row',-3,15),'Pot of red beans'),parked('fam_car','ford_model_a','sharecropper_row',12)],place:[act('bonnie',F('sharecropper_row',2,14),'emma')]}),
  st('collect',{keys:['beans'],objective:'Eat supper with the families',checkpoint:true}),
  use('@emma','Sit with Mama','Talk to your mother',{hold:1}),
  jump('knows','st_told_emma'),
  talk(`emma: You told me that you were selling cosmetics in Houston, Bonnie.
   bonnie: Yes, Mama. That's what I said.
   emma: I called that company in Houston. It doesn't exist. Then I saw your picture in the newspaper, next to Clyde's.
   bonnie: I lied because I didn't want you to worry.
   emma: I worry much more when I don't know the truth. Whatever you do from now on, please tell me, even if it's bad.
   emma: You can still tell me the truth. It's never too late for that. You're my child, and I'll always love you.`),jump('ask'),
  label('knows'),talk(`emma: You told me in August that Clyde will be killed. I think about it every night. What will you do when it happens?
   bonnie: I'll be with him, Mama.
   emma: Do you mean that you'll die with him?
   bonnie: Yes, Mama. I think so.`),
  label('ask'),
  pick('Emma says, "Come to the police with me tonight, Bonnie. You\'ve never shot anybody. They\'ll let you off with a few years."',[
   ['cant','"I can\'t, Mama. Clyde would try to get me out, and they would shoot him."','',{st_emma_cant:true}],
   ['happy','"I don\'t want to, Mama. I\'m happy with him."','',{st_emma_happy:true}]]),
  st('photograph',{key:'emma',objective:'Billie, Bonnie\'s sister, has brought a camera. Take a picture of your mother'}),
  st('hold_up',{key:'poacher',objective:'A man with a lantern is standing between the trees. Go and see who he is',music:'tension',spawn:[ped('poacher','farmer',B('sharecropper_row',10,20),{name:'Man in the trees',behavior:'idle'})],failIf:[{dead:'poacher'}]}),
  pick('He is a poor farmer with four children, and he has a gun. There is a reward for Clyde and Bonnie, and he has recognised them.',[
   ['pay','Give him twenty dollars, and invite him to supper','',{st_farmer_fed:true},{money:-20,sympathy:6}],
   ['scare','Take the bullets out of his gun, and send him home','',{},{sympathy:-1}]]),
  go(R('sharecropper_row',70),'It is time to leave. Drive away',{inVehicle:true,music:'sorrow'}),
  talk(`clyde: You looked back at your mother. You always say that brings bad luck.
   bonnie: I know. I couldn't help it.`)],
 rewards:{money:0,sympathy:5,fame:0,items:{red_beans:2,sandwich:2},unlock:{flags:{st_bottle_code:true}}},medals:[{id:'peace',text:'Harm nobody',test:'noKills'},{id:'tidy',text:'Finish in under twelve minutes',test:'time<720'}]}),

mission(C,'st_11_christmas_boy','The Boy Who Came for Christmas','25 December 1932','st_10_red_beans',{
 blurb:'W.D. Jones is sixteen. As a child he lived next to the Barrows, and he admires Clyde. On Christmas morning he asks to come along.',
 setup:{hour:5.5,weather:'cloudy',heat:0,character:'clyde',teleport:'wd_camp',weapons:{colt45:28}},
 stages:[
  cut('Christmas Day, 1932. Not light yet',[
   shot('wd_camp',[-15,3,22],'wd_camp',5,'',{to:[6,0,-5]}),
   shot('@wd_jones',[.9,1.5,1.8],'@wd_jones',5,`wd_jones: Clyde! It's me, W.D. Jones! Our families lived next to each other, under the bridge!
    clyde: W.D.! You were a little boy when I last saw you!
    wd_jones: I've packed my bag. I want to come with you. I can change tyres, and I don't eat much.
    bonnie: He's a child, Clyde. We can't take him.
    wd_jones: I'm not a child! I'm sixteen!
    bonnie: That is a child, W.D. Do you know what they'll do to you if they catch you with us?`,{near:'wd_camp',fov:34})],
   {music:'town',spawn:[ped('wd_jones','wd_jones',F('wd_camp',2,6),{name:'W.D. Jones',faction:'gang',essential:true}),parked('xmas_ford','ford_v8_b400','wd_camp',12),prop('fire','campfire',F('wd_camp',-2,8)),thing('stocking','chocolates',F('wd_camp',-6,5),'Can of peppermints')]}),
  pick('W.D. begs Clyde to take him along. What does Clyde say?',[
   ['no','"No, W.D. Go home to your mother."','',{st_wd_refused:true}],
   ['drive','"You can come for one day. This evening you go home."','',{st_wd_ride:true}]]),
  jump('ride','st_wd_ride'),
  st('enter',{vehicle:'xmas_ford',objective:'Drive away without W.D.'}),
  talk(`bonnie: Clyde, W.D. is hiding in the back of our car! I can see his boot!
   clyde: W.D., come out of there.
   wd_jones: Please don't send me home! I'll do everything you say!`),
  label('ride'),
  go('west_dallas_store','Bring your friend Nell her Christmas present',{inVehicle:true,checkpoint:true}),
  st('deliver',{item:'chocolates',at:'west_dallas_store',objective:'Put the peppermints on Nell\'s doorstep',spawn:[thing('parcel','chocolates',R('west_dallas_store',-4,3),'Present for Nell')],say:`wd_jones: Everybody in Dallas talks about you, Bonnie. What's it like to be famous?
   bonnie: It isn't nice, W.D. We can't sleep in a bed, and I can't see my mother at Christmas.`}),
  st('minigame',{game:'shooting_gallery',opts:{difficulty:1,targets:'bottles'},objective:'W.D. wants to see how well Clyde can shoot. Hit the bottles on the fence'}),
  cut('',[
   shot('hoover_camp',[-12,2.4,18],'hoover_camp',5,`clyde: We need a second car, W.D., and you can help me. There's a Model A over there with the key in it. Get in, start it, and drive behind us.
    wd_jones: I'll do it, Clyde. You'll see.`,{to:[4,0,-4]})],{teleport:'hoover_camp',music:'tension',spawn:[parked('jessup_car','ford_model_a','hoover_camp',24,{color:0x5a5f66}),ped('wd2','wd_jones',R('hoover_camp',10,3),{name:'W.D. Jones',faction:'gang',essential:true})]}),
  st('follow',{key:'wd2',path:[R('hoover_camp',14,3),R('hoover_camp',20,3)],min:2,max:20,objective:'W.D. is frightened. Go to the car with him',say:`wd_jones: It won't start, Clyde! I've tried everything!`}),
  st('minigame',{game:'hotwire',opts:{difficulty:2,timeLimit:20},objective:'Get in and start the car yourself'}),
  cut('',[
   shot('hoover_camp',[10,1.7,14],'@jessup',4,`jessup: Hey! That's my car! Get out of it!`,{fov:36}),
   shot('@jessup',[1,1.5,1.8],'@jessup',4,`clyde: Get back, mister! Get off the car, or you'll get hurt!
    jessup: Please don't take it! My wife and the baby need it!`,{near:'hoover_camp',fov:28}),
   shot('hoover_camp',[-20,10,30],'hoover_camp',4,'',{lookUp:1})],{flash:'gunshot',spawn:[ped('jessup','man_town',R('hoover_camp',22,5),{name:'Dale Jessup',behavior:'scripted',essential:true})],place:[act('jessup',R('hoover_camp',24,4),'clyde','talk')]}),
  st('escape',{heatBelow:1,heat:3,objective:'The man has been shot. Drive away with W.D.',music:'chase',checkpoint:true,say:`wd_jones: Is he dead, Clyde? We both had our guns out. Was it me? Did I shoot him?
   clyde: I don't know, W.D. Look at the road, not at me.`}),
  use(B('cotton_gin',0,10),'Look under the car seat','Stop behind the cotton gin and look at the car',{hold:2,music:'sorrow'}),
  talk(`clyde: There's a baby's rattle under the seat, with a ribbon round it. It was a Christmas present.
   wd_jones: I want to go home, Clyde. I want to go home to my mother.
   clyde: You can't go home now. The man is dead, and people saw you. They'll look for you, the same as they look for us.
   wd_jones: But I only wanted to drive a car!`),
  talk(`bonnie: That man's wife will look for this rattle. She'll search the whole house for it.
   wd_jones: Can't we take it back to her? We can't bring him back, but we could bring that back.
   clyde: It's dangerous, W.D. The police are at the house. But I'd like to do it.`),
  pick('What do you do with the rattle?',[
   ['return','Drive back, and leave it where the man\'s wife will find it','give_back',{st_returned_rattle:true},{sympathy:4}],
   ['keep','Leave it in the car, and burn the car so that nobody finds fingerprints','burn',{st_burned_rattle:true},{sympathy:-3}]]),
  label('give_back'),use(F('hoover_camp',4,6),'Put it on the doorstep','There are neighbours at the house. You could throw the rattle over the fence. Or take your hat off, and walk up to them',{hold:2,music:'sorrow',spawn:[ped('mourner','woman_town',F('hoover_camp',-6,12),{name:'Neighbour',count:2,spread:8})],say:`mourner_0: Did you work with Dale?
   clyde: No, ma'am. I found this on the road.
   mourner_1: That's the rattle for the baby! Dale bought it yesterday! Where did you find it?
   clyde: On the road, ma'am. I'm very sorry for you.
   mourner_0: Did you see the men who shot him?
   clyde: Yes, ma'am. One of them was still a boy. He was crying.`}),jump('close'),
  label('burn'),st('destroy',{keys:['jessup_car'],objective:'Burn the car',spawn:[thing('can','jerrycan',B('cotton_gin',4,10),'Can of gasoline')]}),
  label('close'),
  cut('',[shot('@bonnie',[.8,1.4,1.5],'@bonnie',6,`bonnie: W.D. has cried himself to sleep. He's only a child, Clyde.
    bonnie: We should have left him in Dallas this morning. Then that man would still be alive.
    clyde: I know. It's my fault.`,{near:'cotton_gin',fov:30})],{music:'sorrow'})],
 rewards:{money:0,sympathy:-7,fame:10,items:{},unlock:{flags:{st_wd_joined:true,gang_wd_jones:true}}},medals:[{id:'nomore',text:'Do not hurt anybody else',test:'noKills'},{id:'drive',text:'Do not wreck a car',test:'vehicleHealth>70'}],
 news:{headline:'YOUNG FATHER SHOT ON CHRISTMAS DAY',body:'Dale Jessup, 27, was shot dead on Christmas Day when he tried to stop two men from stealing his car. He leaves a wife and a baby.'}}),

mission(C,'st_12_red_lamp','The Lamp in the Window','6 January 1933','st_11_christmas_boy',{
 blurb:'A lamp in Nell\'s window tells Clyde that it is safe to visit her. He wants to ask her for news of Raymond.',
 setup:{hour:23,weather:'fog',heat:0,character:'clyde',companions:['wd_jones'],teleport:'west_dallas_church',weapons:{shotgun:18,colt45:28}},
 stages:[
  talk(`clyde: I want to ask Nell if there's any news of Raymond. Bonnie, drive round the block with W.D., and pick me up here in five minutes.
   bonnie: How do you know that there are no police in the house?
   clyde: Nell puts a lamp in the window when it's safe. The lamp is on, so I can go in.
   wd_jones: But what if the police have put the lamp there?
   clyde: Then you'll hear shooting, and you come and get me.`,{spawn:[parked('block_car','ford_v8_b400','west_dallas_church',10)]}),
  go(R('west_dallas_store',-40),'Walk to Nell\'s store',{onFoot:true,music:'tension'}),
  st('photograph',{at:F('west_dallas_store',0,0),objective:'Look at the window carefully before you go in',say:`clyde: The lamp is on. But the curtain is closed, and Nell never closes that curtain. Something is wrong.`}),
  pick('The police may be in the house.',[
   ['back','Go round to the back of the house and look','alley',{st_lamp_alley:true}],
   ['knock','Go to the front door and knock. Nell is a friend','porch',{st_lamp_porch:true}]]),
  label('alley'),st('sneak',{at:B('west_dallas_store',2,4),detectors:['yard_man'],objective:'Go to the back of the house quietly',spawn:[ped('yard_man','deputy',B('west_dallas_store',-7,8),{name:'Deputy',behavior:'guard',faction:'police'})]}),jump('trap'),
  label('porch'),go(F('west_dallas_store',0,2),'Go up to the front door',{onFoot:true}),
  label('trap'),
  cut('',[shot('west_dallas_store',[4,1.6,7],'@nell',3.5,`nell: Don't come in, Clyde! The police are here!`,{fov:30,to:[-1,0,-1]}),
   shot('west_dallas_store',[-10,2,12],'west_dallas_store',3,'',{fov:40})],{flash:'gunshot',music:'shootout',spawn:[who('nell','Nell Ortega','woman_town',I('west_dallas_store',1,2),'nell_ortega',{behavior:'cower'}),law('trap',F('west_dallas_store',10,8),{count:3,spread:6,name:'Deputy'})]}),
  ...branch([['st_lamp_alley',st('survive',{seconds:18,objective:'It is a trap, but you are behind the policemen. Fight your way to the river',heat:3,failIf:[{dead:'nell'}]})]],
   [st('survive',{seconds:38,objective:'It is a trap, and the policemen are shooting at you. Fight your way to the river',heat:3,failIf:[{dead:'nell'}],spawn:[law('porch_law',F('west_dallas_store',-10,10),{count:2,spread:4,weapon:'shotgun'})]})]),
  st('sneak',{at:F('parker_house',10,18),detectors:['trap_0','trap_1','trap_2'],objective:'Escape into the fog between the houses',checkpoint:true}),
  swap('bonnie',{objective:'Bonnie has heard the shots. She has to find Clyde'}),
  st('enter',{vehicle:'block_car',objective:'Bonnie, take the steering wheel',teleport:'west_dallas_church',say:`wd_jones: Clyde told us to keep driving round the block!
   bonnie: That was before the shooting! We're going to get him!`}),
  st('rescue',{key:'clyde',at:R('parker_house',20),objective:'Drive into the fog and find Clyde before the police do',timeLimit:150,music:'chase'}),
  st('race',{checkpoints:way('parker_house','grapevine_road',[.12,.24,.36,.48,.6]),laps:1,rivals:[],inVehicle:true,timeLimit:190,objective:'The headlights must stay off, and in the fog Bonnie cannot see the road. W.D. is lying on the side of the car and tells her where the road ends. Drive to the river',music:'tension',failIf:[{vehicleDestroyed:'block_car'}],onFail:{heat:2,flags:{st_fog_slow:true}},say:`wd_jones: You're too far to the right, Bonnie! That's grass! Go left!
   bonnie: Is this better? I can't see anything!
   wd_jones: Yes, that's the road! But there's a policeman with a lamp in front of us!
   bonnie: Then be quiet. I'll turn off the engine and roll past him.`}),
  ...branch([['st_fog_slow',talk(`Voice in the fog: You there, in the car! Why don't you have your lights on?
   bonnie: Why don't you put out your lamp, Officer? They'll see you!
   Voice in the fog: You're right, ma'am. I'm sorry.`)]]),
  cut('',[shot('grapevine_road',[-7,1.8,9],'@clyde',5,`clyde: One of the policemen came round the house towards me. I thought that he had a gun in his hand, and I shot him. It was only his hat.
    bonnie: Is he dead, Clyde?
    clyde: Yes. In Grapevine and Stringtown it was Raymond who fired. This time it was me.`,{fov:32,to:[2,0,-2]}),
   shot('@wd_jones',[.8,1.4,1.5],'@wd_jones',4,`wd_jones: Shall I drive, Clyde? Your hands are shaking.`,{near:'grapevine_road',fov:32})],{music:'sorrow',teleport:'grapevine_road',place:[act('wd_jones',R('grapevine_road',4,2),'clyde')]}),
  jump('teller','st_teller_paid'),
  talk(`bonnie: How did the police know about the lamp?
   clyde: From Captain Teller. I refused to pay him last year, and now he sells everything that he knows about me.`),jump('end'),
  label('teller'),talk(`bonnie: But you paid Captain Teller so that he would leave us alone!
   clyde: He took my money, and then somebody gave him more. I'll never trust a policeman again.`),
  label('end'),
  pick('The police know all your friends in Dallas now. You cannot stay here.',[
   ['write','Bonnie writes a letter to the wife of the dead policeman, but does not send it','',{st_unsent_letter:true}],
   ['drive','Drive away','',{}]]),
  go('state_line_store','Drive north, out of Texas. Clyde\'s brother Buck will be let out of prison in the spring',{inVehicle:true,music:'explore'})],
 rewards:{money:0,sympathy:-6,fame:12,items:{bandage:1},unlock:{weapons:['shotgun'],flags:{st_no_home:true}}},medals:[{id:'quickwheel',text:'Finish in under ten minutes',test:'time<600'},{id:'whole',text:'Come out unhurt',test:'noDamage'}],
 news:{headline:'DEPUTY SLAIN AT WEST DALLAS STAKE-OUT',body:'Deputy Martin Oakes, 51, was shot dead on Friday night. He and other policemen were waiting in a house in West Dallas for a friend of Clyde Barrow.'}}),
];
