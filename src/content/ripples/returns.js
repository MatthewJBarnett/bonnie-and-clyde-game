// What comes back face to face. Nobody in these scenes explains a system, and nobody but the players knows who began it. The dead have names, families and work.
// Choices set rip_mend (the family is on its feet again) or rip_worse; the code reads and clears both.
import {back,RETURNS,ped,foe,car,prop,pick,say,go,act,actAt,take,get,to,talk,on,st,fork,n} from './_kit.js';
const DAY={hours:[7,19]},EVE={hours:[17,24]},MEND={rip_mend:true},WORSE={rip_worse:true},SAID={rip_told:true},stay=s=>st('wait',{seconds:s});

// ------------------------------------------------------------ a Friday without wages
back('hruska_road','wages','grim',3,'house:hruska:gone',200,'A Lift as Far as the Highway',['red_crown','commerce_mine','joplin','dexfield_park'],{},
 [ped('anton','worker','Anton Hruska')],[
 go('anton','A man is walking with a rolled mattress on his back',{radius:9}),
 say('anton: You are stopping? For me? People do not stop for a mattress.','anton: I look for the road to the south. I had a house. Now I have the part of it you sleep on.'),
 ...fork('He puts the mattress down very carefully, as if somebody were in it.',
  ['ride','Give him a lift',{sympathy:3,flags:MEND},[talk(take('anton','drive_diner','Take Anton Hruska down the road'),
   'anton: Eleven years I was in the lead mine at Joplin. I was never sick on a Friday.','anton: Then one Friday the pay is gone. Men with guns, in and out, five minutes. Nobody is hurt, says the company. Everybody clap.',
   'anton: The store wants its money. The landlord wants his money. The company says, go and ask the robbers.','anton: My wife took the clock to her sister. She said it is only the clock that is going. The next day she went to see how it was.'),
   say('anton: Here is good. You are quiet people. I talk, and you look at the road.','anton: If I met them I would not hit them. I would ask what they bought.')]],
  ['pay','Put money in the mattress when he is not looking',{money:-40,sympathy:4,flags:MEND},[say('anton: It is heavier. You put something in it?','anton: No. Do not tell me. If you tell me I must say no, and I am too tired to say no.')]],
  ['tell','Tell him whose guns they were',{sympathy:-1,flags:SAID},[say('anton: ...','anton: I thought you would be bigger.','anton: The blue house after the depot. It has a step I made. When you go by there, you wipe your feet.')]]),stay(1)],
 'Anton Hruska carried a mattress eleven miles. He had been paid every Friday but one.');
back('corrigan_table','wages','grim',2,'house:corrigan:short|owing',90,'Seats Six',['joplin_station','joplin_saloon','commerce_garage'],DAY,
 [ped('nettie','woman_town','Nettie Corrigan'),prop('table','crate',n('nettie',1.5,0))],[
 go('nettie','A woman is selling a kitchen table at the kerb'),
 say('nettie: Four dollars. It seats six. It has seated nine.','nettie: Tom runs the hoist at the mine. They were held up on pay day, and the company is paying what it lost out of what it owes. That is how they put it. I had to have it said twice.','nettie: Leave the chairs. I still believe in the chairs.'),
 ...fork('Under the edge somebody has cut five heights and five names, and the last is quite new.',
  ['buy','Buy the table, and leave it where it is',{money:-10,sympathy:3,flags:MEND},[say('nettie: You have forgotten your table.','nettie: Oh. Oh, I see. Well, then it is your table, and we are minding it, and you will come and eat at it. I am not asking.')]],
  ['cheap','Offer two dollars',{money:-2,sympathy:-2,flags:WORSE},[say('nettie: Two. Yes. All right.','nettie: Would you turn it so I need not see the underneath.')]],
  ['go','Say you have no kitchen',{},[say('nettie: No. Nor has anyone. I have asked.')]])],
 'The Corrigans kept the chairs. The table came later, or did not.');
back('nance_boots','wages','mixed',2,'house:nance:short|owing',90,'The Night Shift\'s Boots',['cement_works','west_dallas_store'],{hours:[5,8]},
 [ped('roy','worker','Elbert Nance'),ped('dean','worker','Dean Nance',n('roy',2,0))],[
 go('roy','Two brothers are sitting on the kerb. One is unlacing, one is lacing up'),
 say('roy: Hold on to that lace, it is the good one.','dean: One pair of boots between us. He has days, I have nights. They are never cold, you can say that for them.','roy: We each had a pair coming. Then somebody relieved the cement works of its cash box, and the works relieved us of our wages.','dean: If those fellows were on fire I would lend them the boots.'),
 ...fork('The boots have CEMENT WORKS burned into the heel, and newspaper in the toe.',
  ['boots','Give them the price of a second pair',{money:-5,sympathy:3,flags:MEND},[say('dean: What will we talk about now?','roy: We will not have to talk. We will each be somewhere.')]],
  ['laugh','Ask who has them on Sundays',{sympathy:1},[say('roy: Whoever is in the state of grace.','dean: So they mostly stand by the door.')]]),stay(1)],
 'The Nance brothers wore one pair of boots around the clock for five weeks.');
back('maddern_share','wages','mixed',2,'house:maddern:short|owing|gone',90,'One Sixteenth of a Hole',['kilgore_field','kilgore_saloon','kilgore_bank'],DAY,
 [ped('pete','worker','Pete Maddern')],[
 go('pete','A roughneck is trying to pay for a haircut with a printed certificate'),
 say('pete: It is worth forty dollars! It says so on it. There is an eagle.','pete: The field had its pay taken on the road, or out of the box, they tell it both ways. So we were paid in oil. Oil that is down there. We have only to go and get it.','pete: I have asked for a sandwich in three places and been wished luck in all three.'),
 ...fork('He holds the certificate up to the light, for you to admire the eagle.',
  ['buy','Buy his share for ten dollars',{money:-10,sympathy:2,flags:MEND},[say('pete: Sold! You are in petroleum now. How does it feel?','pete: That is how it feels, yes. It goes off after a sandwich.')]],
  ['eat','Buy him the sandwich',{money:-1,sympathy:2},[say('pete: I will remember this when I am rich. I will send a car.','pete: Not for you to keep. To come to lunch in.')]]),stay(1)],
 'Pete Maddern was paid in oil that is still down there.');
back('fontenot_saw','wages','grim',2,'house:fontenot:short|owing',90,'Nine Fingers\' Worth',['lumber_mill','gibsland_store'],DAY,
 [ped('alcide','worker','Alcide Fontenot')],[
 go('alcide','A sawyer with a bandaged hand is sitting on a log, looking at the mill'),
 say('alcide: They let the second man go. After the robbery. The one who stands across from you and says, Alcide, your sleeve.','alcide: So nobody said it.','alcide: It is only the small finger. I never used it but for tea, and I don\'t take tea.'),
 ...fork('The saw starts up behind him. He puts his good hand over the other one.',
  ['doc','Pay for a doctor to look at it',{money:-8,sympathy:3,flags:MEND},[say('alcide: The foreman sewed it. He sews sacks. It is a neat job, it only wants to be a sack.','alcide: Thank you. My wife will ask who you were. I will say, somebody\'s family.')]],
  ['mill','Go and tell the foreman to hire the second man back',{sympathy:2,flags:MEND},[actAt(n('alcide',-9,4),'Speak to the foreman through the door','Have a word at the mill door',4),say('alcide: What did you say to him? He has gone the colour of pine.','alcide: He says Batiste can start tomorrow. He says please.')]]),stay(1)],
 'There used to be a man at the mill whose work was to say: Alcide, your sleeve.');
back('hruska_settled','wages','warm',2,'house:hruska:settled',400,'Only Wood',['kilgore_field','kilgore_saloon','lumber_mill'],DAY,
 [ped('anton','worker','Anton Hruska'),ped('vera','woman_town','Vera Hruska',n('anton',2,1))],[
 go('anton','A couple is nailing up a door that has no house behind it yet'),
 say('anton: First the door. Then you know where to stand.','vera: We were robbed out of Joplin. That is how he says it, as if they had come for us with a cart.','anton: There the dust is lead. Here it is only wood. I cough, and then it stops. You understand? It stops.','vera: He wants to send them a card. I say he may, when he has the address.'),
 on(act('anton','Hold the door straight','Hold the door while he puts in the last hinge',5),{sympathy:3,items:{pie:1}}),
 say('anton: Good. It is a little crooked. So nobody will steal it.')],
 'The Hruskas built the door first. It is still a little crooked.');

// ------------------------------------------------------------ savings that were in the safe
back('ashlock_auction','savings','mixed',3,'house:ashlock:owing|gone',140,'Going for a Penny',['grapevine_store','grapevine_bank','cattle_ranch'],DAY,
 [ped('clerk','man_town','Mr. Loomis, auctioneer'),ped('dwight','farmer','Dwight Ashlock',n('clerk',5,0)),ped('one','farmer','A neighbour with a rope',n('clerk',4,4)),ped('two','farmer','A neighbour with folded arms',n('clerk',6,4)),ped('buyer','banker','A man from the city',n('clerk',9,2)),prop('plough','crate',n('clerk',1,2))],[
 go('clerk','A farm is being sold off in the road, very quietly'),
 say('clerk: One plough. One team of mules. What am I bid?','one: A penny.','clerk: Gentlemen. The Grapevine bank was robbed, the bank has called in its paper, and I have a wife. What am I bid?','two: He has bid a penny. I heard it plain.','buyer: Fifteen dollars.'),
 ...fork('It goes so still that you can hear the rope being passed from one hand to the other.',
  ['stand','Go and stand very close to the man from the city',{sympathy:4,fame:1,flags:MEND},[act('buyer','Stand beside him','Stand beside the man from the city',3),say('buyer: On reflection I have no use for mules.','clerk: Sold. For a penny. And the house, two cents, God forgive me.','dwight: That is all my money that was not in the bank. Take it back, neighbours, and come in. There is a chair again.')]],
  ['bid','Bid two hundred dollars, and give it all back to Ashlock',{money:-200,sympathy:6,fame:1,flags:MEND},[say('clerk: Two hundred! From the... from whom?','dwight: I don\'t know you.','dwight: There was nineteen years in that bank, and it went out of the door in a sack. And you walk up the same road and put it in my hand. I do not know what to do with my face.')]],
  ['leave','Walk on',{sympathy:-1},[say('buyer: Fifteen dollars. Anyone? Anyone at all?')]]),stay(2)],
 'Dwight Ashlock\'s farm was sold in the road, after the Grapevine bank had been robbed.');
