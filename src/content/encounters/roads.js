// Met on any road: the drivers, walkers, preachers and frauds of 1932 to 1934.
import {enc,W,ped,res,foe,car,prop,pick,say,go,to,act,take,get,talk,on,st,fork,when,n,L,day} from './_kit.js';
const DRY=['clear','cloudy','heat'];
export default [
// 1-2: the bride, and what became of her
enc('bride_flat','The Bride with the Flat Tire',W('road',['texas','oklahoma'],{hours:[9,17],weather:DRY,months:[4,5,6,7,8,9]}),
 [ped('bride','woman_town','Verna Lusk'),car('hired','buick_roadster',n('bride',4,0,{snap:'road'}),{locked:true}),prop('case','crate',n('bride',-2,1))],[
 go('bride','Talk to the woman in the wedding dress'),
 say('bride: My tire is flat, and I\'m supposed to be getting married in half an hour.','bride: There are a hundred and ten people waiting for me in the church. Can you look at the wheel?','bride: And please tell me it will take an hour to repair. Two would be better.'),
 act('hired','Look at the tire','Look at the flat tire',3),
 say('bride: You won\'t find a nail in it. I have it here in my glove. I made the hole myself, because I don\'t want to get to the church.','bride: He isn\'t a bad man. He owns two feed stores, and my father chose him. But I don\'t love him.'),
 ...fork('Verna does not know what to do.',
  ['church','Tell her that every bride is nervous, and repair the car',{sympathy:1,flags:{enc_bride_married:true}},[act('hired','Fit the spare','Fit the spare wheel',5),say('bride: Perhaps you\'re right, and I\'m only nervous. I\'ll go to the church.','bride: Thank you. If I\'d stayed here because of a tire, I would never have been sure what I wanted.')]],
  ['depot','Take her to the railroad station',{sympathy:2,flags:{enc_bride_ran:true}},[talk(take('bride','dallas_station','Drive Verna to Union Terminal'),'bride: I\'m really doing it! I\'ve never even been to Dallas by myself.','bride: I\'ll send him a letter tonight. He ought to know why I didn\'t come.'),say('bride: I can go anywhere I want! I think I\'ll stay here in Dallas and look for work.')]],
  ['keys','Give her the tire kit and let her decide alone',{sympathy:1,flags:{enc_bride_ran:true}},[say('bride: Nobody has let me decide anything for a year. My father did, and then my fiance did.','bride: Then I\'ve decided. I\'m not getting married. Show me how to put this wheel on, and I\'ll drive myself to Dallas.')]])],{weight:3,once:true}),
enc('bride_after','Verna\'s New Job',W('town',['texas'],{near:['dallas_station','dallas_cafe','dallas_paper'],hours:[8,18]}),
 [ped('verna','woman_town','Verna Lusk')],[
 go('verna','Talk to the woman who is waving at you'),
 say('verna: It\'s you! You helped me with my flat tire on my wedding day!','verna: I didn\'t get married. I work as a typist here in Dallas now, and I have a room of my own.','verna: He isn\'t unhappy either. He married my cousin Pauline a month later.'),
 on(say('verna: I\'d hidden fifteen dollars in my wedding dress, in case I ran away. I don\'t need it now, so please take it.'),{money:15,sympathy:1})],{once:true,requires:{flags:{enc_bride_ran:true}}}),
// 3-5: the family going west, and coming back
enc('haskell_west','The Haskells Go West',W('road',['oklahoma'],{hours:[7,18],weather:DRY,months:[7,8,9]}),
 [ped('ruth','woman_town','Ruth Haskell'),ped('ames','farmer','Ames Haskell',n('ruth',2,1)),car('jalopy','ford_model_t',n('ruth',4,-1,{snap:'road'})),ped('gran','woman_town','Old Mrs. Haskell',n('ruth',-3,2),{behavior:'sit'}),prop('clock','crate',n('ruth',-3,3))],[
 go('ruth','Talk to the family beside the overheated Ford'),
 say('ames: The radiator is dry. I poured our drinking water into it at noon, and that\'s gone too.','ruth: I told him not to.','gran: The bank took our farm on Tuesday. We could only bring what fits on the car. This clock was my mother\'s.','ruth: We\'re going to California to look for work. They say it\'s fourteen hundred miles, and we have no water and three dollars.'),
 ...fork('The Haskells need water and money.',
  ['water','Fill their radiator',{sympathy:2},[act('jalopy','Pour water into the radiator','Fill the radiator slowly',5),say('ames: She\'s running! We can get to the next town now.','ruth: Thank you. I was afraid we\'d have to leave the car here and walk.')]],
  ['money','Give them ten dollars',{money:-10,sympathy:4},[say('ames: We can\'t take your money.','ruth: Yes, we can, Ames. That\'s gasoline for four days. Thank you.')]],
  ['clock','Buy the clock for twenty dollars, and leave it with them',{money:-20,sympathy:5,flags:{enc_haskell_clock:true}},[say('gran: Twenty dollars? It isn\'t worth five!','ruth: They don\'t want to take it with them, Mother. They\'re giving us the money and leaving you the clock.','gran: Then I\'ll look after it for you, and you can have it back whenever you ask.')]]),
 on(say('ames: Our name is Haskell. We\'re from Boise City. If you ever come to California, look for us.'),{flags:{enc_haskell_met:true}})],{weight:4,once:true}),
enc('haskell_back','The Haskells Come Back',W('road',['oklahoma'],{hours:[7,19],months:[10,11,12,1,2]}),
 [ped('ruth','woman_town','Ruth Haskell'),ped('ames','farmer','Ames Haskell',n('ruth',2,1),{behavior:'sit'}),car('jalopy','ford_model_t',n('ruth',4,-1,{snap:'road'}))],[
 go('ruth','Talk to the Haskells. They are driving back from California'),
 say('ruth: There are ten people for every job in California. The growers only take you if you have your own tent and tools. That costs fifty dollars, and we didn\'t have it.','ames: We picked peas by the day for a while. The pay was too low to live on, so we\'ve come back.','ruth: Ames\'s mother died on the way. We buried her at Barstow.'),
 ...when('enc_haskell_clock',[say('ruth: She wanted you to have your clock. It\'s in the back, wrapped in a blanket. She wound it every day.')]),
 ...fork('The Haskells have no work and nowhere to live.',
  ['camp','Take them to June Hadley\'s relief camp',{sympathy:3,flags:{enc_haskell_camp:true}},[talk(to('relief_camp','Lead the Haskells to the relief camp'),'ames: You drive ahead. We\'ll follow your tail light.'),say('ruth: They\'ve given us a tent with a wooden floor, and there\'s soup. We can stay until Ames finds work.')]],
  ['nora','Send them to Nora Lyle\'s diner, which needs a dishwasher',{sympathy:2,opinion:{nora_lyle:6},flags:{enc_haskell_diner:true}},[say('ruth: I\'ll take it. I can start tonight. Thank you!')]],
  ['fifty','Give them fifty dollars for a tent and tools, so that they can work in California',{money:-50,sympathy:6,flags:{enc_haskell_fifty:true}},[say('ames: I said I\'d never go back there.','ruth: That was because we had no tent and no tools, Ames. With fifty dollars we can buy both. Turn the car round!')]])],{weight:5,once:true,requires:{flags:{enc_haskell_met:true}}}),
enc('haskell_letter','A Postcard from the Haskells',W('road',['oklahoma','texas','arkansas'],{near:['state_line_store','drive_diner'],hours:[7,18]}),
 [res('earl','worker','Earl Dunaway','earl_dunaway')],[
 go('earl','Talk to Earl Dunaway, who is running after you'),
 say('earl: Wait! A postcard came for you. It only says "To the people in the fast car, State Line Filling Station," but I think it\'s for you.','earl: "Ames has steady work picking oranges, and we have a room with a stove. The clock is still running. Thank you for the fifty dollars. Ruth Haskell."','earl: I\'m sorry, I read it. It was a postcard, so I could see what it said.'),
 on(act('earl','Take the card','Take the card from Earl',1),{sympathy:2,opinion:{earl_dunaway:5}})],{once:true,requires:{flags:{enc_haskell_fifty:true}}}),
// 6-7: the verse on the fence posts
enc('sign_painter','The Sign Painter',W('road',['texas','oklahoma','missouri'],{hours:[8,18],weather:DRY}),
 [ped('percy','man_town','Percy Lark'),prop('post_a','fence_post',n('percy',2,0)),prop('post_b','fence_post',n('percy',9,0)),prop('post_c','fence_post',n('percy',16,0)),car('van','truck_flatbed',n('percy',-6,2))],[
 go('percy','Talk to the man who is painting signs along the road'),
 say('percy: I paint advertising rhymes, one line on each board, so that drivers can read them as they go by. I have four lines, and I can\'t think of the last one.','percy: It\'s for Dr. Bogle\'s Liniment. "HIS BACK WAS BENT / HIS HEAD WAS SORE / HE TRIED OUR OIL / HE\'S BENT NO MORE." Now I need an ending. Can you help me?'),
 ...fork('The fifth board is still blank.',
  ['write','Write the last line for him',{flags:{enc_sign_verse:true}},[st('minigame',{game:'poem',opts:{difficulty:1,title:'The Fifth Board',lines:['He rubbed it in and danced a mile','He\'s danced since then, and with a smile']},objective:'Finish the rhyme'}),say('percy: That\'s it! That\'s better than my four. I\'ll put it up at once.')]],
  ['truth','Tell him to paint what is really in the bottle',{flags:{enc_sign_truth:true}},[say('percy: It\'s only turpentine and lamp oil. It doesn\'t cure anything.','percy: You\'re right. People ought to know that before they pay for it. I\'ll write "TURPENTINE AND LAMP OIL."','percy: The company will dismiss me for it, but I don\'t care. I\'m tired of lying for them.')]]),
 act('post_c','Hold the board','Hold the last board while he nails it to the post',4),
 on(say('percy: I get paid a dollar a board. Here are four dollars. I\'d never have finished without you.'),{money:4,sympathy:1})],{weight:3,once:true}),
enc('sign_after','The Sign by the Road',W('road',['texas','oklahoma','missouri'],{hours:[8,18]}),
 [ped('percy','man_town','Percy Lark'),ped('fan','farmer','Farmer with a bad back',n('percy',2,1))],[
 go('percy','Talk to Percy Lark, the sign painter'),
 ...when('enc_sign_truth',[say('percy: I lost my job for painting the truth on that sign. But then a turpentine company saw it and hired me.','fan: I bought their turpentine because the sign was honest.')],[say('percy: Here\'s the person who wrote the last line on my sign! Everybody likes it.','fan: I drove back to read it again. I bought a bottle because of it.')]),
 on(say('percy: The company was so pleased that they paid me extra. Half of it is yours. Here\'s ten dollars.'),{money:10,fame:1})],{once:true,requires:{flags:{enc_sign_verse:true}}}),
enc('sign_honest','The Honest Sign Painter',W('road',['texas','oklahoma','missouri'],{hours:[8,18]}),
 [ped('percy','man_town','Percy Lark'),car('van','truck_flatbed',n('percy',5,1))],[
 go('percy','Talk to Percy Lark, the sign painter'),
 say('percy: The liniment company dismissed me because of that sign. But then a turpentine company saw it, and they hired me for more money!','percy: Now I only paint signs that are true. A dentist in Joplin has just ordered one that says IT WILL HURT, BUT NOT FOR LONG.'),
 on(act('van','Take the parcel','Take the parcel from Percy\'s van. It is a present for you',1),{money:10,items:{tyre_kit:1}})],{once:true,requires:{flags:{enc_sign_truth:true}}}),
// 8: hens
enc('hob_hens','Hob\'s Lost Hens',W('road',['missouri','arkansas'],{near:['ozark_still','ozark_cabin','fayetteville_store','joplin'],hours:[7,17],weather:DRY}),
 [res('hob','farmer','Hob Fitch','hob_fitch'),car('truck','truck_moonshine',n('hob',5,1)),pick('hen_a','hen','A hen',n('hob',10,6)),pick('hen_b','hen','A hen',n('hob',-9,8)),pick('hen_c','hen','A hen',n('hob',14,-7)),pick('hen_d','hen','A hen',n('hob',-13,-6)),pick('hen_e','hen','A hen',n('hob',4,18)),pick('hen_f','hen','A hen',n('hob',2,3))],[
 go('hob','Talk to Hob Fitch. There are hens all over the road'),
 say('hob: A goose ran in front of me, and I had to swerve. The crates fell off, and now the hens are out.','hob: There were forty of them. They belong to my grandmother, and she\'ll skin me if I come home without them. Will you help me catch them?'),
 talk(get(['hen_a','hen_b','hen_c','hen_d','hen_e','hen_f'],'Catch six hens before a car hits them'),'hob: Go slowly! They run away if you chase them!'),
 say('hob: Thirty-eight, thirty-nine. There\'s one missing.','hob: And please don\'t look under the crates. All right, it\'s moonshine. Granny puts the hens on top so that the police don\'t search the truck.'),
 ...fork('Hob is afraid to go home with one hen missing.',
  ['jar','Ask for some moonshine as payment',{items:{moonshine:2}},[say('hob: Take two jars. She\'ll be angry with me anyway.')]],
  ['story','Go with him and tell Granny Fitch that it was not his fault',{opinion:{hob_fitch:10,granny_fitch:4},sympathy:1},[talk(take('hob','ozark_still','Take Hob home to Granny Fitch'),'hob: Don\'t say it was a goose. I\'ve blamed a goose twice already. Say it was a fox.'),say('hob: She believed you! She gave me supper, and she never even shouted. Thank you!')]])],{weight:4}),
// 9-10: the other Bonnie and Clyde
enc('false_gang','The False Bonnie and Clyde',W('road',['texas','oklahoma','arkansas','louisiana'],{hours:[10,22]}),
 [ped('floyd_p','man_town','Young man with a pistol',null,{weapon:'revolver'}),ped('dolly','woman_town','Young woman in a beret',n('floyd_p',2,1)),car('coupe','ford_model_a',n('floyd_p',5,-1,{snap:'road'}))],[
 go('floyd_p','Talk to the couple who have parked across the road',{radius:9}),
 say('floyd_p: This is a stick-up! We\'re Clyde Barrow and Bonnie Parker!','dolly: Tell them to put their hands up, Eugene.','floyd_p: Hands up! Why aren\'t you putting your hands up?','dolly: Eugene, look at their faces. They\'re in the newspaper. It\'s really them!'),
 ...fork('Eugene\'s hand is shaking.',
  ['home','Take his pistol and send them home',{sympathy:3,flags:{enc_eugene_home:true}},[st('hold_up',{key:'floyd_p',objective:'Take Eugene\'s pistol'}),say('floyd_p: We only wanted to do it once. I needed money for a ring.','dolly: What ring?','floyd_p: A wedding ring, Dolly. I wanted to ask you to marry me.')]],
  ['lesson','Tell them how you really live',{sympathy:2,flags:{enc_eugene_home:true}},[act('dolly','Sit down with Dolly','Tell them about sleeping in the car and being shot at',5),say('dolly: You sleep in the car, and you wash in a ditch? And you can never go home?','floyd_p: The newspapers never write about that.','dolly: Take me home, Eugene. I don\'t want to do this any more.')]],
  ['name','Let them go on using your names',{fame:2,heat:-1,flags:{enc_eugene_loose:true}},[say('floyd_p: You don\'t mind? We can go on saying that we\'re you?','dolly: The police will be looking for us as well, then. Are you sure about this, Eugene?')]])],{weight:4,once:true,requires:{afterDay:day(1933,4,20)}}),
enc('eugene_home','Eugene and Dolly Are Married',W('town',['texas','louisiana','oklahoma'],{hours:[9,18]}),
 [ped('dolly','woman_town','Dolly Platt'),ped('floyd_p','man_town','Eugene Platt',n('dolly',1.5,0))],[
 go('dolly','Talk to the young couple in front of you'),
 say('floyd_p: It\'s them, Dolly! We met you on the road, when I tried to rob you. We\'re married now.','dolly: Eugene sells hats. He tells the customers that Clyde Barrow wears the same kind, and they buy them.','floyd_p: It paid for the ring.'),
 on(say('dolly: Two policemen came into the shop this morning and asked if we\'d seen you. Eugene told them you were on the road to Tulsa.'),{heat:-1,sympathy:1})],{once:true,requires:{flags:{enc_eugene_home:true}}}),
enc('eugene_loose','Eugene Has Been Shot',W('road',['texas','louisiana','oklahoma','arkansas'],{}),
 [ped('dolly','woman_town','Dolly'),car('coupe','ford_model_a',n('dolly',4,1))],[
 go('dolly','Talk to Dolly, who is sitting beside a car full of bullet holes'),
 say('dolly: The police thought we were you, and they shot at us.','dolly: Eugene was hit. He\'s in the hospital at Shreveport, with a policeman at the door. They say he\'ll live.','dolly: He\'s twenty years old. We only wanted people to be afraid of us for once.'),
 ...fork('Dolly is alone and has no money.',
  ['fare','Give her the money to get home',{money:-25,sympathy:1},[say('dolly: Thank you. I wish you\'d told us to stop, that day on the road. I think we would have listened to you.')]],
  ['drive','Drive her to her uncle',{sympathy:2},[talk(take('dolly','shreveport_docks','Drive Dolly to her uncle at the Red River docks'),'dolly: I used to practice walking like you, in my mother\'s kitchen. I thought your life was exciting.'),say('dolly: That\'s my uncle\'s boat. Don\'t get out, please. He reads the newspaper, and he\'d know you.')]])],{once:true,requires:{flags:{enc_eugene_loose:true}},news:{headline:'MAN SHOT AT ROADBLOCK WAS NOT BARROW BUT HAT SALESMAN',body:'The man shot by officers near the state line as Clyde Barrow is Mr. Eugene Platt, 20, a hat salesman. He is expected to live. Officers said that Mr. Platt had told people he was Barrow.'}}),
// 11: relics
enc('relic_man','The Souvenir Seller',W('road',['texas','oklahoma','missouri','arkansas','louisiana'],{hours:[8,18],weather:DRY}),
 [ped('col_dade','man_town','Colonel Thaddeus Dade'),car('van','ford_model_t',n('col_dade',4,1)),ped('buyer','farmer','Customer',n('col_dade',1,3))],[
 go('col_dade','Talk to the man who is selling souvenirs from his car'),
 say('col_dade: Buy the hat that Clyde Barrow wore at Joplin! It\'s the real one, and I have only one!','buyer: You sold my brother the same hat last week!','col_dade: Then have a look at this cigar. Bonnie Parker bit it herself! You can see the mark of her teeth!'),
 ...fork('He has not recognized you yet.',
  ['stand','Stand in front of him until he recognizes you',{fame:1,money:12},[say('col_dade: You\'re... oh, no. Ladies and gentlemen, the sale is over!','col_dade: Please don\'t hurt me. None of it is real. I buy the hats in Tulsa by the dozen.','col_dade: Here\'s the money I made today. It\'s twelve dollars. Take it, it\'s yours by rights.')]],
  ['sign','Sign the hats for half of the money',{fame:3,money:30,heat:1},[act('van','Sign eleven hats','Sign eleven hats',4),say('col_dade: With your names on them they sold in ten minutes! Here\'s your half, thirty dollars. Go now, somebody has called the sheriff.')]],
  ['buy','Buy the cigar',{money:-1,sympathy:1,items:{cigar:1}},[say('col_dade: That\'s one dollar. Wait, I know your face! Take it and go, please, before anybody else sees you.')]])],{weight:3,once:true,requires:{afterDay:day(1933,5,1)}}),
// 12: bounty
enc('felled_tree','The Tree Across the Road',W('road',['louisiana','arkansas','missouri'],{night:true,weather:['clear','cloudy','fog']}),
 [prop('log','fence',null,{snap:'road'}),ped('caller','farmer','Man with a lantern',n('log',3,2)),prop('lamp','lantern',n('log',4,2))],[
 go('log','Look at the tree across the road. It has been cut down with a saw',{radius:16}),
 say('caller: Evening! The storm blew this tree down! Would you all get out and help me move it?'),
 st('eliminate',{keys:['gun_a','gun_b','caller_b'],objective:'There has been no storm. Fight the men hiding in the trees',music:'shootout',spawn:[foe('gun_a','farmer','Man in the trees',n('log',14,9),'shotgun'),foe('gun_b','worker','Man in the trees',n('log',-13,8),'rifle'),foe('caller_b','drifter','Man by the ditch',n('log',9,-12),'revolver')]}),
 go('caller','Talk to the man with the lantern'),
 say('caller: Don\'t shoot, I have no gun! They wanted the reward for you, and we were going to share it.','caller: I only held the lantern. I owe the bank forty dollars, and I\'ll lose my farm if I can\'t pay.'),
 ...fork('He is about sixty years old and unarmed.',
  ['go','Let him go home',{sympathy:2,flags:{enc_lamp_man:true}},[say('caller: Thank you. I\'ll clear the tree off the road, and I won\'t tell anybody which way you went.')]],
  ['pay','Give him the forty dollars for the bank',{money:-40,sympathy:5,flags:{enc_lamp_man:true}},[say('caller: You\'re giving me the money? After I helped them set a trap for you? I won\'t forget this.')]],
  ['tie','Tie him to the tree and leave him for the police',{sympathy:-1},[act('caller','Tie his hands','Tie the man to the tree',3),say('caller: You could have shot me, so I won\'t complain.')]])],{weight:4,cooldownHours:200,requires:{afterDay:day(1932,9,1)}}),
enc('lamp_man','The Old Man\'s Warning',W('road',['louisiana','arkansas','missouri'],{night:true}),
 [ped('caller','farmer','Man with a lantern'),prop('lamp','lantern',n('caller',1,0))],[
 go('caller','Talk to the old man with the lantern. You have met him before'),
 say('caller: Turn around! There\'s a roadblock behind the bend, with eight policemen and a chain across the road!','caller: They made me come and hold the lantern for them. I said I had to fetch some oil, so that I could warn you.','caller: You let me go that night at the tree, and now we\'re even. Turn off your lights and go back.'),
 on(to(n('caller',-160,120),'Turn around and drive back without lights',{radius:60}),{sympathy:1})],{once:true,requires:{flags:{enc_lamp_man:true},afterDay:day(1933,3,1)}}),
// 13: Hamer
enc('cold_camp','Hamer\'s Camp',W('wild',['texas','louisiana','oklahoma','missouri','arkansas'],{hours:[4,7]}),
 [prop('fire','campfire'),prop('seat','crate',n('fire',2,0)),pick('cup','tin_cup','Tin cup',n('fire',2,1))],[
 go('fire','Look at the campfire. There is nobody near it',{radius:5}),
 act('fire','Feel the ashes','Search the camp. The ashes are still warm',3),
 act('seat','Look at the ground','Look at the footprints. One man in large boots sat here for hours and watched the road',3),
 get(['cup'],'Pick up the cup'),
 act('seat','Look under the crate','Pick up what lies under the crate. It is a cigarette end of yours, from your last camp',2),
 ...fork('Frank Hamer was here last night. You slept just over that hill, and he is following you.',
  ['leave','Put the cup back, so that he does not know you were here',{flags:{enc_hamer_cup:true}},[act('seat','Set the cup down','Put the cup back where it was',1)]],
  ['note','Leave a quarter in the cup, so that he knows you were here',{fame:1,flags:{enc_hamer_note:true}},[act('seat','Put a quarter in the cup','Leave the quarter for Hamer',1)]],
  ['trail','Wipe out your tracks',{heat:-1},[act('fire','Wipe out your tracks','Sweep away your tracks with a branch',4)]])],{weight:5,once:true,requires:{afterDay:day(1934,2,14)}}),
enc('hamer_change','Hamer\'s Answer',W('road',['texas','louisiana'],{hours:[6,20]}),
 [prop('post','fence_post'),pick('coin','silver_coins','Quarter',n('post',0,0.4))],[
 go('post','Look at the coin on the fence post',{radius:5}),
 on(get(['coin'],'Take the quarter'),{money:0.25}),
 act('post','Read the paper that was wrapped around it','Read the note. It says: THE STATE OF TEXAS PAYS FOR MY COFFEE. F. HAMER',2)],{once:true,requires:{flags:{enc_hamer_note:true}}}),
// 14
enc('wrong_medicine','The Medicine Show',W('camp',['oklahoma','texas'],{hours:[17,22],weather:DRY}),
 [ped('prof','man_town','Professor Alonzo Dent'),prop('drum','barrel',n('prof',2,0)),ped('listener','farmer','Man in the crowd',n('prof',0,5),{count:4,spread:5}),ped('wife','woman_town','Woman with an empty bottle',n('prof',5,4))],[
 go('prof','Talk to the man who is selling medicine'),
 say('prof: Are you tired in the morning? Does your back hurt? My Nerve Tonic will cure you for only forty cents!','wife: It\'s poison! I poured it on my geraniums, and they died!','prof: Madam, it is made for people, not for flowers!'),
 ...fork('Many people here are spending their last forty cents on this.',
  ['test','Make him drink a bottle himself',{sympathy:2,flags:{enc_vane_drank:true}},[st('hold_up',{key:'prof',objective:'Make the Professor drink his own medicine'}),say('prof: I would rather not. It is only for people who are ill. Oh, very well.','prof: It burns! Take your money back, all of you, and don\'t drink it!','listener_0: He\'s giving the money back! Get in line!')]],
  ['pitch','Help him sell it for a share of the money',{money:18,sympathy:-2},[act('drum','Beat the drum','Beat the drum to bring in more customers',4),say('prof: We sold ninety bottles! Your half comes to eighteen dollars. We should leave before they drink it.')]],
  ['walk','Give the woman a dollar for her bottle',{money:-1,sympathy:1},[say('wife: A dollar? I only paid forty cents. Thank you! I can buy new geraniums.')]])],{weight:3}),
// 15
enc('walking_guard','The Prison Guard',W('road',['texas'],{near:['eastham_farm','eastham_culvert','huntsville_diner'],hours:[17,22]}),
 [ped('guard','guard','Dell Roy Mapes')],[
 go('guard','Talk to the prison guard who wants a ride'),
 say('guard: Can you give me a ride? The guards\' truck left without me. A prisoner fell down in the field from the heat, and I stopped to help him up.','guard: We aren\'t allowed to help them, so they left me behind as a punishment.'),
 talk(take('guard','huntsville_diner','Drive the guard to the Huntsville diner'),'guard: I took the job for one winter, because it came with a house. That was two years ago.','guard: In my first week I couldn\'t sleep, because the prisoners kept begging for water. Now I sleep fine, and that scares me.'),
 say('guard: I know who you are. I knew it when you stopped. I got in anyway, because I was too tired to walk.'),
 ...fork('He keeps his hands where you can see them.',
  ['quit','Tell him to leave the job',{sympathy:1,flags:{enc_mapes_quit:true}},[say('guard: We\'d lose the house if I did.','guard: But my wife has wanted me to leave for a year. I\'ll tell her tonight, and I\'ll hand in my keys tomorrow.')]],
  ['water','Tell him to bring the prisoners water tomorrow',{sympathy:2,flags:{enc_mapes_water:true}},[say('guard: I\'d be punished for that.','guard: They\'d punish me for a bucket of water. That\'s how bad it is there. All right, I\'ll do it.')]],
  ['out','Make him get out here',{sympathy:-1},[say('guard: I understand. You\'ve got friends in that prison. I\'ll walk the last part.')]])],{requires:{afterDay:60},weight:4,once:true}),
];
