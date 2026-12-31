// Chapter 2, Running. August 1932 to January 1933.
import {branch,F,I,B,R,RH,way,on,carOn,shot,cut,act,go,talk,pick,use,st,label,jump,swap,ped,who,car,parked,thing,prop,law,mission,giver} from './_story_kit.js';
const C='2. Running';
export default [
mission(C,'st_07_aunt_nettie','Peach Ice Cream','14 August 1932','st_06_stringtown',{
 blurb:'Bonnie\'s aunt lives at the edge of the dust. She has peaches, a hand-cranked freezer, and a deputy with a good memory for licence plates.',
 setup:{hour:9,weather:'heat',heat:0,character:'clyde',teleport:'boise_store',weapons:{shotgun:12,revolver:18}},
 stages:[
  cut('14 August 1932',[
   shot('dust_farm',[-24,3,30],'dust_farm',5,`nettie: They're newlyweds. That's what she said, so that's what I'll say if I'm asked.`,{to:[10,0,-6]}),
   shot('@nettie',[.8,1.5,1.7],'@bonnie',5,`nettie: Bonnie Parker, you're thin. Is he feeding you? Son, are you feeding her?
    clyde: Yes ma'am. Mostly out of cans.
    nettie: We'll see about that. I want ice, a sack of sugar and no arguments.`,{near:'dust_farm',fov:34})],
   {music:'town',teleport:'dust_farm',spawn:[who('nettie','Aunt Nettie','woman_town',F('dust_farm',2,3),null),parked('aunt_car','ford_v8_b400','boise_store',12)],place:[act('bonnie',F('dust_farm',0,5),'nettie'),act('clyde',F('dust_farm',-2,6),'nettie')]}),
  st('buy',{teleport:'boise_store',item:'groceries',count:1,at:'boise_store',objective:'Buy sugar and ice at the Cimarron Mercantile',spawn:[who('hattie','Hattie Yoder','woman_town',I('boise_store',0,-2),'hattie_yoder')],say:`hattie: Out of town plates. We don't get many who come IN.`}),
  st('enter',{vehicle:'aunt_car',objective:'Get the ice back before it is water'}),
  go('dust_farm','Drive out to Aunt Nettie\'s farm. It is a hundred and four, and it is dripping on the seat',{inVehicle:true,timeLimit:150,checkpoint:true,onFail:{flags:{st_ice_melted:true}},say:`clyde: Newlyweds.
   bonnie: She asked. It was that or Presbyterians.`}),
  ...branch([['st_ice_melted',talk(`nettie: That's not ice. That's a wet sack.
   clyde: It was ice in town, ma'am.
   nettie: So was my wedding cake. There's a lump left here the size of a hymn book. Crank fast.`)]]),
  st('minigame',{game:'arm_wrestle',opts:{opponent:'The ice cream freezer',difficulty:1},objective:'Crank the freezer. It fights back'}),
  cut('',[shot('@nance',[-3,1.6,6],'@nance',4,`nance: Morning, folks. Whose V8 is that? She's a beauty. I only ask because there's a fella in Dallas asking too.`,{near:'dust_farm',fov:36,to:[1.4,0,-1.5]}),
   shot('@bonnie',[.7,1.5,1.5],'@bonnie',4,`bonnie: The boys are getting dressed, Deputy. Won't you have some ice cream while you wait?`,{near:'dust_farm',fov:30})],
   {music:'tension',spawn:[ped('nance','deputy',F('dust_farm',-5,12),{name:'Deputy Joe Nance',faction:'civilian',essential:true})]}),
  swap('bonnie',{objective:'Keep him talking while Clyde goes out the back'}),
  pick('Deputy Nance has taken off his hat. He has a sunburn line like a chalk mark.',[
   ['flirt','"Did you grow that moustache on purpose?"','',{st_nance_teased:true}],
   ['peaches','Ask him about the drought, and mean it','',{st_nance_listened:true},{sympathy:1}]]),
  swap('clyde'),
  st('hold_up',{key:'nance',objective:'Get the drop on the deputy. Do not hurt him',failIf:[{dead:'nance'}],say:`clyde: Hands, please, Deputy. That's fine. Now the belt.
   nance: I hadn't finished my ice cream.`}),
  talk(`nettie: Clyde Barrow! In my YARD!
   bonnie: We're so sorry, Aunt Nettie. It was lovely ice cream.
   nettie: Newlyweds! I'll give you newlyweds!`),
  st('escort',{key:'nance',at:R('boise_church',0,2),objective:'Put him in the back seat and go',inVehicle:true,checkpoint:true,weather:'duststorm',failIf:[{dead:'nance'},{vehicleDestroyed:'aunt_car'}],say:`nance: That's not weather. That's Kansas coming. Roll your window up, Miss.
   clyde: I can't see the road.
   nance: Fence posts. Count them on your left. When they stop, so do you.`}),
  st('minigame',{game:'race',opts:{mode:'blind',difficulty:1},objective:'Hold the road by the fence posts'}),
  talk(`nance: Turn at the steeple. ...You know, you could've put me out in that.
   clyde: You could've sent us in the ditch.
   nance: I'm IN the car.
   Radio announcer: ...the body of Deputy Joe Nance has been found beside the Dallas road, shot twice...
   nance: Well, that's going to worry my wife.
   bonnie: Clyde, stop at a telephone.`),
  pick('He has a wife named Dorothy and it is four hundred miles of dust home.',[
   ['fare','Give him bus fare and let him telephone from the depot','fare',{st_deputy_home:true},{money:-3,sympathy:6}],
   ['tie','Leave him tied, loosely, where he will be found by dark','tied',{st_deputy_tied:true},{sympathy:1}]]),
  label('fare'),go('relief_camp','Drive him to the camp. There is a telephone in the nurse\'s tent',{inVehicle:true}),
  talk(`nance: I'll have to tell them which way you went.
   clyde: Tell them.
   nance: Which way did you go?
   clyde: Which way would you like?
   nance: ...You want some advice? Sell the car. It isn't you they notice. It's that beautiful car.`),jump('done'),
  label('tied'),go('boise_church','Pull up behind the tabernacle',{inVehicle:true}),
  use('@nance','Tie his wrists','Tie him, and not too tight',{hold:2,say:`nance: Granny knot. I'll be out of that in ten minutes.
   clyde: Take twenty.`}),
  label('done'),
  cut('',[shot('boise_store',[-14,5,22],'boise_store',5,`bonnie: He said thank you. Did you notice? We kidnapped a policeman and he said thank you.
    clyde: Did you get any of that ice cream?
    bonnie: I had it on my shoe.`,{to:[6,0,-4]})],{music:'explore'})],
 rewards:{money:0,sympathy:3,fame:8,items:{sandwich:2},unlock:{flags:{st_aunt:true}}},medals:[{id:'softly',text:'Nobody hurt',test:'noKills'},{id:'car',text:'Keep the Ford pretty',test:'vehicleHealth>70'}],
 news:{headline:'DEPUTY BACK FROM THE DEAD',body:'Deputy Joe Nance, whose murder was widely reported, telephoned his wife on Sunday to ask what was for supper. "They were all right," he said of his captors. "She talks and he drives."'}}),

mission(C,'st_08_birthday','Twenty-Two','1 October 1932','st_07_aunt_nettie',{
 blurb:'Bonnie has a birthday, no address, and one clean dress. Clyde means to do something about it.',
 setup:{hour:8,weather:'fog',heat:0,character:'clyde',teleport:'ozark_cabin'},
 stages:[
  cut('1 October 1932',[
   shot('ozark_cabin',[-16,3,22],'ozark_cabin',5,`clyde: That's nineteen nights we've slept in this Ford. You only complained the once, and that was to the Ford.`,{to:[6,0,-5]}),
   shot('@bonnie',[.6,1.2,1.4],'@bonnie',4,`bonnie: What's today?
    clyde: Saturday.
    bonnie: That's all it is?
    clyde: Far as I heard.`,{near:'ozark_cabin',fov:32})],{music:'romance',spawn:[parked('home_ford','ford_v8_sedan','ozark_cabin',10)]}),
  st('minigame',{game:'fishing',opts:{difficulty:1},objective:'Catch breakfast before she is properly awake'}),
  talk(`bonnie: You caught that?
   clyde: With my own hands. And a hook.
   bonnie: It's looking at me, Clyde.`),
  pick('She has her back to you, washing at the creek. What does a person get Bonnie Parker?',[
   ['typewriter','A typewriter. She is tired of pencils','type',{st_gift_typewriter:true}],
   ['shoes','Red shoes. To make up for the ones in the mud','shoes',{st_gift_shoes:true}]]),
  label('type'),go('fayetteville_store','Drive down to Brown\'s Grocery. There is a portable in the office',{checkpoint:true}),
  st('sneak',{at:I('fayetteville_store',3,-5),detectors:['brown'],objective:'Get into the office behind the shop',spawn:[ped('brown','man_town',I('fayetteville_store',-2,-2),{name:'Mr. Brown',behavior:'work',essential:true}),thing('gift_t','typewriter',I('fayetteville_store',3,-6),'Portable typewriter')],failIf:[{kills:1}]}),
  st('collect',{keys:['gift_t'],objective:'Take the typewriter. Leave ten dollars on the desk',onDone:{money:-10}}),jump('spa'),
  label('shoes'),go('fayetteville_store','Drive down to Brown\'s Grocery and Dry Goods',{checkpoint:true}),
  use('@clerk','Ask about the red shoes','Buy the shoes in the window',{hold:1,spawn:[ped('clerk','woman_town',I('fayetteville_store',0,-2),{name:'Shop girl',behavior:'work',essential:true}),thing('gift_s','flowers',I('fayetteville_store',2,-3),'Red shoes, size three')]}),
  talk(`clerk: Size three? Is she a little girl?
   clyde: No ma'am. She's a very small giant.`,{with:'clerk'}),
  st('collect',{keys:['gift_s'],objective:'Take the shoes. Pay the girl',onDone:{money:-6}}),
  label('spa'),
  go('hot_springs','Pick up Bonnie and take her to the bathhouse at Hot Springs',{inVehicle:true,checkpoint:true,weather:'clear',say:`bonnie: Where are we going?
   clyde: Out of the way.
   bonnie: We're always out of the way.
   clyde: This one's got towels.`}),
  swap('bonnie'),
  cut('',[shot('hot_springs',[-16,4,26],'hot_springs',5,`bonnie: Clyde. That's a doorman.
    clyde: Then you'd better let him get the door.`,{to:[8,0,-8],lookUp:4})],{spawn:[ped('matron','woman_town',I('hot_springs',0,-3),{name:'Matron Fairweather',behavior:'work',essential:true}),ped('colonel','banker',I('hot_springs',-4,1),{name:'Colonel Beauregard Hale',behavior:'sit',essential:true})]}),
  pick('The matron looks at the dust on your hem. "And you are?"',[
   ['actress','"Miss Vivian Lamarr, of the pictures. I\'m travelling quietly."','',{st_vivian:true}],
   ['bride','"Mrs. Jack Sale. We\'re on our honeymoon and he\'s run us through every puddle in Arkansas."','',{st_honeymoon:true}],
   ['honest','"Dirty. And I can pay."','',{st_paid_bath:true},{sympathy:2,money:-1}]]),
  st('wait',{seconds:12,objective:'Hot water. As much as you like',music:'romance',say:`bonnie: If I'm not out by Christmas, leave a wreath.`}),
  st('minigame',{game:'poker',opts:{stake:5,opponent:'Colonel Hale',difficulty:1},objective:'The Colonel in the lounge thinks ladies cannot play poker'}),
  talk(`colonel: You've cleaned me out, my dear, and I believe I enjoyed it. You put me in mind of that Parker girl in the newspapers.
   bonnie: I hear she's taller.
   colonel: I hear she smokes cigars.
   bonnie: People will say anything.`,{with:'colonel'}),
  ...branch([['st_vivian',[talk(`matron: Miss Lamarr! They're all in the music room. I took the liberty.
   bonnie: Of what?
   matron: Of announcing you.
   bonnie: Clyde. Get your saxophone. I'm going to recite, and I don't know what.`),
  st('minigame',{game:'sax',opts:{song:'sheets_and_sky',tempo:66},objective:'Forty guests in wicker chairs. Cover for Miss Lamarr until she thinks of a second verse'}),
  talk(`colonel: Brava! I saw you in "The Desert Bride"!
   bonnie: Did you? ...What was I like?`)]],
   ['st_honeymoon',[talk(`Hotel photographer: Hold that, Mrs. Sale! Lovely! That's for the bridal page!
   clyde: What bridal page?
   Hotel photographer: The Sentinel's. Saturday. Your people will be so surprised.`),
  st('collect',{keys:['plate_glass'],objective:'He has left the plate on the desk and gone for a carbon. Get it before Saturday does',timeLimit:45,onFail:{flags:{st_bridal_page:true},fame:4},spawn:[{...thing('plate_glass','camera_film',I('hot_springs',4,4),'Photographic plate, still wet'),quest:true}]})]]],
   [talk(`Laundress: Sit down, honey. Nobody pays to come round the back, and nobody has to be anybody here, either.
   bonnie: That's the nicest thing anyone's said to me since August.
   Laundress: There's a house detective gone to look at your car. Your dress is dry. I'd use the coal door.`),
  go(B('hot_springs',-6,8),'Out by the coal door, in a clean dress',{onFoot:true})]),
  jump('dressed','st_paid_bath'),
  cut('',[shot('@matron',[.8,1.5,1.7],'@matron',5,`bonnie: Where's my dress?
    matron: In the wash, madam. We could not tell what colour it was meant to be.
    bonnie: Clyde. That man by the desk is looking at a piece of paper, and then he's looking at you.`,{near:'hot_springs',fov:32})],{music:'tension',spawn:[ped('teasdale','guard',I('hot_springs',2,5),{name:'Mr. Teasdale, house detective',behavior:'wander',faction:'civilian'})]}),
  st('collect',{keys:['wet_dress'],objective:'Wanted in three states, in two bathrobes. The dress is on the line behind the boiler house',checkpoint:true,spawn:[{...thing('wet_dress','bandana',B('hot_springs',6,8),'The one clean dress, still wet'),quest:true}]}),
  st('sneak',{at:R('hot_springs',14,4),detectors:['teasdale'],radius:8,objective:'Get to the car. Slippers do not run',failIf:[{detected:true}],onFail:{flags:{st_robe_run:true},heat:1}}),
  ...branch([['st_robe_run',[talk(`teasdale: Those robes are the property of the establishment!
   bonnie: SEND US THE BILL!`),st('enter',{vehicle:'any',timeLimit:30,objective:'The fastest bathrobes in Arkansas. Into a car. Any car. Not the hearse',music:'chase',onFail:{fame:3}})]]],[talk(`clyde: All the jobs they say I've done, and I never had a getaway with a draught like this one.
   bonnie: Don't look back. I'm changing.`)]),
  label('dressed'),
  st('escort',{key:'clyde',at:'stringtown_dance',objective:'Clyde has one more place to stop. He will not say where',inVehicle:true,checkpoint:true,say:`clyde: Not here. I thought I could, but not here.
   bonnie: Is this the place?
   clyde: That's where he stood.
   bonnie: Then we'll just sit a minute.`}),
  cut('',[shot('@bonnie',[1.1,1.4,1.7],'@clyde',5,`clyde: It isn't wrapped. I've got nowhere to keep wrapping.`,{near:'stringtown_dance',fov:30}),
   shot('@bonnie',[-.5,1.45,1.3],'@bonnie',5,`bonnie: You remembered.
    clyde: I've had it written on the inside of my hat since August.
    bonnie: I thought I'd die old and forgotten, at twenty-two.`,{near:'stringtown_dance',fov:26,to:[0,0,-.2]}),
   shot('stringtown_dance',[-26,9,34],'stringtown_dance',6,'',{to:[-6,4,8]})],{music:'romance',place:[act('bonnie',F('stringtown_dance',-1,8),'clyde','dance'),act('clyde',F('stringtown_dance',0,8),'bonnie','dance')]}),
  st('minigame',{game:'poem',opts:{theme:'birthday',lines:4},objective:'Four lines, for the year. He has lent her his back to write on'}),
  talk(`clyde: What's it say?
   bonnie: It says hold still.`)],
 rewards:{money:6,sympathy:2,fame:0,items:{bandage:2},unlock:{safehouses:['ozark_cabin'],flags:{st_birthday:true}}},medals:[{id:'gent',text:'Not one shot fired in anger',test:'noKills'},{id:'unseen',text:'Never cause a scene',test:'stealth'}]}),

mission(C,'st_09_cotton_rows','The Cotton Rows','12 November 1932','st_08_birthday',{
 blurb:'Clyde has started driving south at night without saying why. Tonight Bonnie makes him stop the car.',
 setup:{hour:5,weather:'fog',heat:0,character:'clyde',teleport:'huntsville_diner'},
 stages:[
  cut('12 November 1932',[
   shot('huntsville_diner',[-9,2,13],'huntsville_diner',4,`Radio announcer: ...Raymond Hamilton, nineteen, taken without resistance at a skating rink. The sentences come to two hundred and sixty-three years...`,{to:[3,0,-2]}),
   shot('@bonnie',[.8,1.4,1.5],'@clyde',5,`bonnie: They'll send him to the farm.
    clyde: Yes.
    bonnie: That's where we keep driving to. Isn't it? Every third night. You turn round at the same mailbox.
    clyde: I wanted to see if I could go past it.`,{near:'huntsville_diner',fov:32})],{music:'sorrow',spawn:[parked('night_ford','ford_v8_b400','huntsville_diner',12)]}),
  st('enter',{vehicle:'night_ford',objective:'Drive to the farm road'}),
  go(R('eastham_farm',-80),'Go past the mailbox',{inVehicle:true,checkpoint:true}),
  cut('What he remembers',[
   shot('eastham_farm',[-50,9,60],'eastham_farm',5,`clyde: They'd have us out before it was light, like now. You run to the field. It's two miles and you run it. The guards are on horses.`,{to:[20,-4,-10],lookUp:2}),
   shot('@capn',[1.4,2,3],'@capn',4,`capn: Two hundred pounds a day, Barrow. A child could pick it. I've SEEN a child pick it.`,{near:'eastham_farm',fov:36})],
   {grade:'sepia',weather:'fog',teleport:'eastham_farm',outfit:{clyde:'convict'},spawn:[ped('capn','guard',F('eastham_farm',10,34),{name:'Captain of the line',faction:'civilian',essential:true}),ped('con','worker',F('eastham_farm',-6,46),{name:'Convict',count:4,spread:16,behavior:'work',essential:true}),ped('old_aubrey','worker',F('eastham_farm',2,50),{name:'Aubrey, a lifer',essential:true}),ped('fell_boy','drifter',F('eastham_farm',-14,58),{name:'New boy',behavior:'cower',essential:true}),thing('sack','satchel',F('eastham_farm',-18,40),'Full cotton sack'),thing('sack2','satchel',F('eastham_farm',0,62),'Full cotton sack'),thing('sack3','satchel',F('eastham_farm',16,54),'Full cotton sack'),thing('water','coca_cola',F('eastham_farm',22,36),'Tin of water')]}),
  st('collect',{keys:['sack','sack2','sack3'],objective:'Pick your weight before the whistle',timeLimit:150,disarm:true}),
  talk(`old_aubrey: Don't look up when he's talking. And don't look down, neither. Look at his hat.
   clyde: How long have you been here?
   old_aubrey: What year is it? No, don't tell me. I like it as a surprise.`,{with:'old_aubrey'}),
  pick('The new boy has gone down in the row. The captain has the only water, and he is watching you see it.',[
   ['water','Take the boy the water','water',{st_gave_water:true}],
   ['sack','Keep picking. Put your own cotton in his sack','cotton',{st_gave_cotton:true}]]),
  label('water'),st('collect',{keys:['water'],objective:'Take the captain\'s water tin'}),
  st('sneak',{at:{spawn:'fell_boy'},detectors:['capn'],objective:'Get it to him along the row without being seen',failIf:[{detected:true}],onFail:{flags:{st_took_the_bat:true}}}),
  use('@fell_boy','Hold his head up','Give him the water',{hold:2,say:`fell_boy: You'll get the bat for that.
   clyde: I'll get it for something.`}),
  ...branch([['st_took_the_bat',cut('',[shot('@capn',[1.2,1.6,2.4],'@capn',5,`capn: Barrow. Leave that where it is and walk over here. Slow. I want them all to have time to look up.`,{near:'eastham_farm',fov:32}),shot('eastham_farm',[-30,12,50],'eastham_farm',4,`old_aubrey: Look at his hat, son. Just look at his hat.`,{lookUp:1})],{flash:'white',music:'sorrow'})]]),
  jump('night'),
  label('cotton'),use('@fell_boy','Fill his sack','Tip your cotton into his',{hold:3,say:`fell_boy: That's yours.
   clyde: It's the State of Texas's. We're only moving it about.`}),
  label('night'),
  cut('',[shot('eastham_farm',[5,1.5,9],'@old_aubrey',5,`old_aubrey: There's a man in the tank at night the guards don't see. Boys come in here singing and in a month they don't talk.
    old_aubrey: I'm in for life. You're not. You understand what I'm saying to you? Whatever happens tonight, I did it.`,{fov:30,to:[-1,0,-2]}),
   shot('@clyde',[.5,1.5,1.2],'@clyde',5,`clyde: He never said why. I asked him, after. He said he hadn't anything planned.`,{near:'eastham_farm',fov:26})],{music:'tension'}),
  st('sneak',{at:B('eastham_farm',-10,10),detectors:['tank_guard'],objective:'The tank, with the lamps out. Cross the yard. Do not be seen',spawn:[ped('tank_guard','guard',F('eastham_farm',0,6),{behavior:'wander',faction:'civilian',essential:true})]}),
  cut('',[shot('eastham_farm',[0,16,34],'eastham_farm',4,`clyde: They counted us and there was one less. Aubrey was washing his hands. Nobody asked twice.`,{to:[0,6,6]}),
   shot('@clyde',[-.7,1.2,1.6],'@clyde',6,`clyde: They got a schoolboy out of me when I went in. I don't know what it was that came out. It had two toes less, and it had your letters.`,{near:'eastham_farm',fov:28,to:[0,.2,-.4]})],{music:'sorrow'}),
  cut('Now',[shot('@clyde',[1.2,1.4,1.7],'@bonnie',6,`bonnie: You never told me.
    clyde: I'm telling you.
    bonnie: What do you want to do about it? Not run. Not get rich. What do you want?
    clyde: I want to come back down this road and open that door.`,{near:'eastham_culvert',fov:32})],{grade:'color',weather:'fog',teleport:'eastham_culvert',outfit:{clyde:'default'}}),
  swap('bonnie',{checkpoint:true}),
  st('sneak',{at:'eastham_culvert',detectors:['rider_0','rider_1'],objective:'Bonnie: get close, count the riders, and find where the work line crosses the ditch',music:'tension',spawn:[ped('rider','guard',R('eastham_culvert',26),{behavior:'wander',count:2,spread:22})],failIf:[{detected:true}]}),
  st('photograph',{at:F('eastham_farm',0,30),objective:'Photograph the gate and the tower'}),
  go('huntsville_diner','Get back to the diner before the shift changes',{inVehicle:true}),
  talk(`bonnie: Two riders. One of them sleeps. The line crosses at the culvert because the bridge is rotten. And the towers can't see the ditch when there's fog.
   clyde: You got all that?
   bonnie: I was a waitress, honey. I can hold six tables in my head.`)],
 rewards:{money:0,sympathy:0,fame:0,items:{camera_film:1},unlock:{flags:{st_eastham_plan:true}}},medals:[{id:'shadow',text:'Never be seen',test:'stealth'},{id:'nohurt',text:'Take no damage',test:'noDamage'}],
 epilogue:'The state investigated its prison farms several times in these years. The transfer Clyde had cut his toes off to get had not been needed: his mother\'s letters to the Governor had already freed him.'}),

mission(C,'st_10_red_beans','Red Beans','10 December 1932','st_09_cotton_rows',{
 giver:giver('Pastor Eli Greer','preacher','west_dallas_church','eli_greer'),
 blurb:'Police sit outside both mothers\' houses, and somebody is listening on the telephone line. But nobody ever suspected a soda bottle.',
 setup:{hour:16.5,weather:'cloudy',heat:0,character:'bonnie',teleport:'west_dallas_church'},
 stages:[
  talk(`greer: Your mother sits in the third pew and looks at the door. I've begun preaching at the door myself.
   bonnie: I can't come to the house, Pastor. There's a car on each end of the street.
   greer: The Lord moves in mysterious ways. The Barrows, I notice, move in Fords.
   clyde: We'll do it the usual way. A bottle. If Mama says she's cooking red beans, they're coming.`,{spawn:[who('greer','Pastor Eli Greer','preacher',F('west_dallas_church',2,3),'eli_greer'),parked('note_car','ford_v8_sedan','west_dallas_church',10),thing('bottle','coca_cola',F('west_dallas_church',-5,4),'Empty soda bottle')]}),
  st('collect',{keys:['bottle'],objective:'Pick up the bottle'}),
  pick('One line goes in the bottle. Where, and when, and nothing a policeman could use.',[
   ['axle','"Where Papa broke the axle in 1924, and said the word." Only a Parker would know','',{st_note_axle:true}],
   ['hymn','"Hymn 212, third verse, after the gin." Pastor Greer supplies the hymn','',{st_note_hymn:true}],
   ['plain','"Sharecropper Row, third dirt road, at dark." So that Mama cannot get lost','',{st_note_plain:true}]]),
  st('enter',{vehicle:'note_car',seat:1,objective:'Get in. Clyde drives, Bonnie throws'}),
  use(R('barrow_station',0),'Throw the bottle','Pass the Barrow station at a crawl and toss the bottle into the yard',{hold:.4,inVehicle:true,radius:14,checkpoint:true,spawn:[who('cumie','Cumie Barrow','woman_town',F('barrow_station',1,2),'cumie_barrow'),ped('stake','deputy',R('barrow_station',-45,5),{name:'Plain-clothes man',faction:'civilian',essential:true}),parked('stake_car','ford_police','barrow_station',-50)],say:`clyde: Not so hard as last time. You broke the window last time.
   bonnie: I was showing off.`}),
  talk(`cumie: HENRY! I believe I'll put on some RED BEANS!
   stake: Smells good, Mrs. Barrow.
   cumie: You haven't got any beans yet, Deputy, so I don't know what it is you're smelling.`,{with:'cumie'}),
  ...branch([['st_note_plain',talk(`bonnie: Clyde, that one's reading it. He's got it out of the bottle and he's READING it.
   clyde: What did you put?
   bonnie: ...I put the road.
   clyde: Then he'll have to be somewhere else tonight. Hold on.`)],['st_note_hymn',talk(`stake: There's a paper in this bottle. "Hymn 212."
   cumie: Well? Sing it, Deputy.`)]],[talk(`stake: "Where Papa broke the axle." What axle?
   cumie: That's what HE said.`)]),
  st('lose',{key:'tail_car',distance:120,objective:'One of them is not as slow as he looks. Shake him off',music:'chase',spawn:[parked('tail_car','ford_model_a','barrow_station',-65,{driver:'tail_man'}),ped('tail_man','deputy',R('barrow_station',-66,5),{name:'Detective',faction:'police',behavior:'drive'})],failIf:[{kills:1}]}),
  cut('',[shot('sharecropper_row',[-18,4,26],'sharecropper_row',5,`emma: Somewhere past the gin, she says. In the dark. As if I were a mail truck.`,{to:[8,0,-6]}),
   shot('@emma',[1,1.5,2],'@bonnie',5,`bonnie: Mama.
    emma: You've got a hole in that stocking. Come here to me.`,{near:'sharecropper_row',fov:32})],
   {music:'romance',teleport:'sharecropper_row',spawn:[who('emma','Emma Parker','woman_town',F('sharecropper_row',3,12),'emma_parker'),ped('billie','woman_town',F('sharecropper_row',5,13),{name:'Billie Jean',essential:true}),who('henry_b','Henry Barrow','farmer',F('sharecropper_row',-4,12),'henry_barrow'),prop('fire','campfire',F('sharecropper_row',0,14)),thing('beans','red_beans',F('sharecropper_row',-3,15),'Pot of red beans'),parked('fam_car','ford_model_a','sharecropper_row',12)],place:[act('bonnie',F('sharecropper_row',2,14),'emma')]}),
  st('collect',{keys:['beans'],objective:'Eat something. That is an order from two mothers',checkpoint:true}),
  use('@emma','Sit with Mama','Talk to Emma',{hold:1}),
  jump('knows','st_told_emma'),
  talk(`emma: How is the cosmetics business?
   bonnie: Mama.
   emma: I telephoned Houston. There isn't a Houston number for a company that doesn't exist. Did you know that? The operator was very kind.
   bonnie: I didn't want you to worry.
   emma: I'd sooner have it than wonder, Bonnie. Any time you like. It doesn't go bad with keeping.
   emma: You're my child. It isn't a tap.`),jump('ask'),
  label('knows'),talk(`emma: You told me he'd die. I've been turning it over. You never said what you'd do, after.
   bonnie: No.
   emma: You heard yourself not say it, though.
   bonnie: Yes, Mama.`),
  label('ask'),
  pick('"Come in with me tonight," Emma says. "Walk into the police station on my arm. They\'d go easy on a girl."',[
   ['cant','"If I walk in, he\'ll come and get me, and they know it."','',{st_emma_cant:true}],
   ['happy','"I\'m happy, Mama. Isn\'t that the awful part?"','',{st_emma_happy:true}]]),
  st('photograph',{key:'emma',objective:'Billie brought the Kodak. Take a picture of Mama'}),
  st('hold_up',{key:'poacher',objective:'Somebody is standing in the tree line with a lantern',music:'tension',spawn:[ped('poacher','farmer',B('sharecropper_row',10,20),{name:'Man in the trees',behavior:'idle'})],failIf:[{dead:'poacher'}]}),
  pick('He is a tenant farmer with a rabbit gun and four children. There is a reward out, and he knows it.',[
   ['pay','Give him twenty dollars and ask him in to supper','',{st_farmer_fed:true},{money:-20,sympathy:6}],
   ['scare','Take the shells out of his gun and send him home','',{},{sympathy:-1}]]),
  go(R('sharecropper_row',70),'Time to go. Do not look back until the bend',{inVehicle:true,music:'sorrow'}),
  talk(`clyde: You looked back.
   bonnie: I looked at the bend.`)],
 rewards:{money:0,sympathy:5,fame:0,items:{red_beans:2,sandwich:2},unlock:{flags:{st_bottle_code:true}}},medals:[{id:'peace',text:'Harm nobody',test:'noKills'},{id:'tidy',text:'Finish in under twelve minutes',test:'time<720'}]}),

mission(C,'st_11_christmas_boy','The Boy Who Came for Christmas','25 December 1932','st_10_red_beans',{
 blurb:'W.D. Jones is sixteen. He has worshipped Clyde since they were neighbours under the viaduct, and he has packed a bag.',
 setup:{hour:5.5,weather:'cloudy',heat:0,character:'clyde',teleport:'wd_camp',weapons:{colt45:28}},
 stages:[
  cut('Christmas Day, 1932. Not light yet',[
   shot('wd_camp',[-15,3,22],'wd_camp',5,'',{to:[6,0,-5]}),
   shot('@wd_jones',[.9,1.5,1.8],'@wd_jones',5,`wd_jones: Mr. Clyde! It's me, it's Dub! We lived under the same wagon!
    clyde: You were this high.
    wd_jones: I been sat here since the church bells. I got a bag packed. I can change a tyre. I don't eat hardly anything.
    bonnie: He's a child, Clyde.
    wd_jones: I'm sixteen!
    bonnie: That's what I said.`,{near:'wd_camp',fov:34})],
   {music:'town',spawn:[ped('wd_jones','wd_jones',F('wd_camp',2,6),{name:'W.D. Jones',faction:'gang',essential:true}),parked('xmas_ford','ford_v8_b400','wd_camp',12),prop('fire','campfire',F('wd_camp',-2,8)),thing('stocking','chocolates',F('wd_camp',-6,5),'Tin of peppermints')]}),
  pick('He is standing very straight.',[
   ['no','"Go home, Dub. Go home and be sixteen."','',{st_wd_refused:true}],
   ['drive','"One ride. You sit in back and you\'re home for dinner."','',{st_wd_ride:true}]]),
  jump('ride','st_wd_ride'),
  st('enter',{vehicle:'xmas_ford',objective:'Leave without him'}),
  talk(`bonnie: Clyde. There's a boot sticking out of the rumble.
   clyde: ...Dub.
   wd_jones: I'm not here!`),
  label('ride'),
  go('west_dallas_store','Take Nell her present on the way',{inVehicle:true,checkpoint:true}),
  st('deliver',{item:'chocolates',at:'west_dallas_store',objective:'Leave the peppermints on Nell\'s step',spawn:[thing('parcel','chocolates',R('west_dallas_store',-4,3),'Parcel for Nell')],say:`wd_jones: What's it like, Miss Bonnie? Being famous?
   bonnie: It's like being cold, Dub, with people pointing.`}),
  st('minigame',{game:'shooting_gallery',opts:{difficulty:1,targets:'bottles'},objective:'W.D. wants to see you shoot. Bottles on a fence, that is all'}),
  cut('',[
   shot('hoover_camp',[-12,2.4,18],'hoover_camp',5,`clyde: You want to be useful? There's a Model A roadster with the keys in. We need a second car. In, start it, follow us. That's all it is.
    wd_jones: That's all it is.`,{to:[4,0,-4]})],{teleport:'hoover_camp',music:'tension',spawn:[parked('jessup_car','ford_model_a','hoover_camp',24,{color:0x5a5f66}),ped('wd2','wd_jones',R('hoover_camp',10,3),{name:'W.D. Jones',faction:'gang',essential:true})]}),
  st('follow',{key:'wd2',path:[R('hoover_camp',14,3),R('hoover_camp',20,3)],min:2,max:20,objective:'Go along with him. He has gone white',say:`wd_jones: It won't catch. Mr. Clyde, it won't catch!`}),
  st('minigame',{game:'hotwire',opts:{difficulty:2,timeLimit:20},objective:'It is flooded. Get in and start it yourself'}),
  cut('',[
   shot('hoover_camp',[10,1.7,14],'@jessup',4,`jessup: Hey! HEY! That's my car! It's CHRISTMAS!`,{fov:36}),
   shot('@jessup',[1,1.5,1.8],'@jessup',4,`clyde: Get back, mister! Get off the running board!
    jessup: My wife's in the- there's a present under the seat-`,{near:'hoover_camp',fov:28}),
   shot('hoover_camp',[-20,10,30],'hoover_camp',4,'',{lookUp:1})],{flash:'gunshot',spawn:[ped('jessup','man_town',R('hoover_camp',22,5),{name:'Dale Jessup',behavior:'scripted',essential:true})],place:[act('jessup',R('hoover_camp',24,4),'clyde','talk')]}),
  st('escape',{heatBelow:1,heat:3,objective:'Get the boy away from here',music:'chase',checkpoint:true,say:`wd_jones: I didn't mean- did I- was it me? Mr. Clyde, was it ME?
   clyde: Look at the road. Dub. Look at the road.`}),
  use(B('cotton_gin',0,10),'Look under the seat','Stop behind the gin. Look at what you stole',{hold:2,music:'sorrow'}),
  talk(`clyde: It's a rattle. It's a baby's rattle, with a ribbon.
   wd_jones: I want to go home.
   clyde: You can't, now. That's what it is. That's all it ever is, Dub. It's a door and it only goes the one way.
   wd_jones: But I only came for the ride.`),
  talk(`bonnie: Somebody's going to look for that. She'll look in the same drawer every day.
   wd_jones: Can't we take it back? If a thing can go one way it can go the other.
   clyde: I took a whole car back once. ...It was harder than taking it.`),
  pick('The rattle weighs nothing at all.',[
   ['return','Drive back. Leave it where the wife will find it','give_back',{st_returned_rattle:true},{sympathy:4}],
   ['keep','Put it back under the seat and burn the car','burn',{st_burned_rattle:true},{sympathy:-3}]]),
  label('give_back'),use(F('hoover_camp',4,6),'Set it on the step','There are women in the yard, and a wreath already. You could throw it over the fence. Take your hat off, and walk up to the house',{hold:2,music:'sorrow',spawn:[ped('mourner','woman_town',F('hoover_camp',-6,12),{name:'Neighbour',count:2,spread:8})],say:`mourner_0: Are you from Dale's work?
   clyde: No ma'am. This was in the road.
   mourner_1: That's... where did you get that? Where did you GET that?
   clyde: It was in the road, ma'am. I'm sorry for your trouble.
   mourner_0: Did you see who they were?
   clyde: ...Yes ma'am. There was a boy.`}),jump('close'),
  label('burn'),st('destroy',{keys:['jessup_car'],objective:'Burn the roadster',spawn:[thing('can','jerrycan',B('cotton_gin',4,10),'Can of gasoline')]}),
  label('close'),
  cut('',[shot('@bonnie',[.8,1.4,1.5],'@bonnie',6,`bonnie: He's asleep. He's got his thumb folded in his fist like a baby does.
    bonnie: We should have thrown him out at the first corner. We should have thrown him out and broken his leg.
    clyde: I know it.`,{near:'cotton_gin',fov:30})],{music:'sorrow'})],
 rewards:{money:0,sympathy:-7,fame:10,items:{},unlock:{flags:{st_wd_joined:true,gang_wd_jones:true}}},medals:[{id:'nomore',text:'No further harm done',test:'noKills'},{id:'drive',text:'Bring a car through it whole',test:'vehicleHealth>70'}],
 news:{headline:'YOUNG FATHER SHOT ON CHRISTMAS DAY',body:'Dale Jessup, 27, a clerk, ran out in his shirtsleeves to save his car. His wife says it was not a very good car.'}}),

mission(C,'st_12_red_lamp','The Lamp in the Window','6 January 1933','st_11_christmas_boy',{
 blurb:'A lamp in Nell\'s front room means the coast is clear. Tonight somebody else has lit it.',
 setup:{hour:23,weather:'fog',heat:0,character:'clyde',companions:['wd_jones'],teleport:'west_dallas_church',weapons:{shotgun:18,colt45:28}},
 stages:[
  talk(`clyde: I walk up, I see if there's word from Raymond, I walk back. Five minutes. Circle the block and keep it in second.
   bonnie: Which window?
   clyde: If the lamp's lit, come in. If it's out, keep walking.
   wd_jones: What if it's lit and it's not supposed to be?
   clyde: Then I'll hear about it.`,{spawn:[parked('block_car','ford_v8_b400','west_dallas_church',10)]}),
  go(R('west_dallas_store',-40),'Walk up to the grocery',{onFoot:true,music:'tension'}),
  st('photograph',{at:F('west_dallas_store',0,0),objective:'Stand in the dark a minute, and look at the window. Look at all of it',say:`clyde: It's lit. ...She's never got that curtain closed. Nell hates that curtain.`}),
  pick('The lamp burns very steadily.',[
   ['back','Go round by the alley','alley',{st_lamp_alley:true}],
   ['knock','Go up and knock. Nell is a friend','porch',{st_lamp_porch:true}]]),
  label('alley'),st('sneak',{at:B('west_dallas_store',2,4),detectors:['yard_man'],objective:'Go round the back, quietly',spawn:[ped('yard_man','deputy',B('west_dallas_store',-7,8),{name:'Deputy',behavior:'guard',faction:'police'})]}),jump('trap'),
  label('porch'),go(F('west_dallas_store',0,2),'Step onto the porch',{onFoot:true}),
  label('trap'),
  cut('',[shot('west_dallas_store',[4,1.6,7],'@nell',3.5,`nell: DON'T COME IN! CLYDE, DON'T-`,{fov:30,to:[-1,0,-1]}),
   shot('west_dallas_store',[-10,2,12],'west_dallas_store',3,'',{fov:40})],{flash:'gunshot',music:'shootout',spawn:[who('nell','Nell Ortega','woman_town',I('west_dallas_store',1,2),'nell_ortega',{behavior:'cower'}),law('trap',F('west_dallas_store',10,8),{count:3,spread:6,name:'Deputy'})]}),
  ...branch([['st_lamp_alley',st('survive',{seconds:18,objective:'It is a trap, and you are behind it. Stay alive and work towards the river',heat:3,failIf:[{dead:'nell'}]})]],
   [st('survive',{seconds:38,objective:'It is a trap, and you are standing on its front step. Stay alive and work towards the river',heat:3,failIf:[{dead:'nell'}],spawn:[law('porch_law',F('west_dallas_store',-10,10),{count:2,spread:4,weapon:'shotgun'})]})]),
  st('sneak',{at:F('parker_house',10,18),detectors:['trap_0','trap_1','trap_2'],objective:'Get into the fog between the houses',checkpoint:true}),
  swap('bonnie',{objective:'Bonnie has heard the shots'}),
  st('enter',{vehicle:'block_car',objective:'Take the wheel, Bonnie',teleport:'west_dallas_church',say:`wd_jones: He said keep circling!
   bonnie: He said a lot of things. Hold on to something!`}),
  st('rescue',{key:'clyde',at:R('parker_house',20),objective:'Drive into the fog and find him before they do',timeLimit:150,music:'chase'}),
  st('race',{checkpoints:way('parker_house','grapevine_road',[.12,.24,.36,.48,.6]),laps:1,rivals:[],inVehicle:true,timeLimit:190,objective:'No lamps, no road, no moon. W.D. is lying along the fender with his hand down, calling out the edge. Drive by ear',music:'tension',failIf:[{vehicleDestroyed:'block_car'}],onFail:{heat:2,flags:{st_fog_slow:true}},say:`wd_jones: Gravel! Gravel! ...Grass! GRASS, Miss Bonnie!
   bonnie: Left or right, Dub? There's two kinds of grass!
   wd_jones: There's a lamp up ahead! It's a law with a lamp!
   bonnie: Then shut your mouth and coast.`}),
  ...branch([['st_fog_slow',talk(`Voice in the fog: You there! In the car! Where's your lights?
   bonnie: Where's YOURS?
   Voice in the fog: ...Sorry, ma'am.`)]]),
  cut('',[shot('grapevine_road',[-7,1.8,9],'@clyde',5,`clyde: There was one of them came round the porch. He had his hat in his hand. He'd only taken it off to fit under the clothes-line.
    bonnie: Don't.
    clyde: I shot him, Bonnie. That one's mine. Nobody else was holding it.`,{fov:32,to:[2,0,-2]}),
   shot('@wd_jones',[.8,1.4,1.5],'@wd_jones',4,`wd_jones: Mr. Clyde? You want me to drive a while?`,{near:'grapevine_road',fov:32})],{music:'sorrow',teleport:'grapevine_road',place:[act('wd_jones',R('grapevine_road',4,2),'clyde')]}),
  jump('teller','st_teller_paid'),
  talk(`bonnie: Who told them about the lamp?
   clyde: Teller. I didn't buy his shoes.`),jump('end'),
  label('teller'),talk(`bonnie: You paid Teller. You said he was a crook who stayed bought.
   clyde: Somebody paid him better. There's always a better pair of shoes.`),
  label('end'),
  pick('It is late, and there is nowhere in Dallas left to go.',[
   ['write','Write to the deputy\'s widow. Do not post it','',{st_unsent_letter:true}],
   ['drive','Just drive','',{}]]),
  go('state_line_store','Head north. Buck gets out in the spring',{inVehicle:true,music:'explore'})],
 rewards:{money:0,sympathy:-6,fame:12,items:{bandage:1},unlock:{weapons:['shotgun'],flags:{st_no_home:true}}},medals:[{id:'quickwheel',text:'Finish in under ten minutes',test:'time<600'},{id:'whole',text:'Come out unhurt',test:'noDamage'}],
 news:{headline:'DEPUTY SLAIN AT WEST DALLAS STAKE-OUT',body:'Deputy Martin Oakes, 51, was killed on a back porch on Friday night. The trap had been laid for another man entirely.'}}),
];