back('haskew_jar','savings','mixed',2,'house:haskew:short|owing',70,'The Bank of Haskew',['gibsland_store','gibsland_church','gibsland_bank'],{hours:[20,24]},
 [ped('orrin','farmer','Orrin Haskew'),prop('lamp','lantern',n('orrin',1,0))],[
 go('orrin','A man is digging by lantern light. He has dug several holes'),
 say('orrin: Don\'t shoot. It\'s only money.','orrin: I had it in the parish bank, and the bank was robbed. So I drew out what was left and put it in a jar. I buried it last week so nobody would know where it is.','orrin: And I have done that part very well.'),
 ...fork('There are nine holes. He looks at the tenth place without much hope.',
  ['dig','Dig where he has not dug',{sympathy:3,flags:MEND},[actAt(n('orrin',5,3),'Dig','Dig by the fence post, where the grass is newer',6),say('orrin: You looked at the grass! I never thought to look at the grass.','orrin: Nineteen dollars, and a button. That is all there. The button is mine.')]],
  ['keep','Find it, and keep it',{money:19,sympathy:-4,flags:WORSE},[actAt(n('orrin',5,3),'Dig quietly','Dig by the fence post, on the dark side',6),say('orrin: Anything over there?','orrin: No. Well. It must be very well buried.')]],
  ['bank','Tell him to put it back in the bank',{sympathy:1},[say('orrin: You are not from here, or you are from the bank.')]]),stay(1)],
 'The Bank of Haskew had ten branches in one field, and one customer.');
back('vance_apples','savings','grim',3,'house:vance:short|owing|gone',120,'Third Window',['dallas_court','dallas_bank','dallas_cafe'],{hours:[9,17]},
 [ped('ted','man_town','Theodore Vance'),prop('box','crate',n('ted',1,0))],[
 go('ted','A man in a very good collar is selling apples off a crate, sorted by size'),
 say('ted: Five cents. I can change a twenty, if you like. I could change it in four ways without looking.','ted: The Merchants Bank, third window, fourteen years. A gentleman put a gun through the bars and I gave him the drawer. It is in the rules. You give them the drawer.','ted: Afterwards they asked why I had been so quick. I said, I am quick. That was the wrong answer.'),
 ...fork('He counts your nickel, faces it, and lays it with the others, all heads up.',
  ['letter','Write to the bank that he never opened his mouth',{sympathy:3,flags:MEND},[actAt(n('ted',1,.5),'Write it on the crate','Write a letter to the Merchants Bank, and sign it so they will believe it',5),say('ted: But this says... you were... Is this your name?','ted: It is a very clear hand.','ted: I ought to call somebody. I find I am folding it up instead. Take an apple. Take a large one.')]],
  ['buy','Buy the whole crate',{money:-3,sympathy:2,items:{apple:3},flags:MEND},[say('ted: Sixty-one apples, three dollars and five cents. You gave me three. No, let it stand! Let one thing not balance.')]],
  ['go','Take the apple and go',{items:{apple:1}},[say('ted: Next, please.','ted: Force of habit.')]])],
 'Theodore Vance gave up the drawer, as the rules say. He was asked why he had been so quick.');
back('unger_truck','savings','grim',2,'house:unger:owing|gone',160,'What You Leave Out',['boise_store','kansas_grain','boise_bank','relief_camp'],DAY,
 [ped('peter','farmer','Peter Unger'),ped('lise','woman_town','Lise Unger',n('peter',2,2)),car('truck','ford_model_t',n('peter',4,0,{snap:'road'})),prop('organ','pump_organ',n('peter',-3,1))],[
 go('peter','A family\'s whole house is on one truck, except for an organ'),
 say('peter: It is forty pounds too much, and we have weighed everything else.','lise: We stayed for the wind. We stayed for the grasshoppers. Then the bank at Boise was robbed, and it was not even a big robbery, they say. It was only ours.','lise: My mother carried that organ from Odessa on a ship. I will not say goodbye to it. It is only an organ. You say it, Peter.'),
 ...fork('He opens the lid, plays one chord, badly, and shuts it.',
  ['tie','Lash it on behind the cab and give them money for a spring',{money:-25,sympathy:4,flags:MEND},[act('organ','Lift the organ','Take one end of it',6),say('lise: If we break an axle in Arizona I shall think of you.','lise: I shall think of you kindly, and then I shall think of the axle.')]],
  ['church','Promise to take it to the tabernacle',{sympathy:2},[say('peter: So somebody will sing at it.','lise: Tell them the F sticks. Tell them it always stuck. It is not from the dust.')]],
  ['stay','Give them the wheat price of a whole year, to stay',{money:-150,sympathy:6,fame:1,flags:MEND},[say('peter: ...','lise: Take the truck round, Peter. No. Do not ask them. Take it round before they think.')]]),stay(1)],
 'The Ungers stayed for the wind and the grasshoppers.');

back('kessler_buttons','savings','mixed',2,'house:kessler:short|owing',100,'Four Hundred Buttons',['dallas_tailor','dallas_station'],DAY,
 [ped('edna','woman_town','Edna Kessler')],[
 go('edna','A woman on a bench is sewing the buttons back on a gentleman\'s coat. He is still in his shirt, waiting'),
 say('edna: A nickel a button. Titche\'s cannot pay me and I cannot pay the bank. No, that is wrong. The bank cannot pay ME. I had two hundred and six dollars in it, on the day it was robbed.','edna: So I counted what else I had. I have four hundred buttons.','edna: You have one coming off. There, on the left. You draw something out from under there very often.'),
 ...fork('She has already threaded the needle.',
  ['sew','Sit down, and let her',{money:-.05,sympathy:2},[act('edna','Hold still','Hold still while she sews it on',5),say('edna: That is thread for a sail. It will be there when the coat is gone.','edna: Whatever it is you keep in there, I should think about keeping it somewhere else.')]],
  ['all','Buy all four hundred',{money:-20,sympathy:3,flags:MEND},[say('edna: What will you do with four hundred buttons?','edna: You do not know. Nobody ever bought anything from me like that. It is as good as flowers.')]])],
 'Edna Kessler had two hundred and six dollars, and then she had four hundred buttons.');

// ------------------------------------------------------------ whoever was behind the counter
back('strand_watched','docked','mixed',3,'house:strand:short|owing',110,'An Inside Job',['joplin_jeweler','joplin_police','joplin_bank'],DAY,
 [ped('ida','woman_town','Ida Strand'),ped('cop','deputy','Officer Beal',n('ida',14,3))],[
 go('ida','A woman is walking very fast, and a policeman is walking at exactly the same speed'),
 say('ida: Do not look round. Is he still there? He has flat feet, I can hear him being patient.','ida: I keep the books at the jeweller\'s. It was robbed, and they knew which drawer. So somebody told them which drawer. So it was the one who can count.','ida: I have been followed to the butcher, to the dentist and to choir.'),
 ...fork('She knows which drawer it was. So, as it happens, do you.',
  ['tell','Tell the policeman how it was done, as something you heard',{sympathy:2,heat:.5,flags:MEND},[go('cop','Go and have a word with Officer Beal'),act('cop','Say what you heard','Tell him where the robbers stood to see the drawer',4),say('cop: From the street? Through the glass, in the mirror? Well, I will be... Then I can go home.','cop: How did you come to hear that, exactly?'),go('ida','Go back to Ida Strand'),say('ida: He tipped his hat. He has never once tipped his hat.')]],
  ['walk','Walk between them for a while',{sympathy:1},[talk(take('ida','platte_doctor','See Ida Strand to the drugstore',{onFoot:true}),'ida: If they ever catch those people I shall want five minutes, and the ledger.')]],
  ['guess','Tell her which drawer it was',{sympathy:-1,flags:{rip_told:true,...WORSE}},[say('ida: Yes. The second from the...','ida: I never said which.','ida: Would you go now, please. I am going to stand here and count to five hundred, and I want you to be a long way off by the end of it. I count quickly.')]])],
 'Ida Strand was followed to the butcher, to the dentist and to choir.');
back('boatright_ledger','docked','mixed',2,'house:boatright:short|owing',90,'Seventy-Five Cents a Week',['dallas_hotel','dallas_paper'],{hours:[19,24]},
 [ped('homer','man_town','Homer Boatright')],[
 go('homer','A night clerk is eating supper out of his hat, behind the hotel'),
 say('homer: The dining room is for guests. The hat is for staff.','homer: I am paying back a robbery. Not mine, you understand. I was present. They take seventy-five cents a week, and by my arithmetic I shall be honest again in the spring of 1935.','homer: One of them said "thank you". I have thought about that more than about the gun.'),
 ...fork('He has a little book. It has one column.',
  ['pay','Pay off the whole column',{money:-60,sympathy:4,flags:MEND},[say('homer: All of it? But then I am... what day is it? I am free on a Tuesday.','homer: Thank you. ...You said that just the way he did.')]],
  ['share','Sit down and share your supper',{sympathy:2},[say('homer: Is that ham? I had forgotten the look of ham. It is so sure of itself.')]],
  ['book','Tear out the page',{sympathy:1},[say('homer: They have a copy. They always have a copy. But that was very nice to watch.')]])],
 'Homer Boatright was paying back your robbery at seventy-five cents a week.');
