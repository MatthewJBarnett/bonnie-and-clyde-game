// What comes back face to face. Nobody in these scenes explains a system, and nobody but the players knows who began it. The dead have names, families and work.
// Choices set rip_mend (the family is on its feet again) or rip_worse; the code reads and clears both.
import {back,RETURNS,ped,foe,car,prop,pick,say,go,act,actAt,take,get,to,talk,on,st,fork,n} from './_kit.js';
const DAY={hours:[7,19]},EVE={hours:[17,24]},MEND={rip_mend:true},WORSE={rip_worse:true},SAID={rip_told:true},stay=s=>st('wait',{seconds:s});

// ------------------------------------------------------------ a Friday without wages
back('hruska_road','wages','grim',3,'house:hruska:gone',200,'A Lift as Far as the Highway',['red_crown','commerce_mine','joplin','dexfield_park'],{},
 [ped('anton','worker','Anton Hruska')],[
 go('anton','Talk to the man carrying a mattress along the road',{radius:9}),
 say("anton: Could you give me a lift to the south road? I am looking for work in Texas.","anton: I was a miner here in Joplin. Robbers stole our wages from the mine office, so I could not pay my rent, and I lost my house."),
 ...fork('Anton Hruska has lost his house because of the robbery at the mine.',
  ['ride','Give him a lift',{sympathy:3,flags:MEND},[talk(take('anton','drive_diner','Drive Anton Hruska south to the diner'),
   'anton: I worked in the lead mine for eleven years, and I never missed a day.','anton: Then the robbers came on a payday. The company said it had no money left for us, and that we should ask the robbers.',
   'anton: The grocery store would not give us any more credit. The landlord put us out on the first of the month.','anton: My wife is staying with her sister. I will send for her when I have work.'),
   say('anton: You can let me out here. Thank you.','anton: I am not even angry with those robbers any more. I would only like to know what they spent our money on.')]],
  ['pay','Hide forty dollars in his mattress',{money:-40,sympathy:4,flags:MEND},[say('anton: I saw you put money in there. It is a lot of money.','anton: I should say no, but I need it. Thank you. I will send for my wife.')]],
  ['tell','Tell him that you robbed the mine',{sympathy:-1,flags:SAID},[say('anton: It was you? You took the wages of everybody in the mine.','anton: We lived in the blue house behind the depot. I built the front step myself. Go and look at it, and see who lives there now.')]]),stay(1)],
 'Anton Hruska lost his house after the wages at the mine were stolen. He walked eleven miles with his mattress.');
back('corrigan_table','wages','grim',2,'house:corrigan:short|owing',90,'A Kitchen Table for Sale',['joplin_station','joplin_saloon','commerce_garage'],DAY,
 [ped('nettie','woman_town','Nettie Corrigan'),prop('table','crate',n('nettie',1.5,0))],[
 go('nettie','Talk to the woman who is selling a kitchen table'),
 say("nettie: Would you like to buy this table? It's four dollars, and it seats six.","nettie: My husband Tom runs the hoist at the mine. Robbers took the wages on payday, so the company hasn't paid him. I'm selling our furniture to buy food."),
 ...fork('Somebody has cut the heights and names of five children into the edge of the table.',
  ['buy','Pay her ten dollars and let her keep the table',{money:-10,sympathy:3,flags:MEND},[say("nettie: You've paid for it. Don't you want to take it with you?","nettie: You mean we can keep it? Thank you. Come and eat with us, any evening you like.")]],
  ['cheap','Offer her two dollars',{money:-2,sympathy:-2,flags:WORSE},[say("nettie: It's worth twice that. But I need the money today, so all right.","nettie: Please be careful with that edge. I marked my children's heights on it.")]],
  ['go','Say that you do not need a table',{},[say("nettie: Nobody does. I've asked everybody on this street since eight o'clock.")]])],
 'Nettie Corrigan had to sell her kitchen table because her husband was not paid.');
back('nance_boots','wages','mixed',2,'house:nance:short|owing',90,'One Pair of Boots',['cement_works','west_dallas_store'],{hours:[5,8]},
 [ped('roy','worker','Elbert Nance'),ped('dean','worker','Dean Nance',n('roy',2,0))],[
 go('roy','Talk to the two brothers who are sharing a pair of boots'),
 say("dean: Give me the boots, Elbert. My shift starts in ten minutes.","roy: We only have one pair between us. I work nights at the cement works and my brother Dean works days, so we trade them here every morning.","roy: We were going to buy a second pair last week. Then somebody robbed the cash box at the works, and we didn't get paid."),
 ...fork('The boots are worn through, and there is newspaper in the toes.',
  ['boots','Give them five dollars for a second pair',{money:-5,sympathy:3,flags:MEND},[say("roy: Five dollars? That'll buy a good pair. Thank you.","dean: I'll go to the store after my shift. Then you can walk home in your own boots, Elbert.")]],
  ['laugh','Ask who wears them on Sundays',{sympathy:1},[say("dean: Whoever goes to church. The other one stays in bed.")]]),stay(1)],
 'The Nance brothers shared one pair of boots for five weeks.');
back('maddern_share','wages','mixed',2,'house:maddern:short|owing|gone',90,'Paid in Shares',['kilgore_field','kilgore_saloon','kilgore_bank'],DAY,
 [ped('pete','worker','Pete Maddern')],[
 go('pete','Talk to the oil worker with a printed certificate'),
 say("pete: Would you buy this from me? It's a share in an oil well. It says forty dollars on it.","pete: I work on the oil field. Robbers got our payroll, so the boss paid us in shares instead. But no store will take them, and I haven't eaten since yesterday."),
 ...fork('Pete Maddern needs money for food.',
  ['buy','Buy his share for ten dollars',{money:-10,sympathy:2,flags:MEND},[say("pete: Ten dollars! Thank you. I hope they find oil and you get rich.","pete: I'm going straight to the diner.")]],
  ['eat','Buy him a sandwich',{money:-1,sympathy:2},[say("pete: Thank you. If this well ever makes money, I'll buy you a steak.")]]),stay(1)],
 'After the payroll was stolen, Pete Maddern was paid in oil shares that nobody would buy.');
back('fontenot_saw','wages','grim',2,'house:fontenot:short|owing',90,'The Second Man',['lumber_mill','gibsland_store'],DAY,
 [ped('alcide','worker','Alcide Fontenot')],[
 go('alcide','Talk to the sawyer with the bandaged hand'),
 say("alcide: I lost a finger in that saw yesterday.","alcide: Two men are supposed to work it, and one watches the other's sleeves. But the mill was robbed, and the owner fired my partner Batiste to save money. So nobody was watching when my sleeve got caught."),
 ...fork('The bandage is dirty. The mill is still running with one man at the saw.',
  ['doc','Pay for a doctor',{money:-8,sympathy:3,flags:MEND},[say("alcide: Thank you. The foreman sewed it up himself, with thread for flour sacks, and now it's swelling. I'll go to the doctor today.")]],
  ['mill','Tell the foreman to hire Batiste back',{sympathy:2,flags:MEND},[actAt(n('alcide',-9,4),'Speak to the foreman through the door','Talk to the foreman at the mill door',4),say("alcide: What did you say to him? He's afraid of you.","alcide: He says that Batiste can start again tomorrow.")]]),stay(1)],
 'After the mill was robbed, it kept one man at the saw instead of two. Alcide Fontenot lost a finger.');
back('hruska_settled','wages','warm',2,'house:hruska:settled',400,'A New House',['kilgore_field','kilgore_saloon','lumber_mill'],DAY,
 [ped('anton','worker','Anton Hruska'),ped('vera','woman_town','Vera Hruska',n('anton',2,1))],[
 go('anton','Talk to the couple who are building a house'),
 say("anton: Good day! We are building our own house. We came here from Joplin.","vera: Robbers took his wages at the mine there, and we lost our home. We thought that we were finished.","anton: But I have work with wood here, and there is no lead dust in the air. My cough is almost gone.","anton: Could you hold this door straight for me? I must put in the last hinge."),
 on(act('anton','Hold the door straight','Hold the door while Anton puts in the last hinge',5),{sympathy:3,items:{pie:1}}),
 say("vera: Thank you. Please take this pie. I baked two.")],
 'Anton and Vera Hruska built a new house, and he stopped coughing.');

// ------------------------------------------------------------ savings that were in the safe
back('ashlock_auction','savings','mixed',3,'house:ashlock:owing|gone',140,'The Penny Auction',['grapevine_store','grapevine_bank','cattle_ranch'],DAY,
 [ped('clerk','man_town','Mr. Loomis, auctioneer'),ped('dwight','farmer','Dwight Ashlock',n('clerk',5,0)),ped('one','farmer','A neighbor with a rope',n('clerk',4,4)),ped('two','farmer','A neighbor with folded arms',n('clerk',6,4)),ped('buyer','banker','A man from the city',n('clerk',9,2)),prop('plough','crate',n('clerk',1,2))],[
 go('clerk','Go to the farm auction by the road'),
 say("clerk: The bank is selling Dwight Ashlock's farm. It was robbed, so it wants all its loans paid back at once, and Mr. Ashlock can't pay. What am I bid for the plow and the mules?","one: One cent. And nobody else here is going to bid, because we're giving it all back to Dwight.","clerk: I have a bid of one cent. Does anybody offer more?","buyer: I'll give fifteen dollars."),
 ...fork('The neighbors turn round and look at the man from the city. One of them is holding a rope.',
  ['stand','Stand close to the man from the city, so that he stops bidding',{sympathy:4,fame:1,flags:MEND},[act('buyer','Stand beside him','Stand beside the man from the city',3),say("buyer: I take back my bid. I don't want any trouble.","clerk: Then it's sold for one cent, and the house for two.","dwight: Thank you, neighbors. I thought I'd be sleeping in the road tonight. Come in, all of you.")]],
  ['bid','Buy it for two hundred dollars and give it back to Ashlock',{money:-200,sympathy:6,fame:1,flags:MEND},[say("clerk: Two hundred dollars! Sold!","dwight: You're giving me my own farm back? But I don't know you.","dwight: I had nineteen years of savings in that bank, and the robbers took it all. I never thought a stranger would help me. Thank you.")]],
  ['leave','Walk on',{sympathy:-1},[say("buyer: Fifteen dollars. If nobody bids more, the farm equipment is mine.")]]),stay(2)],
 "Dwight Ashlock's farm was auctioned after the Grapevine bank was robbed.");
