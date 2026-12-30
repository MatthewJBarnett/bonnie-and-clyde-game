// Met on any road: the drivers, walkers, preachers and frauds of 1932 to 1934.
import {enc,W,ped,res,foe,car,prop,pick,say,go,to,act,take,get,talk,on,st,fork,when,n,L,day} from './_kit.js';
const DRY=['clear','cloudy','heat'];
export default [
// 1-2: the bride, and what became of her
enc('bride_flat','Something Borrowed',W('road',['texas','oklahoma'],{hours:[9,17],weather:DRY,months:[4,5,6,7,8,9]}),
 [ped('bride','woman_town','Verna Lusk'),car('hired','buick_roadster',n('bride',4,0,{snap:'road'}),{locked:true}),prop('case','crate',n('bride',-2,1))],[
 go('bride','A woman in a wedding dress is kicking a car'),
 say('bride: It is flat. I kicked it, and now it is flat and my toe is broken.','bride: The service is at the hour. There are a hundred and ten people in that church, and a ham.','bride: Would you say that looks like an hour\'s work? Say an hour. Say two, if you like.'),
 act('hired','Look at the tyre','See to the wheel',3),
 say('bride: You needn\'t hunt about for the nail. It\'s in my glove. I put it in myself, back at the crossroads.','bride: He isn\'t a bad man. He owns two feed stores. He told my father I was "sound".'),
 ...fork('She is looking up the road and then down it.',
  ['church','Mend it, and say everybody is frightened that morning',{sympathy:1,flags:{enc_bride_married:true}},[act('hired','Fit the spare','Fit the spare wheel',5),say('bride: Well. That\'s that, then.','bride: Thank you. No, I mean it. If I\'d run I would always have thought it was because of a tyre.')]],
  ['depot','Take her to the train',{sympathy:2,flags:{enc_bride_ran:true}},[talk(take('bride','dallas_station','Drive Verna to Union Terminal'),'bride: Is it always this loud in here? I love it.','bride: He\'ll keep the ham. He\'ll be all right, he\'ll have the ham.'),say('bride: I never bought a ticket to anywhere before. The man wants to know where. Isn\'t that a thing to be asked!')]],
  ['keys','Give her the tyre kit and let her choose alone',{sympathy:1,flags:{enc_bride_ran:true}},[say('bride: You\'re the first soul in a year who hasn\'t told me what I want.','bride: Show me which end of that goes on the bolt. Then go away, please, and don\'t look back to see which way I turn.')]])],{weight:3,once:true}),
enc('bride_after','Forty Words a Minute',W('town',['texas'],{near:['dallas_station','dallas_cafe','dallas_paper'],hours:[8,18]}),
 [ped('verna','woman_town','Verna Lusk')],[
 go('verna','Somebody is waving with her whole arm'),
 say('verna: It\'s you! It\'s the tyre people!','verna: I type. Forty words a minute, and eleven of them are right. I have a room with a door, and I shut it whenever I like.','verna: He married my cousin Pauline in the same church. They used the same ham.'),
 on(say('verna: Here. I\'ve carried it about in case. It\'s what I had sewn in the hem that day. I didn\'t need it, so it must be yours.'),{money:15,sympathy:1})],{once:true,requires:{flags:{enc_bride_ran:true}}}),
// 3-5: the family going west, and coming back
enc('haskell_west','Everything but the Stove',W('road',['oklahoma'],{hours:[7,18],weather:DRY,months:[5,6,7,8,9]}),
 [ped('ruth','woman_town','Ruth Haskell'),ped('ames','farmer','Ames Haskell',n('ruth',2,1)),car('jalopy','ford_model_t',n('ruth',4,-1,{snap:'road'})),ped('gran','woman_town','Old Mrs. Haskell',n('ruth',-3,2),{behavior:'sit'}),prop('clock','crate',n('ruth',-3,3))],[
 go('ruth','A loaded Ford is boiling at the roadside'),
 say('ames: She\'s dry. We put the drinking water in her at noon.','ruth: And I said don\'t. Put that in too, when you tell it.','gran: They sold the ground out from under us and let us keep the clock. I\'ve been holding it since Tuesday. It strikes.','ruth: It\'s fourteen hundred miles, somebody told us. He didn\'t say it was all like this.'),
 ...fork('What they lack is water, money, and a reason to think well of strangers.',
  ['water','Fill the radiator',{sympathy:2},[act('jalopy','Pour water into the radiator','Fill it slowly. It spits',5),say('ames: Listen to that. Ruth, listen. That\'s all four.','ruth: He\'s crying about a motor. He never shed a tear about the house.')]],
  ['money','Press ten dollars on them',{money:-10,sympathy:4},[say('ames: I can\'t take it.','ruth: I can.')]],
  ['clock','Buy the clock for twenty. Leave it with them',{money:-20,sympathy:5,flags:{enc_haskell_clock:true}},[say('gran: Sold! And who\'s to carry it?','ruth: They\'ve gone and left it, Mother. They\'ve bought it and left it.','gran: Then we are minding it. That\'s different. A person can sit up straight, minding a thing.')]]),
 on(say('ames: Haskell. From out by Boise City. If you\'re ever in California, well, I expect it\'s not that big.'),{flags:{enc_haskell_met:true}})],{weight:4,once:true}),
enc('haskell_back','The Wrong Side of the Sign',W('road',['oklahoma'],{hours:[7,19],months:[10,11,12,1,2]}),
 [ped('ruth','woman_town','Ruth Haskell'),ped('ames','farmer','Ames Haskell',n('ruth',2,1),{behavior:'sit'}),car('jalopy','ford_model_t',n('ruth',4,-1,{snap:'road'}))],[
 go('ruth','You know that Ford. It is pointing the other way now'),
 say('ruth: There\'s police at the California line. They ask to see fifty dollars. If you haven\'t got it, you\'re a vagrant, and if you have, they ask where you stole it.','ames: We picked peas a while. They don\'t tell you, the peas are lower than you think.','ruth: Old Mrs. Haskell is at Barstow. There\'s a good view.'),
 ...when('enc_haskell_clock',[say('ruth: She said to tell the owner it never missed an hour. It\'s in the back, wrapped up. We minded it.')]),
 ...fork('They have the road behind them and nothing in front.',
  ['camp','Lead them to June Hadley\'s relief camp',{sympathy:3,flags:{enc_haskell_camp:true}},[talk(to('relief_camp','Go ahead of them to the relief camp'),'ames: We\'ll keep your lamp in sight. If we drop back it\'s only the hills.'),say('ruth: It\'s a tent. It\'s a tent with a floor. Ames, come and stand on this.')]],
  ['nora','Send them to the diner. Nora Lyle needs a dishwasher',{sympathy:2,opinion:{nora_lyle:6},flags:{enc_haskell_diner:true}},[say('ruth: Dishes. In hot water? I\'d pay her.')]],
  ['fifty','Give them the fifty dollars',{money:-50,sympathy:6,flags:{enc_haskell_fifty:true}},[say('ames: I said I\'d never set foot out there again.','ruth: That was when we were poor. Turn the car round.')]])],{weight:5,once:true,requires:{flags:{enc_haskell_met:true}}}),
enc('haskell_letter','A Card with a Palm Tree',W('road',['oklahoma','texas','arkansas'],{near:['state_line_store','drive_diner'],hours:[7,18]}),
 [res('earl','worker','Earl Dunaway','earl_dunaway')],[
 go('earl','Earl Dunaway is running after you with a piece of card'),
 say('earl: Hey! It says "To the People in the Fast Car". I get a lot of cars, but I thought, well.','earl: "Ames has steady work with oranges. I have a stove. The clock is wrong now but we like it. R. Haskell."','earl: I didn\'t read it. I only read it because it was a card.'),
 on(act('earl','Take the card','Take the card from Earl',1),{sympathy:2,opinion:{earl_dunaway:5}})],{once:true,requires:{flags:{enc_haskell_fifty:true}}}),
// 6-7: the verse on the fence posts
enc('sign_painter','A Rhyme for Liniment',W('road',['texas','oklahoma','missouri'],{hours:[8,18],weather:DRY}),
 [ped('percy','man_town','Percy Lark'),prop('post_a','fence_post',n('percy',2,0)),prop('post_b','fence_post',n('percy',9,0)),prop('post_c','fence_post',n('percy',16,0)),car('van','truck_flatbed',n('percy',-6,2))],[
 go('percy','A man is swearing at a fence post, in couplets'),
 say('percy: Five boards, forty yards apart, and the fifth has got to land. I have four. I\'ve had four since Tuesday.','percy: "HIS BACK WAS BENT / HIS HEAD WAS SORE / HE CAN\'T RECALL / WHAT HE LIMPED FOR", and then the product. Do you see the difficulty? Nothing rhymes with Dr. Bogle\'s.'),
 ...fork('The fifth board is blank and the brush is wet.',
  ['write','Write him a line',{flags:{enc_sign_verse:true}},[st('minigame',{game:'poem',opts:{difficulty:1,title:'The Fifth Board',lines:['He took one spoon and danced a mile','He has not sat down since, nor cared to smile']},objective:'Finish the rhyme'}),say('percy: It doesn\'t sell a drop. It\'s far too good. I\'ll put it up at once.')]],
  ['truth','Tell him to paint what is in the bottle',{flags:{enc_sign_truth:true}},[say('percy: Turpentine and lamp oil.','percy: "TURPENTINE / AND LAMP OIL". My God. It scans.','percy: They\'ll sack me by Friday. Hold the ladder.')]]),
 act('post_c','Hold the board','Hold the last board straight while he nails it',4),
 on(say('percy: A dollar a board, less paint. No, you have it. I\'ve waited six days to owe somebody for a line.'),{money:4,sympathy:1})],{weight:3,once:true}),
enc('sign_after','Literature',W('road',['texas','oklahoma','missouri'],{hours:[8,18]}),
 [ped('percy','man_town','Percy Lark'),ped('fan','farmer','Man with a bad back',n('percy',2,1))],[
 go('percy','The sign painter has drawn a small crowd'),
 ...when('enc_sign_truth',[say('percy: They sacked me by Thursday. But the turpentine people have been in touch.','fan: I bought it because it was honest. Didn\'t do a thing for me. But it was honest.')],[say('percy: Here\'s the poet! Tell this man you wrote it.','fan: I drove back and read it twice. My wife says it\'s about her brother.')]),
 on(say('percy: I have put you down for ten per cent of the next one. That\'s what it comes to, in full. Don\'t laugh, it\'s more than Milton got.'),{money:10,fame:1})],{once:true,requires:{flags:{enc_sign_verse:true}}}),
enc('sign_honest','An Honest Living',W('road',['texas','oklahoma','missouri'],{hours:[8,18]}),
 [ped('percy','man_town','Percy Lark'),car('van','truck_flatbed',n('percy',5,1))],[
 go('percy','That is the liniment man, in a new hat'),
 say('percy: You ruined me, and I\'ve never eaten so well. A turpentine company saw the sign. They\'d been hoping for years that somebody would mention them.','percy: I paint only true things now. It\'s much quicker. There\'s a dentist at Joplin paying me to write IT WILL HURT.'),
 on(act('van','Take the parcel off the seat','He has something for you in the van',1),{money:10,items:{tyre_kit:1}})],{once:true,requires:{flags:{enc_sign_truth:true}}}),
// 8: hens
enc('hob_hens','Forty Hens, Thirty-Nine',W('road',['missouri','arkansas'],{near:['ozark_still','ozark_cabin','fayetteville_store','joplin'],hours:[7,17],weather:DRY}),
 [res('hob','farmer','Hob Fitch','hob_fitch'),car('truck','truck_moonshine',n('hob',5,1)),pick('hen_a','hen','A hen',n('hob',10,6)),pick('hen_b','hen','A hen',n('hob',-9,8)),pick('hen_c','hen','A hen',n('hob',14,-7)),pick('hen_d','hen','A hen',n('hob',-13,-6)),pick('hen_e','hen','A hen, up a bank',n('hob',4,18)),pick('hen_f','hen','A hen, resigned',n('hob',2,3))],[
 go('hob','There are hens all over the road, and Hob Fitch is under one'),
 say('hob: I swerved for a goose. It\'s the same goose. I swear to you that goose knows the truck.','hob: There\'s forty of \'em, and Granny counted. You ain\'t never been counted at by Granny.'),
 talk(get(['hen_a','hen_b','hen_c','hen_d','hen_e','hen_f'],'Catch the hens before a car does'),'hob: Don\'t run at it, talk to it! Tell it about its mother!'),
 say('hob: Thirty-seven, thirty-eight, thirty-nine. And the one I sat on.','hob: Under the hens there\'s crates, and in the crates there ain\'t eggs. That\'s all I\'m allowed to say.'),
 ...fork('Hob is one hen short and sweating.',
  ['jar','Take a jar for the trouble',{items:{moonshine:2}},[say('hob: Two! Take two. If I\'m short on hens I may as well be short.')]],
  ['story','Ride along and swear to the goose',{opinion:{hob_fitch:10,granny_fitch:4},sympathy:1},[talk(take('hob','ozark_still','Go with Hob and be his witness'),'hob: So by the time we get there it\'s a fox, all right? A goose don\'t sound like nothing. It\'s two foxes.'),say('hob: She believed it! She said she\'d seen the foxes! There ain\'t no foxes, what did she see?')]])],{weight:4}),
// 9-10: the other Bonnie and Clyde
enc('false_gang','We Are the Barrow Gang',W('road',['texas','oklahoma','arkansas','louisiana'],{hours:[10,22]}),
 [ped('floyd_p','man_town','Young man with a pistol',null,{weapon:'revolver'}),ped('dolly','woman_town','Young woman in a beret',n('floyd_p',2,1)),car('coupe','ford_model_a',n('floyd_p',5,-1,{snap:'road'}))],[
 go('floyd_p','A couple have parked across the road. He has a gun and a very new hat',{radius:9}),
 say('floyd_p: This is a stick-up! We are Clyde Barrow and Bonnie Parker, and we\'ve killed, uh. How many?','dolly: Don\'t say it like a price, Eugene.','floyd_p: Hands up, and nobody will be... why aren\'t they putting their hands up?','dolly: Eugene. Eugene, look at them. Look at the paper, and look at them.'),
 ...fork('The pistol is shaking so hard it rattles.',
  ['home','Take the pistol and send them home',{sympathy:3,flags:{enc_eugene_home:true}},[st('hold_up',{key:'floyd_p',objective:'Relieve Eugene of the pistol'}),say('floyd_p: It was only going to be the once. For the ring.','dolly: What ring?','floyd_p: Well, I was going to ASK you, Dolly, only then this went so badly.')]],
  ['lesson','Tell them what it is really like',{sympathy:2,flags:{enc_eugene_home:true}},[act('dolly','Sit on the running board and tell her','Tell them about the cold beans, and the rest of it',5),say('dolly: You wash your hair in a ditch?','floyd_p: They don\'t put that in the paper.','dolly: Eugene, take the hat off.')]],
  ['name','Let them keep the name',{fame:2,heat:-1,flags:{enc_eugene_loose:true}},[say('floyd_p: You mean it? We can go on being you?','dolly: He signs it, you know. He leaves notes. He can\'t spell "Barrow".')]])],{weight:4,once:true,requires:{afterDay:day(1933,4,20)}}),
enc('eugene_home','Mr. and Mrs. Eugene Platt',W('town',['texas','louisiana','oklahoma'],{hours:[9,18]}),
 [ped('dolly','woman_town','Dolly Platt'),ped('floyd_p','man_town','Eugene Platt',n('dolly',1.5,0))],[
 go('dolly','A young couple have stopped dead in front of you'),
 say('floyd_p: It\'s... we don\'t know these people, Dolly. Good afternoon, strangers.','dolly: He sells hats. He\'s good at it! He tells them it\'s what Clyde Barrow wears.','floyd_p: It paid for the ring.'),
 on(say('dolly: There were two men in the shop this morning asking who\'d seen you, and which road. Eugene sold them each a hat and sent them to Tulsa.'),{heat:-1,sympathy:1})],{once:true,requires:{flags:{enc_eugene_home:true}}}),
enc('eugene_loose','Barow',W('road',['texas','louisiana','oklahoma','arkansas'],{}),
 [ped('dolly','woman_town','Dolly, without the beret'),car('coupe','ford_model_a',n('dolly',4,1))],[
 go('dolly','The other Bonnie is sitting beside a car with nine holes in it'),
 say('dolly: They thought we were you.','dolly: He\'s in the hospital at Shreveport with a policeman on the door. He asked the nurse if it would be in the paper.','dolly: It was. They spelled him right.'),
 ...fork('She does not seem angry. That is the hard part.',
  ['fare','Give her the money to get home',{money:-25,sympathy:1},[say('dolly: You could have just said no. That day. I keep thinking how easy it would have been, for you to just say no.')]],
  ['drive','Drive her to the train',{sympathy:2},[talk(take('dolly','shreveport_docks','Take Dolly to the Red River crossing'),'dolly: I used to practise your walk. In the kitchen.'),say('dolly: That\'s my uncle\'s boat. Don\'t get out. He reads.')]])],{once:true,requires:{flags:{enc_eugene_loose:true}},news:{headline:'"BARROW" SHOT AT ROADBLOCK IS HAT SALESMAN',body:'The wounded man taken near the state line as Clyde Barrow is a Mr. Eugene Platt, 20, who has never robbed anybody of more than a sandwich. He is expected to live. Officers said that he had introduced himself.'}}),
// 11: relics
enc('relic_man','Guaranteed Bullet Holes',W('road',['texas','oklahoma','missouri','arkansas','louisiana'],{hours:[8,18],weather:DRY}),
 [ped('col_dade','man_town','Colonel Thaddeus Dade'),car('van','ford_model_t',n('col_dade',4,1)),ped('buyer','farmer','A customer',n('col_dade',1,3))],[
 go('col_dade','A man is selling something off a tailgate'),
 say('col_dade: The very hat, madam, worn by Clyde Barrow in the affair at Joplin! Note the size. A small man, with a large hat.','buyer: You sold my brother that hat.','col_dade: He had two heads of hair, sir, and wore a hat on each. And here! One genuine cigar, bitten by Bonnie Parker. There is a tooth mark. The tooth is extra.'),
 ...fork('He has not looked up yet.',
  ['stand','Stand where he can see you',{fame:1,money:12},[say('col_dade: ...','col_dade: And on my left, ladies and gentlemen, on my left there is nobody at all, and I am giving up the trade.','col_dade: Take the box. Take the tooth. It\'s a hog\'s.')]],
  ['sign','Autograph the hats. Half the takings',{fame:3,money:30,heat:1},[act('van','Sign eleven hats','Sign the hats',4),say('col_dade: The first true thing I ever sold, and I\'ll never be believed.')]],
  ['buy','Buy the cigar',{money:-1,sympathy:1,items:{cigar:1}},[say('col_dade: A connoisseur. You\'ve the look of somebody who\'d know a fake. Good day to you. Quickly.')]])],{weight:3,once:true,requires:{afterDay:day(1933,5,1)}}),
// 12: bounty
enc('felled_tree','The Tree Was Cut on Purpose',W('road',['louisiana','arkansas','missouri'],{night:true,weather:['clear','cloudy','fog']}),
 [prop('log','fence',null,{snap:'road'}),ped('caller','farmer','Man with a lantern',n('log',3,2)),prop('lamp','lantern',n('log',4,2))],[
 go('log','There is a tree across the road, and the stump end is clean',{radius:16}),
 say('caller: Evening! Storm brought her down! If you\'d all just step out here in the light, and stand close together!'),
 st('eliminate',{keys:['gun_a','gun_b','caller_b'],objective:'It has not stormed in a week. Deal with the men in the trees',music:'shootout',spawn:[foe('gun_a','farmer','Man in the trees',n('log',14,9),'shotgun'),foe('gun_b','worker','Man in the trees',n('log',-13,8),'rifle'),foe('caller_b','drifter','Man by the ditch',n('log',9,-12),'revolver')]}),
 go('caller','The man with the lantern has not run. He is sitting down'),
 say('caller: It was three ways. The reward. They\'d worked it out on the back of a seed bill.','caller: I only hold the lamp. I got a note due. I told them, I\'ll hold the lamp but I don\'t want to see it.'),
 ...fork('He is about sixty, and has not got a gun.',
  ['go','Tell him to take the lamp and go home',{sympathy:2,flags:{enc_lamp_man:true}},[say('caller: I\'ll shift the tree. It\'s my tree. It was a good tree.')]],
  ['pay','Ask how much the note is, and pay it',{money:-40,sympathy:5,flags:{enc_lamp_man:true}},[say('caller: You don\'t... that\'s not how it... I held the lamp!')]],
  ['tie','Tie him to the stump for the morning',{sympathy:-1},[act('caller','Tie his hands','Leave him for the milk truck',3),say('caller: That\'s fair. That\'s about fair.')]])],{weight:4,cooldownHours:200,requires:{afterDay:day(1932,9,1)}}),
enc('lamp_man','One Lamp, Left Burning',W('road',['louisiana','arkansas','missouri'],{night:true}),
 [ped('caller','farmer','Man with a lantern'),prop('lamp','lantern',n('caller',1,0))],[
 go('caller','An old man is swinging a lantern in the road. You have seen that lantern'),
 say('caller: Don\'t stop! Well, stop, but don\'t stay. There\'s eight of them past the bend, with a chain across. State men and a Ranger.','caller: They asked for somebody local to hold the lamp.','caller: I said I\'d be back directly.'),
 on(to(n('caller',-160,120),'Turn round. Take the long way, with your lamps out',{radius:60}),{sympathy:1})],{once:true,requires:{flags:{enc_lamp_man:true},afterDay:day(1933,3,1)}}),
// 13: Hamer
enc('cold_camp','The Coffee Is Still Warm',W('wild',['texas','louisiana','oklahoma','missouri','arkansas'],{hours:[4,7]}),
 [prop('fire','campfire'),prop('seat','crate',n('fire',2,0)),pick('cup','tin_cup','A tin cup, washed',n('fire',2,1))],[
 go('fire','A thread of smoke, and nobody near it',{radius:5}),
 act('fire','Feel the ashes','Read the camp',3),
 act('seat','Look at the ground','One man, facing the road. Large boots, set side by side, for hours',3),
 get(['cup'],'Pick up the cup'),
 act('seat','Look at what was under it','A cigarette end. It is your brand, and your lipstick or your teeth, from sixty miles back',2),
 ...fork('He sleeps in his car, they say. He was here at three this morning, and so were you, over that rise.',
  ['leave','Put the cup back exactly as it was',{flags:{enc_hamer_cup:true}},[act('seat','Set the cup down','Set it down the way he left it',1)]],
  ['note','Leave him something in it',{fame:1,flags:{enc_hamer_note:true}},[act('seat','Leave two bits for the coffee','Pay for the coffee',1)]],
  ['trail','Drag a branch over your own tracks and go',{heat:-1},[act('fire','Brush out your tracks','Sweep the ground behind you',4)]])],{weight:5,once:true,requires:{afterDay:day(1934,2,14)}}),
enc('hamer_change','Two Bits',W('road',['texas','louisiana'],{hours:[6,20]}),
 [prop('post','fence_post'),pick('coin','silver_coins','A quarter, on top of a post',n('post',0,0.4))],[
 go('post','Something is shining on a fence post, just at the height of a car window',{radius:5}),
 on(get(['coin'],'Take the quarter'),{money:0.25}),
 act('post','Read the paper it was wrapped in','Pencil, square capitals: COFFEE IS ON THE STATE',2)],{once:true,requires:{flags:{enc_hamer_note:true}}}),
// 14
enc('wrong_medicine','Nerve Tonic',W('camp',['oklahoma','texas'],{hours:[17,22],weather:DRY}),
 [ped('prof','man_town','Professor Lucius Vane'),prop('drum','barrel',n('prof',2,0)),ped('listener','farmer','Man in the crowd',n('prof',0,5),{count:4,spread:5}),ped('wife','woman_town','Woman with a bottle',n('prof',5,4))],[
 go('prof','A medicine show has set up by lamplight'),
 say('prof: Do you wake unrefreshed? Do you fall asleep at nights? Then you have a Condition!','wife: It killed my geraniums. I put it on my geraniums because my husband was afraid of it.','prof: Madam, those geraniums died CURED.'),
 ...fork('It is forty cents a bottle, and there are people here with forty cents and nothing else.',
  ['test','Make him drink one',{sympathy:2,flags:{enc_vane_drank:true}},[st('hold_up',{key:'prof',objective:'Invite the Professor to take his own medicine'}),say('prof: I... on an empty stomach, it is not... very well. Your health.','prof: Good heavens. Is that what it\'s like?','listener_0: He\'s giving it back! He\'s giving the money back! Form a line, he\'s only got two hands!')]],
  ['pitch','Join in, and take a cut',{money:18,sympathy:-2},[act('drum','Beat the drum','Drum up trade',4),say('prof: You\'re a natural. It\'s a lonely life, and I\'d ask you along, but you\'d end by owning me.')]],
  ['walk','Buy the wife\'s bottle off her for a dollar',{money:-1,sympathy:1},[say('wife: A dollar! That\'s two geraniums and a stamp.')]])],{weight:3}),
// 15
enc('walking_guard','A Lift from the Prison Road',W('road',['texas'],{near:['eastham_farm','eastham_culvert','huntsville_diner'],hours:[17,22]}),
 [ped('guard','guard','Dell Roy Mapes')],[
 go('guard','A man in khaki is walking home from Eastham with his thumb out'),
 say('guard: Obliged. The truck went without me. I\'d a man fall out in the field, and I stopped to sit him up.','guard: You\'re not supposed to stop.'),
 talk(take('guard','huntsville_diner','Drive him as far as the diner'),'guard: I only took it for the winter. That was two winters. You get a house with it.','guard: The first week, I counted how many times I heard a man ask for water. I don\'t count now. That\'s what frightens me. I used to be a person that counted.'),
 say('guard: I know who you are. I knew when the window came down. I thought, well, get in, Dell Roy, and see what you have coming.'),
 ...fork('He has his hands on his knees, where you can see them.',
  ['quit','Tell him to hand in the keys',{sympathy:1,flags:{enc_mapes_quit:true}},[say('guard: And say what to my wife?','guard: No. I know what to say to her. She\'s been waiting for me to say it.')]],
  ['water','Tell him to carry a bucket tomorrow, and be seen doing it',{sympathy:2,flags:{enc_mapes_water:true}},[say('guard: They\'d write me up.','guard: They\'d write me up for a bucket of water. Lord. You hear it, when it\'s said out loud.')]],
  ['out','Put him out here, in the dark',{sympathy:-1},[say('guard: That\'s all right. It\'s only four miles. They walk it before breakfast.')]])],{weight:4,once:true}),
];