back('landry_guard','docked','mixed',2,'house:landry:short|owing',90,'He Costs Two of Us',['shreveport_docks','gibsland_cafe'],DAY,
 [ped('theo','worker','Theo Landry'),ped('guard','guard','The new guard',n('theo',12,4),{weapon:'shotgun'})],[
 go('theo','Dockers are standing about, and one man with a shotgun is sitting in the only chair'),
 say('theo: That is Mr. Tibbs. He guards the shed, since the robbery. He costs three dollars a day, so there are two of us at home, taking turns.','theo: He has not been awake yet. We had a meeting about waking him, and it was put off.'),
 ...fork('Mr. Tibbs\'s shotgun is leaning against the wall, a good yard from his hand.',
  ['prank','Unload it, and put the shells in his hat',{sympathy:3,fame:1,flags:MEND},[act('guard','Empty the shotgun','Take the shells without waking Mr. Tibbs',5),say('guard: What? Who? I was resting my eyes on it!','theo: There now, Mr. Tibbs. If the foreman should hear. And if he should not, then maybe there is chairs enough for everybody.')]],
  ['work','Do an hour\'s work in the empty place',{money:1,sympathy:2},[actAt(n('theo',-6,3),'Lift sacks','Carry sacks beside Theo Landry',8),say('theo: You have carried sacks before. You carry them like you were leaving with them.')]]),stay(1)],
 'A guard costs three dollars a day, which is two men on the Shreveport docks.');
back('tolbert_plate','docked','mixed',2,'house:tolbert:short|owing',70,'Blue Plate, No Plate',['drive_diner','state_line_store'],{},
 [ped('ray','man_town','Ray Tolbert')],[
 go('ray','A fry cook is flagging down cars with a spatula'),
 say('ray: Eat with us! We have eggs. We had also a till, but we do not talk about the till.','ray: She can\'t pay me this month, so I am paid in eggs. I have eaten eggs every way God allows, and one I am not proud of.','ray: If I can bring in six cars she can buy bread. You are the first one that slowed down.'),
 ...fork('Behind him somebody has chalked on the board: PLEASE.',
  ['eat','Eat until the board can be wiped',{money:-6,sympathy:2,items:{blue_plate:2},flags:MEND},[say('ray: Two, three, FOUR plates! Would you like some eggs with that?','ray: It was a joke. It was not much of a joke. I have been alone with them.')]],
  ['flag','Stand in the road and help him flag',{sympathy:2,flags:MEND},[actAt(n('ray',6,0,{snap:'road'}),'Wave','Stop a car. Without a gun',6),say('ray: How did you make him stop so quick? He looked at you and he put his hands on the roof.','ray: Anyhow, he is having the steak.')]]),stay(1)],
 'Ray Tolbert was paid in eggs.');

// ------------------------------------------------------------ somebody who was somebody's
back('merriwether_bearers','death','grim',3,'house:merriwether:bereaved',20,'They Were One Short',['gibsland_church','gibsland_cafe'],DAY,
 [ped('deacon','preacher','Deacon Ephraim Hall'),ped('esther','woman_town','Esther Merriwether',n('deacon',4,1)),ped('one','farmer','A bearer',n('deacon',-2,2)),ped('two','worker','A bearer',n('deacon',-3,2)),prop('box','crate',n('deacon',-3,0))],[
 go('deacon','Five men are standing round a coffin, looking down the road for a sixth'),
 say('deacon: Friend, are you strong? We are one short. It is not far.','deacon: Otis Merriwether. He hauled for the cafe. He was shot, and nobody can tell his wife what for. She keeps asking it politely.','esther: He was never late in his life. So I thought he was late.'),
 ...fork('There is a place at the left side, at the back. The handle has been polished.',
  ['carry','Take the sixth handle',{sympathy:2},[act('box','Take the handle','Take the sixth handle',3,{onFoot:true}),talk(actAt(n('deacon',30,6),'Set him down','Carry Otis Merriwether to the gate of the churchyard',3,{onFoot:true}),'deacon: Slow. He is not in a hurry now.','one: He owed me a dollar. I would give a hundred to go on being owed it.'),say('esther: Thank you. I do not know you, and you came.','esther: He would have liked your hands. He always said you can tell by the hands.')]],
  ['money','Give the widow money, and do not say for what',{money:-50,sympathy:1,flags:MEND},[say('esther: That is a great deal. Did you know him?','esther: You are looking at the box, and not at me. So you did know him.')]],
  ['go','Say that you cannot',{},[say('deacon: No. Well. There is always somebody who can\'t.')]]),stay(2)],
 'Otis Merriwether hauled for the cafe at Gibsland and was never late. They were one short to carry him.');
back('ames_cap','death','grim',3,'house:ames:kin',190,'The Cap Is Too Big',['dallas_station','dallas_paper'],DAY,
 [ped('hal','worker','Hal Ames')],[
 go('hal','A man is backing an ice wagon, and his cap keeps coming down over his eyes'),
 say('hal: Whoa. Whoa! He does not know my voice yet. He stops for me out of manners.','hal: It was my brother Wendell\'s ice wagon, and his horse, and this is his hat. He was killed on a street corner, by people who were killing somebody else, or nobody. I was laying brick in Tulsa.','hal: The horse goes to his old stops. I let it. That is how I learn who he knew.'),
 ...fork('The horse has walked over, and put its nose into your coat as if there had always been something there.',
  ['round','Ride the round with him',{sympathy:3},[talk(take('hal','dallas_market','Walk with Hal Ames and the ice to the market'),'hal: Here he drank coffee. Here he quarrelled about the weight of a block. Here there is a lady who came out, looked at the hat, and went in again.','hal: I could sew it smaller. I have the needle.')]],
  ['feed','Give him money for the horse\'s winter',{money:-30,sympathy:3,flags:MEND},[say('hal: What is it for? You are not on the round.','hal: ...All right. I will not turn it over and look at the other side of it.')]],
  ['tell','Tell him it was you',{flags:{rip_told:true,...WORSE},heat:1},[say('hal: Say his name.','hal: You do not know it. I told you it a minute ago.','hal: WENDELL. Now you go, before I put down these reins.')]]),stay(1)],
 'Wendell Ames\'s horse still goes to all his stops.');
back('nance_pails','death','mixed',3,'house:nance:bereaved|kin',130,'Forty Dinners',['west_dallas_store','west_dallas_church','barrow_station'],{hours:[10,15]},
 [ped('merle','woman_town','Merle Nance'),prop('p1','lunch_pail',n('merle',1,0)),prop('p2','lunch_pail',n('merle',1.6,.5))],[
 go('merle','A woman in black is loading lunch pails on a handcart. There are a great many'),
 say('merle: Forty dinners, eleven cents, and I am the only one who salts. My husband loaded sacks here. He was killed in September, or it feels like September.','merle: The first week I kept packing his pail. I could not stop my hands. So on the Friday I carried it down to the gate and sold it.','merle: That is how a business begins, they tell me. With a surplus.'),
 ...fork('One of the wheels has a wobble, and it is uphill.',
  ['push','Push the cart up to the gate',{sympathy:3,flags:MEND},[talk(take('merle','cement_works','Take the dinners to the cement works',{onFoot:true}),'merle: They never found who did it. I looked at everybody for a month. Now I only look at whether they have eaten.'),on(say('merle: Take one. I always make one too many. I don\'t correct it.'),{items:{sandwich:1}})]],
  ['buy','Buy twenty and give them to whoever is at the gate',{money:-3,sympathy:3,flags:MEND},[say('merle: They will want to thank somebody. What name shall I...','merle: No. I see. From Elbert, then. He would like that, he was never known to buy a round.')]]),stay(1)],
 'Merle Nance packed one dinner too many, and made a living of it.');
back('inman_benefit','death','mixed',2,'house:inman:bereaved|kin',60,'Pass the Hat',['kilgore_saloon','kilgore_field'],EVE,
 [ped('fid','man_town','A man with a fiddle'),ped('hat','woman_town','A girl with a hat',n('fid',3,0)),ped('opal','woman_town','Winnie Inman',n('fid',6,2),{behavior:'sit'})],[
 go('fid','There is a dance in the road, and nobody at it is smiling'),
 say('hat: It is a benefit. For Winnie Inman, there, with her hands in her lap. Walter laid pipe for eight years and never even fell off anything. Then he stepped out to buy tobacco.','hat: It is a dime to dance, and whatever you like not to.','fid: What did he like? Did anybody ever hear Walter say what he liked?'),
 ...fork('The hat comes round to you. It has eight dollars in it, mostly dimes.',
  ['much','Put in a hundred',{money:-100,sympathy:5,flags:MEND},[say('hat: That is a hundred-dollar... Winnie! Winnie, look!','fid: Do not hold it up, girl. Look at their faces. That was not put in to be held up.')]],
  ['some','Put in what the others put in, and ask Winnie Inman to dance',{money:-1,sympathy:3},[act('opal','Offer her your hand','Ask Winnie Inman',4),say('opal: I do not know this one. Do I? He always whistled it, both parts at once.','opal: Just stand up with me. We need not go anywhere.')]],
  ['none','Pass it on',{sympathy:-2},[say('hat: That is all right, mister. There is no charge for standing there.')]]),stay(3)],
 'Walter Inman stepped out to buy tobacco. Nobody at the dance could say what tune he liked.');