back('haskew_jar','savings','mixed',2,'house:haskew:short|owing',70,'The Buried Jar',['gibsland_store','gibsland_church','gibsland_bank'],{hours:[20,24]},
 [ped('orrin','farmer','Orrin Haskew'),prop('lamp','lantern',n('orrin',1,0))],[
 go('orrin','Talk to the man who is digging by lantern light'),
 say("orrin: Don't shoot! I'm only looking for my own money.","orrin: The bank here was robbed, so I took out what I had left and buried it in a jar. That was last week, and now I can't find the place. I've dug nine holes."),
 ...fork('By the fence post there is a patch where the grass is newer.',
  ['dig','Help him dig by the fence post',{sympathy:3,flags:MEND},[actAt(n('orrin',5,3),'Dig','Dig by the fence post, where the grass is newer',6),say("orrin: That's it! That's my jar! Nineteen dollars, and it's all there.","orrin: Thank you. I'll draw myself a map this time.")]],
  ['keep','Find the jar and keep the money',{money:19,sympathy:-4,flags:WORSE},[actAt(n('orrin',5,3),'Dig quietly','Dig by the fence post without letting him see',6),say("orrin: Did you find anything over there?","orrin: No? Then I'll go on digging. That's all the money I have.")]],
  ['bank','Tell him to put his money back in the bank',{sympathy:1},[say("orrin: They were robbed once, and they'll be robbed again. I'd sooner dig.")]]),stay(1)],
 'After the bank was robbed, Orrin Haskew buried his money and could not find it.');
back('vance_apples','savings','grim',3,'house:vance:short|owing|gone',120,'The Bank Teller',['dallas_court','dallas_bank','dallas_cafe'],{hours:[9,17]},
 [ped('ted','man_town','Theodore Vance'),prop('box','crate',n('ted',1,0))],[
 go('ted','Talk to the man in a good suit who is selling apples'),
 say("ted: Apples, five cents each. Would you like one?","ted: I was a teller at the Merchants Bank for fourteen years. A robber pointed a gun at me and I gave him the money, as the bank's rules say I must.","ted: Afterwards the bank said that I'd handed it over too quickly, and that I must have been helping him. So they fired me."),
 ...fork('Theodore Vance did nothing wrong. You were there.',
  ['letter','Write to the bank that he had nothing to do with it, and sign it',{sympathy:3,flags:MEND},[actAt(n('ted',1,.5),'Write the letter on the crate','Write a letter to the Merchants Bank',5),say("ted: This says that you were the robbers. Is that your real name?","ted: I ought to call the police. But this letter will get me my job back. Take an apple, and go before I change my mind.")]],
  ['buy','Buy the whole crate',{money:-3,sympathy:2,items:{apple:3},flags:MEND},[say("ted: All of them? That's sixty-one apples, so three dollars and five cents. Three dollars will do. Thank you.")]],
  ['go','Take an apple and go',{items:{apple:1}},[say("ted: Good day. Come back tomorrow, if you like them.")]])],
 'Theodore Vance obeyed the rules during the robbery, and the bank fired him for it.');
back('unger_truck','savings','grim',2,'house:unger:owing|gone',160,'The Organ Stays Behind',['boise_store','kansas_grain','boise_bank','relief_camp'],DAY,
 [ped('peter','farmer','Peter Unger'),ped('lise','woman_town','Lise Unger',n('peter',2,2)),car('truck','ford_model_t',n('peter',4,0,{snap:'road'})),prop('organ','pump_organ',n('peter',-3,1))],[
 go('peter','Talk to the family with the loaded truck'),
 say("peter: We're leaving for California. Everything we own is on this truck, except the organ. It's too heavy, and the rear spring would break.","lise: We stayed here through the drought and the dust storms. Then the bank was robbed, and all our savings were in it. Now we can't buy seed.","lise: My mother brought that organ from Russia on a ship. I don't know what to do with it."),
 ...fork('The Ungers lost their savings when the bank in Boise City was robbed.',
  ['tie','Help them load the organ, and pay for a stronger spring',{money:-25,sympathy:4,flags:MEND},[act('organ','Lift the organ','Take one end of the organ',6),say("peter: That will hold. We'll have the new spring put on in town.","lise: Thank you. My mother would have been so glad.")]],
  ['church','Promise to take the organ to the church',{sympathy:2},[say("lise: Then people will sing with it. That's better than leaving it by the road.","lise: Tell them that the F key sticks.")]],
  ['stay','Give them enough money to stay for another year',{money:-150,sympathy:6,fame:1,flags:MEND},[say("peter: A hundred and fifty dollars? We could buy seed with that. We could stay.","lise: Turn the truck around, Peter. We're going home.")]]),stay(1)],
 'The Ungers lived through drought and dust storms. They lost their savings in a bank robbery.');

back('kessler_buttons','savings','mixed',2,'house:kessler:short|owing',100,'Four Hundred Buttons',['dallas_tailor','dallas_station'],DAY,
 [ped('edna','woman_town','Edna Kessler')],[
 go('edna','Talk to the woman who is sewing on a bench'),
 say("edna: I sew on buttons, a nickel each. I'm a seamstress, but the tailor can't pay me this month.","edna: I had two hundred and six dollars in the bank, and it was robbed. All I have left to sell is a box of four hundred buttons.","edna: You have a loose button, there on the left. Shall I sew it on for you?"),
 ...fork('She has her needle ready. Your gun is under that side of your coat.',
  ['sew','Let her sew on the button',{money:-.05,sympathy:2},[act('edna','Hold still','Hold still while she sews the button on',5),say("edna: That's strong thread. It won't come off again.","edna: I felt the gun under your coat. I won't ask about it, but please be careful with it.")]],
  ['all','Buy all four hundred buttons',{money:-20,sympathy:3,flags:MEND},[say("edna: Twenty dollars for buttons? You don't need them. You only want to help me.","edna: Thank you. That pays my rent for two months.")]])],
 'Edna Kessler lost two hundred and six dollars when the bank was robbed.');

// ------------------------------------------------------------ whoever was behind the counter
back('strand_watched','docked','mixed',3,'house:strand:short|owing',110,'The Suspect',['joplin_jeweler','joplin_police','joplin_bank'],DAY,
 [ped('ida','woman_town','Ida Strand'),ped('cop','deputy','Officer Beal',n('ida',14,3))],[
 go('ida','Talk to the woman who is being followed by a policeman'),
 say("ida: Please don't look round. Is that policeman still behind me?","ida: I keep the books at the jeweler's. It was robbed, and the robbers knew which drawer the diamonds were in. So the police think that I told them.","ida: I didn't tell anybody. But he follows me everywhere, and my boss has cut my pay."),
 ...fork('Nobody told you which drawer it was. You saw it through the shop window.',
  ['tell','Tell the policeman how the robbers knew, as if you had heard it somewhere',{sympathy:2,heat:.5,flags:MEND},[go('cop','Go to Officer Beal'),act('cop','Talk to Officer Beal','Tell him that the drawer can be seen from the street',4),say("cop: You can see that drawer through the window, in the mirror? Then Miss Strand had nothing to do with it. I'll stop following her.","cop: How do you know that, by the way?"),go('ida','Go back to Ida Strand'),say("ida: He's leaving! He even tipped his hat to me. Thank you.")]],
  ['walk','Walk with her',{sympathy:1},[talk(take('ida','platte_doctor','Walk Ida Strand to the drugstore',{onFoot:true}),"ida: Thank you for walking with me. The neighbors have stopped talking to me since that policeman started following me.")]],
  ['guess','Tell her which drawer it was',{sympathy:-1,flags:{rip_told:true,...WORSE}},[say("ida: Yes, the second one from the left. But I never told you that.","ida: You're the robbers. I've lost half my pay because of you. Go away, before I call that policeman.")]])],
 'The police suspected Ida Strand, the bookkeeper, of helping the robbers.');
back('boatright_ledger','docked','mixed',2,'house:boatright:short|owing',90,'Seventy-Five Cents a Week',['dallas_hotel','dallas_paper'],{hours:[19,24]},
 [ped('homer','man_town','Homer Boatright')],[
 go('homer','Talk to the hotel clerk who is eating behind the building'),
 say("homer: Good evening. I'm the night clerk at this hotel. I can't afford to eat in the dining room.","homer: The hotel was robbed on my shift, so the manager makes me pay it back. He takes seventy-five cents out of my wages every week. I still owe sixty dollars.","homer: One of the robbers was very polite. He said thank you to me before he left."),
 ...fork('Homer Boatright has written down every payment in a little book.',
  ['pay','Pay the sixty dollars for him',{money:-60,sympathy:4,flags:MEND},[say("homer: All sixty dollars? Then I owe them nothing! Thank you!","homer: Your voice sounds familiar. You're the one who said thank you. I won't tell anybody.")]],
  ['share','Share your supper with him',{sympathy:2},[say("homer: Is that ham? I haven't had any meat this month. Thank you.")]],
  ['book','Tear out the page with his debt',{sympathy:1},[say("homer: The manager has a copy, so I'll still have to pay. But I enjoyed seeing you do that.")]])],
 'Homer Boatright had to pay the hotel back for the robbery, seventy-five cents a week.');