back('quarles_photo','death','grim',3,'house:quarles:bereaved|kin',50,'Have You Seen This Man',['west_dallas_scrap','west_dallas_store','hoover_camp'],DAY,
 [ped('ines','woman_town','Inez Quarles')],[
 go('ines','A young woman is showing a photograph to everyone who passes'),
 say('ines: Excuse me. This is my brother Lester. Did you see him, the day he was shot? I am asking everybody who was in West Dallas. I have asked two hundred and eleven.','ines: The police wrote four lines. I want five. I want to know if he was going somewhere, or coming back.'),
 ...fork('In the photograph he is laughing at somebody who is just outside it.',
  ['true','Tell her what you saw, and leave out who fired',{sympathy:2},[say('ines: Going somewhere. With his jacket over his shoulder.','ines: Then he was coming to me. He only carried it so when he had been paid, and he was bringing me something.','ines: Two hundred and twelve. Thank you. I can stop.')]],
  ['kind','Tell her he did not know anything about it',{sympathy:2},[say('ines: You are the ninth who said that. It is a kind town.','ines: But you looked at the picture before you said it. The others looked at me.')]],
  ['all','Tell her everything',{heat:1,flags:{rip_told:true,...WORSE}},[say('ines: Write it down. Here, on the back. Your hand is not shaking. Mine is.','ines: So. Five lines. Go away from me.')]]),stay(1)],
 'Inez Quarles asked two hundred and twelve people. She wanted a fifth line.');
back('sallee_dog','death','grim',2,'house:sallee:bereaved|kin',40,'A Dog at the Fork',['cattle_ranch','grapevine_store','grapevine_road'],DAY,
 [ped('boss','farmer','A rider from the Double R'),prop('post','fence_post',n('boss',2,0)),prop('dish','water_trough',n('boss',2.5,1))],[
 go('boss','A rider has got down to put fresh water by a fence post, in the middle of nowhere'),
 say('boss: It is for Irvin Sallee\'s dog. She waits here. He rode out by this post one morning, and somebody shot him on the road to town, and nobody can explain it to her.','boss: She goes off a while when folks come. She will be watching us out of that grass.','boss: He had her from a pup. We have tried ham.'),
 ...fork('Something the colour of the grass moves, and lies down again.',
  ['sit','Sit down by the post, and wait',{sympathy:3},[actAt(n('boss',3,3),'Sit down','Sit by the fence post for a while, and do not look at her',9),say('boss: Well, look at that. She has come as far as your boot. She never did that for us.','boss: Maybe you smell of somebody she met.')]],
  ['food','Leave something to eat, and money for her keep',{money:-5,sympathy:2,flags:MEND},[say('boss: That will keep her a year. She is not a big dog. She only looks a long way.')]]),stay(2)],
 'Irvin Sallee\'s dog still waits at the fork, and goes home with the last rider.');
back('boggs_cans','death','grim',2,'house:boggs:bereaved|kin',150,'Six Cans on a Wall',['joplin_quarry','commerce_mine'],DAY,
 [ped('lee','drifter','Lee Boggs',null,{weapon:'revolver'}),prop('wall','crate',n('lee',12,0))],[
 go('lee','A young man is shooting at six cans, and the cans are safe',{radius:10}),
 say('lee: Stand back! Stand further back than that.','lee: My brother Thurman was killed. He handled powder nineteen years and it was a man with a pistol. There is half a porch standing at home. So I bought one. I am going to find him, when I can hit something.','lee: You look as if you know how. What am I doing wrong?'),
 ...fork('He is holding it the way one holds a fish.',
  ['take','Buy the pistol off him for more than it cost',{money:-30,sympathy:4,flags:MEND},[say('lee: Thirty? I gave eight.','lee: You think I could not do it.','lee: No. Nor do I. Thurman would have laughed till he had to sit down. I will send Mother the thirty.')]],
  ['teach','Teach him to miss a little less',{sympathy:-1,flags:WORSE},[act('lee','Correct his grip','Show him how it is held',5),say('lee: Hey! Hey, I hit it! Did you see?','lee: Now I know what it feels like. I thought it would feel like something else.')]],
  ['say','Tell him the man he wants is standing in front of him',{heat:1,flags:SAID},[say('lee: ...','lee: I have got one in it. I have. I counted.','lee: Why did you have to have a face?'),stay(2),say('lee: Go on. Walk. I am going to shoot at that can, and I am going to miss it, and you had better be gone when I do.')]])],
 'Lee Boggs had bought a pistol for eight dollars and could not hit a can.');

back('whitcomb_keys','death','grim',2,'house:whitcomb:bereaved|kin',120,'Which Key Is Which',['boise_hotel','boise_store','boise_church'],DAY,
 [ped('nan','woman_town','Nan Whitcomb'),ped('guest','man_town','A guest without his shoes',n('nan',2,1))],[
 go('nan','A woman is trying keys, one after another, in a door that is not locked'),
 say('nan: There are forty. He never wrote down which. I said, Edgar, what if you should be ill? He said, then nobody will steal the spoons.','nan: He was the porter at the Crystal. They shot him by the pump, they were shooting at something. I asked Mrs. Ostrander for his place, and she said, can you carry? I have carried him home from a dance.','guest: Ma\'am, my shoes are in there.'),
 ...fork('She holds up the ring. One of the keys has a bit of red thread on it.',
  ['try','Go through the keys with her',{sympathy:3},[act('nan','Try the next one','Try the keys, and let her tell you about each',7),say('nan: That one is the cellar. That is the clock. This one, with the thread, that does not fit anything here.','nan: Oh. That is our own door.')]],
  ['pay','Give her money, and say Edgar lent it to you',{money:-25,sympathy:2,flags:MEND},[say('nan: He never had twenty-five dollars.','nan: But he would have said so, if he had lent it. He would have said it every day.')]])],
 'Nan Whitcomb learned which key was which. One of them was for their own door.');

// ------------------------------------------------------------ what a kindness did next
back('drury_shop','gift','warm',3,'house:drury:lifted',70,'Prop. L. Drury',['west_dallas_store','hoover_camp','west_dallas_church'],DAY,
 [ped('lottie','woman_town','Lottie Drury'),prop('tub','barrel',n('lottie',1.5,0))],[
 go('lottie','A woman on a ladder is painting a very large letter D'),
 say('lottie: Is it straight? Don\'t say yes to be nice.','lottie: Somebody gave me money, the way you give somebody a light. I had a tub on my shoulder at the time. I went home and sat and looked at it for a whole evening. And then I thought, that is a wringer. That is a wringer and a sign.','lottie: I have two women working for me. TWO. I shouted at one, Tuesday. It was wonderful. I said sorry after.'),
 on(act('tub','Hold the ladder','Hold the ladder for the R, the U, the R and the Y',6),{sympathy:3}),
 say('lottie: I would know them again, I said. And here I am talking, and I have not even looked down.','lottie: Oh.','lottie: Your shirts are free. Till one of us is dead. Pass me the brush.')],
 'It began with a wringer and a sign. By the summer Lottie Drury had six women working, and shouted at none of them.');
back('quarles_truck','gift','warm',2,'house:quarles:lifted',70,'Half a Truck',['west_dallas_scrap','barrow_station'],DAY,
 [ped('beto','worker','Lester Quarles'),car('truck','ford_tt_truck',n('beto',4,0,{snap:'road'}))],[
 go('beto','A man is polishing a truck that is made of at least three trucks'),
 say('beto: The front is from a hearse. The back is from a chicken farm. In the middle it is love.','beto: You people gave me a hand once, when I had nothing in it. I bought wheels. Then I needed something to put on the wheels.','beto: Now I carry for the whole street, and I do not charge the widows. My sister says that is why I shall never have a third truck. I say, I have only got half of the first.'),
 ...fork('He blows the horn for you. It is a hearse\'s horn. It is very sorry.',
  ['ride','Drive her for him, on her first job',{sympathy:3},[st('steal',{vehicle:'truck',deliver:'cement_works',objective:'Take the truck to the cement works, politely',failIf:[{vehicleDestroyed:'truck'}],failMessage:'She was three trucks. Now she is thirty.'}),say('beto: She likes you! She did not drop anything!')]],
  ['fuel','Pay for her first tank',{money:-3,sympathy:2},[say('beto: A whole tank. She will think it is Christmas, and go off.')]])],
 'Lester Quarles never charged the widows, and never had a third truck.');
back('gaines_lawyer','gift','warm',3,'house:gaines:lifted',90,'He Has Read the Book',['sharecropper_row','huntsville_diner'],DAY,
 [ped('reuben','worker','Reuben Gaines'),ped('law','man_town','Mr. Tilden, attorney',n('reuben',2,1)),ped('mae','farmer','A neighbour',n('reuben',3,3))],[
 go('reuben','Eight people are standing round one small man with a book'),
 say('reuben: Good day. I weigh at the gin. I have written down two weights for every bale for six years: theirs, and the one it was.','reuben: I had no use for it. A book like that is only a way to be sorry in order. Then somebody left us money, and we all sat down and voted, and we bought HIM.','law: Rented. I am rented by the day. But I have read the book, and I have not enjoyed anything so much since law school.'),
 ...fork('The attorney is looking at the gin the way a man looks at a dinner.',
  ['walk','Walk down to the gin with them',{sympathy:4,fame:1},[talk(take('law','cotton_gin','Walk with Mr. Tilden to the gin',{onFoot:true}),'law: You need not say anything. It is only that there are eight of them, and one always feels it more when there are nine.'),say('reuben: They have opened the door. They have never opened that door. We always went round.')]],
  ['pay','Pay for another week of him',{money:-35,sympathy:4},[say('law: A week! I could get as far as 1929 in a week!','reuben: Take your hat, Mr. Tilden. We are going in at the front.')]])],
 'The Caldwell gin paid back four hundred and six dollars, by the book of Reuben Gaines.');