back('landry_guard','docked','mixed',2,'house:landry:short|owing',90,'The New Guard',['shreveport_docks','gibsland_cafe'],DAY,
 [ped('theo','worker','Theo Landry'),ped('guard','guard','Mr. Tibbs, the guard',n('theo',12,4),{weapon:'shotgun'})],[
 go('theo','Talk to the dock worker'),
 say("theo: Do you see that man asleep in the chair? That's Mr. Tibbs, the guard. The boss hired him after the robbery.","theo: He costs three dollars a day, so the boss sent two of us home to pay for him. I only get work every other day now, and he sleeps through every shift."),
 ...fork("Mr. Tibbs is fast asleep. His shotgun is leaning against the wall.",
  ['prank','Unload his shotgun, so that the boss sees how useless he is',{sympathy:3,fame:1,flags:MEND},[act('guard','Empty the shotgun','Take out the shells without waking Mr. Tibbs',5),say("guard: What? Who's there? I wasn't asleep!","theo: Somebody has emptied your gun, Mr. Tibbs. If you don't want the boss to hear about it, tell him that you don't need to be here every day. Then he can hire us back.")]],
  ['work','Work for an hour in the place of a missing man',{money:1,sympathy:2},[actAt(n('theo',-6,3),'Lift sacks','Carry sacks beside Theo Landry',8),say("theo: Thank you. We would have been here until dark without you. Here's your dollar.")]]),stay(1)],
 'The docks hired a guard after the robbery, and sent two men home to pay for him.');
back('tolbert_plate','docked','mixed',2,'house:tolbert:short|owing',70,'Paid in Eggs',['drive_diner','state_line_store'],{},
 [ped('ray','man_town','Ray Tolbert')],[
 go('ray','Talk to the cook who is waving at cars'),
 say("ray: Please come in and eat! I'm the cook here, and we need customers.","ray: The diner was robbed, and the owner can't pay me. She gives me eggs instead of wages. If I bring in six cars today, she can buy flour and bread."),
 ...fork('The diner is empty.',
  ['eat','Order two full meals',{money:-6,sympathy:2,items:{blue_plate:2},flags:MEND},[say("ray: Two blue plates, coming up! And you gave me six dollars. I can pay for the flour now. Thank you!")]],
  ['flag','Help him to stop cars',{sympathy:2,flags:MEND},[actAt(n('ray',6,0,{snap:'road'}),'Wave','Wave at the cars until one stops',6),say("ray: He stopped right away! He put his hands up when he saw you, but he says he'll have the steak.")]]),stay(1)],
 'After the diner was robbed, Ray Tolbert was paid in eggs.');

// ------------------------------------------------------------ somebody who was somebody's
back('merriwether_bearers','death','grim',3,'house:merriwether:bereaved',20,'One Man Short',['gibsland_church','gibsland_cafe'],DAY,
 [ped('deacon','preacher','Deacon Ephraim Hall'),ped('esther','woman_town','Esther Merriwether',n('deacon',4,1)),ped('one','farmer','A bearer',n('deacon',-2,2)),ped('two','worker','A bearer',n('deacon',-3,2)),prop('box','crate',n('deacon',-3,0))],[
 go('deacon','Talk to the people standing round a coffin'),
 say("deacon: Friend, could you help us? We need six men to carry this coffin to the churchyard, and we only have five.","deacon: This is Otis Merriwether. He drove deliveries for the cafe. Somebody shot him in the street, and nobody knows why.","esther: He was my husband. When he didn't come home that night, I thought he was only late."),
 ...fork('You shot Otis Merriwether. Nobody here knows it.',
  ['carry','Help to carry the coffin',{sympathy:2},[act('box','Take the handle','Take the sixth handle',3,{onFoot:true}),talk(actAt(n('deacon',30,6),'Set the coffin down','Carry Otis Merriwether to the gate of the churchyard',3,{onFoot:true}),'deacon: Walk slowly, please, all together.',"one: Otis still owed me a dollar. I wish he was here to owe it to me."),say("esther: Thank you for helping us. You didn't even know him.")]],
  ['money','Give his widow fifty dollars',{money:-50,sympathy:1,flags:MEND},[say("esther: Fifty dollars! Did you know my husband?","esther: You won't look at me. You know something about how he died. Please tell me.")]],
  ['go','Say that you cannot',{},[say("deacon: Then we'll wait for somebody else. Good day.")]]),stay(2)],
 'Otis Merriwether drove deliveries for the cafe at Gibsland. He was shot in the street, and his wife never learned why.');
back('ames_cap','death','grim',3,'house:ames:kin',190,"The Ice Wagon",['dallas_station','dallas_paper'],DAY,
 [ped('hal','worker','Hal Ames')],[
 go('hal','Talk to the driver of the ice wagon'),
 say("hal: Whoa! Sorry about the horse. He isn't used to me yet.","hal: This was my brother Wendell's ice wagon. He was shot dead on a street corner here in Dallas, and he'd done nothing to anybody. I was a bricklayer in Tulsa, and I came to take over his work.","hal: I don't know his customers. But the horse still stops at every house where Wendell delivered, so I just follow the horse."),
 ...fork('You killed Wendell Ames. His brother is wearing his cap.',
  ['round','Help him to deliver the ice',{sympathy:3},[talk(take('hal','dallas_market','Walk with Hal Ames and the ice to the market'),"hal: Wendell had coffee at this house every morning. The lady here cried when she saw me in his cap.","hal: I didn't see him often enough. I was always going to visit in the spring.")]],
  ['feed',"Give him money to feed the horse through the winter",{money:-30,sympathy:3,flags:MEND},[say("hal: Thirty dollars? Why would you do that? You don't even buy ice from me.","hal: You won't say. I'll take it for the horse. But I'd like to know why.")]],
  ['tell','Tell him that you killed his brother',{flags:{rip_told:true,...WORSE},heat:1},[say("hal: You killed Wendell?","hal: He never hurt anybody in his life. He was only standing on that corner.","hal: Get away from me. I'm going to the police.")]]),stay(1)],
 "Hal Ames took over the ice wagon after his brother Wendell was killed.");
back('nance_pails','death','mixed',3,'house:nance:bereaved|kin',130,'Forty Dinners',['west_dallas_store','west_dallas_church','barrow_station'],{hours:[10,15]},
 [ped('merle','woman_town','Merle Nance'),prop('p1','lunch_pail',n('merle',1,0)),prop('p2','lunch_pail',n('merle',1.6,.5))],[
 go('merle','Talk to the woman in black with a cart full of lunch pails'),
 say("merle: I sell dinners to the men at the cement works, eleven cents each. I have forty to deliver before noon.","merle: My husband Elbert worked there. He was shot, and they never found out who did it. I had no money, so I started cooking for the men he worked with."),
 ...fork('You killed Elbert Nance. The cart is heavy, and the road goes uphill.',
  ['push','Push the cart to the cement works for her',{sympathy:3,flags:MEND},[talk(take('merle','cement_works','Take the dinners to the cement works',{onFoot:true}),"merle: For a month I looked at every stranger and wondered if it was him who killed Elbert. I had to stop. I have work to do."),on(say("merle: Thank you. Take one of these. I always make one too many, because I still count one for Elbert."),{items:{sandwich:1}})]],
  ['buy','Buy twenty dinners for the men at the gate',{money:-3,sympathy:3,flags:MEND},[say("merle: Twenty! They'll want to know who paid for them. What's your name?","merle: You don't want to say. Then I'll tell them that they're from Elbert.")]]),stay(1)],
 'Merle Nance began to sell dinners at the cement works after her husband was killed.');
back('inman_benefit','death','mixed',2,'house:inman:bereaved|kin',60,'A Dance for the Widow',['kilgore_saloon','kilgore_field'],EVE,
 [ped('fid','man_town','A man with a fiddle'),ped('hat','woman_town','A girl with a hat',n('fid',3,0)),ped('opal','woman_town','Winnie Inman',n('fid',6,2),{behavior:'sit'})],[
 go('fid','Go to the dance in the road'),
 say("hat: We're collecting money for Winnie Inman. She's the lady sitting over there. A dance is ten cents, and you can give more if you like.","hat: Her husband Walter worked on the pipeline. He went out to buy tobacco, and somebody shot him.","fid: I'd like to play his favorite tune, but nobody here knows what it was."),
 ...fork('You killed Walter Inman. There are eight dollars in the hat.',
  ['much','Put in a hundred dollars',{money:-100,sympathy:5,flags:MEND},[say("hat: A hundred dollars! Winnie, look! Somebody gave you a hundred dollars!","fid: That will pay her rent for most of a year. Thank you, stranger.")]],
  ['some','Put in a dollar, and ask Winnie Inman to dance',{money:-1,sympathy:3},[act('opal','Offer her your hand','Ask Winnie Inman to dance',4),say("opal: I haven't danced since he died. All right, one dance.","opal: Walter used to whistle this tune while he shaved. I'll go and tell the fiddler.")]],
  ['none','Give nothing',{sympathy:-2},[say("hat: That's all right. Not everybody has money to spare.")]]),stay(3)],
 'Walter Inman was shot on his way to buy tobacco. His friends held a dance to raise money for his widow.');
back('quarles_photo','death','grim',3,'house:quarles:bereaved|kin',50,'Have You Seen This Man',['west_dallas_scrap','west_dallas_store','hoover_camp'],DAY,
 [ped('ines','woman_town','Inez Quarles')],[
 go('ines','Talk to the woman who is showing people a photograph'),
 say("ines: Excuse me. This is my brother, Lester Quarles. He was shot here in West Dallas. Did you see him that day?","ines: The police told me nothing. I have asked two hundred and eleven people. I only want to know what he was doing when he died."),
 ...fork('You killed Lester Quarles, and you remember him.',
  ['true','Tell her what you saw, but not who fired',{sympathy:2},[say("ines: He was walking toward the river, with his jacket over his shoulder? Then he was on his way to my house. He always came on payday.","ines: Thank you. You are the first person who could tell me anything.")]],
  ['kind','Tell her that he died at once and felt no pain',{sympathy:2},[say("ines: Thank you. Other people have told me that too, but they were only being kind. You say it as if you had been there.")]],
  ['all','Tell her that you killed him',{heat:1,flags:{rip_told:true,...WORSE}},[say("ines: You killed Lester? Why? What had he done to you?","ines: You don't even have a reason. Get away from me. I am going to tell the police what you look like.")]]),stay(1)],
 'Inez Quarles asked two hundred and twelve people how her brother had died.');
back('sallee_dog','death','grim',2,'house:sallee:bereaved|kin',40,"Irvin Sallee's Dog",['cattle_ranch','grapevine_store','grapevine_road'],DAY,
 [ped('boss','farmer','A rider from the Double R'),prop('post','fence_post',n('boss',2,0)),prop('dish','water_trough',n('boss',2.5,1))],[
 go('boss','Talk to the ranch hand by the fence post'),
 say("boss: I'm leaving water for a dog. She belonged to Irvin Sallee, who worked with me at the Double R Ranch.","boss: Somebody shot Irvin on the road to town. He rode out past this post that morning, and she's been waiting here for him ever since. She won't come home with us, and she hardly eats.","boss: She's hiding in the grass over there. She's afraid of strangers."),
 ...fork("You killed Irvin Sallee. His dog is watching you from the grass.",
  ['sit','Sit down and wait for the dog to come',{sympathy:3},[actAt(n('boss',3,3),'Sit down','Sit by the fence post and keep still',9),say("boss: She came right up to you! She hasn't done that with any of us. Maybe she'll let me take her home now.")]],
  ['food','Leave food and five dollars for the dog',{money:-5,sympathy:2,flags:MEND},[say("boss: Thank you. I'll buy her some meat with that, and I'll come by every day.")]]),stay(2)],
 "Irvin Sallee's dog waited at the fork for weeks after he was killed.");
back('boggs_cans','death','grim',2,'house:boggs:bereaved|kin',150,'Six Cans on a Wall',['joplin_quarry','commerce_mine'],DAY,
 [ped('lee','drifter','Lee Boggs',null,{weapon:'revolver'}),prop('wall','crate',n('lee',12,0))],[
 go('lee','Talk to the young man who is shooting at cans',{radius:10}),
 say("lee: Stand back! I don't always hit what I aim at.","lee: Somebody shot my brother Thurman. He worked with explosives at the quarry for nineteen years, and then a man with a pistol killed him. So I bought a gun, and I'm going to find that man and shoot him.","lee: You look as if you know about guns. I haven't hit one can yet. What am I doing wrong?"),
 ...fork('You killed Thurman Boggs. His brother does not know it.',
  ['take','Buy the pistol from him for thirty dollars',{money:-30,sympathy:4,flags:MEND},[say("lee: Thirty? I only paid eight for it.","lee: You don't think I could shoot a man. I don't think so either. All right, take it. I'll send the money to my mother.")]],
  ['teach','Teach him to shoot',{sympathy:-1,flags:WORSE},[act('lee','Correct his grip','Show him how to hold the gun',5),say("lee: I hit it! Did you see that?","lee: Thank you. Now I can go and look for the man who killed Thurman.")]],
  ['say','Tell him that you killed his brother',{heat:1,flags:SAID},[say("lee: You? You killed Thurman?","lee: I've still got a bullet in this gun. I could shoot you right now."),stay(2),say("lee: I can't do it. Go away. Go, before I change my mind!")]])],
 'Lee Boggs bought a pistol to avenge his brother, and could not hit a can.');

back('whitcomb_keys','death','grim',2,'house:whitcomb:bereaved|kin',120,'Forty Keys',['boise_hotel','boise_store','boise_church'],DAY,
 [ped('nan','woman_town','Nan Whitcomb'),ped('guest','man_town','A guest without his shoes',n('nan',2,1))],[
 go('nan','Talk to the woman with the ring of keys'),
 say("nan: I'm the new porter at the Crystal Hotel, and I don't know which key opens which door. There are forty of them.","nan: My husband Edgar was the porter before me. Somebody fired a gun in the street, and the bullet hit him. He was the only one who knew the keys, and he never wrote it down.","guest: Ma'am, please. My shoes are locked in that room."),
 ...fork('You fired the shot that killed Edgar Whitcomb. One of his keys has a red thread tied to it.',
  ['try','Help her to try the keys',{sympathy:3},[act('nan','Try the next key','Go through the keys with her',7),say("nan: That one's the cellar, and that one's the linen closet. The one with the red thread doesn't fit anything here.","nan: Oh, I know what it is. It's the key to our own house.")]],
  ['pay','Give her twenty-five dollars, and say that you owed it to Edgar',{money:-25,sympathy:2,flags:MEND},[say("nan: Edgar never had twenty-five dollars to lend to anybody.","nan: But I need it, so I won't argue. Thank you.")]])],
 "Nan Whitcomb took over her husband's job at the hotel after he was killed by a stray bullet.");

// ------------------------------------------------------------ what a kindness did next
back('drury_shop','gift','warm',3,'house:drury:lifted',70,"Lottie Drury's Laundry",['west_dallas_store','hoover_camp','west_dallas_church'],DAY,
 [ped('lottie','woman_town','Lottie Drury'),prop('tub','barrel',n('lottie',1.5,0))],[
 go('lottie','Talk to the woman who is painting a sign'),
 say("lottie: Could you hold this ladder for me? I'm painting my name on my own laundry.","lottie: I used to wash clothes in the river. Then a stranger gave me some money and walked off. I bought a wringer with it, and now two women work for me."),
 on(act('tub','Hold the ladder','Hold the ladder while she paints the sign',6),{sympathy:3}),
 say("lottie: Thank you. Is the sign straight?","lottie: Wait a minute. I know your face. It was you! You gave me that money!","lottie: I'll wash your shirts for nothing from now on. Bring them any day.")],
 'Lottie Drury opened a laundry with the money a stranger gave her. By summer six women worked there.');
back('quarles_truck','gift','warm',2,'house:quarles:lifted',70,'The New Truck',['west_dallas_scrap','barrow_station'],DAY,
 [ped('beto','worker','Lester Quarles'),car('truck','ford_tt_truck',n('beto',4,0,{snap:'road'}))],[
 go('beto','Talk to the man who is polishing a truck'),
 say("beto: You're the people who gave me money when I had none! Look what I did with it. I bought the wheels, and I built the rest from scrap.","beto: Now I have my own hauling business. I haul for everybody on this street, and widows don't have to pay."),
 ...fork('Lester Quarles is about to leave for his first delivery.',
  ['ride','Drive the truck for him on its first job',{sympathy:3},[st('steal',{vehicle:'truck',deliver:'cement_works',objective:'Drive the truck to the cement works without wrecking it',failIf:[{vehicleDestroyed:'truck'}],failMessage:'The truck is wrecked.'}),say("beto: She got here in one piece! Thank you. You're welcome to drive her any time.")]],
  ['fuel','Pay for a tank of gas',{money:-3,sympathy:2},[say("beto: A full tank! That will last me all week. Thank you.")]])],
 'Lester Quarles built a truck with the money he was given. He never charged the widows on his street.');
back('gaines_lawyer','gift','warm',3,'house:gaines:lifted',90,'The True Weights',['sharecropper_row','huntsville_diner'],DAY,
 [ped('reuben','worker','Reuben Gaines'),ped('law','man_town','Mr. Tilden, attorney',n('reuben',2,1)),ped('mae','farmer','A neighbor',n('reuben',3,3))],[
 go('reuben','Talk to the group of farmers and their lawyer'),
 say("reuben: I weigh the cotton at the Caldwell gin. For six years the owner made me write down less than the true weight, so he could pay the farmers less. I kept a secret book with the true numbers.","reuben: Then somebody gave us money, and we used it to hire Mr. Tilden here. He's a lawyer.","law: I have read the book, and it proves that the gin cheated these people. We are going there now to ask for their money."),
 ...fork('The farmers have never dared to stand up to the gin before.',
  ['walk','Go to the gin with them',{sympathy:4,fame:1},[talk(take('law','cotton_gin','Walk with Mr. Tilden to the gin',{onFoot:true}),"law: You need not say anything. It helps if there are many of us."),say("reuben: They let us in at the front door. We always had to use the back one.","reuben: Mr. Caldwell has seen the book. He says he'll pay.")]],
  ['pay','Pay the lawyer for another week',{money:-35,sympathy:4},[say("law: Thank you. With another week I can go through all six years.","reuben: Then let's go. I want to see Mr. Caldwell's face when he sees that book.")]])],
 'The Caldwell gin had to pay back four hundred and six dollars, because Reuben Gaines had written down the true weights.');