back('unger_seed','gift','warm',2,'house:unger:lifted',120,'It Is Green',['kansas_grain','boise_store','relief_camp'],DAY,
 [ped('peter','farmer','Peter Unger'),ped('lise','woman_town','Lise Unger',n('peter',2,1)),prop('post','scarecrow',n('peter',5,3))],[
 go('peter','Two people are standing at a fence, looking hard at the ground'),
 say('lise: Do you see it? Tell him you see it. He thinks it is his eyes.','peter: With what you people gave us I bought rye, not wheat. Everybody laughed. Rye! For the wind to eat! And it has held the ground. You see? There. It is only so high. But it is holding.','peter: Four neighbours have been to look. They did not laugh, they asked where I got the seed.'),
 on(actAt(n('peter',4,2),'Kneel down and look','Get down on your knees and look along it',4),{sympathy:3}),
 say('lise: He goes out at night and holds the lantern to it. I said, Peter, let it sleep.','lise: Here. It is last year\'s bread, so to speak. It is all the bread there is. Eat.')],
 'Peter Unger\'s rye held the ground. By the next spring there were five farms with rye.');
back('hruska_bread','gift','warm',2,'house:hruska:lifted',70,'What Goes Round',['joplin','joplin_saloon','red_crown'],DAY,
 [ped('vera','woman_town','Vera Hruska'),ped('kid','drifter','A traveller',n('vera',1.5,1)),prop('b','crate',n('vera',1,0))],[
 go('vera','A woman is handing out bread to people who have got off a freight train'),
 say('vera: One each, and one for the pocket. No, no, the pocket is a rule.','vera: We had a bad time, and somebody helped us. A stranger, into the hand, and gone! You cannot give it back to a stranger. So Anton says, it must be given on. He is a philosopher since he has eaten.','kid: Ma\'am, is there a sermon with it?','vera: There is a sermon if you do not take it.'),
 ...fork('She has already put a loaf under your arm.',
  ['cut','Cut bread for a while',{sympathy:3},[act('b','Cut bread','Cut loaves until the crate is empty',7),say('vera: You cut too thick. Good. That is how it should be cut, by somebody who is not paying.')]],
  ['flour','Pay for tomorrow\'s flour',{money:-6,sympathy:3},[say('vera: Now it is your turn to go away before I thank you. Go, go!')]]),stay(1)],
 'Vera Hruska gave away nine hundred loaves, and had never found out whom to thank.');
back('beasley_bath','gift','warm',1,'house:beasley:lifted',60,'With a Clean Towel',['hot_springs','fayetteville_store'],{hours:[8,20]},
 [ped('clara','woman_town','Clara Beasley')],[
 go('clara','A woman with an armful of towels is counting the people on the road'),
 say('clara: I have been looking out for you for a week. I iron better when I am looking out for somebody.','clara: You gave me something when I needed it, and I never said. I sent my sister to the eye doctor. She has seen me now. She says I have got old, and she is so pleased about it.'),
 on(say('clara: These are for you. They are the good ones, with the hotel\'s name picked out. It took me two nights. If anybody asks, you were always clean.'),{sympathy:3,items:{salve:1,bandage:1}}),stay(1)],
 'Clara Beasley\'s sister saw her face, and said she had got old.');

back('ebersole_wheel','gift','warm',2,'house:ebersole:lifted',60,'One Turn for Nothing',['kansas_racetrack','kansas_grain'],{hours:[10,23]},
 [ped('carl','worker','Carl Ebersole'),prop('wheel','water_trough',n('carl',2,0))],[
 go('carl','A fairground hand is running after you with grease up to his elbows'),
 say('carl: Wait! Wait. You will not remember. You helped us out, a while back, and you did not stay to be told what it was for.','carl: It was for a bearing. The big wheel had stood since June. No wheel, no fair, no wages, not for any of us. It was eleven dollars, and nobody had it at the same time.','carl: She goes round. You can see Kansas. I have kept a seat.'),
 on(act('wheel','Grease the bearing with him','Give him a hand with the grease first',5),{sympathy:3,items:{coca_cola:2}}),
 say('carl: Up you get. If she stops at the top, that is not the bearing. That is me. I thought you would like to look.')],
 'The big wheel at the fairground had stood still for want of eleven dollars.');

// ------------------------------------------------------------ things that went on without you
back('watch_wrist','object','mixed',3,'trace:watch:2',90,'Eleven Minutes Slow',['dallas_boxing','dallas_speakeasy','joplin_saloon','kilgore_saloon','juke_joint'],EVE,
 [ped('sport','gangster','A man with a new watch')],[
 go('sport','A man keeps taking out his watch so that somebody will ask him the time'),
 say('sport: Nineteen minutes to. Solid gold. Well, gold. A beauty, isn\'t she? She was my grandfather\'s.','sport: Look inside the lid: E.W., 1911. That\'s him. Edgar... W-something. He was a railroad man.','sport: Runs eleven minutes slow. I would not have it touched. That is HIS eleven minutes.'),
 ...fork('You have seen those letters before, and it was not on his grandfather.',
  ['buy','Buy it off him',{money:-25,sympathy:1,items:{gold_watch:1}},[say('sport: Twenty-five? For Grandfather?','sport: Done. He was not that sort of railroad man.')]],
  ['ask','Ask what the E was for, once more',{sympathy:1},[say('sport: Edwin. Edmund. What are you, a policeman?','sport: Eleven dollars, all right? In a pawnshop! But when I hold it I feel like somebody\'s grandson. Leave me that.')]],
  ['tell','Tell him the right time',{},[say('sport: Is it? Is it so late?','sport: She has never been late. I expect it is everybody else.')]]),stay(1)],
 'The watch marked E.W. has had five owners. All of them say it was their grandfather\'s.');
back('watch_owner','object','grim',2,'trace:watch:3',300,'Two Men and One Watch',['dallas_station','joplin_station','drive_diner','dallas_pawn'],DAY,
 [ped('emil','worker','Emil Wendt'),ped('sport','gangster','The man with the watch',n('emil',1.2,0))],[
 go('emil','Two men are holding one watch, and neither is letting go'),
 say('emil: Look inside! It says E.W.! I am E.W.! I have been E.W. for fifty years!','sport: So was my grandfather!','emil: Thirty years on the railroad they gave me that, and somebody put a gun in my ribs, and now I meet it on the platform going by on another man!'),
 ...fork('They have both turned to look at you, because somebody has to be asked.',
  ['emil','Say you know for certain that it is his',{sympathy:3},[say('sport: And how would you know?','sport: ...Oh. I see how you would. Take it, Grandpa. I was never here.','emil: It is slow. It was never slow. What have you all been doing with it?')]],
  ['pay','Pay the other man what he gave for it',{money:-11,sympathy:3},[say('sport: Eleven dollars. Then nobody is out of pocket.','emil: Nobody? I have been asking strangers the time since March.')]],
  ['walk','Say it has nothing to do with you',{sympathy:-1},[say('emil: No. It never has. I have noticed that.')]])],
 'Emil Wendt got his thirty years back, eleven minutes slow.');
back('gun_boy','object','grim',3,'trace:gun:2',160,'The One with the Chipped Grip',['drive_diner','stringtown_jail','grapevine_store','joplin_police'],{},
 [ped('dep','deputy','Deputy Ransome'),ped('boy','drifter','Arlen Moody',n('dep',2,0),{behavior:'surrender'}),car('d','ford_police',n('dep',5,0,{snap:'road'}))],[
 go('dep','A deputy is writing down a revolver, and a young man is standing with his hands on a car'),
 say('dep: Chip out of the grip, left side. Same gun. That gun killed a man, son, and you were asleep on it.','boy: I bought it! Off a fellow at a dance, for three dollars! I only wanted to look as if I had one!','dep: They all bought it at a dance. That must be some dance.'),
 ...fork('You know that chip. You know what made it.',
  ['swap','Tell the deputy the right day, and that the boy was somewhere else',{sympathy:3,heat:.5,flags:SAID},[act('dep','Talk to the deputy','Say where the boy was',4),say('dep: You would swear to that? In front of Judge Sloane, with your name?','dep: No. I did not think so. ...I will tell you what I will do. I will go and look at my tyre for a minute.','boy: I am never going to a dance again.')]],
  ['draw','Take the boy off his hands',{sympathy:1,heat:2,fame:1},[st('hold_up',{key:'dep',objective:'Disarm the deputy'}),say('boy: Who ARE you?','boy: No, don\'t! Don\'t tell me! It will only turn out I had you off a fellow.')]],
  ['go','Drive on',{sympathy:-2},[say('boy: Ask them! Ask THEM, they look as if they know about guns!')]]),stay(1)],
 'The gun with the chipped grip went on without you. It nearly hanged a boy who wanted to look as if he had one.');
back('coat_son','object','warm',3,'trace:coat:2',180,'It Is a Good Coat',['dallas_station','drive_diner','grapevine_store','joplin_station'],{},
 [ped('tim','drifter','Tim Alder')],[
 go('tim','A young man is waiting for a lift, in an overcoat a size too large'),
 say('tim: Which way are you going? I am for the camp at the forest. Six months, planting trees. A dollar a day, and boots.','tim: It is my father\'s coat. Somebody gave it him, right off their own back, in the cold. He slept in it all that winter. I think it is why there is still a him.','tim: He said, you are going where it is colder. And he took it off. He had to be asked twice to let go of the sleeve.'),
 ...fork('You know that tear by the pocket. It has been mended, by somebody who took their time.',
  ['ride','Give him a lift',{sympathy:3},[talk(take('tim','state_line_store','Take Tim Alder as far as the state line'),'tim: There was a ticket stub in the pocket, from a picture house in Dallas. We made up who they were. My sister says a lady in the pictures. Dad says, no, somebody who had been cold.','tim: I am to give it on, when I am done with it. That is the arrangement.')]],
  ['gloves','Give him what you have in your pockets as well',{money:-10,sympathy:3},[say('tim: Say, do you do this a lot?','tim: You look at that coat as if you knew it.')]]),stay(1)],
 'The coat went from the father to the son, and from the son to a man in Oregon with a cough.');