back('unger_seed','gift','warm',2,'house:unger:lifted',120,'The Rye Is Growing',['kansas_grain','boise_store','relief_camp'],DAY,
 [ped('peter','farmer','Peter Unger'),ped('lise','woman_town','Lise Unger',n('peter',2,1)),prop('post','scarecrow',n('peter',5,3))],[
 go('peter','Talk to the couple at the fence'),
 say("lise: It's you! Peter, these are the people who gave us the money!","peter: Come and look. We bought rye seed with it, because rye has deep roots and holds the soil down. The neighbors laughed at me. Now it's growing, and the wind hasn't taken it.","peter: Four of them have asked me where I got the seed."),
 on(actAt(n('peter',4,2),'Kneel down and look','Look at the young rye',4),{sympathy:3}),
 say("lise: He goes out with a lantern every night to look at it.","lise: Here, take this bread. Next year I'll bake you some from our own rye.")],
 "Peter Unger planted rye with the money he was given, and it held the soil. The next spring four neighbors planted it too.");
back('hruska_bread','gift','warm',2,'house:hruska:lifted',70,'Free Bread',['joplin','joplin_saloon','red_crown'],DAY,
 [ped('vera','woman_town','Vera Hruska'),ped('kid','drifter','A traveler',n('vera',1.5,1)),prop('b','crate',n('vera',1,0))],[
 go('vera','Talk to the woman who is handing out bread'),
 say("vera: Take some bread! It is free. One loaf to eat now, and one to take with you.","kid: Do we have to listen to a sermon first, ma'am?","vera: No sermon. We had a bad time, my husband and I, and a stranger gave us money. We could not find him to give it back, so we give bread to other people."),
 ...fork('More people are getting off the freight train.',
  ['cut','Help her cut the bread',{sympathy:3},[act('b','Cut bread','Cut loaves until the crate is empty',7),say("vera: Thank you. Forty people ate today.")]],
  ['flour',"Pay for tomorrow's flour",{money:-6,sympathy:3},[say("vera: Six dollars! That is enough flour for a hundred loaves. Thank you.")]]),stay(1)],
 'Vera Hruska gave away nine hundred loaves of bread, because a stranger had once helped her.');
back('beasley_bath','gift','warm',1,'house:beasley:lifted',60,'Clean Towels',['hot_springs','fayetteville_store'],{hours:[8,20]},
 [ped('clara','woman_town','Clara Beasley')],[
 go('clara','Talk to the woman with the towels'),
 say("clara: There you are! I've been looking for you all week. You gave me money once, and I never told you what it was for.","clara: My sister was going blind. I sent her to an eye doctor with it, and now she can see again."),
 on(say("clara: Please take these. There are towels from the hotel, a bandage and some salve. It isn't much, but I wanted to give you something."),{sympathy:3,items:{salve:1,bandage:1}}),stay(1)],
 "With the money she was given, Clara Beasley paid an eye doctor for her sister, who could then see again.");

back('ebersole_wheel','gift','warm',2,'house:ebersole:lifted',60,'The Big Wheel',['kansas_racetrack','kansas_grain'],{hours:[10,23]},
 [ped('carl','worker','Carl Ebersole'),prop('wheel','water_trough',n('carl',2,0))],[
 go('carl','Talk to the man from the fairground'),
 say("carl: Wait! You gave me money a while back, and you left before I could tell you what it was for.","carl: The big wheel at the fairground was broken. We needed eleven dollars for a new bearing, and nobody had it. With no wheel we had no customers, so none of us got paid.","carl: I bought the bearing with your money, and the wheel's running again. I just have to grease it."),
 on(act('wheel','Grease the bearing with him','Help Carl grease the bearing',5),{sympathy:3,items:{coca_cola:2}}),
 say("carl: Thank you. Here are two cold sodas. And you two ride the wheel for free, any time you like.")],
 'The big wheel at the fairground had stood still, because nobody had eleven dollars to repair it.');

// ------------------------------------------------------------ things that went on without you
back('watch_wrist','object','mixed',3,'trace:watch:2',90,'The Gold Watch',['dallas_boxing','dallas_speakeasy','joplin_saloon','kilgore_saloon','juke_joint'],EVE,
 [ped('sport','gangster','A man with a gold watch')],[
 go('sport','Talk to the man with the gold watch'),
 say("sport: Do you like my watch? It's gold. It belonged to my grandfather.","sport: His initials are inside the lid, E.W., 1911. It runs eleven minutes slow, but I won't have it repaired."),
 ...fork('You stole this watch yourself, from somebody else. He is lying about his grandfather.',
  ['buy','Buy it from him for twenty-five dollars',{money:-25,sympathy:1,items:{gold_watch:1}},[say("sport: Twenty-five dollars? It's yours!","sport: He wasn't really my grandfather. I bought it in a pawnshop for eleven.")]],
  ['ask',"Ask him what his grandfather's name was",{sympathy:1},[say("sport: Edwin. No, Edmund. Are you a policeman?","sport: All right, I bought it in a pawnshop for eleven dollars. Please don't tell my friends.")]],
  ['tell','Tell him the right time',{},[say("sport: Is it that late? I've missed my train!")]]),stay(1)],
 'The stolen watch marked E.W. was sold five times.');
back('watch_owner','object','grim',2,'trace:watch:3',300,'Two Men and One Watch',['dallas_station','joplin_station','drive_diner','dallas_pawn'],DAY,
 [ped('emil','worker','Emil Wendt'),ped('sport','gangster','The man with the watch',n('emil',1.2,0))],[
 go('emil','Talk to the two men who are fighting over a watch'),
 say("emil: This is my watch! My initials are inside the lid, E.W., Emil Wendt. The railroad gave it to me for thirty years of work, and a robber took it from me!","sport: I paid eleven dollars for it in a pawnshop. How do I know that you're telling the truth?"),
 ...fork('Emil Wendt is telling the truth. You are the ones who robbed him.',
  ['emil','Say that you know it is his',{sympathy:3},[say("sport: How would you know that? Oh. I think I understand. I don't want any trouble with you. Take it, old man.","emil: My watch! Thank you. It runs slow now, but I can have that repaired.")]],
  ['pay','Pay the other man the eleven dollars',{money:-11,sympathy:3},[say("sport: Then I've lost nothing. Here's your watch, mister.","emil: Thank you. I never thought I would see it again.")]],
  ['walk','Say that it is not your business',{sympathy:-1},[say("emil: Then I'll go to the police. Somebody must believe me.")]])],
 'Emil Wendt got back the watch that the railroad had given him.');
back('gun_boy','object','grim',3,'trace:gun:2',160,'The Wrong Man',['drive_diner','stringtown_jail','grapevine_store','joplin_police'],{},
 [ped('dep','deputy','Deputy Ransome'),ped('boy','drifter','Arlen Moody',n('dep',2,0),{behavior:'surrender'}),car('d','ford_police',n('dep',5,0,{snap:'road'}))],[
 go('dep','Talk to the deputy who is arresting a young man'),
 say("dep: This revolver has a chip out of the grip. It's the gun from a murder, son, and I found it on you.","boy: I didn't kill anybody! I bought it from a man at a dance for three dollars, because I wanted to look tough!","dep: Everybody says that they bought it at a dance."),
 ...fork('It is your old gun. You did the killing, and the young man is telling the truth.',
  ['swap','Tell the deputy that the young man was somewhere else that day',{sympathy:3,heat:.5,flags:SAID},[act('dep','Talk to the deputy','Say where the young man was',4),say("dep: Would you swear to that in court and give your name? No, I didn't think so.","dep: I believe you, though. I'm going to look at my tires for a minute. If he's gone when I turn round, I won't go after him.","boy: Thank you! I'm never buying a gun again!")]],
  ['draw','Point your gun at the deputy and free the young man',{sympathy:1,heat:2,fame:1},[st('hold_up',{key:'dep',objective:'Disarm the deputy'}),say("boy: Thank you! Who are you?","boy: No, don't tell me. They'd only ask me about it.")]],
  ['go','Drive on',{sympathy:-2},[say("boy: Please, somebody help me! I didn't do it!")]]),stay(1)],
 'The gun that was used in the killing was found on Arlen Moody, who had bought it at a dance.');
back('coat_son','object','warm',3,'trace:coat:2',180,"His Father's Coat",['dallas_station','drive_diner','grapevine_store','joplin_station'],{},
 [ped('tim','drifter','Tim Alder')],[
 go('tim','Talk to the young man who is waiting for a lift'),
 say("tim: Could you give me a lift north? I have a job planting trees in a government camp. It's a dollar a day for six months.","tim: This is my father's coat. He was sleeping outdoors last winter, and a stranger took off his own coat and gave it to him. My father says it saved his life. Now he's given it to me, because it's cold where I'm going."),
 ...fork('It is the coat that you gave away.',
  ['ride','Give him a lift',{sympathy:3},[talk(take('tim','state_line_store','Drive Tim Alder to the state line'),"tim: There was a ticket for a Dallas movie theater in the pocket. We always wondered who the man was.","tim: When I don't need the coat any more, I'm going to give it to somebody else who's cold. I promised my father.")]],
  ['gloves','Give him ten dollars',{money:-10,sympathy:3},[say("tim: Ten dollars? Thank you! You're as kind as the man who gave us this coat.","tim: You keep looking at it. Was it you?")]]),stay(1)],
 'The coat was given to a father, then to his son, and then to another man who was cold.');
back('car_doctor','object','grim',3,'trace:car:1',20,"The Doctor's Car",['joplin','west_dallas_church','drive_diner','kilgore_field','gibsland_store','boise_store','grapevine_store'],{hours:[18,6]},
 [ped('doc','doctor','Dr. Amy Lindgren')],[
 go('doc','Talk to the woman with the doctor\'s bag'),
 say("doc: Stop, please! I'm a doctor. Somebody stole my car, and there's a woman having twins four miles from here. Can you drive me there?","doc: It was a black Ford. I'd only left it for ten minutes, with the engine running, because I had to leave again so soon."),
 ...fork('You stole her car.',
  ['drive','Drive her there as fast as you can',{sympathy:4,flags:MEND},[talk(take('doc','red_river_bridge','Drive Dr. Lindgren to the bridge road',{timeLimit:420,failMessage:'You were too slow. She got out and ran the last mile.'}),"doc: Faster, please! The first baby is the wrong way round!","doc: If you see my Ford anywhere, there are four hot-water bottles in it. I need them for the babies."),on(say("doc: It's that house, with the lamp by the door. Thank you! Take these bandages, it's all I have to give you."),{items:{bandage:2}})]],
  ['give','Give her your car',{sympathy:5,fame:1},[say("doc: You're giving me your car? How will you get home?","doc: Never mind, there's no time. Thank you!")]],
  ['no','Say that you are going the other way',{sympathy:-3},[say("doc: Then I'll have to run. If that woman dies, remember that you could have helped her.")]])],
 'Dr. Lindgren delivered the twins that night. She found her stolen car in the spring.');
back('medicine_nurse','object','grim',3,'trace:medicine:1',30,'The Empty Cupboard',['dallas_hospital','platte_doctor','relief_camp','hoover_camp'],{},
 [ped('nurse','waitress','Nurse Colley'),prop('box','crate',n('nurse',1,0))],[
 go('nurse','Talk to the nurse who is cutting tablets in half'),
 say("nurse: Please don't bump my arm. I'm cutting these pills in half, because there aren't enough for all my patients.","nurse: Our medicine cupboard was robbed. They took all the morphine. There's a man on the second floor who fell off an oil derrick, and I have nothing to give him for the pain."),
 ...fork('You robbed the medicine cupboard.',
  ['money','Give her the money to fill the cupboard again',{money:-45,sympathy:4,flags:MEND},[say("nurse: Forty-five dollars! That will buy the morphine and almost everything else. He'll be able to sleep tonight. Thank you.")]],
  ['give','Give her your bandages',{sympathy:2},[say("nurse: These have our own stamp on them. They were stolen from this cupboard.","nurse: I won't ask how you got them. I need them too badly.")]],
  ['sit','Sit with the injured man for a while',{sympathy:3},[actAt(n('nurse',4,3),'Talk to him','Sit under his window and talk to him',8),say("nurse: Thank you. He said that talking to you took his mind off the pain.")]])],
 'After the medicine cupboard was robbed, there was no morphine for a man with broken bones.');
back('bill_waitress','object','mixed',2,'trace:bills:1',60,'The Marked Bill',['drive_diner','dallas_cafe','gibsland_cafe','huntsville_diner'],{hours:[7,21]},
 [ped('may','waitress','May Dollar'),ped('man','man_town','A bank detective',n('may',2.5,1))],[
 go('may','Talk to the waitress who is arguing with a man'),
 say("may: A customer left me this five-dollar bill as a tip! I've never had a tip like that, and now this man wants to take it away!","man: I work for the bank, miss. We wrote down the numbers of our bills before we were robbed, and this is one of the stolen ones. Who gave it to you?"),
 ...fork('You robbed that bank. You have more of the same bills in your pocket.',
  ['swap','Give her a different five-dollar bill for it',{money:-5,sympathy:3},[say("may: Is this one all right? Check the number.","man: It's not on my list. You can keep it, miss.","may: Thank you! I'm going to spend it today, before somebody else comes for it.")]],
  ['list','Ask the detective if you may see his list',{sympathy:1,heat:.5},[act('man','Read the list','Look at the numbers',3),say("man: There are four hundred numbers. The robbers are spending the money all over the state, so we ask every shopkeeper to check large bills. You should be careful too.")]]),stay(1)],
 'The bank had written down the numbers of the stolen bills. One of them was a waitress\'s tip.');
back('plate_bell','object','mixed',2,'trace:plate:1',60,'Money for a Bell',['gibsland_church','west_dallas_church','boise_church','revival_tent'],DAY,
 [ped('sis','woman_town','A lady of the church'),ped('ringer','farmer','A man with a frying pan',n('sis',2,0))],[
 go('sis','Talk to the people outside the church'),
 say("sis: Hit it harder, Willard! They can't hear you at the end of the street!","sis: We're calling people to church with a frying pan, because we have no bell. We'd saved thirty-one dollars for one, and somebody stole it out of the collection box."),
 ...fork('You stole the collection.',
  ['bell','Give them sixty dollars for a bell',{money:-60,sympathy:5,flags:MEND},[say("sis: Sixty dollars! That will buy a bell and a rope! What name shall we put on it?","sis: You don't want to say? Then we'll write \"From a Friend\".")]],
  ['ring','Ring the frying pan for them',{sympathy:2},[act('ringer','Ring','Ring for the ten o\'clock service',5),say("ringer: That was louder than I can do it. Look, people are coming!")]])],
 'The church had saved thirty-one dollars for a bell when the collection was stolen.');
back('ledger_mailbox','object','warm',3,'trace:ledger:1',90,'A Name on the Mailbox',['boise_city','kansas_grain','boise_bank','grapevine_bank','gibsland_bank','joplin_bank','kilgore_bank'],DAY,
 [ped('old','farmer','A farmer with a paint pot'),ped('wife','woman_town','His wife',n('old',2,0))],[
 go('old','Talk to the farmer who is painting his mailbox'),
 say("old: I'm painting our name on the mailbox, because this farm's ours again.","wife: The bank was going to take it from us, but somebody burned the bank's books. Now they can't prove that we owe them anything.","wife: A man from the bank came and asked us how much we owed. My husband told him that we couldn't remember."),
 on(act('old','Look at the name with him','Tell him whether the name is straight',4),{sympathy:4,items:{pie:1}}),
 say("old: It's straight? Good. My wife baked a pie to celebrate. Take it with you.")],
 'After the bank\'s books were burned, forty-three families kept their farms.');
back('hostage_tale','object','warm',2,'trace:hostage:1',60,"The Hostage's Story",['dallas_barber','dallas_cafe','joplin_saloon','grapevine_store','gibsland_cafe','drive_diner','kilgore_saloon'],{hours:[9,22]},
 [ped('ern','man_town','Ernest Pickard'),ped('a','man_town','A listener',n('ern',2,1)),ped('b','worker','Another listener',n('ern',2,-1)),ped('c','farmer','A third listener',n('ern',3,0))],[
 go('ern','Listen to the man who is telling a story'),
 say("ern: So the bandits took me hostage, and I told them, \"You'll have to kill me first!\"","a: Last week you said that you gave them cigarettes.","ern: That was later! Then they let me go, gave me a dollar for the bus and told me that I was a brave man."),
 ...fork('You were the bandits. Ernest Pickard has just recognized you, and he has gone pale.',
  ['yes','Say that you heard it happened just as he says',{sympathy:4,fame:1},[say("b: They heard about it too! So it's true!","ern: Yes! It's all true. And the bandits were very polite people. I want everybody to know that.")]],
  ['wink','Ask him what he did with the dollar',{sympathy:3},[say("ern: I had it framed. I'll never spend it.","c: That's true. It hangs over his stove.")]]),stay(1)],
 'Ernest Pickard told people for the rest of his life how he had been taken hostage.');
back('basket_plate','object','warm',2,'trace:basket:1',40,'The Pie Plate',['hoover_camp','west_dallas_store','joplin','boise_store','gibsland_store','huntsville_diner','drive_diner'],DAY,
 [ped('ma','woman_town','Hester Lyle')],[
 go('ma','Talk to the woman with the plate'),
 say("ma: Is this your plate? I've asked at eleven houses.","ma: We had no food left, and somebody put a basket of it at our door, on this plate. I want to give the plate back and say thank you."),
 ...fork('You left that food for her.',
  ['mine','Say that it is yours',{sympathy:3,items:{pie:1}},[say("ma: I'm so glad I found you! I didn't want to bring it back empty, so I baked you a pie. Thank you for what you did.")]],
  ['keep','Say that she should keep it',{sympathy:2},[say("ma: Then I'll put some food on it when I have any to spare, and leave it at somebody else's door.")]])],
 'Hester Lyle filled the plate and passed it on. It went to thirty houses.');

// ------------------------------------------------------------ what grew where something was broken
back('owner_dallas','renewal','warm',2,'owner:dallas',100,'The New Owner',['dallas_market','dallas_cafe','dallas_guns','dallas_garage'],DAY,
 [ped('new','man_town','Leopold Fisk')],[
 go('new','Talk to the man who is painting a shop window'),
 say("new: Good morning! I'm Leopold Fisk. I've just bought this shop. It was very cheap, because the last owner was robbed and wanted to get out of Dallas.","new: My wife's afraid that the robbers will come back. I told her that they never rob the same place twice. That's right, isn't it?"),
 ...fork('You are the ones who robbed the last owner.',
  ['luck','Promise him that they will not come back',{sympathy:3,fame:1},[say("new: You sound very sure. Thank you, I'll tell my wife. She'll sleep better.")]],
  ['advice','Tell him where robbers never look for money',{sympathy:2},[say("new: In the flour barrel? I'd never have thought of that. You must have worked in a shop yourself.")]])],
 'Leopold Fisk bought a shop cheaply after it was robbed, and hid his money in the flour.');