back('car_doctor','object','grim',3,'trace:car:1',20,'The Doctor Is Walking',['joplin','west_dallas_church','drive_diner','kilgore_field','gibsland_store','boise_store','grapevine_store'],{hours:[18,6]},
 [ped('doc','doctor','Dr. Amy Lindgren')],[
 go('doc','Somebody with a black bag is walking along the road in the dark, nearly running'),
 say('doc: Are you going on? You are going on now. I am a doctor. My car was stolen, and I have a woman four miles off who is having twins, or thinks so.','doc: I left it for ten minutes with the engine warm. I leave it so on purpose. I expect they were glad.'),
 ...fork('She has already opened your door.',
  ['drive','Drive her, as fast as it will go',{sympathy:4,flags:MEND},[talk(take('doc','red_river_bridge','Get Dr. Lindgren to the bridge road. She is holding on to the dashboard',{timeLimit:420,failMessage:'She got out, and ran the last mile.'}),'doc: I thought I drove fast!','doc: If you see a black Ford with a blanket in the back, that is mine. There were four hot-water bottles in it. Who steals four hot-water bottles?'),on(say('doc: That lamp there. She has put a lamp out. Good girl.','doc: You drive as if somebody were always behind you. Bless you for it.'),{items:{bandage:2}})]],
  ['give','Give her your car',{sympathy:5,fame:1},[say('doc: Give me your... And what will YOU do?','doc: Yes. I see. That is more or less what I have been doing. Good night!')]],
  ['no','Say that you are not going that way',{sympathy:-3},[say('doc: Then get out of my road.')]])],
 'It was twins. Dr. Lindgren got her Ford back in the spring, without the hot-water bottles.');
back('medicine_nurse','object','grim',3,'trace:medicine:1',30,'Half of Everything',['dallas_hospital','platte_doctor','relief_camp','hoover_camp'],{},
 [ped('nurse','waitress','Nurse Colley'),prop('box','crate',n('nurse',1,0))],[
 go('nurse','A nurse is breaking tablets in half with a butter knife'),
 say('nurse: Do not joggle me. Half for the leg, half for the chest. The chest will not know.','nurse: The cupboard was robbed. I do not even mind the money. They took the morphine, and there is a man on the second floor who fell off a derrick, and he has asked me very nicely, every hour, what time it is.'),
 ...fork('She has written a list on her cuff. Most of it is crossed out.',
  ['money','Pay to fill the cupboard again',{money:-45,sympathy:4,flags:MEND},[say('nurse: Forty-five. That is all of it but the ether.','nurse: He will sleep. I will tell him it is half past nine, and he will be asleep. What an odd thing to buy somebody.')]],
  ['give','Give her the bandages you have',{sympathy:2},[say('nurse: These are ours. That is our stamp.','nurse: I am not going to ask. I have eleven people to turn over.')]],
  ['sit','Go and sit with the man on the second floor',{sympathy:3},[actAt(n('nurse',4,3),'Tell him the time','Sit under his window and tell him the time',8),say('nurse: He says you told him about driving at night. He says to go on.')]])],
 'A man on the second floor asked, every hour, very nicely, what time it was.');
back('bill_waitress','object','mixed',2,'trace:bills:1',60,'Her Tip',['drive_diner','dallas_cafe','gibsland_cafe','huntsville_diner'],{hours:[7,21]},
 [ped('may','waitress','May Dollar'),ped('man','man_town','A man with a printed list',n('may',2.5,1))],[
 go('may','A waitress is crying with rage at a five-dollar bill'),
 say('may: He LEFT it. It was a tip. I have never had a five-dollar tip, and he says it is evidence.','man: The number is on the list, miss. It came out of a bank in a sack. I must ask who gave it you.','may: A nice man! He had the pie! You people had better not be nice to me, if this is what it is!'),
 ...fork('You have one or two just like it on you.',
  ['swap','Give her a clean five for it',{money:-5,sympathy:3},[say('may: Is this one all right? Hold it up. Read him the number.','man: It is not on my list.','may: Then I am going to SPEND it. Before I put this apron on again.')]],
  ['list','Ask the man whether you might see his list',{sympathy:1,heat:.5},[act('man','Read the list','Look at the numbers',3),say('man: There are four hundred. They are turning up all over. It is wonderful, how far a robbery gets. That one bought a hat, and a burial, and a goat.')]]),stay(1)],
 'The numbered bills bought a hat, a burial and a goat, and one waitress lost her tip.');
back('plate_bell','object','mixed',2,'trace:plate:1',60,'They Were Saving for a Bell',['gibsland_church','west_dallas_church','boise_church','revival_tent'],DAY,
 [ped('sis','woman_town','A lady of the church'),ped('ringer','farmer','A man with a frying pan',n('sis',2,0))],[
 go('sis','A man is calling people to church with a frying pan'),
 say('sis: Harder, Willard. Mrs. Loftis is deaf on this side.','sis: We had thirty-one dollars toward a bell. It was taken out of the box. I do not say stolen. I say borrowed by somebody who did not know the word.','ringer: I had got quite fond of the idea of a bell.'),
 ...fork('It is a very flat sort of note, and people are coming all the same.',
  ['bell','Put a bell in the box',{money:-60,sympathy:5,flags:MEND},[say('sis: That is sixty. That is a bell and a rope!','sis: We shall want to put a name on it. ...No? Then we shall put, From One Who Knew the Word.')]],
  ['ring','Take a turn at the frying pan',{sympathy:2},[act('ringer','Ring','Ring for the ten o\'clock',5),say('ringer: You hit it like you meant it. I think that brought in the Baptists.')]])],
 'The bell says, From One Who Knew the Word. Or there is still a frying pan.');
back('ledger_mailbox','object','warm',3,'trace:ledger:1',90,'Whose Name Is on It',['boise_city','kansas_grain','boise_bank','grapevine_bank','gibsland_bank','joplin_bank','kilgore_bank'],DAY,
 [ped('old','farmer','A farmer with a paint pot'),ped('wife','woman_town','His wife',n('old',2,0))],[
 go('old','A farmer is painting a mailbox, and standing back, and painting it again'),
 say('old: Does it want a full stop after it?','wife: He has done it three times. It was only ever on the bank\'s book, whose place this is. And somebody burned the book!','wife: They came out from town to tell us we still owed. They were ever so polite. They asked had we any idea how much.','old: I said I would have to look it up.'),
 on(act('old','Give your opinion','Stand back, and look at the name with him',4),{sympathy:4,items:{pie:1}}),
 say('old: Leave it. Let it run a little. That way they can see it is wet.')],
 'Forty-three names were painted on mailboxes that month. Some of them ran.');
back('hostage_tale','object','warm',2,'trace:hostage:1',60,'The Way He Tells It',['dallas_barber','dallas_cafe','joplin_saloon','grapevine_store','gibsland_cafe','drive_diner','kilgore_saloon'],{hours:[9,22]},
 [ped('ern','man_town','Ernest Pickard'),ped('a','man_town','A listener',n('ern',2,1)),ped('b','worker','Another listener',n('ern',2,-1)),ped('c','farmer','A third',n('ern',3,0))],[
 go('ern','A small man is telling a story to a ring of people, and doing all the voices'),
 say('ern: And there I was with my hands up, and I looked him in the eye, and I said, "Sir, you will have to go THROUGH me!"','a: Last week you gave him cigarettes.','ern: That was after! And they let me go at a crossroads, with a dollar for the bus, and he said, "Pickard, you are a brave man."'),
 ...fork('He has seen you over their heads. He has gone the colour of paper, and he is still holding his arms out.',
  ['yes','Say that you heard it happened just like that',{sympathy:4,fame:1},[say('b: There! They heard it too!','ern: ...Yes. Yes! Just like that.','ern: He was quite tall, as I recall. Handsome. Everybody was very well behaved.')]],
  ['wink','Ask what became of the dollar',{sympathy:3},[say('ern: I framed it.','c: He did, too. It is over the stove. His wife dusts it.')]]),stay(1)],
 'Ernest Pickard told it for forty years. In the end he had driven the car.');
back('basket_plate','object','warm',2,'trace:basket:1',40,'Somebody\'s Pie Plate',['hoover_camp','west_dallas_store','joplin','boise_store','gibsland_store','huntsville_diner','drive_diner'],DAY,
 [ped('ma','woman_town','Hester Lyle')],[
 go('ma','A woman is carrying a clean plate from door to door'),
 say('ma: Is this yours? Is it anybody\'s? I have asked at eleven houses.','ma: Somebody left us food, when we had come down to salt. It was in this. I cannot eat off another woman\'s plate and not take it back. I have lain awake about it.'),
 ...fork('It is a plain tin plate, with a dent. It came from a store, for nothing, with the groceries.',
  ['mine','Say that it is yours',{sympathy:3,items:{pie:1}},[say('ma: Oh, thank God. Here. I could not bring it back empty, so there is a pie on it. That is how it is done.','ma: Now you will have to bring ME the plate.')]],
  ['keep','Say that it is hers now',{sympathy:2},[say('ma: Mine? Then I shall have to put something in it for somebody.','ma: Oh, that is sly. That is very sly.')]])],
 'The plate has been to thirty houses. It has never yet gone back empty.');

// ------------------------------------------------------------ what grew where something was broken
back('owner_dallas','renewal','warm',2,'owner:dallas',100,'Under New Management',['dallas_market','dallas_cafe','dallas_guns','dallas_garage'],DAY,
 [ped('new','man_town','Leopold Fisk')],[
 go('new','A man is scraping one name off a window and holding another ready'),
 say('new: Good morning! Fisk. Leopold Fisk, of nowhere in particular. I have bought a shop! I have bought it for a third of what it is worth, on account of robbers.','new: The last man could not sleep. So he sold it to me, and he sleeps in Galveston. My wife asked, "Leopold, and what if they come back?" I said, "Rosalind, they never go to the same place twice."','new: You have gone quiet. DO they?'),
 ...fork('He has a very new bell on the door, and very little on the shelves.',
  ['luck','Tell him they will not come to him',{sympathy:3,fame:1},[say('new: You say it as if you had asked them.','new: Then I will put the good cups in the window.')]],
  ['advice','Tell him where to keep the money',{sympathy:2},[say('new: In the flour? Not the tea? But everyone would look in the... Oh! You ARE in the insurance line!')]])],
 'Leopold Fisk kept his money in the flour, and slept.');