back('owner_joplin','renewal','mixed',2,'owner:joplin',100,"Bertha Nagle's Shop",['joplin_station','platte_doctor','commerce_garage'],DAY,
 [ped('ola','woman_town','Bertha Nagle')],[
 go('ola','Talk to the woman who is carrying a cash register'),
 say("ola: This is heavy! The robbers left it behind, and now it's mine.","ola: My cousin had a shop here. After the robbery he was too frightened to open it again, so I took it over. I've been a widow for nineteen years, and I wanted something to do.","ola: I've bought a shotgun too. If they come back, I'll use it."),
 ...fork('You are the ones who robbed her cousin.',
  ['carry','Carry the cash register for her',{sympathy:3},[talk(take('ola','platte_store','Carry the cash register for Bertha Nagle'),"ola: You're strong. Did you ever work in a shop?"),say("ola: Put it down there, please. Thank you. I open tomorrow at eight, and you'll be my first customer.")]],
  ['wish','Wish her good luck',{sympathy:2},[say("ola: Thank you. I open tomorrow at eight. Tell your friends.")]])],
 'Bertha Nagle took over the shop after her cousin was robbed.');
back('insurance_man','renewal','mixed',2,'fear:any',60,'Robbery Insurance',['drive_diner','state_line_store','grapevine_store','joplin','dallas_hotel','gibsland_store','boise_hotel','kilgore_bank'],DAY,
 [ped('agent','man_town','Mr. J. Alvah Prine'),car('c','essex_coach',n('agent',4,0,{snap:'road'}))],[
 go('agent','Talk to the man who is changing a tire'),
 say("agent: Good day! I'm J. Alvah Prine, and I sell insurance against robbery. It costs forty cents a week. Would you like some?","agent: There's a gang robbing shops all over this county, so everybody wants to be insured. I've sold eleven policies today.","agent: I've drawn a chart of their robberies. If they go on like this until June, I'll have enough money to get married."),
 ...fork('All the robberies on the chart are yours, except the third one.',
  ['buy','Buy a week of insurance',{money:-.4,sympathy:1},[say("agent: What name shall I write? Smith? I've sold to four people called Smith today.")]],
  ['chart','Tell him that the gang did not do the third one',{sympathy:1,fame:1},[say("agent: The feed store was somebody else? How do you know that?","agent: Then there are two gangs, and I can sell twice as much insurance! Thank you!")]]),stay(1)],
 'Mr. Prine sold so much robbery insurance that he could marry in June.');
back('guard_laidoff','renewal','mixed',2,'trace:guard:1',200,'A Guard Without Work',['dallas_hotel','joplin_station','gibsland_store','boise_store','kilgore_saloon','grapevine_store','drive_diner'],DAY,
 [ped('g','drifter','Virgil Amos')],[
 go('g','Talk to the man sitting on a suitcase'),
 say("g: I was a guard outside a store until this morning. After all those shootings they hired six of us.","g: Then the bandits stopped coming, so the owner said that he didn't need us any more. Now I have no job and no place to sleep.","g: It's a terrible thing to say, but I wish somebody would rob a store. Then they'd hire me back."),
 ...fork('He does not know that he is talking to the bandits.',
  ['job','Tell him that the ice plant needs a night watchman',{sympathy:3},[say("g: They're hiring? I'll go there right now. Thank you!")]],
  ['dollar','Give him five dollars, and say that it is from his old boss',{money:-5,sympathy:2},[say("g: He sent me five dollars? That's a week's rent. Tell him thank you.")]])],
 'Virgil Amos lost his job as a guard when the robberies stopped.');
back('committee','renewal','mixed',2,'fear:joplin',40,'The Citizens\' Committee',['joplin_station','joplin_police','commerce_garage','platte_doctor'],EVE,
 [ped('cap','banker','Captain Orville Trask, notary'),ped('m1','man_town','Milton, a dentist',n('cap',3,1),{weapon:'shotgun'}),ped('m2','man_town','A pastry cook',n('cap',4,1),{weapon:'shotgun'}),ped('m3','farmer','A man in slippers',n('cap',5,1))],[
 go('cap','Talk to the four men with shotguns'),
 say("cap: Halt! Who goes there?","m1: Good evening. We're the citizens' committee. There have been so many robberies that we patrol the town ourselves now. Have you seen the bandits?","m2: What do we do if we find them, Orville? You never told us.","cap: We form a line across the road! Like this!","m3: I have to be home by ten."),
 ...fork('They are standing across the only road out of town, and they do not know that you are the bandits.',
  ['inspect','Pretend that the Governor sent you to inspect them',{sympathy:3,fame:1},[act('cap','Walk down the line','Look at each man slowly',5),say("cap: The Governor sent you? Nobody told me! Stand up straight, everybody! Let them through!","m2: That went well, didn't it?")]],
  ['cakes','Suggest that the pastry cook brings cakes next time',{sympathy:2},[say("m2: That's a good idea. It's a long night, and we all get hungry. Let them through, Orville.")]],
  ['home','Tell them to go home before somebody shoots them',{sympathy:2},[say("m1: My wife says the same thing. She doesn't think that we could stop real bandits.","cap: She may be right. All right, everybody, go home.")]])],
 'The citizens\' committee of Joplin never caught anybody.');
// ------------------------------------------------------------ a county where people are being killed
back('undertaker','blood','grim',3,'blood:any',20,'The Undertaker',['dallas_market','joplin_station','gibsland_store','boise_store','kilgore_saloon','grapevine_store','drive_diner'],DAY,
 [ped('und','man_town','Mr. Ambrose Pettibone'),prop('box','crate',n('und',2,0))],[
 go('und','Talk to the man who is building coffins by the road'),
 say("und: I am the undertaker. Please excuse the noise. I have so many coffins to build that there is no room left in my shop.","und: Eleven people have been killed here this month. In a whole winter I usually bury four, and they die of old age. I have run out of wood."),
 ...fork('You killed the people he is burying.',
  ['wood','Give him thirty dollars for wood',{money:-30,sympathy:3},[say("und: That is generous. Some of these families cannot pay for a coffin, so I shall use it for them.")]],
  ['saw','Hold the plank for him while he saws',{sympathy:2},[act('box','Hold the plank','Hold it steady while he saws',6),say("und: Thank you. This one is for a man of your height. He was shot on Tuesday.")]],
  ['ask','Ask what he will do if there are more',{},[say("und: Then I shall have to bury them without coffins. I pray that they catch the killers first.")]])],
 'Mr. Pettibone, the undertaker, had so many people to bury that he ran out of wood.');
back('walk_home','blood','mixed',3,'blood:any',20,'Walking Home Together',['cement_works','dallas_station','commerce_mine','kilgore_field','lumber_mill','kansas_grain','drive_diner'],{hours:[17,23]},
 [ped('lead','worker','Hugh Dacey'),ped('b','worker','A man in the middle',n('lead',-2,0)),ped('c','worker','A man in the middle',n('lead',-3.5,0)),ped('d','worker','The last man',n('lead',-5,0)),prop('lamp','lantern',n('lead',1,0))],[
 go('lead','Talk to the men who are walking home with a lamp'),
 say("lead: Good evening. Walk with us, if you're going our way. So many people have been killed here that nobody goes home alone after work.","lead: We take each man to his door. The last one has to walk the rest of the way by himself, so we draw lots for it.","d: I've been last four times this week, and I'm scared."),
 ...fork('They are afraid of you, and they do not know who you are.',
  ['last','Walk the last man to his door',{sympathy:4},[talk(actAt(n('lead',40,8),'Stop at his door','Walk with the last man to his house',3,{onFoot:true}),"d: Thank you for coming with me. Aren't you afraid out here at night?"),say("d: This is my house. Good night, and be careful on your way back.")]],
  ['front','Tell them that nothing will happen tonight',{sympathy:1},[say("lead: You can't know that. A man told Bill Yancey the same thing, and Bill was shot an hour later.")]]),stay(1)],
 'After the killings, the men walked home from work together and drew lots for who had to go last.');
back('name_list','blood','grim',3,'blood:any',40,'The Names of the Dead',['west_dallas_church','gibsland_church','boise_church','revival_tent','joplin_station'],DAY,
 [ped('rev','preacher','Rev. Tobias Lunt'),ped('a','woman_town','A woman with a hat in her hands',n('rev',2,2)),ped('b','farmer','A man in a borrowed tie',n('rev',3,1))],[
 go('rev','Talk to the preacher who has lost his voice'),
 say("rev: Friend, could you help me? This is a service for the people who were killed here. I have read their names aloud twice today, and my voice is gone.","rev: Their families want to hear the names. Would you read the rest of the list for me?"),
 ...fork('There are nineteen names on the list. You killed these people.',
  ['read','Read the names aloud',{sympathy:3},[act('rev','Read','Read the names slowly',9),say("a: The fourth one was my son. Thank you for saying his name so clearly.","rev: Thank you. You knew one of them without looking at the paper. Was he a friend of yours?")]],
  ['add','Tell him that a name is missing',{sympathy:1,flags:SAID},[say("rev: Somebody else is dead? Nobody has told us. How do you know about it?","rev: I think I understand. Tell me the name. His family has to know.")]],
  ['go','Say that you cannot do it',{sympathy:-1},[say("rev: I understand. I shall ask somebody else.")]]),stay(1)],
 'The Rev. Tobias Lunt read out the names of the dead until he lost his voice.');
back('knock_twice','blood','mixed',2,'blood:any',20,'Locked Out',['dallas_barber','joplin_saloon','platte_doctor','boise_hotel','gibsland_cafe','huntsville_diner'],{hours:[10,20]},
 [ped('voice','man_town','Leonard, behind the door'),ped('cus','man_town','Arthur, half shaved',n('voice',2,1))],[
 go('voice','Talk to the man with half a beard'),
 say("cus: Leonard was shaving me when he heard a car stop. He thought it was the killers, so he pushed me out and locked the door!","voice: Who's there? How do I know that you're not the killers?","cus: It's Arthur, Leonard! You've known me for twenty years!"),
 ...fork('Leonard is looking at you through the keyhole.',
  ['song','Tell Arthur to say something that only he could know',{sympathy:3},[say("cus: You still owe me two dollars for the canary, Leonard.","voice: That is Arthur. Come in, quickly. But those strangers stay outside!")]],
  ['pay','Finish the shave yourself',{sympathy:2,fame:1},[act('cus','Shave him','Take the razor and finish the shave',7),say("cus: That's a good shave. Thank you. Leonard, it's safe to come out!","voice: Not until those strangers have gone!")]],
  ['away','Walk away, so that Leonard can see you leave',{sympathy:1},[say("voice: They've gone. All right, Arthur, you can come back in.")]])],
 'Leonard was so afraid of the killers that he locked his own customer out.');
back('last_train','blood','grim',2,'blood:any',60,'Leaving Town',['dallas_station','joplin_station','boise_hotel','state_line_store','kilgore_field'],{},
 [ped('w','woman_town','Mrs. Lorna Teasley'),prop('t','crate',n('w',1,0))],[
 go('w','Talk to the woman who is sitting on a trunk'),
 say("w: I'm waiting for my ride. I'm leaving this town and I'm not coming back.","w: The Coles lived on one side of me and the Pruitts on the other. Somebody killed people in both houses. Now everybody on my street is dead or has moved away, and I'm afraid to sleep there."),
 ...fork('You killed her neighbors.',
  ['lift','Help her with the trunk',{sympathy:3},[act('t','Lift the trunk','Lift the trunk for her',4),say("w: Thank you. You're the only person who has helped me today. Get out of this town yourselves, while you can.")]],
  ['stay','Ask her to stay',{sympathy:1},[say("w: No. Whoever killed them is still out there. I won't wait until he comes to my house.")]]),stay(1)],
 'Mrs. Teasley moved away because everybody else on her street was dead or gone.');
back('postcards','blood','mixed',2,'blood:any',40,'The Bullet Hole',['dallas_hotel','joplin','kilgore_saloon','gibsland','drive_diner','grapevine_store'],DAY,
 [ped('m','man_town','Cyril Stope'),ped('l','woman_town','A lady from out of town',n('m',2,1))],[
 go('m','Talk to the man with the camera'),
 say("m: Ladies and gentlemen, a man was murdered here! This is the bullet hole! You can touch it for ten cents, or buy a postcard of it for five!","l: Did he suffer?","m: Oh, terribly, ma'am. I can tell you all about it for fifteen cents."),
 ...fork('He is lying. You shot the man on the other side of the street.',
  ['right','Tell him that it was on the other side',{},[say("m: No, it was here. I've had the postcards printed.","m: How do you know that? You were there! I'll give you a dollar if you'll tell it to my customers!")]],
  ['stop','Buy all the postcards, so that he stops',{money:-15,sympathy:3},[say("m: All sixty? Did you know the man?","m: I'm sorry. I didn't think about his family. I'll go home.")]],
  ['pose','Pay ten cents and pose with the bullet hole',{money:-.1,sympathy:-2,fame:1},[say("m: Put your finger in it and smile! Thank you, that'll be a fine picture.")]])],
 'Cyril Stope sold postcards of a bullet hole. It was in the wrong wall.');

// ------------------------------------------------------------ a county that has stopped keeping money
back('dear_sirs','care','warm',3,'care:any',20,'A Letter to the Robbers',['grapevine_store','boise_store','gibsland_store','west_dallas_store','state_line_store','dallas_market','fayetteville_store'],DAY,
 [ped('k','man_town','Mr. Walter Ives'),prop('till','crate',n('k',1.5,0))],[
 go('k','Talk to the shopkeeper on the porch'),
 say("k: There have been so many robberies here that I've written a letter to the robbers. I pinned it to my cash drawer. Listen to this.","k: \"Dear Sirs. There are ten dollars in this drawer, and there is no other money in the shop. Please take it and do not break the window. I have had to replace it twice.\"","k: Do you think they'll read it?"),
 ...fork('You are the robbers he means. He has left a pencil beside the letter.',
  ['reply','Write an answer',{sympathy:3,fame:1},[act('till','Write','Write an answer under his letter',5),say("k: \"Dear Sir. Thank you for your letter. We will not take the ten dollars, and we are sorry about the window.\"","k: That's just what I'd like them to say! Wait. Did you write this for them, or are you...")]],
  ['ten','Take the ten dollars',{money:10,sympathy:-3},[say("k: Hey! That's my money! So it was you!","k: Well, I did write that you could take it. At least you didn't break the window.")]],
  ['truly','Tell him that it is a good letter',{sympathy:2},[say("k: Thank you. My wife says it's foolish, but windows cost four dollars.")]])],
 'Mr. Ives wrote a polite letter to the robbers and pinned it to his cash drawer.');
back('hen_change','care','warm',2,'care:any',20,'Paying with a Hen',['drive_diner','boise_store','huntsville_diner','gibsland_cafe','red_crown','grapevine_store'],{hours:[7,20]},
 [ped('f','farmer','Clovis Hartnett'),ped('w','waitress','Ina Bell',n('f',2,0))],[
 go('f','Talk to the farmer with the hen'),
 say("w: I can't give you change for a hen, Clovis.","f: Nobody here has any cash. There have been so many robberies that all the shops send their money to the bank in Dallas. So I have to pay with a hen.","f: She's worth sixty cents, and my breakfast cost thirty-five. That means that the diner owes me twenty-five cents."),
 ...fork('They cannot agree about the twenty-five cents.',
  ['hen','Buy the hen for sixty cents',{money:-.6,sympathy:3},[say("w: Real money! Now you can pay me, Clovis, and I can give you change.","f: Thank you. Do you want the hen in a sack?")]],
  ['egg','Suggest that the diner pays him back in eggs',{sympathy:3},[say("w: She stays here, and he gets twelve of her eggs. Is that fair, Clovis?","f: That's fair. Sit down, and I'll buy you a coffee. I can pay with an egg.")]])],
 'There was so little cash in the county that people paid for breakfast with hens.');
back('heavy_piano','care','mixed',3,'care:any',60,'The Heavy Organ',['dallas_bank','joplin_bank','gibsland_bank','kilgore_bank','grapevine_bank','boise_bank'],DAY,
 [ped('one','banker','Mr. Osgood, in overalls'),ped('two','banker','Mr. Lyle Finch, in overalls',n('one',3,0)),prop('piano','pump_organ',n('one',1.5,0)),car('truck','truck_flatbed',n('one',7,0,{snap:'road'}))],[
 go('one','Talk to the two men with the organ'),
 say("one: Good day. We're furniture movers. We're taking this organ to a church in Dallas.","two: It's very heavy, Mr. Osgood. How can it be so heavy, when there's only paper in it?","one: Be quiet, Lyle! There's nothing in it at all!"),
 ...fork('They are bankers in new overalls. The organ is full of money, which they are hiding from robbers like you.',
  ['help','Help them lift it onto the truck',{sympathy:4,fame:1},[act('piano','Lift','Take the heavy end',6),say("one: Thank you. You're very kind. We were told not to trust anybody on this road.")]],
  ['play','Ask them to play a tune on it',{sympathy:2},[say("two: I can play \"Abide with Me\", Mr. Osgood.","one: No, you can't, Lyle! The money's in the pipes! I mean, it's broken.")]],
  ['open','Open the organ and take the money',{money:280,heat:2.5,sympathy:-1,flags:WORSE},[act('piano','Open it','Open the organ',5),say("two: They found it, Mr. Osgood! I told you that we should have left it in the safe!")]])],
 'After the robberies, the banks hid their cash in a church organ and sent it to Dallas.');
back('safe_sleeper','care','mixed',2,'care:any',30,'Locked Out of the Bank',['kilgore_bank','grapevine_bank','dallas_pawn','joplin_jeweler','boise_bank'],{hours:[20,24]},
 [ped('c','man_town','Eugene Tarrant'),prop('lamp','lantern',n('c',1,0))],[
 go('c','Talk to the man in a nightshirt'),
 say("c: I've locked myself out! I'm the clerk here. Since the robberies my boss makes me sleep on top of the safe, to guard it.","c: I heard a noise and came out to look, and the door shut behind me. The key's inside. If my boss finds out, he'll fire me.","c: There's hardly any money in there, only twenty dollars. We send the rest to Dallas every day at noon."),
 ...fork('One window is not quite shut.',
  ['window','Open the window and help him climb in',{sympathy:3},[actAt(n('c',5,-3),'Help him up','Lift Eugene Tarrant up to the window',4),say("c: Thank you! You opened that lock very quickly. Please don't tell anybody how easy it was.")]],
  ['coat','Lend him your coat until morning',{sympathy:3},[say("c: Thank you, I was freezing. There's something heavy in the pocket.","c: It's a gun. I haven't seen it, and I won't tell anybody.")]]),stay(1)],
 'After the robberies, Eugene Tarrant had to sleep on top of the safe. There were twenty dollars in it.');
export default RETURNS;