back('owner_joplin','renewal','mixed',2,'owner:joplin',100,'The Widow\'s Counter',['joplin_station','platte_doctor','commerce_garage'],DAY,
 [ped('ola','woman_town','Bertha Nagle')],[
 go('ola','A woman is carrying a cash register along the street in her arms'),
 say('ola: Mind. It bites. It is the one thing they left, and they only left it because it was open.','ola: It was my cousin\'s business. After the trouble he said, "Bertha, I am done." I had been nineteen years a widow and nobody had ever asked me if I was done. So I said, "Give me the key."','ola: I have put in a bell, a bench and a shotgun. The bench is for customers.'),
 ...fork('She is not young, and it is a heavy thing.',
  ['carry','Carry it for her',{sympathy:3},[talk(take('ola','platte_store','Carry the register for Bertha Nagle'),'ola: You have a nice way of holding it. As if you had done it before.'),say('ola: Down there. Thank you. You get the first sale, and you pay full price, and that is how I shall know it is a business.')]],
  ['wish','Wish her a quiet year',{sympathy:2},[say('ola: Quiet! I have HAD quiet.')]])],
 'Bertha Nagle had been nineteen years a widow when somebody robbed her cousin.');
back('insurance_man','renewal','mixed',2,'fear:any',60,'Forty Cents a Week',['drive_diner','state_line_store','grapevine_store','joplin','dallas_hotel','gibsland_store','boise_hotel','kilgore_bank'],DAY,
 [ped('agent','man_town','Mr. J. Alvah Prine'),car('c','essex_coach',n('agent',4,0,{snap:'road'}))],[
 go('agent','A man in a straw hat is changing a tyre and whistling'),
 say('agent: Prine, Midland Surety. Robbery, burglary, larceny from the person. Forty cents a week! I sold eleven before lunch. I tell you, this is God\'s own country.','agent: A year ago I sold hail. You cannot depend on hail. But these people, whoever they are! So regular! I have put them in a chart.','agent: Look at that line. If they keep it up until June I can marry.'),
 ...fork('It is a beautiful chart. You are in red.',
  ['buy','Buy a policy',{money:-.4,sympathy:1},[say('agent: And the name? "Smith." Everybody on this road is a Smith. You would think it would lower the risk.')]],
  ['chart','Tell him that the third one was not them',{sympathy:1,fame:1},[say('agent: Not them? The feed store? But then the curve is... why, then it is steeper!','agent: Friend, you have given me a honeymoon.')]]),stay(1)],
 'Mr. J. Alvah Prine married in June. He named the boat after the third quarter.');
back('guard_laidoff','renewal','mixed',2,'trace:guard:1',200,'Nothing Happened',['dallas_hotel','joplin_station','gibsland_store','boise_store','kilgore_saloon','grapevine_store','drive_diner'],DAY,
 [ped('g','drifter','Virgil Amos')],[
 go('g','A big man is sitting on his suitcase, with a peaked cap in his hands'),
 say('g: I was a guard. Outside a store. They took on six of us, after all that shooting, and it was the best job I ever had. I had a chair.','g: And then nothing happened. Week after week. I guarded it so well they let me go.','g: I do not wish anybody harm. But if somebody could see their way to rob a feed store. Just a small one.'),
 ...fork('He looks at you with great goodwill, and no idea at all.',
  ['job','Find him something else: tell him who is hiring',{sympathy:3},[say('g: Night man at the ice plant? Is there a chair?','g: God bless you. If I ever do meet those people I will tell them about you.')]],
  ['dollar','Give him five dollars and say it is from the management',{money:-5,sympathy:2},[say('g: Severance! I have heard of that.')]])],
 'Virgil Amos guarded a feed store so well that they let him go.');
back('committee','renewal','mixed',2,'fear:joplin',40,'The Committee Drills',['joplin_station','joplin_police','commerce_garage','platte_doctor'],EVE,
 [ped('cap','banker','Captain Orville Trask, notary'),ped('m1','man_town','A dentist',n('cap',3,1),{weapon:'shotgun'}),ped('m2','man_town','A pastry cook',n('cap',4,1),{weapon:'shotgun'}),ped('m3','farmer','A man in slippers',n('cap',5,1))],[
 go('cap','Four citizens are drilling under a street lamp. They have two shotguns'),
 say('cap: Halt! Who goes there? No, you say it, Milton, it is your turn.','m1: Good evening. We are the committee. It is on account of the outrages. Have you seen anything?','m2: If we do see them, Orville, what is it we do? I have asked it before.','cap: We form a line!','m3: I have to be home by ten.'),
 ...fork('They have formed the line. It is across the only way out of town, and you are on the wrong side of it.',
  ['inspect','Inspect them',{sympathy:3,fame:1},[act('cap','Walk down the line','Look them up and down, slowly',5),say('cap: From the Governor? Tonight? Nobody told me! Milton, your button!','m2: I think that went well. Did it? What did they look like?')]],
  ['cakes','Ask the pastry cook to bring something next time',{sympathy:2},[say('m2: You know, I SAID that. I said, we could be a committee with cakes.')]],
  ['home','Tell them to go home before they are hurt',{sympathy:2},[say('m1: That is what my wife says. She is a better shot, too.','cap: ...Fall out. Quietly.')]])],
 'The committee never met anybody. It still meets, for cakes.');
// ------------------------------------------------------------ a county where people are being killed
back('undertaker','blood','grim',3,'blood:any',20,'Five Foot Nine',['dallas_market','joplin_station','gibsland_store','boise_store','kilgore_saloon','grapevine_store','drive_diner'],DAY,
 [ped('und','man_town','Mr. Ambrose Pettibone'),prop('box','crate',n('und',2,0))],[
 go('und','A man in black is sawing planks at the roadside, with his coat folded on a coffin'),
 say('und: Forgive the sawdust. I do not usually work out of doors. I do not usually work past Wednesday.','und: Eleven this month. In a good winter I have four, and they are old, and I have been to school with them. I have run out of pine. I have run out of handles.','und: Five foot nine, and a half. ...I beg your pardon. One gets into the way of it.'),
 ...fork('He has put down his pencil. There is a number on the plank, and it is yours.',
  ['wood','Buy him a load of pine',{money:-30,sympathy:3},[say('und: That is handsome. Most people hope I shall not need it.','und: You did not say so. You did not say anything, now that I think.')]],
  ['saw','Hold the plank for him',{sympathy:2},[act('box','Hold the plank','Hold it steady while he saws',6),say('und: You have a very steady hand. The last one shook, and he was only the brother.')]],
  ['ask','Ask what he does if business gets worse',{},[say('und: I have a nephew who paints signs. He says there is no money in signs.','und: I would give a great deal to be painting signs.')]])],
 'Mr. Pettibone ran out of pine, and then of handles.');
back('walk_home','blood','mixed',3,'blood:any',20,'Eight Men and a Lamp',['cement_works','dallas_station','commerce_mine','kilgore_field','lumber_mill','kansas_grain','drive_diner'],{hours:[17,23]},
 [ped('lead','worker','Hugh Dacey'),ped('b','worker','A man in the middle',n('lead',-2,0)),ped('c','worker','A man in the middle',n('lead',-3.5,0)),ped('d','worker','The last man',n('lead',-5,0)),prop('lamp','lantern',n('lead',1,0))],[
 go('lead','Men are walking home from work in single file, holding on to one rope'),
 say('lead: Evening. Fall in, if you are going our way. Nobody goes home alone now.','lead: We leave them off one at a time. The trouble is the last man. We draw for it.','d: I have been last four times. I think there is something wrong with the hat.'),
 ...fork('The last man has the end of the rope wound round his hand.',
  ['last','Walk at the end yourself',{sympathy:4},[talk(actAt(n('lead',40,8),'Let go of the rope','Walk at the end of the rope, as far as the last door',3,{onFoot:true}),'d: You are not afraid? Out there on the end?','lead: Look at that. The dogs have stopped. They always go for the last man.'),say('d: That is me. That is my door. Good night. Listen, how will YOU get home?')]],
  ['front','Tell them they are safe tonight',{sympathy:1},[say('lead: That is what the fellow said to Bill Yancey.','lead: You say it as if you had it in writing.')]]),stay(1)],
 'Men walked home on a rope that season, and drew lots for the end of it.');
back('name_list','blood','grim',3,'blood:any',40,'Would You Read the Next',['west_dallas_church','gibsland_church','boise_church','revival_tent','joplin_station'],DAY,
 [ped('rev','preacher','Rev. Tobias Lunt'),ped('a','woman_town','A woman with a hat in her hands',n('rev',2,2)),ped('b','farmer','A man in a borrowed tie',n('rev',3,1))],[
 go('rev','A preacher with no voice left is reading a list, out of doors, because there was no room inside'),
 say('rev: Friend, have you your glasses? Have you a voice? I have read it at nine and at eleven, and I have got as far as the P\'s.','rev: They only want to hear it said. Loudly. And then leave a space.'),
 ...fork('There are nineteen names, in three different inks.',
  ['read','Read the rest of them out',{sympathy:3},[act('rev','Read','Read the names. Leave a space after each',9),say('a: That was mine. The fourth. You said it right. Most people put the weight on the wrong end.','rev: You slowed down. Everybody slows down. There was one you did not need to look at the paper for.')]],
  ['add','Tell him one is missing',{sympathy:1,flags:SAID},[say('rev: Who? Nobody has told us of any...','rev: And how do you come to know that, friend, before his people do?','rev: No. Say the name. Say the name first.')]],
  ['go','Say you have no voice either',{sympathy:-1},[say('rev: No. It takes it out of one.')]]),stay(1)],
 'The Rev. Tobias Lunt lost his voice at the letter P.');
back('knock_twice','blood','mixed',2,'blood:any',20,'Who Is It',['dallas_barber','joplin_saloon','platte_doctor','boise_hotel','gibsland_cafe','huntsville_diner'],{hours:[10,20]},
 [ped('voice','man_town','A voice behind a door'),ped('cus','man_town','A man with half a beard',n('voice',2,1))],[
 go('voice','A man with half his face shaved is standing outside a locked door'),
 say('cus: He put me out! He heard a car stop, he put me out, and he locked it.','voice: What is the word?','cus: There was no word this morning!','voice: There is one now. How do I know you are not them? THEY would say they were Arthur.'),
 ...fork('An eye has come to the keyhole. It looks at you, and it stays there.',
  ['song','Tell Arthur to say something only Arthur would know',{sympathy:3},[say('cus: You owe me for the canary, Leonard.','voice: ...That is Arthur.','voice: You, behind him. You stand there until I have shut it again.')]],
  ['pay','Finish the shave yourself',{sympathy:2,fame:1},[act('cus','Shave him','He has the razor in his hand. Be careful',7),say('cus: You are good at that. I hardly breathed. Was I supposed to breathe?','voice: Ask them the word!')]],
  ['away','Walk away, slowly, where the eye can see it',{sympathy:1},[say('voice: They are going. Arthur? ...Arthur, was that them?')]])],
 'Arthur was let in when he remembered the canary.');
back('last_train','blood','grim',2,'blood:any',60,'One Way',['dallas_station','joplin_station','boise_hotel','state_line_store','kilgore_field'],{},
 [ped('w','woman_town','Mrs. Lorna Teasley'),prop('t','crate',n('w',1,0))],[
 go('w','A woman is sitting on a trunk, with a clock in her lap, facing away from the town'),
 say('w: I am not looking at it. I said, when I have shut the door I am not going to look.','w: On my side of the street there was a light at the Coles\', and one at the Pruitts\', and Mr. Beal, who snored. Last night I sat on the porch, and I was the street.','w: Nobody has done a thing to me. You understand? I have only run out of people to say good night to.'),
 ...fork('The clock is right. She winds it all the same.',
  ['lift','Put the trunk up for her, and wait until she has gone',{sympathy:3},[act('t','Lift the trunk','Take the trunk',4),say('w: Good night.','w: There. That is the last one I had.')]],
  ['stay','Ask her to stay',{sympathy:1},[say('w: Are you going to live there? In the Coles\' house?','w: No. You are on your way somewhere. You have had the motor running all this time.')]]),stay(1)],
 'Mrs. Teasley had run out of people to say good night to.');
back('postcards','blood','mixed',2,'blood:any',40,'Where It Happened',['dallas_hotel','joplin','kilgore_saloon','gibsland','drive_diner','grapevine_store'],DAY,
 [ped('m','man_town','Cyril Stope'),ped('l','woman_town','A lady from out of town',n('m',2,1))],[
 go('m','A man with a camera is showing visitors a hole in a wall'),
 say('m: THIS hole, ladies and gentlemen. Put your finger in it. A dime with the finger, a nickel without. He stood where the gentleman there is standing.','l: Did he suffer?','m: For fifteen cents he suffered a good deal.'),
 ...fork('It is the wrong wall. It was the other side of the street.',
  ['right','Tell him it was the other side',{},[say('m: It was not. I have had cards printed.','m: ...How do you know? You were THERE? Madam! Madam, a dollar, with a witness!')]],
  ['stop','Buy all the cards, and the plate',{money:-15,sympathy:3},[say('m: All sixty? A collector!','m: Oh. You are not a collector. Was he yours? I am sorry. One forgets that they are anybody\'s.')]],
  ['pose','Put your finger in the hole',{money:-.1,sympathy:-2,fame:1},[say('m: Smile! There. You have a wonderful face for it.')]])],
 'Sixty postcards of the wrong wall were sold, at a nickel.');

// ------------------------------------------------------------ a county that has stopped keeping money
back('dear_sirs','care','warm',3,'care:any',20,'To Whom It May Concern',['grapevine_store','boise_store','gibsland_store','west_dallas_store','state_line_store','dallas_market','fayetteville_store'],DAY,
 [ped('k','man_town','Mr. Walter Ives'),prop('till','crate',n('k',1.5,0))],[
 go('k','A shopkeeper has put his cash drawer out on the porch, open, with a letter pinned to it'),
 say('k: Read it! Read it out. I was up till two with it.','k: "Dear Sirs. There is ten dollars in here and there is never more than ten dollars in here. The rest goes to town with the egg man. Kindly do not break the glass, it is the third. Yours faithfully."','k: Is "faithfully" right? My wife says "truly".'),
 ...fork('He has left them a pencil, on a string, in case they should wish to reply.',
  ['reply','Write a reply',{sympathy:3,fame:1},[act('till','Write','Take the pencil and write something civil',5),say('k: "Dear Sir. Received with thanks. We have not taken the ten. The glass was an accident."','k: Ha! That is good. That is just how they would... that is...','k: "Faithfully" was right, then.')]],
  ['ten','Take the ten dollars',{money:10,sympathy:-3},[say('k: But I did not mean...','k: Well. I suppose I did, at that. It works. They did not break the glass.')]],
  ['truly','Agree with his wife',{sympathy:2},[say('k: Everybody does. Forty years. I had hoped for one stranger.')]])],
 'Mr. Ives wrote to his robbers. He always hoped for an answer.');
back('hen_change','care','warm',2,'care:any',20,'Change for a Hen',['drive_diner','boise_store','huntsville_diner','gibsland_cafe','red_crown','grapevine_store'],{hours:[7,20]},
 [ped('f','farmer','Clovis Hartnett'),ped('w','waitress','Ina Bell',n('f',2,0))],[
 go('f','A farmer is trying to pay for breakfast with a live hen'),
 say('w: I cannot give change for a hen, Clovis.','f: There is no money in the place, she says. There is no money in ANY place. It has all gone to bed in the bank at Dallas. They keep getting held up, so they have stopped having any.','f: She is worth sixty cents. The breakfast was thirty-five. I am owed twenty-five cents\' worth of something.'),
 ...fork('The hen looks at you as if you might know.',
  ['hen','Buy the hen for sixty cents',{money:-.6,sympathy:3},[say('w: MONEY! Clovis, look, coins!','f: I remember those.','w: Mister, do you want your hen in a sack?')]],
  ['egg','Suggest that he waits until she has laid twenty-five cents\' worth',{sympathy:3},[say('f: At two cents an egg. That is a week Thursday.','w: Then sit down, the pair of you. I will bring some more coffee.')]])],
 'For some weeks a hen was worth sixty cents, and nobody could change one.');
back('heavy_piano','care','mixed',3,'care:any',60,'It Does Not Play',['dallas_bank','joplin_bank','gibsland_bank','kilgore_bank','grapevine_bank','boise_bank'],DAY,
 [ped('one','banker','Mr. Osgood, in overalls'),ped('two','banker','Mr. Lyle Finch, in overalls',n('one',3,0)),prop('piano','pump_organ',n('one',1.5,0)),car('truck','truck_flatbed',n('one',7,0,{snap:'road'}))],[
 go('one','Two men in brand-new overalls and polished shoes cannot get an organ on to a truck'),
 say('one: We are piano movers. Good day. We move pianos.','two: It is an organ, Mr. Osgood.','one: It is for a church! In Dallas. It is not at all heavy.','two: It is the heaviest thing I have ever touched. There is only paper in it, sir, how can it...'),
 ...fork('One of the pipes has a paper band round it. You know those bands.',
  ['help','Help them lift it, and wish the church joy of it',{sympathy:4,fame:1},[act('piano','Lift','Take the heavy end',6),say('one: You are most kind. We were told to trust nobody.','two: He looked straight at it, sir.','one: Hush. He is musical.')]],
  ['play','Ask them to play something',{sympathy:2},[say('one: It is not in tune.','two: I can play "Abide with Me", sir.','one: You cannot, Lyle. It is FULL.')]],
  ['open','Lift the lid, and help yourself',{money:280,heat:2.5,sympathy:-1,flags:WORSE},[act('piano','Open it','Open the organ',5),say('two: That is what comes of hiding it, Mr. Osgood. In the vault they would have had to work.')]])],
 'The Merchants Bank sent its cash to Dallas in a church organ, twice a week, and never once in tune.');
back('safe_sleeper','care','mixed',2,'care:any',30,'Night Clerk of the Safe',['kilgore_bank','grapevine_bank','dallas_pawn','joplin_jeweler','boise_bank'],{hours:[20,24]},
 [ped('c','man_town','Eugene Tarrant'),prop('lamp','lantern',n('c',1,0))],[
 go('c','A man in a nightshirt is standing in the road with a pillow, looking at a lighted window'),
 say('c: I have locked myself out. I am supposed to be IN there. I sleep on it.','c: On the safe. Since the robberies. It is only four feet long. I had a dream that it opened, and I stepped out to see, and the door went shut behind me.','c: If you were robbers this would be your night. Ha! There\'s not above twenty dollars in it. We send it off at noon. I am guarding the idea.'),
 ...fork('He has very cold feet, and no key.',
  ['window','Give him a leg up to the window',{sympathy:3},[actAt(n('c',5,-3),'Give him a leg up','Lift Eugene Tarrant to the window',4),say('c: You did that catch with one finger! It is supposed to be the good kind!','c: I will not tell them. They would only make me sleep on the window.')]],
  ['coat','Lend him your coat until morning',{sympathy:3},[say('c: It is heavy. What have you got in the...','c: I am not going to ask what you have got in the pocket.')]]),stay(1)],
 'Eugene Tarrant slept on a safe with twenty dollars in it. He was guarding the idea.');
export default RETURNS;
