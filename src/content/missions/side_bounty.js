// Side missions: rival outlaws, crooked bounty hunters, prison breaks, revenge and rescue. Eleven jobs, March 1932 to March 1934.
// The only chain is Ambrose Gentry (dead_only -> receipts -> paid_in_full). Everything else stands alone but remembers the others through flags.
// Extras beyond the base contract, safe to ignore: onDone/effects may carry `places:{locationId:placeStatePatch}` and `opinions:{residentId:delta}` (life system);
// a position may carry `layer:'roof'|'cellar'|'back'|'mine'|'drain'` as a hint. Objectives read correctly at ground level too.
// Flags written here: bounty_plate_opal bounty_plate_teller bounty_book_judge bounty_book_leash bounty_gentry_dead bounty_gentry_jailed bounty_gentry_worked
//  bounty_reuben_inside bounty_reuben_free bounty_colonel_exposed bounty_colonel_squeezed bounty_clem_photo bounty_wendt_exposed bounty_wendt_gone bounty_jonah_spared bounty_jonah_robbed
//  bounty_june_dark bounty_book_read bounty_lost_cards bounty_guns_quit bounty_reuben_box bounty_clem_arrest bounty_harbins_fooled bounty_cypress_fog bounty_dogs_yard bounty_dogs_treed bounty_crade_did_it
//  bounty_cypress_law bounty_cypress_blood bounty_cypress_song bounty_nate_cleared bounty_nate_river bounty_crade_tied bounty_crade_jailed bounty_crade_loose bounty_agnes_ally bounty_agnes_exposed bounty_june_kept bounty_june_sold
import {withCrew,L,on} from './_story_kit.js';
const at=(loc,dx=0,dz=0,layer)=>layer?{loc,dx,dz,layer}:{loc,dx,dz};
const ped=(key,preset,name,pos,behavior='idle',x={})=>({key,type:'ped',preset,name,at:pos,behavior,...x});
const who=(resident,preset,name,pos,x={})=>({key:resident,type:'ped',resident,preset,name,at:pos,behavior:'idle',faction:'civilian',essential:true,...x});
const foe=(key,name,pos,weapon,x={})=>({key,type:'ped',preset:'gangster',name,at:pos,behavior:'guard',weapon,faction:'criminal',health:90,...x});
const car=(key,model,pos,heading=0,x={})=>({key,type:'vehicle',model,at:pos,heading,...x});
const prop=(key,name,pos)=>({key,type:'prop',prop:name,at:pos});
const item=(key,pos,label)=>({key,type:'pickup',item:key,at:pos,label});
const shot=(pos,from,look,dur,lines,x={})=>({cam:{at:pos,from,look,fov:42,...x},dur,lines});
const near=(key,from,dur,lines,x)=>shot({spawn:key},from,{spawn:key},dur,lines,x);
const talk=(lines,x={})=>({type:'dialogue',lines,...x});
// A short scene in the text form of the story kit; own = more fields of the stage.
const say=(w,text,own={})=>({type:'dialogue',...(w?{with:w}:{}),lines:L(text),...own});
const label=name=>({type:'label',name});
const jump=(to,flag)=>flag?{type:'jump',to,if:{flag}}:{type:'jump',to};
const ending=(id,text)=>({type:'ending',id,text});
// Different words if a flag from another mission is set.
const recall=(id,flag,yes,no)=>[jump(id+'_yes',flag),...(no?[talk(no)]:[]),jump(id+'_end'),label(id+'_yes'),talk(yes),label(id+'_end')];

const deadOnly={
 id:'sm_bounty_dead_only',title:'Five Thousand Dead',kind:'side',theme:'bounty',date:'Dallas, March 1932',
 giver:{name:'Opal Reeves',preset:'woman_town',location:'dallas_paper',resident:'opal_reeves'},
 requires:{missions:[],flags:{},heatMax:1,afterDay:3},
 blurb:'The bankers pay five thousand dollars for a dead bank robber and not one cent for a live one. Opal Reeves thinks somebody is having innocent men shot to collect the money.',
 setup:{hour:10},
 stages:[
  talk(L(`opal_reeves: The police have shot three men outside banks since New Year, and called them bank robbers. I don't believe they were robbers. They had no money, no car and no getaway driver.
   bonnie: Then why did the police shoot them?
     > ma_barker: Those boys had mothers. Why did the police shoot them?
     > any
   opal_reeves: For the reward. The Bankers Association pays five thousand dollars for a dead bank robber, and nothing for a live one. I think somebody hires homeless men, sends them to a bank, and has them shot there.
   clyde: What do you want us to do?
     > st_clair: I read newspapers, Miss Reeves, but I don't work for them. What do you want me to do?
     > any
   opal_reeves: Go to the Riverbank Hooverville and find out who is hiring them. Take my camera. If you bring me a photograph that proves it, I'll print it on the front page.`),
   {with:'opal_reeves',spawn:[who('opal_reeves','woman_town','Opal Reeves','dallas_paper')]}),
  {type:'goto',at:'hoover_camp',radius:22,onFoot:true,objective:'Walk into the Riverbank Hooverville and find Cap Purdy',checkpoint:true,
   spawn:[ped('cap_purdy','hobo','Cap Purdy',at('hoover_camp',6,5),'idle',{essential:true,resident:'cap_purdy'}),ped('teddy','drifter','Teddy Wicks',at('hoover_camp',-9,8),'idle',{essential:true}),ped('dunc','hobo','Old Dunc',at('hoover_camp',-12,5),'sit'),
    ped('crisp','man_town','Mr. Crisp',at('hoover_camp',-6,10),'idle',{essential:true}),{...ped('soup','hobo','Man in the soup line',at('hoover_camp',12,-6),'idle'),count:4,spread:4}],
   say:L(`bonnie: Cap Purdy is in charge here. Opal says he talks to everybody who comes into the camp.
     > floyd: Take your hats off. These folks live here. We're looking for Cap Purdy, who's in charge.
     > ma_barker: Be polite, now. This is where these people live. We're looking for Cap Purdy, who's in charge here.
     > blanche: I brought a loaf of bread, because you don't visit people with nothing. We're looking for Cap Purdy, who's in charge here.
     > any`)},
  talk(L(`cap_purdy: I'm the mayor of this camp. What do you want here?
   clyde: We're looking for a man who hires people from the camp for bank work.
     > any
   cap_purdy: That's Mr. Crisp, the man in the good shoes. He pays two dollars for a night-watch job. Eight of our boys went with him, and none of them came back.
   bonnie: Did you tell the police?
     > nelson: And you let them go with him? Did you tell anybody?
     > any
   cap_purdy: I told four different policemen, and not one of them did anything. Crisp is here again today. He's over there, hiring Teddy Wicks.`),{with:'cap_purdy'}),
  {type:'photograph',key:'crisp',objective:'Photograph Mr. Crisp while he hires Teddy Wicks',say:L(`crisp: It's easy work, boys. You stand outside a bank and guard it, and I pay you two dollars. What's your name, son?
   teddy: Teddy Wicks, sir. I'll take the job.`)},
  {type:'follow',key:'crisp_car',path:['west_dallas','grapevine_store'],min:18,max:170,objective:'Follow Crisp\'s Hudson toward Grapevine, and do not get too close',checkpoint:true,
   spawn:[car('crisp_car','hudson_police',at('hoover_camp',-24,-20),-.8,{driver:'crisp',locked:true,color:0x1d2a24})],
   say:L(`clyde: Crisp is driving an old police car. They painted over the star on the door.
     > dillinger: Crisp is driving an old police car. They painted over the star on the door, but I've been arrested in enough of those to know one.
     > any
   bonnie: Teddy and two others are in the back seat. They don't know what's going to happen to them.
     > ma_barker: Teddy and two others are in the back seat. He bought them hamburgers, so they trust him. They don't know what's going to happen to them.
     > any`),failIf:[{vehicleDestroyed:'crisp_car'},{dead:'crisp'}]},
  {type:'cutscene',title:'The false robbery',spawn:[
    foe('rent_a','Rented deputy',at('grapevine_bank',-19,14),'shotgun',{preset:'deputy'}),foe('rent_b','Rented deputy',at('grapevine_bank',18,17),'rifle',{preset:'deputy'}),foe('rent_c','Rented deputy',at('grapevine_bank',21,-12),'revolver',{preset:'deputy'}),
    ped('finn','hobo','Finn',at('grapevine_bank',3,17),'idle')],
   shots:[shot('grapevine_bank',[16,3.2,24],'grapevine_bank',4,L(`crisp: Hold these pistols. They're only for show. When the clock strikes eleven, walk up to the bank door.`),{move:[-5,0,-2]}),
    near('rent_a',[2.2,1.5,2.6],3.5,L(`rent_a: Wait until they have the pistols in their hands. Then we shoot, and we split the five thousand.`),{fov:32}),
    near('finn',[-1.6,1.6,2],4,L(`finn: Teddy, this pistol isn't real. It's made of soap.
   bonnie: He gave them pistols made of soap, so they'll look like robbers. The deputies are going to shoot them at eleven.
     > dillinger: Those pistols are made of soap. I know a false gun when I see one. The deputies are going to say they were robbers, and shoot them at eleven.
     > any`),{fov:30})]},
  {type:'photograph',key:'rent_a',radius:60,checkpoint:true,objective:'Photograph the deputies and the men with the soap pistols. Stay on this side of the street'},
  {type:'choice',prompt:'It is four minutes to eleven. How will you save the three men?',options:[{id:'quiet',text:'Sneak to the bank door and send the men away',goto:'quiet'},{id:'loud',text:'Attack the deputies',goto:'loud'},{id:'clock',text:'Climb up to the bank clock and stop it before it strikes eleven',goto:'clock'}]},
  label('quiet'),
  {type:'sneak',at:at('grapevine_bank',3,17),detectors:['rent_a','rent_b','rent_c'],timeLimit:240,objective:'Reach Finn before the clock strikes, without the deputies seeing you',checkpoint:true,failIf:[{detected:true}],failGoto:'strike'},
  {type:'interact',key:'finn',prompt:'Take the soap pistol out of his hand',hold:0,say:L(`bonnie: That man brought you here to be shot. Give me the pistol, take your friends, and go home.
     > floyd: Easy, son. That man brought you here to be shot. Give me the pistol, take your friends, and go on home.
     > ma_barker: Give me that pistol, dear. That man brought you here to be shot. Take your friends, go home, and write to your mother.
     > any
   finn: But he owes me two dollars!
   bonnie: He was going to get five thousand dollars for your body. Go!
     > any`)},
  {type:'hold_up',key:'crisp',objective:'Hold Mr. Crisp at gunpoint',say:L(`clyde: Mr. Crisp, put your hands up. You've hired your last man.
     > any`)},
  jump('after'),
  label('clock'),
  {type:'sneak',at:at('grapevine_bank',-3,-2,'roof'),radius:4,detectors:['rent_a','rent_b','rent_c'],timeLimit:200,objective:'Climb up behind the bank to the clock before it strikes',checkpoint:true,failIf:[{detected:true}],failGoto:'strike'},
  {type:'interact',at:at('grapevine_bank',0,4,'roof'),prompt:'Hold back the minute hand',hold:7,objective:'Keep the clock from striking eleven',music:'tension',say:L(`rent_a: Why hasn't it struck eleven yet? It must be time.
   rent_b: We have to wait for the clock. Crisp said nobody shoots before it strikes.
   clyde: This hand is heavy! I can't hold it for long!
     > nelson: This hand is heavy! But I'm stronger than I look!
     > kelly: This hand is heavy! I hope somebody can see me doing this!
     > any`)},
  {type:'wait',seconds:9,objective:'Keep holding the clock hand',spawn:[ped('crisp','man_town','Mr. Crisp',at('grapevine_bank',1,9),'idle',{essential:true})],say:L(`teddy: Mr. Crisp, the clock has stopped. Do we still get our two dollars?
   crisp: Stay where you are, all of you! I'll go and see what's wrong with it.
   rent_c: I'm not standing here all day. I'm going home.`)},
  {type:'hold_up',key:'crisp',objective:'Mr. Crisp is under the clock. Jump down and hold him at gunpoint',say:L(`crisp: Don't shoot! What do you want?
   bonnie: Tell those three men to go home, Mr. Crisp. Then tell your deputies it's over.
     > st_clair: Pay those three men their two dollars, Mr. Crisp, and send them home. Then tell your deputies it's over.
     > any`)},
  jump('after'),
  label('strike'),
  {type:'wait',seconds:4,objective:'The clock is striking',music:'tension',say:L(`finn: It's eleven, Teddy! Get your pistol out!
   rent_a: Now! Shoot them!`)},
  label('loud'),
  {type:'eliminate',keys:['rent_a','rent_b','rent_c'],objective:'Stop the deputies before they kill the three men',heat:1,music:'shootout',checkpoint:true,failIf:[{dead:'finn'}],say:L(`clyde: Leave them alone! Their pistols are made of soap!
     > nelson: Hey, deputies! I'm worth more than they are! Come and get me!
     > ma_barker: Leave those boys alone! Their pistols are made of soap!
     > any`)},
  {type:'hold_up',key:'crisp',objective:'Catch Crisp before he gets away',say:L(`crisp: Don't shoot! It wasn't my idea! I work for a man called Gentry!`)},
  label('after'),
  {type:'collect',keys:['soap_gun','blank_warrant'],objective:'Collect the proof: a soap pistol, and a death warrant with no name on it',spawn:[item('soap_gun',at('grapevine_bank',5,18),'Pistol carved from soap'),item('blank_warrant',at('grapevine_bank',9,20),'Death warrant, signed and sealed. The name is blank')]},
  {type:'goto',at:'grapevine_road',radius:16,objective:'Leave town by Dove Road',checkpoint:true,
   spawn:[car('gentry_hearse','hearse',at('grapevine_road',6,4),1.2,{locked:true}),ped('gentry','banker','Ambrose Gentry',at('grapevine_road',2,7),'idle',{faction:'criminal',essential:true,health:200})],say:L(`bonnie: There's a hearse parked across the road. We can't get past it.
     > any
   clyde: Then stop the car. Somebody is waiting for us.
     > any
     > if party 2`)},
  {type:'cutscene',title:'Mr. Gentry',shots:[
    near('gentry_hearse',[-5,1.4,5],3.5,L(`gentry: Good morning. My name is Ambrose Gentry. Mr. Crisp works for me.`),{move:[1.5,0,0]}),
    near('gentry',[1.3,1.65,1.9],8,L(`gentry: You've cost me fifteen thousand dollars today. Three dead men, at five thousand dollars each.
   clyde: They weren't robbers. You were going to have them murdered.
     > st_clair: I'm in business too, Mr. Gentry, and I never killed my customers. They weren't robbers. You were going to have them murdered.
     > any
   gentry: The bankers want dead robbers, and I supply them. I write a receipt for each one, and a policeman signs it. This is a business, and you've interfered with it.`),{fov:32}),
    near('gentry',[-2.4,1.5,2.4],5,L(`bonnie: Why shouldn't we shoot you right now?
     > nelson: Why shouldn't I shoot you right now? I'd like to.
     > any
   gentry: Because a number of policemen earn money from me, and they would come after you for it. Good day, Miss Parker. The next receipt will have your name on it.
     > any: Because a number of policemen earn money from me, and they would come after you for it. Good day, {name}. The next receipt will have your name on it.`),{fov:36})]},
  {type:'choice',prompt:'Your photograph proves that policemen work for Crisp. Who will you give it to?',options:[
   {id:'opal',text:'Give it to Opal Reeves, to print in the Dispatch',goto:'print',effects:{flags:{bounty_plate_opal:true},sympathy:6,opinions:{opal_reeves:15}}},
   {id:'teller',text:'Sell it to Captain Teller, whose men are in the picture',goto:'sell',effects:{flags:{bounty_plate_teller:true},opinions:{opal_reeves:-15}}}]},
  label('print'),
  {type:'deliver',item:'blank_warrant',at:'dallas_paper',objective:'Bring the photograph and the warrant to the Dispatch'},
  talk(L(`opal_reeves: This is what I needed. It shows Crisp, the deputies and the soap pistols. It'll be on the front page tomorrow.
   bonnie: What will happen to Gentry?
     > kelly: Will the paper say that I helped? And what will happen to Gentry?
     > any
   opal_reeves: Nothing yet, because he isn't in the picture. But he'll lose a lot of money, and he knows who did it. Be careful.`),{with:'opal_reeves'}),
  ending('print','The Dispatch ran the photograph over four columns. The bankers changed the reward to "dead or alive". Finn and Teddy Wicks went home to the camp.'),
  jump('done'),
  label('sell'),
  {type:'goto',at:'dallas_boxing',radius:12,objective:'Meet Captain Teller behind the boxing gym',spawn:[who('roy_teller','deputy','Captain Roy Teller',at('dallas_boxing',14,10),{faction:'police'})]},
  talk(L(`roy_teller: One of the men in this picture is my brother-in-law. How much do you want for it?
   clyde: Four hundred dollars.
     > st_clair: I've paid police captains before, so I know what you earn. Four hundred dollars.
     > any
   roy_teller: All right, here it is. And if you ever show this picture to anybody, I'll have you arrested.`),{with:'roy_teller',onDone:{money:400,sympathy:-3}}),
  ending('sell','Captain Teller burned the photograph. A week later the police shot a homeless man called Harris outside the bank at Grapevine. He had a pistol made of soap.'),
  label('done')],
 rewards:{money:60,sympathy:4,fame:4,items:{camera_film:2}},
 medals:[{id:'unused',text:'Kill nobody',test:'noKills'},{id:'soap',text:'Finish unhurt',test:'noDamage'},{id:'eleven',text:'Finish in under 11 minutes',test:'time<660'}],
 news:{headline:'BANK "BANDITS" CARRIED PISTOLS OF SOAP',body:'Three men found outside the Home Bank of Grapevine were carrying pistols carved from laundry soap. A man had hired them to stand there. The Bankers Association says that it will go on paying its reward for dead robbers.'},
 epilogue:'Ambrose Gentry was not arrested. He went on hiring men.'};

const receipts={
 id:'sm_bounty_receipts',title:'The Receipt Book',kind:'side',theme:'bounty',date:'Dallas, November 1932',
 giver:{name:'Sgt. Walt Dunning',preset:'deputy',location:'dallas_boxing',resident:'walt_dunning'},
 requires:{missions:['sm_bounty_dead_only'],flags:{},heatMax:1,afterDay:240},
 blurb:'An honest policeman wants a burglary done. Ambrose Gentry keeps a book with the names of every policeman he pays, and Sergeant Dunning needs it.',
 setup:{hour:20,weather:'rain'},
 stages:[
  talk(L(`walt_dunning: Officially I'm not here. I should be arresting you, but I need your help, and nobody else will do it.
     > any
   clyde: What do you want, Sergeant?
     > any
   walt_dunning: You've met Ambrose Gentry. He has innocent men shot for the reward money, and policemen help him. He keeps a receipt book with all their badge numbers. I told my captain about it, and he threatened me.
   bonnie: Can't you get a search warrant?
     > st_clair: The law says you need a search warrant, Sergeant. Can't you get one?
     > any
   walt_dunning: No. Some of the judges are probably in that book too. It's in the safe in Gentry's room at the Adolphus Annex. I can't break in there, because I'm a policeman. You can.`),
   {with:'walt_dunning',spawn:[who('walt_dunning','deputy','Sgt. Walt Dunning','dallas_boxing',{faction:'civilian'})]}),
  ...recall('plate','bounty_plate_opal',L(`walt_dunning: Your photograph in the Dispatch cost four policemen their jobs. Five more are still working for Gentry. With the book I can get them all.
     > any: That photograph in the Dispatch cost four policemen their jobs. Five more are still working for Gentry. With the book I can get them all.`),L(`walt_dunning: I heard there was a photograph of Gentry's men in March, and that somebody sold it to Captain Teller.
   clyde: We needed the money.
     > any
   walt_dunning: A man named Harris was shot at the same bank a week later. The photograph would have saved him. So get me this book.`)),
  {type:'goto',at:'dallas_barber',radius:9,objective:'Ask Moses Tate, the barber, about a secret way out of the Annex',checkpoint:true,spawn:[who('moses_tate','man_town','Moses Tate','dallas_barber')]},
  talk(L(`clyde: Moses, we need a way out of the Adolphus Annex that nobody watches.
     > any: Mr. Tate, we need a way out of the Adolphus Annex that nobody watches.
     > clyde: Moses, we need a way out of the Adolphus Annex that nobody watches.
   moses_tate: One of my customers works in the boiler room there. He says there is a grate in the wash cellar. It opens into the storm drain, and you can walk through that all the way to the Hooverville.
   bonnie: But it's raining. Won't the drain be full of water?
     > any
   moses_tate: Not yet. But if it goes on raining, it will be. You will have to be quick.`),{with:'moses_tate'}),
  {type:'goto',at:'dallas_hotel',radius:9,objective:'Go to the Hotel Adolphus Annex',checkpoint:true,
   spawn:[ped('gentry','banker','Ambrose Gentry',at('dallas_hotel',3,2),'sit',{faction:'criminal',essential:true,health:200}),ped('desk','worker','Night clerk',at('dallas_hotel',-3,-2),'work'),
    foe('floor_a','Gentry\'s floor man',at('dallas_hotel',-4,5),'revolver'),foe('floor_b','Gentry\'s floor man',at('dallas_hotel',5,-5),'sawed_off')],
   say:L(`bonnie: Gentry plays cards in the lobby every night. I'll sit down with him and keep him busy while you open the safe.
     > any: Gentry plays cards in the lobby every night. One of us should sit down with him and keep him busy, while the other opens the safe.
     > as: cards
     > if party 2
   clyde: He knows who you are.
     > any
     > if party 2
   bonnie: That's why he'll want to talk to me.
     > any
     > as: cards
     > if party 2`)},
  {type:'switch',to:'bonnie',objective:'Sit down with Ambrose Gentry in the lobby'},
  talk(L(`gentry: Good evening, Miss Parker. I suppose Mr. Barrow is climbing my fire escape while you talk to me.
     > any: Good evening, {name}. I suppose one of your friends is climbing my fire escape while you talk to me.
   bonnie: I came to play cards, Mr. Gentry.
     > any
     > as: cards
   gentry: Then let's play. I have a man on the fire escape. If you win, I'll call him off. If you lose, he stays there.`),{with:'gentry'}),
  {type:'minigame',game:'poker',opts:{opponents:1,stake:5,hands:3,opponent:'Ambrose Gentry'},objective:'Play cards with Gentry. Win, and he calls off the man on the stairs',music:'speakeasy',onFail:{flags:{bounty_lost_cards:true}}},
  {type:'switch',to:'clyde',objective:'Go up the back of the hotel'},
  jump('stairs','bounty_lost_cards'),jump('climb'),
  label('stairs'),
  {type:'eliminate',keys:['stair_man'],timeLimit:70,onFail:{heat:1.5},objective:'Gentry won, so his man is still on the fire escape. Put him to sleep with your fists before he calls down',checkpoint:true,music:'tension',
   spawn:[foe('stair_man','Gentry\'s man on the stairs',at('dallas_hotel',-3,-17,'back'),'bat')],say:L(`stair_man: Mr. Gentry said somebody would come up here tonight. Get back down!`)},
  label('climb'),
  {type:'interact',at:at('dallas_hotel',0,-16,'roof'),prompt:'Force the service window off the fire escape',hold:0,objective:'Climb the fire escape behind the Annex and force the window',checkpoint:true},
  {type:'minigame',game:'safecrack',opts:{difficulty:3,time:75},objective:'Open Gentry\'s wall safe',say:L(`clyde: Here's the safe, behind the picture. Gentry will only stay at the card table for a few minutes.
     > blanche: He folds his clothes just like I do. That frightens me. Here's the safe, behind the picture. Gentry will only stay at the card table for a few minutes.
     > any
     > as: climber`)},
  {type:'collect',keys:['receipt_book'],objective:'Take the receipt book',spawn:[item('receipt_book',at('dallas_hotel',2,-4),'Ambrose Gentry\'s receipt book, 1929 to 1932')]},
  {type:'cutscene',title:'The receipt book',shots:[shot('dallas_hotel',[9,5,15],'dallas_hotel',4,L(`clyde: "One hobo, Waco, five thousand dollars. One hobo, Waco, five thousand dollars. One railroad man, Fort Worth." He's written down every man he had killed, and the policeman who signed for him.
     > ma_barker: "One hobo, Waco, five thousand dollars. One hobo, Waco, five thousand dollars. One railroad man, Fort Worth." Those were somebody's sons, and he's written down the policeman who signed for each one.
     > any
     > as: climber`),{fov:38}),
    shot('dallas_hotel',[5,2.2,12],'dallas_hotel',7,L(`clyde: Here are our names. "C. Barrow and B. Parker, dead." It's dated this Thursday, and that's in two days.
     > kelly: Here's my name! "G. Kelly, dead." But it's dated this Thursday, and that's in two days.
     > any: Here are names I know. "{crew}, dead." It's dated this Thursday, and that's in two days.
   bonnie: So he's planning to have us killed in two days. Who signed for it?
     > any
     > if party 2
   clyde: Captain Teller. He gets forty dollars for each signature, and every time it says "half to H.W." And under that it says "Sergeant Dunning, accident". They're going to kill Dunning on Thursday too.
     > st_clair: Captain Teller. He keeps his books in good order. Under that it says "Sergeant Dunning, accident". They're going to kill Dunning on Thursday too.
     > any`),{fov:30,move:[0,0,-2]})]},
  {type:'goto',at:at('dallas_hotel',6,-14,'cellar'),radius:6,objective:'Get down to the grate in the wash cellar',heat:2,music:'chase',say:L(`gentry: You've been keeping me here on purpose, Miss Parker! Somebody is in my room! Stop them!
     > any: You've been keeping me here on purpose, {name}! Somebody is in my room! Stop them!`),
   spawn:[foe('cellar_a','Gentry\'s man',at('dallas_hotel',14,-17),'revolver')]},
  {type:'race',checkpoints:[at('dallas_hotel',-40,18,'drain'),at('dallas_hotel',-190,66,'drain'),at('dallas_hotel',-350,122,'drain'),at('dallas_hotel',-520,182,'drain'),at('hoover_camp',34,-20,'drain')],laps:1,rivals:[],onFoot:true,timeLimit:300,failGoto:'washed',music:'chase',objective:'Gentry is flooding the storm drain. Run to the other end before the water fills it',checkpoint:true,
   say:L(`gentry: (Far behind.) Open the water all the way! I want them drowned!
   bonnie: The water's up to my knees! Which way?
     > nelson: The water's over my knees! Don't say anything about it! Which way?
     > any
   clyde: Keep left! I can see a light at the end!
     > dillinger: I've crawled out of worse places than this! Keep left! I can see a light at the end!
     > any`)},
  {type:'eliminate',keys:['bank_a','bank_b','bank_c'],objective:'Stop Gentry\'s men at the end of the drain',spawn:[foe('bank_a','Gentry\'s man',at('hoover_camp',50,-34),'shotgun',{behavior:'hostile'}),foe('bank_b','Gentry\'s man',at('hoover_camp',56,-14),'revolver',{behavior:'hostile'}),foe('bank_c','Gentry\'s man',at('hoover_camp',30,-44),'revolver',{behavior:'hostile'})]},
  jump('names'),
  label('washed'),
  say('cap_purdy',`cap_purdy: The water washed you out of the drain, and you were unconscious. Your book came out too. We hung the pages up to dry, and we've been reading them.
   bonnie: Then you know what's in it.
     > st_clair: Then you know what kind of accounts he kept.
     > any
   cap_purdy: Yes. The "hobo from Waco" was called Little Swede. He lived in this camp. Somebody got forty dollars for signing that he was a bank robber.
   clyde: Gentry's men are coming along the levee, Cap. They want that book back.
     > floyd: Gentry's men are coming along the levee, friend. They want that book back. We'll keep them off you folks.
     > any: Gentry's men are coming along the levee. They want that book back.
   cap_purdy: They can't have it yet. We're going to read every name in it first, so that we know what happened to our friends.`,{checkpoint:true,music:'sorrow',spawn:[who('cap_purdy','hobo','Cap Purdy',at('hoover_camp',6,5)),{...ped('reader','hobo','Man at the bean line',at('hoover_camp',2,9),'idle'),count:5,spread:5},prop('drying','campfire',at('hoover_camp',4,8))]}),
  {type:'defend',at:'hoover_camp',seconds:60,objective:'Hold off Gentry\'s men until the people of the camp have read every name',music:'shootout',onDone:{flags:{bounty_book_read:true},sympathy:3},
   waves:[{delay:4,spawn:[foe('bank_a','Gentry\'s man',at('hoover_camp',50,-34),'shotgun',{behavior:'hostile'}),foe('bank_b','Gentry\'s man',at('hoover_camp',56,-14),'revolver',{behavior:'hostile'})]},{delay:28,spawn:[foe('bank_c','Gentry\'s man',at('hoover_camp',-40,34),'revolver',{behavior:'hostile'})]}],
   say:L(`cap_purdy: Page thirty-one! "One man, gray coat, Fort Worth." Does anybody know him?
   reader_0: That was Dutch! I lent him that coat!
   cap_purdy: Page thirty-two! Keep your heads down, all of you!`)},
  label('names'),
  {type:'choice',prompt:'The book proves which policemen worked for Gentry. What will you do with it?',options:[
   {id:'judge',text:'Give the book to Sergeant Dunning, so that he can take it to court',goto:'judge',effects:{flags:{bounty_book_judge:true},sympathy:7,opinions:{walt_dunning:25,roy_teller:-40},places:{dallas_police:{guarded:true}}}},
   {id:'leash',text:'Keep the book, and blackmail Captain Teller with it',goto:'leash',effects:{flags:{bounty_book_leash:true},money:350,sympathy:-4,opinions:{walt_dunning:-25,roy_teller:-20}}}]},
  label('judge'),
  {type:'deliver',item:'receipt_book',at:'dallas_court',objective:'Bring the book to Sergeant Dunning on the courthouse steps'},
  ...recall('wet','bounty_book_read',L(`walt_dunning: The pages are wet. The people in the Hooverville have read it? Good. They had a right to know what happened to their friends.`),null),
  talk(L(`walt_dunning: There are nine policemen in here, and Captain Teller is one of them. This is enough to take to court.
   bonnie: Your own name is in it, Sergeant. They were going to kill you on Thursday, and us too.
     > floyd: Your own name is in it, Sergeant, and so are a lot of poor folks. They were going to kill you on Thursday.
     > any: Your own name is in it, Sergeant. They were going to kill you on Thursday.
   walt_dunning: Then you've saved my life. I still have to arrest you if I see you again. So don't let me see you.`),{with:'walt_dunning'}),
  ending('judge','Six policemen were charged, and two were convicted. Captain Teller kept his job. Ambrose Gentry escaped from the hotel and disappeared.'),
  jump('done'),
  label('leash'),
  {type:'goto',at:at('dallas_police',22,20),radius:9,objective:'Show Captain Teller the book',spawn:[who('roy_teller','deputy','Captain Roy Teller',at('dallas_police',24,22),{faction:'police'})]},
  talk(L(`clyde: This is Gentry's receipt book, Captain. Your signature is on page twelve.
     > st_clair: This is Gentry's receipt book, Captain. I've read all of it, and I'm good with account books. Your signature is on page twelve.
     > any
   roy_teller: What do you want for it?
   bonnie: We're keeping it. When somebody reports that we're in town, your men come late. And nothing happens to Sergeant Dunning, or the book goes to the newspapers.
     > nelson: I'm keeping it. When somebody tells you I'm in town, you didn't hear it. And nothing happens to Sergeant Dunning, or the book goes to the newspapers.
     > st_clair: I'm keeping it. When somebody reports that we're in town, your men come late. And nothing happens to Sergeant Dunning, or I write to the newspapers. I did that in Harlem, and captains lost their jobs.
     > any
   roy_teller: All right. You have my word.`),{with:'roy_teller'}),
  ending('leash','For a while the Dallas police came late whenever somebody reported the gang. Sergeant Dunning found out why, and he stopped keeping their names out of his reports.'),
  label('done')],
 rewards:{money:120,sympathy:3,fame:5,items:{gold_watch:1}},
 medals:[{id:'thursday',text:'Finish in under 15 minutes',test:'time<900'},{id:'dry',text:'Accuracy over 60%',test:'accuracy>60'},{id:'unmarked',text:'Finish unhurt',test:'noDamage'}],
 news:{headline:'BURGLARS TAKE NOTHING BUT A BOOK',body:'The room of a Mr. Gentry at the Adolphus Annex was entered last night. Nine hundred dollars in the safe was left untouched. Mr. Gentry says that only a business book is missing.'},
 epilogue:'There were a hundred and six dead men in Gentry\'s book. About thirty of them had no name in it.'};

const paidInFull={
 id:'sm_bounty_paid_in_full',title:'Paid in Full',kind:'side',theme:'bounty',date:'Old Calico, May 1933',
 giver:{name:'Pastor Eli Greer',preset:'preacher',location:'west_dallas_church',resident:'eli_greer'},
 requires:{missions:['sm_bounty_receipts'],flags:{},heatMax:2,afterDay:430},
 blurb:'Somebody nailed a receipt to the chapel door. It says that Bonnie and Clyde are dead, and that their bodies will be shown on Saturday.',
 setup:{hour:16,weather:'heat'},
 stages:[
  talk(L(`eli_greer: This was nailed to my church door this morning. It's a receipt from Ambrose Gentry, and it says that you two are dead.
     > any: This was nailed to my church door this morning. It's a receipt from Ambrose Gentry, and it says that Bonnie Parker and Clyde Barrow are dead.
   bonnie: "Two outlaws, received at Old Calico. Bodies to be shown Saturday, admission ten cents."
     > any
   clyde: But we're alive. Whose bodies is he going to show?
     > dillinger: I saw them alive this week. Whose bodies is he going to show?
     > any: But they're alive. Whose bodies is he going to show?
     > clyde: But we're alive. Whose bodies is he going to show?
     > bonnie: But I'm alive. Whose bodies is he going to show?
   eli_greer: I'm afraid I know. Teddy Wicks, who sweeps my church, is missing since Thursday, and so is Mae Dobbs from the lunch counter. Teddy is as tall as Clyde Barrow, and Mae looks like Bonnie Parker. Gentry must have taken them to Old Calico.`),
   {with:'eli_greer',spawn:[who('eli_greer','preacher','Pastor Eli Greer','west_dallas_church')]}),
  {type:'goto',at:'cattle_ranch',radius:25,inVehicle:true,objective:'Drive to Old Calico, west past the Double R Ranch',checkpoint:true,say:L(`bonnie: Gentry is going to kill Teddy and Mae, and say that they're us.
     > floyd: Teddy's only a farm boy who sweeps a church. Gentry is going to kill him and Mae, and say that they're Bonnie and Clyde.
     > any: Gentry is going to kill Teddy and Mae, and say that they're Bonnie and Clyde.
   clyde: Then he'll collect the reward for us, and charge people ten cents to see the bodies. We have to get there first.
     > any: Then he'll collect the reward, and charge people ten cents to see the bodies. We have to get there first.
     > if party 2`)},
  {type:'photograph',at:at('ghost_town',10,30),objective:'Photograph the town from the south, to see where Gentry\'s men are',spawn:[
    ped('teddy','drifter','Teddy Wicks',at('ghost_town',2,3),'scripted',{essential:true}),ped('mae','waitress','Mae Dobbs',at('ghost_town',4,2),'scripted',{essential:true}),ped('gentry','banker','Ambrose Gentry',at('ghost_town',-6,1),'idle',{weapon:'colt45',faction:'criminal',health:220}),
    foe('gun_a','Hired gun',at('ghost_town',18,12),'rifle'),foe('gun_b','Hired gun',at('ghost_town',-20,10),'shotgun'),foe('gun_c','Hired gun',at('ghost_town',-14,-18),'revolver',{behavior:'wander'}),foe('gun_d','Hired gun',at('ghost_town',16,-16),'thompson'),
    car('gentry_hearse','hearse',at('ghost_town',-22,-6),0,{locked:true}),car('display_ford','ford_v8_sedan',at('ghost_town',12,-3),1.57,{locked:true,color:0x9a8f74})],
   say:L(`clyde: I can see four guards, and Gentry's hearse. Teddy and Mae are standing in the street, dressed like us.
     > any: I can see four guards, and Gentry's hearse. Teddy and Mae are standing in the street, dressed like Bonnie and Clyde.`)},
  {type:'cutscene',title:'Teddy and Mae',shots:[
    near('teddy',[2.2,1.5,2.6],5,L(`teddy: Mister, why does this suit have bullet holes in it?
   gentry: Because Clyde Barrow is going to be found in it.`),{fov:33}),
    near('gentry',[-1.8,1.6,2.2],7,L(`gentry: My business is ruined, Mr. Wicks. The reward for Barrow and Parker will pay for my losses. My men will shoot you as soon as the light is right for the photograph.
   mae: Please let us go! We haven't done anything!`),{fov:30,move:[.6,0,0]})]},
  {type:'choice',prompt:'Gentry will have Teddy and Mae shot in a few minutes. How will you save them?',options:[
   {id:'hearse',text:'Blow up the hearse, and get them out while the guards are busy',goto:'hearse'},
   {id:'swap',text:'Sneak in and take their places, dressed in their clothes',goto:'swap'}]},
  label('swap'),
  {type:'sneak',at:at('ghost_town',8,-7,'back'),radius:4,detectors:['gun_a','gun_b','gun_c','gun_d'],objective:'Get into the back of the assay office, where Teddy and Mae are being dressed',checkpoint:true,music:'tension',failIf:[{detected:true}],failGoto:'street',
   spawn:[ped('teddy','drifter','Teddy Wicks',at('ghost_town',9,-4),'sit',{essential:true}),ped('mae','waitress','Mae Dobbs',at('ghost_town',11,-4),'sit',{essential:true})]},
  {type:'interact',key:'teddy',prompt:'Change clothes with Teddy Wicks',hold:0,objective:'Send Teddy and Mae out of the window, and put on their clothes',say:L(`clyde: Give me your coat, Teddy, and climb out of the window with Mae. I'll stand out there instead of you.
     > kelly: Give me your coat, Teddy, and climb out of the window with Mae. I can act, so I'll stand out there instead of you.
     > ma_barker: Give me your coat, dear, and climb out of the window with Mae. I'll stand out there instead of you.
     > any
   teddy: But they'll shoot you!
   clyde: They'll have to come close first, and then I'll have a gun on Gentry.
     > any`)},
  {type:'interact',at:at('ghost_town',2,3),prompt:'Stand on the chalk mark',hold:2,objective:'Walk into the street with your hat over your face, and stand on the chalk mark',checkpoint:true,say:L(`gentry: Lift your chin, Mr. Wicks. Good. Now stand still. Men, get your rifles ready. I'll count to three. One.
   gentry: Wait. You're not Mr. Wicks.`)},
  {type:'choice',timeLimit:8,prompt:'Gentry has recognized you. What do you do?',options:[
   {id:'tie',text:'Grab Gentry and put your gun to his head',goto:'tie'},
   {id:'dive',text:'Take cover behind the hearse',goto:'street'}]},
  label('tie'),
  {type:'hold_up',key:'gentry',objective:'Hold Gentry at gunpoint',failIf:[{dead:'gentry'}],say:L(`clyde: If anybody shoots, I'll kill Gentry, and then none of you will be paid.
     > st_clair: Ask him where your money is before you shoot. If I kill Gentry, none of you will be paid.
     > any
   gun_a: Is that true, Mr. Gentry? Have you got our money here?
   gentry: You'll be paid when I've collected the reward.
   gun_d: Then there's no money. I'm going home, boys.`),onDone:{flags:{bounty_guns_quit:true}}},
  {type:'wait',seconds:4,objective:'Wait until the hired guns have left',remove:['gun_a','gun_b','gun_c','gun_d'],say:L(`mae: They've gone! Thank you! I thought we were going to die here.
   bonnie: You're safe now. Go and wait with Teddy by our car.
     > any`)},
  jump('cornered'),
  label('hearse'),
  {type:'sneak',at:at('ghost_town',-17,-24),detectors:['gun_a','gun_b','gun_c','gun_d'],objective:'Circle behind the old livery without being seen',checkpoint:true,failIf:[{detected:true},{dead:'teddy'},{dead:'mae'}]},
  {type:'plant',item:'dynamite',at:at('ghost_town',-24,-10),fuse:12,objective:'Put dynamite under Gentry\'s hearse',spawn:[item('dynamite',at('ghost_town',-18,-25),'Stick of dynamite, left by the miners')]},
  {type:'rescue',key:'mae',at:at('ghost_town',22,28),objective:'When it explodes, get Mae out of the street',music:'shootout',say:L(`mae: Who are you?
   bonnie: I'm Bonnie Parker. We've come to get you out. Run!
     > nelson: Never mind who I am! I've come to get you out! Shut up and run!
     > ma_barker: I'm a friend of Pastor Greer, honey. I've come to get you out. Run!
     > any: We're friends of Pastor Greer. We've come to get you out. Run!`),failIf:[{dead:'mae'}]},
  label('street'),
  {type:'eliminate',keys:['gun_a','gun_b','gun_c','gun_d'],objective:'Fight Gentry\'s hired guns, but keep Gentry alive',checkpoint:true,failIf:[{dead:'teddy'},{dead:'gentry'}]},
  {type:'hold_up',key:'gentry',objective:'Corner Ambrose Gentry',failIf:[{dead:'gentry'}],say:L(`gentry: Don't shoot! I can pay you!`)},
  label('cornered'),
  ...recall('book','bounty_book_judge',L(`gentry: You gave my book to Sergeant Dunning, and it cost me everything I had. I needed your two bodies to start again.
     > any: Somebody gave my book to Sergeant Dunning, and it cost me everything I had. I needed two bodies to start again.`),L(`gentry: You still have my book. I couldn't do any business without it, so I needed your two bodies to start again.
     > any: Somebody still has my book. I couldn't do any business without it, so I needed two bodies to start again.
   clyde: You won't start again.
     > st_clair: I've read your accounts, Mr. Gentry. You won't start again.
     > any`)),
  {type:'interact',at:at('ghost_town',14,10),prompt:'Telephone Frank Hamer',hold:0,objective:'Use the telephone at the assay office to call Frank Hamer, who used to be a Texas Ranger',spawn:[prop('phone','telephone_booth',at('ghost_town',14,11))]},
  talk(L(`Frank Hamer: Hamer speaking.
   bonnie: Captain Hamer, this is Bonnie Parker. We've caught Ambrose Gentry. He's been having innocent men killed for the bank reward.
     > dillinger: Captain Hamer, this is John Dillinger. We've caught Ambrose Gentry for you. He's been having innocent men killed for the bank reward.
     > kelly: Captain Hamer, this is Machine Gun Kelly. You've heard of me. We've caught Ambrose Gentry. He's been having innocent men killed for the bank reward.
     > any: Captain Hamer, this is {me}. We've caught Ambrose Gentry. He's been having innocent men killed for the bank reward.
   Frank Hamer: I've been trying to stop that since 1928. Is he alive?
   clyde: Yes. He's in Old Calico, and you can come and get him.
     > any
   Frank Hamer: I'll be there in twenty minutes. If you're still there, I'll arrest you too.`)),
  {type:'choice',prompt:'What will you do with Gentry?',options:[
   {id:'hamer',text:'Leave him here in chains for Hamer',goto:'hamer',effects:{flags:{bounty_gentry_jailed:true},sympathy:8,opinions:{frank_hamer:10,walt_dunning:10}}},
   {id:'camp',text:'Give him to Teddy and the men of the Hooverville',goto:'camp',effects:{flags:{bounty_gentry_worked:true},sympathy:5}},
   {id:'shoot',text:'Shoot him for the hundred and six men he had killed',goto:'shoot',effects:{flags:{bounty_gentry_dead:true},sympathy:-5}}]},
  label('hamer'),
  {type:'interact',key:'gentry',prompt:'Chain him to the hearse axle',hold:0,say:L(`clyde: Captain Hamer will be here soon. Tell him about all hundred and six men.
     > any
   gentry: They'll hang me.
   bonnie: That's for a judge to decide.
     > blanche: That's for a judge to decide. I'll pray for you, Mr. Gentry.
     > any`)},
  jump('leave'),
  label('camp'),
  talk(L(`teddy: We'll take him back to the camp. Men from there are dead because of him, and their friends want to talk to him.
   gentry: You can't leave me with those people!
   mae: You left us with yours. Get in the truck.`),{with:'teddy',onDone:{places:{hoover_camp:{guarded:true}}}}),
  jump('leave'),
  label('shoot'),
  {type:'eliminate',keys:['gentry'],objective:'Shoot Ambrose Gentry',music:'sorrow'},
  talk(L(`bonnie: He had a hundred and six men killed, and I still feel sick.
     > blanche: He had a hundred and six men killed, but somebody ought to say a prayer for him.
     > any
     > if party 2
   clyde: Come on. Hamer will be here in a few minutes.
     > floyd: Most of those hundred and six were poor men looking for work. Come on. Hamer will be here in a few minutes.
     > any`)),
  label('leave'),
  {type:'enter',vehicle:'any',objective:'Get in a car before Hamer comes'},
  {type:'sneak',at:on('ghost_town','cattle_ranch',.55),inVehicle:true,amongPeople:true,radius:16,detectors:['hamer_road'],objective:'Hamer is coming the other way in a gray Ford. Drive past him slowly, like an ordinary farmer, so that he does not notice you',music:'tension',checkpoint:true,failIf:[{detected:true}],onFail:{heat:3},spawn:[ped('hamer_road','hamer','Frank Hamer',on('ghost_town','cattle_ranch',.42),'drive',{faction:'civilian',essential:true}),car('hamer_gray','ford_v8_sedan',on('ghost_town','cattle_ranch',.43),0,{driver:'hamer_road',color:0x6d7072})],say:L(`bonnie: That gray Ford is Hamer! He said twenty minutes, and it's only been eighteen!
     > nelson: That gray Ford is Hamer! That cop lied to me! He said twenty minutes, and it's only been eighteen!
     > any
   clyde: Don't turn round. If we drive past him slowly, he'll think we're farmers.
     > any
     > if party 2`)},
  {type:'goto',at:'west_dallas_church',radius:14,objective:'Go back to Pastor Greer'},
  talk(L(`eli_greer: Teddy and Mae are home, and neither of them is hurt. Thank you.
   bonnie: Gentry won't hurt anybody again, Pastor.
     > any
   eli_greer: Then I can take that receipt down. If you ever need a place to rest, my side door is open.`),{with:'eli_greer'})],
 rewards:{money:200,sympathy:6,fame:8,items:{vest:1}},
 medals:[{id:'whole',text:'Finish unhurt',test:'noDamage'},{id:'sharp',text:'Accuracy over 60%',test:'accuracy>60'},{id:'ghost',text:'Finish in under 15 minutes',test:'time<900'}],
 news:{headline:'"BARROW AND PARKER BODIES" WERE A FRAUD',body:'A ten-cent exhibition of the bandits\' remains, billed for Saturday at Old Calico, was cancelled. The promoter, Ambrose Gentry, had planned to murder two people who looked like them. Both are safe.'},
 epilogue:'Teddy Wicks went back to sweeping the chapel, and Mae Dobbs to the lunch counter.'};

const theCount={
 id:'sm_bounty_the_count',title:'Back Before the Count',kind:'side',theme:'bounty',date:'Eastham Prison Farm, February 1933',
 giver:{name:'Moses Tate',preset:'man_town',location:'dallas_barber',resident:'moses_tate'},
 requires:{missions:['st_09_cotton_rows'],flags:{},heatMax:1,afterDay:345},
 blurb:'Moses Tate\'s brother slipped out of Eastham prison farm for one night, because their mother has died. Moses wants you to take him back before the guards count the prisoners.',
 setup:{hour:22,weather:'clear'},
 stages:[
  talk(L(`moses_tate: My brother Reuben is serving nine years at Eastham for stealing a mule. Our mother died on Tuesday, and tonight he got out in a laundry truck to see her once more before the funeral. He has to be back inside before the count at four in the morning.
   clyde: He's out. Why would he want to go back to that place?
     > dillinger: He's out. I know prisons, and nobody goes back into one. Why would he want to?
     > any
   moses_tate: Because of the other men. If one man in a squad runs, the warden punishes all of them. There are nineteen men in Reuben's squad, and he will not let them be beaten for him.
   clyde: I was in Eastham, Moses. I cut off two of my own toes to get out of the work there. You're asking me to go back.
     > buck: I walked out of a Texas prison once, Moses, and my wife talked me into going back. So I understand him. But why are you asking us?
     > dillinger: I was in prison for nine years in Indiana, and even there we were afraid of Eastham. Why are you asking us?
     > floyd: I've done time myself, and men there said Eastham was the worst prison of all. Why are you asking us?
     > any: People say it's the worst prison in Texas. Why are you asking us?
     > clyde: I was in Eastham, Moses. I cut off two of my own toes to get out of the work there. You're asking me to go back.
   moses_tate: I am asking you because you know the way in. Will you drive him there tonight?
     > any: I am asking you because you can drive, and you are not afraid of the guards. Will you take him there tonight?
     > clyde: I am asking you because you know the way in. Will you drive him there tonight?`),
   {with:'moses_tate',spawn:[who('moses_tate','man_town','Moses Tate','dallas_barber')]}),
  {type:'goto',at:'sharecropper_row',radius:18,failMessage:'There is not enough time left before the count.',objective:'Pick up Reuben Tate at his mother\'s house on Sharecropper Row',checkpoint:true,timeLimit:600,
   spawn:[ped('reuben','man_town','Reuben Tate',at('sharecropper_row',9,17),'idle',{essential:true}),ped('aunt_vesta','woman_town','Aunt Vesta',at('sharecropper_row',5,19),'idle',{essential:true}),{...ped('mourner','farmer','Mourner',at('sharecropper_row',13,22),'idle'),count:4,spread:4}],say:L(`bonnie: You don't have to go into Eastham. I've seen the ditch behind it, and I can take Reuben in myself.
     > if cast clyde
   clyde: No. I know that place better than you do. I'll take him in.
     > if cast bonnie`)},
  talk(L(`aunt_vesta: He's ready. I gave him some food to take with him.
   reuben: Thank you for coming, Mr. Barrow. There's a ditch from the culvert to the laundry, and the laundry floor has loose boards. That's how I got out. The searchlight crosses the ditch every fifty seconds.
     > any: Thank you for coming. There's a ditch from the culvert to the laundry, and the laundry floor has loose boards. That's how I got out. The searchlight crosses the ditch every fifty seconds.
   clyde: We could drive you to Joplin instead. You'd be free by breakfast.
     > nelson: Forget them. I'll get you a car, and you'll be in Chicago by Thursday.
     > any
   reuben: No. At four o'clock Boss Toomey would see that I'm gone, and he'd beat Willie Pratt first. Willie is sixty-one years old. Please take me back.`),{with:'reuben'}),
  {type:'deliver',ped:'reuben',at:'eastham_culvert',timeLimit:420,failMessage:'It is four o\'clock, and one man is missing at the count.',objective:'Drive Reuben to the Eastham drainage culvert before the four o\'clock count',checkpoint:true,failIf:[{dead:'reuben'},{heatAbove:2}],
   say:L(`bonnie: I'm sorry about your mother, Reuben.
     > ma_barker: I'm sorry about your mother, Reuben. She raised a good son.
     > any
   reuben: Thank you. I got to sit with her tonight, and to say goodbye. I'm glad I went.`)},
  {type:'switch',to:'clyde',objective:'Clyde knows the ditch'},
  {type:'sneak',at:at('eastham_farm',-40,-62),detectors:['picket_a','picket_b','picket_c'],objective:'Take Reuben up the drainage ditch to the laundry. Do not be seen',checkpoint:true,weather:'fog',failIf:[{detected:true}],failGoto:'light',
   spawn:[ped('picket_a','guard','Picket',at('eastham_farm',-58,-96),'wander',{weapon:'shotgun',faction:'guard'}),ped('picket_b','guard','Picket',at('eastham_farm',-14,-84),'guard',{weapon:'lever_rifle',faction:'guard'}),ped('picket_c','guard','Picket',at('eastham_farm',-72,-58),'wander',{weapon:'shotgun',faction:'guard'})],
   say:L(`clyde: The guards walk along both sides of the ditch. Stay low, Reuben, and don't talk.
     > dillinger: It smells like the prison in Michigan City. The guards walk along both sides of the ditch. Stay low, Reuben, and don't talk.
     > any
   reuben: The light has gone past. Go now!`)},
  {type:'interact',at:at('eastham_farm',-36,-58),prompt:'Lift the loose boards under the laundry',hold:0,objective:'Open the crawl space under the laundry'},
  {type:'wait',seconds:10,objective:'Keep still. A guard is standing on the boards above you',spawn:[ped('grady','guard','Boss Toomey',at('eastham_farm',-31,-54),'scripted',{weapon:'revolver',faction:'guard',essential:true})],
   say:L(`grady: Is that you down there, Tate? I counted your squad at midnight, and there were only eighteen men. I counted twice.
   grady: I didn't report it, because I heard that your mother died. But I have to count again at four. If there are nineteen, I'll forget about it.`)},
  {type:'cutscene',title:'Reuben\'s list',shots:[near('reuben',[1.5,1.2,1.9],8,L(`reuben: There's one more thing. I have a list of nine prisoners. The guards killed them and buried them under the levee, past the cotton gin. The prison books say they were released.
   clyde: How do you know where they are?
     > blanche: God have mercy on them. How do you know where they are?
     > any
   reuben: Because the guards made me dig the graves. One of them was only twenty-two.`),{fov:30}),
    near('reuben',[-2,1.5,1.4],5,L(`bonnie: Reuben, come with us, and take that list to a newspaper yourself.
     > floyd: Reuben, come with me. I can hide you with folks in the Oklahoma hills, and you can take that list to a newspaper yourself.
     > any
   reuben: I want to, miss. But if I go, they'll beat the others. You take the list.
     > any: I want to. But if I go, they'll beat the others. You take the list.`),{fov:34})]},
  {type:'choice',prompt:'It is fourteen minutes to four. What will you do?',options:[
   {id:'inside',text:'Help Reuben back inside, and take the list to the newspaper',goto:'inside',effects:{flags:{bounty_reuben_inside:true},sympathy:6,opinions:{moses_tate:20}}},
   {id:'free',text:'Take Reuben with you, even though his squad will be punished',goto:'free',effects:{flags:{bounty_reuben_free:true},sympathy:-3,opinions:{moses_tate:-5}}}]},
  label('inside'),
  {type:'interact',at:at('eastham_farm',-36,-58),prompt:'Set the boards back over him',hold:3,timeLimit:12,failMessage:'The searchlight has found you at the laundry.',objective:'Close the boards before the searchlight comes back',music:'sorrow',say:L(`reuben: Please tell Moses that I got back in time.
   clyde: I will. And that list will be in the newspaper.
     > any
   reuben: Thank you. Now go, before the light comes back.`)},
  {type:'collect',keys:['punish_book'],optional:true,objective:'Optional: Sutter\'s punishment ledger is in the tool shed',spawn:[item('punish_book',at('eastham_farm',-66,-34),'Punishment ledger. It lists every beating')]},
  {type:'sneak',at:'eastham_culvert',detectors:['picket_a','picket_b','picket_c'],failIf:[{detected:true}],failMessage:'The guards have seen you.',objective:'Go back down the ditch without being seen',checkpoint:true},
  {type:'wait',seconds:9,objective:'Listen to the guards count the prisoners',music:'sorrow',say:L(`grady: Seventeen. Eighteen. Nineteen. That's all of them.
   bonnie: They counted nineteen. Reuben is safe, and nobody will be punished.
     > any`)},
  {type:'goto',at:'dallas_paper',radius:12,objective:'Take the list of nine names to Opal Reeves at the Dispatch',spawn:[who('opal_reeves','woman_town','Opal Reeves','dallas_paper')]},
  talk(L(`opal_reeves: Nine men, buried at Eastham? Who gave you this list?
   bonnie: A prisoner who dug the graves. If you print his name, they'll kill him.
     > st_clair: A prisoner who dug the graves. I know newspapers, Miss Reeves. If you print his name, they'll kill him.
     > any
   opal_reeves: Then I won't print it. I'll take a photographer and some men with shovels out there, and we'll dig past the cotton gin.`),{with:'opal_reeves'}),
  ending('inside','In March Opal Reeves had men dig past the cotton gin, and they found seven bodies. Reuben Tate finished the night in his bunk, and nobody in his squad was punished.'),
  jump('done'),
  label('free'),
  {type:'goto',at:'eastham_culvert',radius:12,onFoot:true,heat:3,music:'chase',checkpoint:true,objective:'The guards have seen you. Get Reuben back to the culvert',failIf:[{dead:'reuben'}],say:L(`grady: Eighteen! There's a man missing! Sound the alarm!
   reuben: God forgive me. They'll beat the others for this.`)},
  {type:'escape',heatBelow:1,objective:'Lose the prison posse',failIf:[{dead:'reuben'}]},
  {type:'escort',key:'reuben',at:'dallas_barber',objective:'Take Reuben to his brother'},
  talk(L(`moses_tate: Reuben! You were supposed to go back! What happened?
   reuben: They wouldn't let me, Mo. The guards know by now. They'll be beating Willie.
   moses_tate: I know. I am glad that you are free, and I am ashamed that I am glad. Come in, before somebody sees you.`),{with:'moses_tate',onDone:{places:{eastham_farm:{guarded:true}}}}),
  ending('free','Reuben Tate went north under another name, and mailed his list to the Dispatch. The guards punished his whole squad for his escape, and two men had to go to the hospital.'),
  jump('done'),
  label('light'),
  {type:'wait',seconds:12,objective:'The searchlight has found the ditch. Lie flat and do not move',music:null,checkpoint:true,spawn:[ped('grady','guard','Boss Toomey',at('eastham_farm',-34,-58),'scripted',{weapon:'revolver',faction:'guard',essential:true}),ped('reuben','man_town','Reuben Tate',at('eastham_farm',-42,-66),'surrender',{essential:true})],
   say:L(`Picket: Somebody's in the ditch! Come out, or I'll shoot!
   reuben: Stay down. They only know about me. Take this paper, and don't move.
   reuben: Don't shoot, Boss! It's Reuben Tate! I went to see my mother, and I've come back!
   grady: You got out of here, and then you walked back in? Why?
   reuben: So that you wouldn't punish the others, Boss.
   grady: That makes nineteen, so nobody ran. But you're going in the punishment box, Tate. Take him away.`)},
  say(null,`clyde: Reuben put this paper in my hand before he stood up.
     > any
   bonnie: It's a list of nine names. "These men are buried under the levee, past the cotton gin. The prison books say they were released."
     > any
   clyde: The guards killed them, and he wanted people to know. We'll take it to Opal Reeves at the Dispatch.
     > any`,{music:'sorrow',onDone:{flags:{bounty_reuben_box:true,bounty_reuben_inside:true},opinions:{moses_tate:10}}}),
  {type:'sneak',at:'eastham_culvert',detectors:['picket_a','picket_b','picket_c'],checkpoint:true,failIf:[{detected:true}],failMessage:'The guards have seen you.',objective:'The guards are busy with Reuben. Go back down the ditch without being seen'},
  {type:'goto',at:'dallas_paper',radius:12,objective:'Take the list of nine names to Opal Reeves at the Dispatch',checkpoint:true,spawn:[who('opal_reeves','woman_town','Opal Reeves','dallas_paper')]},
  say('opal_reeves',`opal_reeves: Nine men, buried at Eastham? Who gave you this list?
   bonnie: A prisoner called Reuben Tate. The guards caught him tonight, and he's in the punishment box.
     > any
   opal_reeves: Then I'll print the names, and I'll go there with men and shovels, and we'll dig.`),
  ending('light','Reuben Tate spent thirty days in the punishment box. Nobody else in his squad was punished. In March Opal Reeves had men dig past the cotton gin, and they found seven bodies.'),
  label('done')],
 rewards:{money:40,sympathy:4,fame:3,items:{red_beans:2}},
 medals:[{id:'unseen',text:'Finish without being detected',test:'stealth'},{id:'nobody',text:'Kill nobody',test:'noKills'},{id:'early',text:'Finish in under 16 minutes',test:'time<960'}],
 news:{headline:'EASTHAM FARM DENIES THAT PRISONERS WERE KILLED',body:'Warden Cole Sutter states that the prison farm\'s records are exact and are open to nobody. Relatives of nine men listed as released have written to this newspaper asking where they are.'},
 epilogue:'Moses Tate buried his mother that week. Reuben had been able to say goodbye to her the night before.'};

const dollarPosse={
 id:'sm_bounty_dollar_posse',title:'The Dollar Posse',kind:'side',theme:'bounty',date:'Boise City, February 1933',
 giver:{name:'Hattie Yoder',preset:'woman_town',location:'boise_store',resident:'hattie_yoder'},
 requires:{missions:[],flags:{},heatMax:2,afterDay:330},
 blurb:'Clem Yoder bought a tin badge from a radio show and has gone out to arrest Bonnie and Clyde. His wife Hattie is afraid he will get hurt.',
 setup:{hour:14,weather:'cloudy'},
 stages:[
  talk(L(`hattie_yoder: You're Bonnie and Clyde, aren't you? I need your help. My husband Clem has gone out to arrest you.
     > any: People say that you're an outlaw. I need your help. My husband Clem has gone out to arrest Bonnie and Clyde, or any other outlaw he can find.
   clyde: Is he a policeman?
     > nelson: He wants to arrest me? Is he a cop?
     > kelly: So people talk about me? Is your husband a policeman?
     > any
   hattie_yoder: No, he's a storekeeper. There's a radio show, Colonel Tarrant's Manhunt Hour. You send the Colonel a dollar, and he sends you a badge and tells you where the outlaws are hiding. Tonight he told them all to go to the grain elevator.
   bonnie: What do you want us to do?
     > any
   hattie_yoder: Clem is fifty-six, and he has a bad chest and an old gun. Please go there and send him home before somebody shoots him.`),
   {with:'hattie_yoder',spawn:[who('hattie_yoder','woman_town','Hattie Yoder','boise_store')]}),
  ...recall('knows','rob_yoder_friend',L(`hattie_yoder: You were kind to us in September. That's why I'm asking you.`),null),
  {type:'goto',at:'kansas_grain',radius:24,objective:'Go to the Santa Fe Grain Elevator and find Clem Yoder. Do not hurt him',checkpoint:true,
   spawn:[who('clem_yoder','farmer','Clem Yoder',at('kansas_grain',13,16),{weapon:'shotgun'}),ped('henderson','farmer','Ab Henderson',at('kansas_grain',17,18),'idle',{essential:true}),{...ped('member','farmer','Posse member No. 212',at('kansas_grain',21,13),'idle'),count:3,spread:4}]},
  {type:'cutscene',title:'You are under arrest',shots:[near('clem_yoder',[2.4,1.6,3],7,L(`clem_yoder: (He blows a whistle.) Stop! You're under arrest!
   henderson: Clem, that's really them!
     > any: Clem, those are real outlaws!`),{fov:38}),
    near('clem_yoder',[-1.6,1.6,2.1],7,L(`bonnie: Mr. Yoder, your wife sent us. She wants you to come home.
     > ma_barker: Mr. Yoder, your wife sent me. Your supper's at six, and she wants you home.
     > any
   clem_yoder: Hattie sent you? But I've been out here all day to arrest somebody. I paid a dollar for this badge.
   clyde: Your gun is blocked up, sir. If you fire it, it'll blow up in your hands.
     > blanche: Please put that gun down, sir. There's a wasp nest in the barrel. If you fire it, it'll blow up in your hands.
     > nelson: Hey, grandpa, there's a wasp nest in your gun. If you fire it, it'll blow up in your hands.
     > any`),{fov:31})]},
  {type:'choice',prompt:'Clem is disappointed. What do you do?',options:[
   {id:'hands',text:'Put your hands up and let him arrest you',goto:'hands',effects:{flags:{bounty_clem_arrest:true},opinions:{clem_yoder:10}}},
   {id:'supper',text:'Tell him to go home to supper',goto:'ambush'}]},
  label('hands'),
  {type:'follow',key:'clem_yoder',path:[at('kansas_grain',24,26),at('kansas_grain',38,34)],min:1,max:25,objective:'Let Clem lead you to his truck',
   say:L(`clem_yoder: Walk to that truck over there, please.
   henderson: Clem, shouldn't one of us walk behind them, with the gun?
   clem_yoder: They gave up, Ab. They won't run away.
     > any`)},
  label('ambush'),
  {type:'defend',key:'clem_yoder',seconds:55,objective:'Real bounty hunters are attacking. Protect Clem and his friends',music:'shootout',checkpoint:true,failIf:[{dead:'clem_yoder'},{dead:'henderson'}],
   say:L(`Bounty man: Shoot them all! The Colonel wants the outlaws, and he doesn't care about the farmers!
   henderson: Those men work for the Colonel! Why are they shooting at us?`),
   waves:[{delay:2,spawn:[foe('pro_a','Tarrant\'s professional',at('kansas_grain',56,40),'rifle',{behavior:'hostile'}),foe('pro_b','Tarrant\'s professional',at('kansas_grain',62,32),'shotgun',{behavior:'hostile'})]},
    {delay:25,spawn:[foe('pro_c','Tarrant\'s professional',at('kansas_grain',-46,38),'thompson',{behavior:'hostile'}),foe('pro_d','Tarrant\'s professional',at('kansas_grain',-52,28),'revolver',{behavior:'hostile'})]}]},
  {type:'collect',keys:['posse_list'],objective:'Search the bounty hunters',spawn:[item('posse_list',at('kansas_grain',40,30),'Typed list: every posse member\'s address, and the hours he will be away from it')]},
  talk(L(`bonnie: Here's a list of everybody who bought a badge. "Yoder, Boise City. Cash, a radio, a silver tea service. Nobody at home but his wife."
     > any
   clem_yoder: That's my address! I wrote it on the form when I sent the Colonel my dollar.
   clyde: He sends you out to look for outlaws, and while you're gone his men rob your house.
     > st_clair: I took bets from people for ten years, but I never robbed their houses. He sends you out to look for outlaws, and while you're gone his men rob your house.
     > any
   clem_yoder: Hattie is at home alone! We have to go back!`),{with:'clem_yoder'}),
  {type:'goto',at:'boise_store',radius:24,timeLimit:170,failMessage:'The burglars have emptied the store.',objective:'Get back to the store in Boise City before Tarrant\'s burglars do',music:'chase',checkpoint:true,
   spawn:[ped('burglar','gangster','Mr. Smalls',at('boise_store',19,18),'idle',{faction:'criminal',essential:true}),ped('burglar_b','gangster','Burglar',at('boise_store',23,21),'idle',{faction:'criminal'})]},
  {type:'chase',key:'swag_truck',distance:15,path:['kansas_racetrack'],objective:'The burglars are driving off with the Yoders\' silver. Stop their truck',spawn:[car('swag_truck','truck_flatbed',at('boise_store',26,24),1.57,{driver:'burglar',color:0x4b5a48})],failIf:[{dead:'burglar'}],
   say:L(`hattie_yoder: Stop them! They've taken my mother's silver teapot!
   bonnie: Mrs. Yoder is all right! Go after that truck!
     > any`)},
  {type:'hold_up',key:'burglar',objective:'Ask the burglar where Colonel Tarrant is',say:L(`burglar: Colonel Tarrant sent us! He's at the radio station. He's on the air from six to seven, and he keeps all the dollars in a trunk under his chair.`)},
  {type:'goto',at:'radio_mast',radius:28,objective:'Drive to the Border Radio Station while the Manhunt Hour is on the air',checkpoint:true,
   spawn:[ped('tarrant','banker','Colonel Beau Tarrant',at('radio_mast',2,1),'sit',{faction:'criminal',essential:true}),foe('mast_a','Station guard',at('radio_mast',19,17),'revolver'),foe('mast_b','Station guard',at('radio_mast',-20,14),'shotgun',{behavior:'wander'})],
   say:L(`Colonel Tarrant: (On the radio.) Possemen, stay out there tonight! Bonnie and Clyde are hiding in a grain elevator, and one of you will catch them!
     > any: (On the radio.) Possemen, stay out there tonight! The outlaws are hiding in a grain elevator, and one of you will catch them!
   clyde: He wants to keep those men away from home until his burglars are finished.
     > nelson: Hiding? I don't hide in grain elevators! He wants to keep those men away from home until his burglars are finished.
     > kelly: He didn't say my name! He wants to keep those men away from home until his burglars are finished.
     > any`)},
  {type:'dialogue',with:'mast_a',checkpoint:true,objective:'Show the guard at the front door Clem\'s badge',lines:L(`mast_a: The studio is closed to visitors.
   clyde: I'm a member of the posse, number two hundred and eleven. Here's my badge.
     > any
   mast_a: All right, members can watch the show. Go in, and be quiet, because he's on the air.`)},
  {type:'interact',at:at('radio_mast',-3,-3),prompt:'Open the studio door, softly',hold:0,objective:'Go into the studio'},
  {type:'choice',prompt:'Colonel Tarrant is speaking on the radio, and four hundred possemen are listening. What will you do?',options:[
   {id:'air',text:'Bonnie takes the microphone and reads out the list of houses he plans to rob',goto:'air',effects:{flags:{bounty_colonel_exposed:true},sympathy:7,opinions:{hattie_yoder:15,clem_yoder:15}}},
   {id:'trunk',text:'Let him go on, but take his trunk of money',goto:'trunk',effects:{flags:{bounty_colonel_squeezed:true},money:380,sympathy:-6}}]},
  label('air'),
  {type:'switch',to:'bonnie',objective:'Bonnie speaks on the radio'},
  talk(L(`bonnie: Good evening. This is Bonnie Parker. I'm not in a grain elevator, I'm in the Colonel's studio. While you're out looking for me, his men are robbing your houses.
     > kelly: Good evening! This is Machine Gun Kelly, live on the radio! I'm not in a grain elevator, I'm in the Colonel's studio. While you're out looking for outlaws, his men are robbing your houses.
     > ma_barker: Good evening, boys. This is Kate Barker. I'm not in a grain elevator, I'm in the Colonel's studio. While you're out in the cold looking for outlaws, his men are robbing your houses.
     > any: Good evening. This is {me}. I'm not in a grain elevator, I'm in the Colonel's studio. While you're out looking for outlaws, his men are robbing your houses.
     > as: air
   bonnie: I have his list here. Abbott, in Dalhart: two shotguns and a clock. Adair, in Guymon: jewelry. Go home, all of you, and lock your doors.
     > any
     > as: air
   tarrant: Friends, don't believe this! It's only a play!
   bonnie: It isn't a play. The dollars you sent him are in a trunk under his chair.
     > st_clair: It isn't a play. I ran a lottery for ten years, and I paid my winners. The dollars you sent him are in a trunk under his chair.
     > any
     > as: air`),{with:'tarrant'}),
  {type:'photograph',at:at('radio_mast',30,60),checkpoint:true,music:'tension',objective:'Tarrant\'s guards are breaking down the studio door. Photograph what is coming up the road',spawn:[ped('arrivals','farmer','Posse member, with a whistle',at('radio_mast',30,56),'idle',{count:6,spread:12}),car('posse_truck','truck_flatbed',at('radio_mast',24,62),0),who('clem_yoder','farmer','Clem Yoder',at('radio_mast',22,34),{weapon:'shotgun'}),foe('mast_c','Station guard',at('radio_mast',6,8),'shotgun'),foe('mast_d','Station guard',at('radio_mast',-5,8),'revolver')],
   say:L(`bonnie: There are lights on the road, dozens of them. Are those more of Tarrant's men?
     > any
   clyde: No, those are farmers' trucks. The possemen heard you, and they're coming here.
     > any: No, those are farmers' trucks. The possemen heard it on the radio, and they're coming here.`)},
  {type:'escort',key:'clem_yoder',at:at('radio_mast',2,6),failIf:[{dead:'clem_yoder'},{kills:1}],objective:'Clem wants to arrest Colonel Tarrant himself. Walk beside him to the door, and do not kill anybody',
   say:L(`mast_c: Stop there, old man, or I'll shoot.
   clem_yoder: There are two hundred people behind me, and he robbed every one of them. You can't shoot us all.
   mast_c: I don't get paid enough for this. Go on in. He's all yours.`)},
  {type:'goto',at:'boise_store',radius:12,objective:'Bring Hattie her teapot',heat:1},
  jump('photo'),
  label('trunk'),
  talk(L(`tarrant: Let's be partners! I'll give you thirty per cent of everything!
   clyde: No. We're taking the whole trunk. And you'll never rob anybody in Boise City again.
     > st_clair: I don't need a partner like you. I'm taking the whole trunk. And you'll never rob anybody in Boise City again.
     > any
   tarrant: And the other towns?
   clyde: I don't care about the other towns. Go on with your show.
     > any`),{with:'tarrant'}),
  {type:'goto',at:'boise_store',radius:12,objective:'Bring Hattie her teapot',heat:1},
  label('photo'),
  {type:'photograph',at:at('boise_store',15,15),objective:'Clem wants a photograph of himself arresting you. Take the picture',spawn:[who('clem_yoder','farmer','Clem Yoder',at('boise_store',15,14)),who('hattie_yoder','woman_town','Hattie Yoder',at('boise_store',17,15))],
   say:L(`clem_yoder: Would you put your hands up for the photograph, Mr. Barrow? I want it to look like a real arrest.
     > any: Would you put your hands up for the photograph, {name}? I want it to look like a real arrest.
   clyde: All right, but don't show it to the police.
     > dillinger: All right, but get my hat in the picture. My father collects them.
     > nelson: All right, but if any of my friends ever see this, I'm coming back for it.
     > kelly: All right. Take it from the left, that's my good side.
     > ma_barker: All right. Hold the camera straight, Hattie.
     > any
   hattie_yoder: Stand up straight, Clem, and look at the camera.`),onDone:{flags:{bounty_clem_photo:true},places:{boise_store:{priceFactor:.75}},opinions:{clem_yoder:25,hattie_yoder:15}}},
  ...recall('twice','bounty_clem_arrest',L(`hattie_yoder: He told me you let him arrest you at the grain elevator, too. That was kind.`),null),
  talk(L(`clem_yoder: I won't show it to the sheriff. I'll hang it up in the store.
   hattie_yoder: Thank you for bringing him home. Now all of you come in and eat.`),{with:'hattie_yoder'})],
 rewards:{money:60,sympathy:4,fame:6,items:{pie:2,coffee:2}},
 medals:[{id:'six',text:'Finish in under 15 minutes',test:'time<900'},{id:'badge',text:'Finish unhurt',test:'noDamage'},{id:'teapot',text:'Keep the car above 70%',test:'vehicleHealth>70'}],
 news:{headline:'FOUR HUNDRED DEPUTISED BY RADIO; NONE BY LAW',body:'The sheriff of Cimarron County says that a tin badge from the Manhunt Hour radio show gives nobody the right to arrest anybody. Several members were robbed at home while they were guarding a grain elevator.'},
 epilogue:'The photograph hangs by the till at the Cimarron Mercantile. It shows Clem arresting Clyde Barrow. Both of them are smiling.'};

const nobodyDown={
 id:'sm_bounty_nobody_down_there',title:'Nobody Down There',kind:'side',theme:'bounty',date:'Joplin, March 1933',
 giver:{name:'Big Stan Kowalski',preset:'worker',location:'joplin_saloon',resident:'stan_kowalski'},
 requires:{missions:[],flags:{},heatMax:2,afterDay:365},
 blurb:'The Harbin brothers have kidnapped the miners\' union bookkeeper, and they want two thousand dollars for him. The police will not look for him.',
 setup:{hour:19,weather:'rain',weapons:{dynamite:3}},
 stages:[
  talk(L(`stan_kowalski: Our union bookkeeper, Joe Wendt, is kidnapped. Six years he keeps our books. Please help us get him back.
   clyde: Who took him?
     > nelson: Who took him? Give me the names.
     > any
   stan_kowalski: The Harbin brothers, Cobb and Jonah. They want two thousand dollars. That is our whole strike fund. We need it to buy milk for the children.
   bonnie: What are the police doing?
     > st_clair: I pay taxes for policemen, too. What are yours doing about it?
     > any
   stan_kowalski: Nothing. People saw the brothers at the old lead mine. Chief Maddox shouted into the mine, nobody answered, and he went home.`),
   {with:'stan_kowalski',spawn:[who('stan_kowalski','worker','Big Stan Kowalski','joplin_saloon'),who('ruby_lamar','woman_town','Ruby Lamar',at('joplin_saloon',2,-2))]}),
  ...recall('paid','rob_miners_paid',L(`stan_kowalski: You gave money to the miners before. So I trust you.`),null),
  talk(L(`ruby_lamar: I can tell you something about Jonah Harbin. He came in here tonight and bought three suppers to take away. So Joe Wendt is alive.
   bonnie: Did he say where he was taking them?
     > any
   ruby_lamar: No, but there was lead dust on his boots. And he told me to cut the crusts off one sandwich. That's how Joe likes it. He's very polite to a man he kidnapped.`),{with:'ruby_lamar',objective:'Talk to Ruby in the back room'}),
  {type:'goto',at:'commerce_mine',radius:25,objective:'Drive out to the Lead and Zinc Mine',checkpoint:true,spawn:[foe('watch_a','Harbin lookout',at('commerce_mine',24,20),'rifle'),foe('watch_b','Harbin lookout',at('commerce_mine',-22,18),'shotgun',{behavior:'wander'}),car('harker_truck','truck_flatbed',at('commerce_mine',30,27),0,{color:0x5a3a2a})]},
  {type:'choice',prompt:'You are carrying a box of dynamite, and one of the Harbins\' guards is coming to stop you. What do you tell him?',timeLimit:20,checkpoint:true,options:[
   {id:'powder',text:'"We work for the mine company. We have to blow up the old air tunnel."',goto:'powder'},
   {id:'maddox',text:'"The police are at the front of the mine. You should go and look."',goto:'maddox'},
   {id:'plain',text:'Say nothing. Put the box down and walk away from it',goto:'powder'}]},
  label('powder'),
  talk(L(`watch_a: Is that dynamite? How far away do I have to stand?
   clyde: Go down to the road, and wait there until you hear the explosion.
     > nelson: If you like your legs, go down to the road, and wait there until you hear the explosion.
     > any`)),
  jump('adit'),
  label('maddox'),
  talk(L(`watch_b: The police? They were here this morning, and they only shouted. Are they coming in this time?
   bonnie: Yes. There are ten of them.
     > any
   watch_b: I have to warn Cobb!`)),
  label('adit'),
  {type:'goto',at:at('commerce_mine',-16,-20),radius:6,onFoot:true,objective:'Carry the dynamite to the old air tunnel behind the hill',say:L(`clyde: The brothers are watching the front entrance. This tunnel comes out behind them.
     > dillinger: The brothers are watching the front entrance. I always look for the back door, in banks too. This tunnel comes out behind them.
     > any`)},
  {type:'plant',item:'dynamite',at:at('commerce_mine',-20,-25),fuse:10,objective:'The air tunnel is walled up. Blow it open',say:L(`clyde: I'm only using one stick. With two, the whole tunnel could come down.
     > nelson: I'd use four. All right, one. With more, the whole tunnel could come down.
     > any`)},
  {type:'survive',seconds:35,objective:'The roof is breaking. Keep away from the falling rock',weather:'storm',say:L(`bonnie: The roof is coming down!
     > kelly: Is the roof supposed to do that? It's coming down!
     > any
   clyde: Stay close to the wall!
     > floyd: I've worked underground before! Stay close to the wall, and walk softly!
     > any
     > if party 2`)},
  {type:'goto',at:at('commerce_mine',-27,-36,'mine'),radius:7,onFoot:true,objective:'Follow the tunnel toward the lantern light',checkpoint:true,
   spawn:[ped('wendt','man_town','Joe Wendt',at('commerce_mine',-30,-42),'sit',{essential:true}),foe('cobb','Cobb Harbin',at('commerce_mine',-24,-45),'sawed_off',{health:170,behavior:'idle'}),foe('jonah','Jonah Harbin',at('commerce_mine',-34,-39),'revolver',{behavior:'idle',essential:true})]},
  {type:'cutscene',title:'The hostage',shots:[near('wendt',[2.3,1.3,2.5],7,L(`wendt: Don't ask the union for two thousand dollars. There are only nineteen hundred and fifty in the fund. I know, because I keep the books.
   cobb: All right, Joe. We'll ask for nineteen hundred and fifty.`),{fov:36}),
    near('wendt',[-1.5,1.5,1.8],5,L(`bonnie: He isn't tied up. And he's telling them how much money to ask for.
     > ma_barker: That man isn't tied up, and they've given him a napkin. And he's telling them how much money to ask for.
     > any
   clyde: He's helping them. He must have planned this with them.
     > any
     > if party 2`),{fov:30})]},
  {type:'choice',prompt:'How will you get Joe Wendt away from the brothers?',options:[
   {id:'sack',text:'Fill a sack with metal washers, and tell them it is the ransom',goto:'sack'},
   {id:'lamp',text:'Shoot out the lamp and go in',goto:'lamp'}]},
  label('sack'),
  {type:'collect',keys:['washers'],objective:'Fill a sack with washers from the bin beside the old hoist. Be quiet, they are close',music:'tension',checkpoint:true,spawn:[{...item('washers',at('commerce_mine',-24,-33,'mine'),'Sack of metal washers'),item:'bank_sack',quest:true}]},
  say('cobb',`clyde: We've brought the ransom from the union. Nineteen hundred and fifty dollars, all in coins.
     > kelly: We've brought the ransom from the union. Nineteen hundred and fifty dollars, all in coins. Please don't count it in here.
     > any
   cobb: That was quick. Joe, count it for us.
   wendt: (He looks into the sack and sees the washers.) Yes. Nineteen hundred and fifty dollars. It's all here.
   cobb: Good. Come on, Jonah, let's go. You can have Joe.`),
  say('wendt',`bonnie: You saw that it was washers, Mr. Wendt. Why did you lie to them?
     > dillinger: You saw that it was washers, Mr. Wendt, and your face never changed. I've played cards with worse liars. Why did you do it?
     > any
   wendt: Because they would have shot you. How long will it take them to look in the sack?
   clyde: A few minutes. Let's get out of here.
     > any`,{remove:['cobb','jonah'],onDone:{flags:{bounty_harbins_fooled:true},sympathy:2}}),
  jump('tunnel'),
  label('lamp'),
  {type:'eliminate',keys:['cobb'],objective:'Fight Cobb Harbin',music:'shootout',checkpoint:true,failIf:[{dead:'wendt'}],say:L(`cobb: Jonah, put out the lamp and shoot!
   jonah: Cobb, stop! Let's give up!`)},
  {type:'hold_up',key:'jonah',objective:'Capture Jonah Harbin alive',say:L(`jonah: Don't shoot! Is Cobb dead? Is my brother dead?`)},
  {type:'choice',prompt:'Cobb is dead. What will you do with Jonah?',options:[
   {id:'spare',text:'Let him go, and take his brother\'s body home',effects:{flags:{bounty_jonah_spared:true},sympathy:3}},
   {id:'rob',text:'Take his money and leave him here',effects:{flags:{bounty_jonah_robbed:true},money:85,sympathy:-1}}]},
  label('tunnel'),
  {type:'rescue',key:'wendt',at:'commerce_mine',failMessage:'The tunnel has fallen in.',objective:'Bring Wendt out before the tunnel falls in',timeLimit:200,checkpoint:true,failIf:[{dead:'wendt'}],say:L(`wendt: This way! It's about ninety feet to the entrance!`)},
  jump('washers','bounty_harbins_fooled'),jump('road'),
  label('washers'),
  {type:'wait',seconds:4,objective:'Listen to the Harbins',say:L(`Cobb Harbin: (Outside.) These are washers! They cheated us! Get after them!
   wendt: They've opened the sack.`)},
  label('road'),
  {type:'escort',key:'wendt',at:'joplin_station',objective:'Drive Wendt to Joplin, and get away from the Harbins\' men',music:'chase',checkpoint:true,failIf:[{dead:'wendt'}],
   spawn:[foe('crew_a','Harbin man',at('commerce_mine',52,34),'revolver',{behavior:'hostile'}),car('crew_car','ford_model_a',at('commerce_mine',54,36),0,{driver:'crew_a'}),foe('crew_b','Harbin man',at('commerce_mine',46,24),'shotgun',{behavior:'hostile'}),foe('crew_c','Harbin man',at('commerce_mine',-60,40),'rifle',{behavior:'hostile'}),car('crew_truck','truck_flatbed',at('commerce_mine',-62,42),0,{driver:'crew_c',color:0x5a3a2a})],
   say:L(`clyde: Get down, Mr. Wendt! Now tell us the truth. Did you plan this with the Harbins?
     > any
   wendt: Yes. I've kept the books for six years, and the union has never paid me. They owe me nineteen hundred and fifty dollars. I asked every January, and nobody listened.
   bonnie: But that money is for the children's milk!
     > floyd: Mister, that money is for the children's milk! I grew up hungry, and I know what that means!
     > ma_barker: Look at me, Mr. Wendt. That money is for the children's milk!
     > st_clair: I've been owed money too, Mr. Wendt, and I never took it from children. That's their milk money!
     > any
   wendt: I know. I was angry, and I did a terrible thing. What are you going to tell Stan?`)},
  {type:'choice',prompt:'The night train to Kansas City is about to leave. Stan Kowalski is waiting for his friend. What will you do with Joe Wendt?',options:[
   {id:'truth',text:'Bring Wendt to Stan, and make him tell the truth',goto:'truth',effects:{flags:{bounty_wendt_exposed:true},opinions:{stan_kowalski:15}}},
   {id:'lie',text:'Put Wendt on the train, and tell Stan that he is dead',goto:'lie',effects:{flags:{bounty_wendt_gone:true},opinions:{stan_kowalski:10}}}]},
  label('truth'),
  {type:'escort',key:'wendt',at:'joplin_saloon',objective:'Take Joe Wendt to Stan at the House of Lords saloon'},
  talk(L(`wendt: Stan, I have to tell you something. The Harbins didn't kidnap me. I asked them to do it, to get the money you owe me.
   stan_kowalski: What money do we owe you?
   wendt: Nineteen hundred and fifty dollars. I worked six years, and the union never paid me.
   stan_kowalski: Six years, and we did not see it. That is our shame. But Joe, why did you not shout at us? That is what a union is for!
   ruby_lamar: I'll pass a hat round. Everybody here can put something in it for Joe.`),{with:'stan_kowalski',onDone:{sympathy:4,places:{joplin_saloon:{priceFactor:.7}}}}),
  ending('truth','Joe Wendt kept his job. The union now pays him six dollars and a quarter a week, and it is paying what it owed him a little at a time.'),
  jump('done'),
  label('lie'),
  {type:'wait',seconds:8,objective:'See him onto the train',music:'sorrow',say:L(`wendt: What will you tell Stan?
   clyde: That you wouldn't tell the Harbins how much was in the fund, and they killed you for it.
     > any
   wendt: Thank you. That's better than I deserve.`)},
  {type:'goto',at:'joplin_saloon',radius:10,objective:'Tell Stan that Joe Wendt is dead'},
  talk(L(`clyde: I'm sorry, Stan. Joe wouldn't tell them how much money you have, and they killed him.
     > blanche: I'm sorry, Mr. Kowalski. (She looks down.) Joe wouldn't tell them how much money you have, and they killed him.
     > any
   stan_kowalski: I knew he would never tell them. Joe was an honest man.
   ruby_lamar: (Quietly.) That isn't true, is it? Don't worry, I won't tell Stan.`),{with:'stan_kowalski',onDone:{sympathy:1}}),
  ending('lie','The union named its reading room after Joe Wendt. At Christmas an unsigned money order for a year\'s dues came from Kansas City. Stan does not know who sent it.'),
  label('done')],
 rewards:{money:110,sympathy:4,fame:4,items:{whiskey:1},unlock:{weapons:['dynamite']}},
 medals:[{id:'shift',text:'Finish in under 14 minutes',test:'time<840'},{id:'hardhat',text:'Finish unhurt',test:'noDamage'},{id:'steady',text:'Accuracy over 60%',test:'accuracy>60'}],
 news:{headline:'EXPLOSION AT "EMPTY" MINE; CHIEF MADDOX SURPRISED',body:'A disused air tunnel at the Lead and Zinc Mine blew out last night. Chief Orrin Maddox had said that nobody was in the mine. He had shouted into it that morning, and nobody had answered.'},
 epilogue:'The miners kept their strike fund, and their children had milk.'};

const blueCypress={
 id:'sm_bounty_blue_cypress',title:'Blue Cypress',kind:'side',theme:'bounty',date:'Deep Ellum, October 1932',
 giver:{name:'Lila Fontaine',preset:'woman_town',location:'dallas_jazz',resident:'lila_fontaine'},
 requires:{missions:[],flags:{},heatMax:1,afterDay:205},
 blurb:'Lila Fontaine\'s husband was murdered on the night he wrote a song. Nobody else ever heard it, but now a stranger is asking her to sing it.',
 setup:{hour:21},
 stages:[
  talk(L(`lila_fontaine: My husband, Charles, wrote a song called Blue Cypress. He hummed it to me one evening, and then he went out to buy cigarettes. The next morning they found him dead in the river.
   bonnie: When was that?
     > blanche: Oh, you poor woman. When was that?
     > any
   lila_fontaine: Three years ago. He never wrote the song down, and I've never sung it for anybody. But for five weeks now somebody has left five dollars on my piano every Friday, with a note that says "Blue Cypress".
   clyde: Then he must have heard it from your husband that night. He could be the murderer.
     > any
   lila_fontaine: That's what I think. Tonight I'm going to sing it. Play it for me, so I can watch who listens.`),{with:'lila_fontaine',spawn:[who('lila_fontaine','woman_town','Lila Fontaine','dallas_jazz')]}),
  {type:'switch',to:'clyde',objective:'Play the saxophone while Lila watches the audience'},
  {type:'minigame',game:'sax',opts:{song:'blue_cypress',tempo:72},objective:'Play Blue Cypress so that Lila can watch the room',music:'romance',checkpoint:true,say:L(`lila_fontaine: Play it slowly. That's how he hummed it.`)},
  {type:'cutscene',title:'The man at table nine',spawn:[ped('linus','drifter','Linus Ott',at('dallas_jazz',4,5),'sit',{essential:true})],
   shots:[near('lila_fontaine',[1.8,1.6,2.4],5,L(`lila_fontaine: (Quietly.) The old man at table nine knows the song. He's humming along.`),{fov:32,move:[-.5,0,0]}),near('linus',[-1.8,1.4,2.2],4,L(`linus: That's it. That's the song he hummed.
   bonnie: He's leaving through the alley. Let's go after him.
     > nelson: He's leaving through the alley. I say he did it. Let's go after him.
     > any`),{fov:32})]},
  {type:'follow',key:'linus',path:['dallas_pawn','dallas_garage'],min:8,max:70,objective:'Follow the old man through Deep Ellum on foot',checkpoint:true,failIf:[{dead:'linus'}],say:L(`bonnie: He's coughing, and he has to stop at every street lamp. He's very sick.
     > blanche: He's coughing, and he has to stop at every street lamp. I've nursed people with bad lungs, and he's very sick.
     > floyd: He's coughing, and he has to stop at every street lamp. My grandpa walked like that in his last winter.
     > any`)},
  {type:'hold_up',key:'linus',objective:'Stop the old man at gunpoint',say:L(`linus: You don't need the gun. I left those notes because I wanted somebody to come and ask me.`)},
  talk(L(`clyde: Did you kill Lila's husband?
     > nelson: Talk, old man. Did you kill Lila's husband?
     > any
   linus: No. I drove the car. A gangster named Nails Rafferty killed him. Mr. Fontaine had seen him pay a police captain in the alley, so Rafferty wanted him dead.
   bonnie: How do you know the song?
     > any
   linus: He hummed it in the car, all the way to the river. I've heard it in my head for three years.
   clyde: Why didn't you tell Lila?
     > blanche: That poor woman waited three years. Why didn't you tell her?
     > any
   linus: I was ashamed. But I have bad lungs, and the doctor gives me a month. She should know who did it before I die. Rafferty gave me her husband's cigarette case to keep quiet, and I pawned it at Sol Adler's.`),{with:'linus'}),
  {type:'interact',at:'dallas_pawn',prompt:'Ask Sol Adler for the cigarette case',hold:0,objective:'Get the cigarette case from Sol Adler\'s pawnshop',spawn:[who('sol_adler','man_town','Sol Adler','dallas_pawn')],
   say:L(`sol_adler: This one? Silver, and inside it says "C.F., from L." Three years I've had it in my window. It belonged to Lila Fontaine's husband? I didn't know!
   sol_adler: Take it to her. I don't want any money for it.`)},
  {type:'goto',at:'dallas_jazz',radius:9,objective:'Bring Lila the cigarette case, and tell her who killed her husband',checkpoint:true},
  talk(L(`bonnie: This was your husband's. A man called Nails Rafferty killed him, because he saw Rafferty pay a police captain.
     > any
   lila_fontaine: Rafferty? He sends me white flowers every time I open a new show. I put them on my piano.
   clyde: Do you know where he is tonight?
     > nelson: Where's this Rafferty tonight? I only want to know.
     > any
   lila_fontaine: He's at the Red River Docks, loading liquor. I'm coming with you.`),{with:'lila_fontaine'}),
  {type:'deliver',ped:'lila_fontaine',at:'shreveport_docks',objective:'Drive Lila to the Red River Docks',checkpoint:true,failIf:[{dead:'lila_fontaine'}],weather:'fog',
   spawn:[foe('rafferty','Nails Rafferty',at('shreveport_docks',-10,8),'colt45',{health:150}),foe('dock_a','Rafferty\'s loader',at('shreveport_docks',-20,14),'shotgun'),foe('dock_b','Rafferty\'s loader',at('shreveport_docks',-14,-15),'revolver'),foe('dock_c','Rafferty\'s loader',at('shreveport_docks',-26,-4),'thompson'),
    car('rum_truck','truck_moonshine',at('shreveport_docks',-24,6),0),car('raff_buick','buick_roadster',at('shreveport_docks',-32,16),0,{color:0x6b1420})],
   say:L(`lila_fontaine: When Charles hummed me the song, it had no ending. He must have finished it in that car. The old man was humming a part I'd never heard.`)},
  {type:'choice',prompt:'Rafferty is on the dock with three armed men. How will you get to him?',options:[
   {id:'sing',text:'Lila sings from the levee, to draw his men away. You sneak in behind them',goto:'sing'},
   {id:'burn',text:'Burn his liquor truck, and fight his men',goto:'burn'}]},
  label('sing'),
  {type:'wait',seconds:9,objective:'Wait until Lila\'s singing draws the men away',music:'romance',checkpoint:true,spawn:[foe('dock_a','Rafferty\'s loader',at('shreveport_docks',-44,34),'shotgun'),foe('dock_b','Rafferty\'s loader',at('shreveport_docks',-48,28),'revolver'),foe('dock_c','Rafferty\'s loader',at('shreveport_docks',-26,-4),'thompson',{behavior:'wander'}),who('lila_fontaine','woman_town','Lila Fontaine',at('shreveport_docks',-70,58))],
   say:L(`lila_fontaine: (Singing in the fog.) "Blue cypress, standing where the water's been..."
   dock_a: Do you hear that? There's a woman singing out there.
   dock_b: Out on the levee, at night? Let's go and look.`)},
  {type:'sneak',at:at('shreveport_docks',-12,5),radius:5,detectors:['dock_c','rafferty'],objective:'Two of the men have gone to look. Sneak up to Rafferty behind the barrels',failIf:[{detected:true}],failGoto:'clear',onDone:{flags:{bounty_cypress_fog:true}}},
  {type:'wait',seconds:5,objective:'Rafferty hears the song',say:L(`rafferty: I know that song! The man who wrote it is dead! Who's singing it?`)},
  jump('run'),
  label('burn'),
  {type:'destroy',keys:['rum_truck'],objective:'Burn Rafferty\'s liquor truck',heat:1,music:'shootout'},
  label('clear'),
  {type:'eliminate',keys:['dock_a','dock_b','dock_c'],objective:'Fight Rafferty\'s men on the dock',checkpoint:true,failIf:[{dead:'lila_fontaine'},{dead:'rafferty'}]},
  label('run'),
  {type:'chase',key:'rafferty',distance:9,path:[at('shreveport_docks',-32,16),'kilgore_field'],objective:'Catch Rafferty alive',failIf:[{dead:'rafferty'}],music:'chase',say:L(`clyde: Rafferty is running for the oil field!
     > nelson: Rafferty is running for the oil field! I can drive faster than he can!
     > any
   lila_fontaine: Don't shoot him! I want to talk to him first!`)},
  {type:'choice',prompt:'You have caught Rafferty, and Lila is pointing your pistol at him. What do you do?',options:[
   {id:'song',text:'Say nothing. Let Lila decide',goto:'song',effects:{flags:{bounty_cypress_song:true},sympathy:6}},
   {id:'law',text:'"Lila, let\'s take him to Sergeant Dunning."',goto:'law',effects:{flags:{bounty_cypress_law:true},sympathy:5,opinions:{walt_dunning:15,roy_teller:-25}}},
   {id:'blood',text:'Take the pistol and shoot Rafferty yourself',goto:'blood',effects:{flags:{bounty_cypress_blood:true},sympathy:-3}}]},
  label('song'),
  {type:'wait',seconds:8,objective:'Let Lila speak to Rafferty',music:'romance',say:L(`lila_fontaine: My husband hummed his song in your car, and then you killed him. I'm going to sing you all of it, and you're going to listen.
   rafferty: Please stop! I'm sorry! I'll confess, I'll tell the police everything!
   lila_fontaine: Then go and do it. Walk to the sheriff in Kilgore, now. If you don't, I'll come and find you again.`)},
  ending('song','Nails Rafferty walked to Kilgore and confessed to the murder. Lila sings Blue Cypress every Friday now.'),
  jump('done'),
  label('law'),
  {type:'deliver',ped:'rafferty',at:'dallas_boxing',failIf:[{dead:'rafferty'}],objective:'Take Rafferty to Sergeant Dunning at the boxing gym',spawn:[who('walt_dunning','deputy','Sgt. Walt Dunning','dallas_boxing')]},
  talk(L(`bonnie: This is Nails Rafferty, Sergeant. He murdered Lila Fontaine's husband three years ago, because he had seen Rafferty pay a police captain.
     > any
   walt_dunning: Which captain, Rafferty?
   rafferty: I'll tell you everything. Just keep that woman away from me.
   walt_dunning: Then I'm arresting you for murder. The rest of you had better go, before I arrest you too.`),{with:'walt_dunning'}),
  ending('law','Rafferty was sentenced to thirty years for the murder. In court he was afraid to name the police captain he had paid.'),
  jump('done'),
  label('blood'),
  {type:'eliminate',keys:['rafferty'],objective:'Shoot Nails Rafferty',music:'sorrow'},
  talk(L(`lila_fontaine: Why did you do that? I hadn't decided what I wanted.
   clyde: I didn't want you to have to live with killing him.
     > kelly: I've never killed anybody, and I didn't want you to have to live with it.
     > ma_barker: You're too young to live with killing a man, honey. I'm not.
     > any
   lila_fontaine: That was for me to choose. Take me home.`),{with:'lila_fontaine'}),
  ending('blood','Nobody was charged with killing Nails Rafferty. Lila Fontaine never sang Blue Cypress again.'),
  label('done')],
 rewards:{money:90,sympathy:3,fame:4,items:{gold_watch:1,cigarettes:3}},
 medals:[{id:'tempo',text:'Finish in under 15 minutes',test:'time<900'},{id:'tone',text:'Accuracy over 60%',test:'accuracy>60'},{id:'ride',text:'Keep the car above 70%',test:'vehicleHealth>70'}],
 news:{headline:'LIQUOR CARGO LOST AT RED RIVER DOCKS',body:'A load of illegal liquor was lost at the Red River Docks last night. Its owner, a man named Rafferty, had left in a hurry. Fishermen heard shouting and a car driving away.'},
 epilogue:'Linus Ott died in November. Lila paid for his funeral, because he had told her the truth.'};

const bayouKeeps={
 id:'sm_bounty_bayou_keeps',title:'What the Bayou Keeps',kind:'side',theme:'bounty',date:'Gibsland, September 1932',
 giver:{name:'Remy Thibodeaux',preset:'moonshiner',location:'bayou_camp',resident:'remy_thibodeaux'},
 requires:{missions:[],flags:{},heatMax:2,afterDay:185},
 blurb:'The Tolbert cousins have hired Remy and his dogs to hunt down a young soldier who ran away from the army. Remy does not want to find him, and he asks you for help.',
 setup:{hour:17,weather:'fog'},
 stages:[
  talk(L(`remy_thibodeaux: The Tolbert cousins, they pay me thirty dollars. They want me and my dogs to find a soldier, Nate Broussard. He is the nephew of Lucille at the store. But I don't want them to catch him. He is a good boy.
   clyde: Why are they looking for him?
     > nelson: So where's the problem? Why are they looking for him?
     > any
   remy_thibodeaux: They say he stole a machine gun from the army. It's a lie. The army sent him to Washington to drive the old soldiers out of their camp. He couldn't do it, so he ran away and came home sick.
   bonnie: Do you know where he is?
     > blanche: That poor sick man. Do you know where he is?
     > any
   remy_thibodeaux: Under the Mount Zion church. For three days I take the Tolberts the wrong way. But tonight my dogs will smell him. Help him, and I give you fifteen dollars, half of my money.`),{with:'remy_thibodeaux',spawn:[who('remy_thibodeaux','moonshiner','Remy Thibodeaux','bayou_camp')]}),
  {type:'goto',at:'gibsland_church',radius:12,objective:'Go to Mount Zion Church and find Nate Broussard',checkpoint:true,spawn:[who('sister_odessa','woman_town','Sister Odessa','gibsland_church')]},
  talk(L(`sister_odessa: We are closed. There is no service until Sunday.
   bonnie: Remy Thibodeaux sent us, ma'am. The Tolberts are coming here tonight with his dogs. We want to help the soldier.
     > nelson: Remy sent us, the man with the dogs. The Tolberts are coming here tonight with them. We want to help the soldier.
     > any: Remy Thibodeaux sent us. The Tolberts are coming here tonight with his dogs. We want to help the soldier.
   sister_odessa: Then come in, quickly. He is down in the cellar. He is a good boy, and he never stole anything.`),{with:'sister_odessa'}),
  {type:'interact',at:at('gibsland_church',2,-3,'cellar'),prompt:'Go down to the church cellar',hold:0,objective:'Find the soldier in the cellar',spawn:[ped('nate','worker','Nate Broussard',at('gibsland_church',3,-4),'cower',{essential:true})]},
  talk(L(`nate: I'm Nate Broussard. It's true that I ran away from the army. But I didn't steal any machine gun. All I took with me is this army blanket.
   clyde: We believe you. The Tolberts are coming with dogs, and the dogs know your smell.
     > kelly: I've got a machine gun, but I bought mine. We believe you. The Tolberts are coming with dogs, and the dogs know your smell.
     > any
   bonnie: Give us your coat, Nate. We'll drag it through the swamp, so the dogs follow us and not you.
     > ma_barker: Give me your coat, dear, you'll get it back. We'll drag it through the swamp, so the dogs follow us and not you.
     > any
   nate: Take it. Remy says the Tolberts keep a shed at Bayou Salvage, and they never let anybody look inside. Maybe the gun is there.`),{with:'nate'}),
  {type:'choice',prompt:'The dogs are a mile away. Where will you lead them with Nate\'s coat?',options:[
   {id:'yard',text:'To the Tolberts\' own shed at Bayou Salvage',goto:'yard'},
   {id:'loop',text:'In a circle through the woods. Then search the shed yourselves',goto:'loop'}]},
  label('yard'),
  {type:'race',checkpoints:[at('gibsland_church',-60,20),at('gibsland_church',-120,64),at('gibsland_church',-190,104),at('shreveport_fence',34,-16),at('shreveport_fence',13,13)],laps:1,rivals:[],timeLimit:150,onFoot:true,failGoto:'treed',objective:'Run to Bayou Salvage with the coat, and stay ahead of the dogs',checkpoint:true,music:'chase',
   say:L(`bonnie: The dogs are right behind us!
     > any
   clyde: Keep dragging the coat, or they'll lose the smell and go back to the church!
     > nelson: I hate dogs! Keep dragging the coat, or they'll lose the smell and go back to the church!
     > floyd: I've hunted with dogs like these. Keep dragging the coat, or they'll lose the smell and go back to the church!
     > any`)},
  {type:'interact',at:at('shreveport_fence',13,14),prompt:'Hang the coat in the shed',hold:0,objective:'Hang the coat in the Tolberts\' shed, and hide',spawn:[prop('army_crate','crate',at('shreveport_fence',13,15))],
   say:L(`clyde: Here's the stolen machine gun! It says "Property U.S. Army", and there's a price on it. The Tolberts stole it themselves.
     > st_clair: Here's the stolen machine gun! It says "Property U.S. Army", and there's a price on it. It's too cheap. The Tolberts stole it themselves.
     > any
   bonnie: Hang the coat on it. The dogs will bring the sheriff straight to the gun.
     > any`),onDone:{flags:{bounty_dogs_yard:true}}},
  {type:'wait',seconds:12,objective:'Stay hidden until the sheriff comes',music:'tension',spawn:[who('amos_kern','deputy','Sheriff Amos Kern',at('shreveport_fence',22,24),{faction:'police'}),who('remy_thibodeaux','moonshiner','Remy Thibodeaux',at('shreveport_fence',18,22)),foe('earl','Earl Tolbert',at('shreveport_fence',10,20),'sawed_off',{behavior:'idle',health:150,essential:true})],
   say:L(`remy_thibodeaux: Sheriff, the dogs are in here! They found something!
   amos_kern: That's Broussard's coat. And that's the army's machine gun. Earl Tolbert, whose shed is this?
   earl: It isn't mine!
   amos_kern: Your name is on the price tag, Earl. You stole that gun, and you blamed an innocent man.
   earl: You'll have to catch me first!`)},
  {type:'chase',key:'earl',distance:12,path:[at('shreveport_fence',30,26),'shreveport_docks','kilgore_field'],objective:'Earl Tolbert is getting away in a truck with the machine gun. Catch him for the sheriff',music:'chase',checkpoint:true,failIf:[{dead:'earl'}],spawn:[foe('earl','Earl Tolbert',at('shreveport_fence',28,25),'sawed_off',{behavior:'drive',health:150,essential:true}),car('earl_truck','truck_flatbed',at('shreveport_fence',28,25),0,{driver:'earl'})]},
  {type:'hold_up',key:'earl',objective:'Hold Earl at gunpoint for the sheriff',say:L(`earl: Let me go! I'll give you half of what I get for the gun!
   clyde: No. You wanted an innocent man to go to prison for it. We're waiting for the sheriff.
     > any`)},
  {type:'goto',at:'gibsland_church',radius:12,objective:'Go back to Mount Zion Church, where the sheriff is waiting',checkpoint:true,spawn:[who('amos_kern','deputy','Sheriff Amos Kern',at('gibsland_church',12,22),{faction:'police'})]},
  say('amos_kern',`amos_kern: Sister Odessa, I had a warrant for Nate Broussard. I won't need it now, because we've found the gun and the man who stole it.
   sister_odessa: Nate is in my cellar, Amos. He has been hiding there for a week, sick and cold.
   amos_kern: Then ask him to come up. I want to talk to him.`,{onDone:{flags:{bounty_nate_cleared:true},sympathy:7,opinions:{amos_kern:12,sister_odessa:20,remy_thibodeaux:15}}}),
  jump('proof'),
  label('treed'),
  say(null,`bonnie: The dogs have caught us! They've torn the coat away!
     > ma_barker: Down! Sit! Good dog. They've caught us, and they've torn the coat away!
     > any
   clyde: Then the Tolberts will see that we only had the coat. They'll go back and search the church. We have to get there first!
     > any`,{checkpoint:true,onDone:{flags:{bounty_dogs_treed:true}}}),
  jump('bells'),
  label('loop'),
  {type:'race',checkpoints:[at('gibsland_church',-62,-34),at('gibsland_church',-20,-112),at('gibsland_church',72,-124),at('gibsland_church',140,-66),'gibsland_store'],laps:1,rivals:[],timeLimit:260,onFoot:true,failMessage:'The dogs have caught up with you.',objective:'Drag the coat in a circle through the woods, and stay ahead of the dogs',checkpoint:true,
   say:L(`bonnie: I can hear the dogs behind us!
     > kelly: I can hear the dogs behind us! They sound very big!
     > any
   clyde: Good, they're following the coat. Keep running!
     > any`)},
  {type:'photograph',at:'shreveport_fence',objective:'Photograph what is in the Tolberts\' shed at Bayou Salvage',checkpoint:true,
   spawn:[prop('army_crate','crate',at('shreveport_fence',13,15)),foe('yard_hand','Salvage hand',at('shreveport_fence',18,20),'bat',{behavior:'work'})],say:L(`clyde: Here's the stolen machine gun! It says "Property U.S. Army", and there's a price on it. The Tolberts stole it themselves.
     > st_clair: Here's the stolen machine gun! It says "Property U.S. Army", and there's a price on it. It's too cheap. The Tolberts stole it themselves.
     > any
   bonnie: Then they blamed Nate, so that nobody would look here. We need proof for the sheriff.
     > any`)},
  {type:'collect',keys:['bill_of_sale'],objective:'Take the bill of sale from the salvage yard',spawn:[item('bill_of_sale',at('shreveport_fence',14,18),'Bill of sale for one Browning machine gun, signed by Earl Tolbert')]},
  label('bells'),
  {type:'goto',at:'gibsland_church',radius:14,objective:'The bells are ringing at Mount Zion Church. Sister Odessa needs help. Go back',checkpoint:true,music:'tension'},
  {type:'interact',at:at('gibsland_church',2,3),prompt:'Ring the church bell',hold:9,timeLimit:45,objective:'The Tolberts have come to the church with guns. Keep ringing the bell until the neighbors come to help',music:'tension',heat:0,checkpoint:true,failIf:[{dead:'nate'},{dead:'sister_odessa'}],onFail:{flags:{bounty_bell_late:true}},
   spawn:[foe('tolbert_a','Purl Tolbert',at('gibsland_church',38,34),'shotgun',{behavior:'guard'}),foe('tolbert_b','Cousin Royce',at('gibsland_church',30,42),'revolver',{behavior:'guard'}),foe('earl','Earl Tolbert',at('gibsland_church',26,30),'sawed_off',{behavior:'guard',health:150}),ped('parish','woman_town','Neighbor with a lamp',at('gibsland_church',40,54),'idle',{count:8,spread:12})],
   say:L(`Earl Tolbert: Send the soldier out, or we'll come in and get him!
   sister_odessa: Earl Tolbert, this is a church! Go home!
   Earl Tolbert: I'm not leaving without him!`)},
  jump('bell_late','bounty_bell_late'),
  talk(L(`sister_odessa: Look behind you, Earl. All your neighbors are here, and your grandmother too.
   Earl Tolbert: What do they want?
   sister_odessa: They want to know why you came to a church with a shotgun. Will you tell them, or shall I?
   Earl Tolbert: Put the guns down, boys. We're going home.`)),
  jump('bell_end'),
  label('bell_late'),
  {type:'defend',at:'gibsland_church',seconds:40,objective:'The bell rope has broken, and the Tolberts are attacking. Hold the church door until the neighbors come',music:'shootout',failIf:[{dead:'nate'},{dead:'sister_odessa'}],
   waves:[{delay:3,spawn:[foe('tolbert_c','Cousin Lum',at('gibsland_church',-40,28),'rifle',{behavior:'hostile'}),foe('tolbert_d','Cousin Virge',at('gibsland_church',-34,36),'revolver',{behavior:'hostile'})]}]},
  label('bell_end'),
  {type:'cutscene',title:'Sheriff Kern',spawn:[who('amos_kern','deputy','Sheriff Amos Kern',at('gibsland_church',12,22),{faction:'police'}),car('kern_car','ford_police',at('gibsland_church',24,32),0,{locked:true})],
   shots:[near('amos_kern',[2.2,1.6,2.8],6,L(`amos_kern: I heard the bell. Sister Odessa, what's going on here? Nate Broussard, I can see you on the cellar steps. Come up here.`),{fov:36}),
    near('amos_kern',[-1.6,1.6,1.9],7,L(`amos_kern: I have a warrant for you, son. It says you stole a machine gun from the army. If anybody here can prove that it isn't true, tell me now.`),{fov:30})]},
  jump('river','bounty_dogs_treed'),
  {type:'choice',prompt:'How will you help Nate?',options:[
   {id:'proof',text:'Give the sheriff the photograph and the bill of sale',goto:'proof',effects:{flags:{bounty_nate_cleared:true},sympathy:7,opinions:{amos_kern:12,sister_odessa:20}}},
   {id:'river',text:'Do not trust the sheriff. Help Nate escape to Remy\'s boat',goto:'river',effects:{flags:{bounty_nate_river:true},sympathy:4,opinions:{amos_kern:-12,sister_odessa:10,remy_thibodeaux:20}}}]},
  label('proof'),
  talk(L(`amos_kern: That machine gun was in Earl Tolbert's own shed, with a price on it and his name on the papers. He stole it himself, and he blamed you, Nate.
   amos_kern: I was in the war too, son, and those veterans in Washington were my friends. I won't arrest you, and I won't tell the army that I saw you. But stay out of sight.
   sister_odessa: Thank God. Now all of you go home before it gets late, and take these two strangers with you.
     > any: Thank God. Now all of you go home before it gets late, and see that our friends get away safely.`),{with:'amos_kern',onDone:{places:{shreveport_fence:{open:false},gibsland_church:{guarded:false}}}}),
  {type:'goto',at:at('gibsland_church',62,40),radius:9,onFoot:true,music:'romance',objective:'The neighbors want to hide you from the sheriff\'s men. Walk away among them',spawn:[ped('parish','woman_town','Neighbor with a lamp',at('gibsland_church',16,14),'idle',{count:8,spread:6})],say:L(`parish_0: Walk between us, so nobody can see your face.
   parish_1: You helped Nate. We won't tell anybody that you were here.`)},
  ending('proof','Earl Tolbert went to prison for stealing the gun. Sheriff Kern told nobody about Nate Broussard, who is hiding in the bayou until the army stops looking for him.'),
  jump('done'),
  label('river'),
  {type:'escort',key:'nate',at:'bayou_camp',objective:'Get Nate out of the church and through the woods to Remy\'s boat',onDone:{flags:{bounty_nate_river:true}},checkpoint:true,heat:2,music:'chase',failIf:[{dead:'nate'}],say:L(`amos_kern: Stop! Nate, if you run, I can't help you!`)},
  talk(L(`remy_thibodeaux: Get in the boat, soldier, and lie down. I take you to my cabin on the other side. Nobody will find you there.
   nate: How long do I have to hide?
   remy_thibodeaux: Until they stop looking. I bring you food, and you help me with the traps.`),{with:'remy_thibodeaux'}),
  ending('river','The sheriff never found Nate Broussard. He lives in Remy\'s cabin across the bayou and helps him with the traps.'),
  label('done')],
 rewards:{money:15,sympathy:4,fame:3,items:{jerky:4,moonshine:2}},
 medals:[{id:'scent',text:'Finish in under 14 minutes',test:'time<840'},{id:'deacon',text:'Finish unhurt',test:'noDamage'},{id:'windows',text:'Accuracy over 60%',test:'accuracy>60'}],
 news:{headline:'BLOODHOUNDS FOLLOW COAT NINE MILES, FIND COAT',body:'A party hunting a deserter near Gibsland followed his coat for nine miles through the swamp, and did not find him. Mr. R. Thibodeaux, the owner of the dogs, said that he could not explain it.'},
 epilogue:'Remy paid you fifteen dollars, as he had promised.'};

const wrongMan={
 id:'sm_bounty_wrong_man_out',title:'The Wrong Man Out',kind:'side',theme:'bounty',date:'Stringtown, May 1933',
 giver:{name:'Granny Fitch',preset:'moonshiner',location:'ozark_still',resident:'granny_fitch'},
 requires:{missions:[],flags:{},heatMax:1,afterDay:425},
 blurb:'Granny Fitch\'s grandson Hob is in the Stringtown jail, and at dawn the jailer will hand him over to killers.',
 setup:{hour:23,weather:'cloudy'},
 stages:[
  talk(L(`granny_fitch: Sit down and listen. My grandson Hob is in the stone jail at Stringtown. They arrested him for driving a truck with a broken tail light.
   clyde: That's only ten days and a fine. Why are you worried?
     > any
     > buck: That's only ten days and a fine. I've been arrested for worse. Why are you worried?
   granny_fitch: Because he drove that truck for the Dace gang, and he saw them kill a man. They've paid the jailer to hand him over at dawn, and then they'll kill him too.
   bonnie: Then we have to get him out tonight. Does he have any tools in there?
     > any
     > dillinger: Then we have to get him out tonight. I was in prison for nine years, so I know what we need. Does he have any tools in there?
     > ma_barker: Then we have to get him out tonight. I'm a mother, I know how you feel. Does he have any tools in there?
   granny_fitch: I baked a file and a hacksaw into a blackberry pie, and sent it to him this afternoon. If the jailer didn't find them, Hob has them now. Bring my boy home.`),{with:'granny_fitch',spawn:[who('granny_fitch','woman_town','Granny Fitch','ozark_still')]}),
  ...recall('granny','ms_granny_friend',L(`granny_fitch: You were fair with me about my barrels, so I know I can trust you.`),null),
  {type:'goto',at:'stringtown_dance',radius:22,objective:'Drive to the dance platform at Stringtown, across from the jail',checkpoint:true,spawn:[ped('jailer','deputy','Jailer Orval Stubbs',at('stringtown_jail',-2,1),'sit',{weapon:'revolver',faction:'police',essential:true,resident:'orval_stubbs'}),ped('night_dep','deputy','Night deputy',at('stringtown_jail',18,15),'wander',{weapon:'shotgun',faction:'police'}),
    ped('crade','drifter','The prisoner',at('stringtown_jail',2,-3),'sit',{health:180})]},
  {type:'interact',at:at('stringtown_jail',-19,-14),prompt:'Cut the jail\'s telephone line',hold:0,objective:'Cut the telephone line behind the jail, so that nobody can call for help'},
  {type:'interact',key:'night_dep',prompt:'Take his ladder away',hold:3,checkpoint:true,failIf:[{kills:1}],objective:'The night deputy is climbing up to repair the line. Take his ladder away while he is up there',
   say:L(`night_dep: Hello down there! The telephone is dead. Hold the ladder for me, will you?
   clyde: Sure. Go on up.
     > any
     > ma_barker: Of course, dear. Go on up.
   night_dep: Hey! Bring that ladder back! I can't get down!`)},
  {type:'minigame',game:'lockpick',opts:{difficulty:3,time:70},objective:'Pick the lock of the cells',say:L(`jailer: (He is snoring.)
   bonnie: The jailer has eaten Hob's pie. The file is lying on his plate.
     > any
     > ma_barker: That jailer ate the boy's pie. The file is lying on his plate, and he's left me the crust.`)},
  {type:'rescue',key:'crade',at:at('stringtown_dance',10,14),objective:'Take the prisoner out to the dance platform, quietly',say:L(`clyde: Are you Hob Fitch?
     > any
   crade: Yes, I am. God bless you both for coming.
     > any: Yes, I am. God bless you for coming.`),failIf:[{dead:'crade'}]},
  {type:'enter',vehicle:'any',objective:'Get in the car',checkpoint:true,heat:1},
  {type:'lose',key:'night_car',distance:260,objective:'Lose the deputy\'s car',music:'chase',spawn:[ped('night_dep2','deputy','Second deputy',at('stringtown_jail',24,24),'drive',{weapon:'revolver',faction:'police'}),car('night_car','ford_police',at('stringtown_jail',26,20),0,{driver:'night_dep2'})],
   say:L(`bonnie: Your grandmother sent us, Hob. She's waiting for you at home.
     > any
     > ma_barker: Your grandmother sent us, Hob. She's worried sick about you.
   crade: Is she? Tell me about her. What is my grandmother's name?
   clyde: He doesn't know his own grandmother's name. This isn't Hob.
     > any
     > floyd: This ain't Hob. Hob's a farm boy, and this fella never did farm work with those hands.
     > blanche: He doesn't know his own grandmother's name. That isn't Hob, and I'm frightened of him.
     > nelson: You don't know your own grandmother's name? Who the hell are you?`)},
  {type:'goto',at:'state_line_store',radius:16,inVehicle:true,objective:'Stop at the State Line Filling Station, and find out who he is',checkpoint:true},
  {type:'cutscene',title:'The wrong man',shots:[near('crade',[2,1.6,2.5],8,L(`clyde: You're not Hob Fitch. Who are you?
     > any
     > nelson: You're not Hob Fitch. Tell me who you are, right now, or get out of my car.
   crade: My name is Eulis Crade. I kill people for money. I'm wanted for it in four states.
   bonnie: Then where's Hob?
     > any
     > blanche: God help us. Then where is that poor boy?`),{fov:34}),
    near('crade',[-1.5,1.6,1.7],8,L(`crade: On Tuesday the Dace gang paid the jailer to let Eulis Crade out, because they want me to do a killing. But Hob wanted to go home, so we exchanged names, and they took him instead. They think he is me. When they find out who he is, they will shoot him.`),{fov:29,move:[.3,0,-.3]})]},
  ...recall('remember','bounty_reuben_inside',L(`clyde: I once took a man back into a prison because he asked me to. I'd like to take this one back too, but we have to find Hob first.
     > any`),L(`clyde: I've broken out of jail myself, and I never wanted to put a man back before. But we have to find Hob first.
     > any: I'd like to take you straight back to that jail. But we have to find Hob first.
     > clyde: I've broken out of jail myself, and I never wanted to put a man back before. But we have to find Hob first.
     > dillinger: I've got friends in prison I'd like to break out, and I never wanted to put a man back in before. But we have to find Hob first.`)),
  {type:'choice',prompt:'Crade offers to show you where the Dace gang has taken Hob. Do you trust him?',options:[
   {id:'use',text:'Take him with you, so that he can show you the way',goto:'use',effects:{flags:{bounty_crade_tied:false}}},
   {id:'tie',text:'Tie him to the gas pump, and find Hob yourselves',goto:'tie'}]},
  label('use'),
  {type:'escort',key:'crade',at:'joplin_quarry',objective:'Drive Crade to the Reddings Mill quarry',checkpoint:true,failIf:[{dead:'crade'}],say:L(`crade: The Daces take people to the Reddings Mill quarry when they want to talk to them alone. "Vengeance is mine, saith the Lord." I help Him with it.
   bonnie: That isn't what it means. Why are you helping us?
     > any
     > blanche: That's Romans twelve, and it tells you not to take revenge. Why are you helping us?
     > ma_barker: I went to church every Sunday, mister, and that isn't what it means. Why are you helping us?
   crade: The boy did me a favor. And Orrie Dace owes me money.`)},
  jump('quarry'),
  label('tie'),
  {type:'interact',key:'crade',prompt:'Tie Crade to the fuel pump',hold:0,say:L(`crade: You're making a mistake. I'll remember it.`)},
  {type:'interact',at:at('state_line_store',4,3),prompt:'Ask about the Dace gang',hold:0,objective:'Ask the man in the store if he has seen the Dace gang',spawn:[ped('pump_man','worker','Counter man',at('state_line_store',4,1),'work')],
   say:L(`pump_man: The Daces? Yes, they were here an hour ago, three of them, with a young man in a cardigan. He told me he was a famous killer. They bought rope, and asked the way to the Reddings Mill quarry.
   clyde: That was Hob. He's still pretending to be Crade. We have to get to that quarry.
     > any
     > ma_barker: That was Hob. That silly boy is still pretending to be Crade. We have to get to that quarry.`),onDone:{flags:{bounty_crade_tied:true}}},
  {type:'goto',at:'joplin_quarry',radius:26,failMessage:'It is light, and Hob is dead.',objective:'Get to the Reddings Mill quarry before dawn',timeLimit:420,checkpoint:true},
  label('quarry'),
  {type:'cutscene',title:'Hob and the Dace gang',spawn:[ped('hob','farmer','Hob Fitch',at('joplin_quarry',-8,5),'surrender',{essential:true,resident:'hob_fitch'}),foe('dace_a','Orrie Dace',at('joplin_quarry',-3,9),'shotgun',{health:140}),foe('dace_b','Dace man',at('joplin_quarry',-15,8),'revolver'),foe('dace_c','Dace man',at('joplin_quarry',6,-4),'rifle'),foe('dace_d','Dace man',at('joplin_quarry',-12,-9),'revolver')],
   shots:[near('hob',[2.4,1.6,2.8],8,L(`hob: I'm Eulis Crade! I've killed twelve men, so you'd better let me go!
   dace_a: Eulis Crade has a scar on his neck, and he knows the Bible by heart. You have no scar. Say something from the Bible.
   hob: I can't remember anything right now.`),{fov:36,move:[-.6,0,0]})]},
  jump('fire','bounty_crade_tied'),
  {type:'choice',prompt:'Four armed men are holding Hob. Eulis Crade is in your car, and offers to deal with them. What will you do?',options:[
   {id:'fire',text:'Fight the Dace gang yourselves',goto:'fire'},
   {id:'give',text:'Let Crade out of the car',goto:'give'}]},
  label('give'),
  {type:'interact',key:'crade',prompt:'Open the car door',hold:0,objective:'Let Crade out of the car',checkpoint:true,music:'tension',say:L(`crade: The Daces wanted Eulis Crade. I'll go and introduce myself. Get the boy when the light goes out.
   bonnie: You haven't got a gun.
     > any
   crade: I'll take one of theirs.`)},
  {type:'rescue',key:'hob',at:at('joplin_quarry',30,34),timeLimit:110,failGoto:'fire',objective:'Crade has put out the lantern. Find Hob in the dark and get him away',music:null,weather:'fog',
   say:L(`Orrie Dace: Who put out that light? Boys, where are you?
   crade: "And the light shineth in darkness." Good evening, Orrie. I'm Eulis Crade.
   Orrie Dace: That's him! That's the real one! Shoot him!
   hob: Don't shoot me! I'm not Crade! I'm Hob Fitch!`)},
  say('hob',`hob: I heard him kill them, one after another. All four of them.
   clyde: Don't look back, Hob. Get to the car.
     > any
     > ma_barker: Don't look back, Hob. Look at me, and keep walking to the car.`,{remove:['dace_a','dace_b','dace_c','dace_d'],spawn:[ped('crade','drifter','The prisoner',at('joplin_quarry',26,30),'idle',{health:180})],onDone:{flags:{bounty_crade_did_it:true}}}),
  say('crade',`crade: That's done. Now I want your car. There isn't enough room in it for all of us.`),
  jump('gun'),
  label('fire'),
  {type:'eliminate',keys:['dace_a','dace_b','dace_c','dace_d'],objective:'Fight the Dace gang and free Hob',music:'shootout',checkpoint:true,failIf:[{dead:'hob'}],say:L(`hob: Help! Over here! They're going to kill me!`)},
  jump('tied_end','bounty_crade_tied'),
  talk(L(`hob: Thank you! Mr. Crade, you're here too? They let you out!
   crade: These people did. Now I want their car, and there isn't enough room in it for all of us.
     > any`),{with:'crade'}),
  label('gun'),
  {type:'choice',prompt:'Crade has picked up a shotgun, but he is not pointing it at you yet. What do you do?',options:[
   {id:'fight',text:'Shoot first',goto:'fight',effects:{sympathy:3}},
   {id:'let',text:'Tell him to walk, and let him go free',goto:'let',effects:{flags:{bounty_crade_loose:true},sympathy:-6}}]},
  label('fight'),
  {type:'eliminate',keys:['crade'],objective:'Stop Eulis Crade',music:'finale',failIf:[{dead:'hob'}],say:L(`crade: You should have given me the car!
   clyde: Get behind something, Hob!
     > any`)},
  jump('home'),
  label('let'),
  talk(L(`bonnie: You can't have the car. But if you walk away now, we won't follow you.
     > any
     > blanche: You can't have the car. Walk away, Mr. Crade, and I'll pray for the people you've killed.
   crade: All right. I'll walk. I won't forget that you got me out of that jail.`),{with:'crade'}),
  jump('home'),
  label('tied_end'),
  talk(L(`hob: Thank you! Did you see Mr. Crade? He was with me in the jail, and he was nice to me.
   bonnie: He's a murderer, Hob. We tied him to a gas pump, and the police are going to find him there.
     > any
   clyde: Get in the car. Your grandmother is waiting for you.
     > any
     > ma_barker: Get in the car, Hob. You've worried your grandmother half to death.`),{with:'hob',onDone:{flags:{bounty_crade_jailed:true},sympathy:5}}),
  label('home'),
  {type:'escort',key:'hob',at:'ozark_still',objective:'Take Hob home to his grandmother',checkpoint:true,failIf:[{dead:'hob'}]},
  talk(L(`granny_fitch: Hob! You're alive! I ought to hit you! All this for a broken tail light!
   hob: I'm sorry, Granny! I'll never drive for those men again!
   granny_fitch: Thank you for bringing him home. Take a jar of my best whiskey with you. And if you ever need a place to hide, come here.`),{with:'granny_fitch',onDone:{opinions:{granny_fitch:25},places:{ozark_still:{priceFactor:.6},stringtown_jail:{guarded:true}}}})],
 rewards:{money:80,sympathy:2,fame:5,items:{moonshine:6,pie:1}},
 medals:[{id:'pie',text:'Finish in under 16 minutes',test:'time<960'},{id:'shape',text:'Finish unhurt',test:'noDamage'},{id:'tail',text:'Keep the car above 70%',test:'vehicleHealth>70'}],
 news:{headline:'ATOKA JAIL LOSES A KILLER',body:'The county jail released a man it believed to be Eulis Crade, wanted for murder in four states. It was another prisoner. The real Crade was taken out of the jail two nights later, while Jailer Orval Stubbs was asleep.'},
 epilogue:'Hob Fitch paid his fine for the tail light, and works for his grandmother now.'};

const belleRive={
 id:'sm_bounty_last_supper',title:'Last Supper at Belle Rive',kind:'side',theme:'bounty',date:'Belle Rive, November 1933',
 giver:{name:'Sol Adler',preset:'man_town',location:'dallas_pawn',resident:'sol_adler'},
 requires:{missions:[],flags:{},heatMax:1,afterDay:610},
 blurb:'A criminal who calls himself Baron Rook has invited wanted outlaws to supper. One of the people in the house is a detective, and Rook wants to know who.',
 setup:{hour:19,weather:'storm'},
 stages:[
  talk(L(`sol_adler: A man rented my table silver for a supper tonight. He calls himself Baron Ansel Rook. He has rented the Belle Rive house from its owner, Mrs. Thorne, while she is away in Shreveport until Christmas. He sells stolen goods, and he wants to do business with famous outlaws. You're invited. I saw your names on the envelopes.
     > any: A man rented my table silver for a supper tonight. He calls himself Baron Ansel Rook. He has rented the Belle Rive house from its owner, Mrs. Thorne, while she is away in Shreveport until Christmas. He sells stolen goods, and he wants to do business with famous outlaws. You're invited. I saw your name on the envelopes.
   clyde: Then why do you look so worried, Sol?
     > any: Then why do you look so worried, Mr. Adler?
     > clyde: Then why do you look so worried, Sol?
     > kelly: He invited me by name? As a famous outlaw? Then why do you look so worried, Mr. Adler?
   sol_adler: Because a detective came to my shop, and knew all about that supper. So somebody in that house works for the police. If Rook finds out, there will be shooting.
   bonnie: What do you want us to do?
     > any
   sol_adler: Go there, find out who it is, and come back alive. And please bring me my silver. Twelve knives, twelve forks, twelve spoons.`),
   {with:'sol_adler',spawn:[who('sol_adler','man_town','Sol Adler','dallas_pawn')]}),
  ...recall('pearls','rob_pearls_home',L(`sol_adler: You brought my wife's pearls back to me. I don't want anything to happen to you.`),null),
  {type:'goto',at:'plantation_house',radius:18,objective:'Drive to Baron Rook\'s supper at Belle Rive',checkpoint:true,spawn:[
    ped('rook','banker','Baron Ansel Rook',at('plantation_house',1,2),'idle',{faction:'criminal',essential:true,health:180,weapon:'colt45'}),ped('agnes','waitress','Agnes, the maid',at('plantation_house',-4,-2),'work',{essential:true}),
    ped('dutch_annie','woman_town','Dutch Annie Kehoe',at('plantation_house',4,0),'sit',{faction:'criminal',essential:true}),ped('sweet','gangster','Sweet Lou Marchetti',at('plantation_house',3,4),'sit',{faction:'criminal',essential:true}),ped('doc_quarles','doctor','Doc Quarles',at('plantation_house',-1,5),'sit',{faction:'criminal',essential:true}),
    foe('house_a','Rook\'s footman',at('plantation_house',18,20),'shotgun'),foe('house_b','Rook\'s footman',at('plantation_house',-19,17),'revolver'),
    car('guest_a','packard',at('plantation_house',26,26),0),car('guest_b','buick_roadster',at('plantation_house',32,28),0)]},
  {type:'cutscene',title:'The guests',shots:[shot('plantation_house',[20,7,28],'plantation_house',4,L(`rook: Welcome to Belle Rive! I'm Baron Rook. Please leave your pistols at the door, and sit down.`),{move:[-6,-1,-4]}),
    near('dutch_annie',[2,1.4,2.2],5,L(`dutch_annie: I'm Annie Kehoe. I blow open safes. You'll have to speak up, because I'm deaf in this ear.`),{fov:33}),near('doc_quarles',[-1.8,1.4,2],5,L(`doc_quarles: I'm Dr. Quarles. I change people's faces, so that the police don't recognize them. If you ever need a new one, come to me.
     > dillinger: I'm Dr. Quarles. I change people's faces, so that the police don't recognize them. I could take away that dimple in your chin, Mr. Dillinger.
     > nelson: I'm Dr. Quarles. I change people's faces, so that the police don't recognize them. I could make you look ten years older, Mr. Nelson.
     > kelly: I'm Dr. Quarles. I change people's faces, so that the police don't recognize them. But you have a good jaw, Mr. Kelly. I'd leave that.`),{fov:33}),
    near('sweet',[1.8,1.4,2.1],5,L(`sweet: Lou Marchetti, from Kansas City. I don't want to talk about business until we've eaten.`),{fov:33})]},
  ...recall('colonel','bounty_colonel_exposed',L(`rook: Colonel Tarrant can't join us tonight. Somebody read out his list of victims on the radio, and he's been arrested.
   bonnie: I heard about that.
     > any`),null),
  ...recall('preacher','bounty_crade_loose',L(`rook: That empty chair is for Eulis Crade. He wrote that he can't come. He also wrote that you once got him out of jail.
   bonnie: That was a mistake.
     > any
     > blanche: That was a mistake. I pray about it every Sunday.`),null),
  {type:'collect',keys:['clue_glass','clue_case','clue_book'],objective:'Search the house before supper is served, and find out who the detective is',timeLimit:200,failGoto:'toast',checkpoint:true,spawn:[item('clue_glass',at('plantation_house',-4,-3),'Six wine glasses in the pantry, dusted for fingerprints. Each one has a label with a guest\'s name'),item('clue_case',at('plantation_house',4,3),'Lou Marchetti\'s cigarette case, with a photograph of his three daughters and a bus ticket home'),item('clue_book',at('plantation_house',-3,3),'Guest book. Dr. Quarles has signed it with his left hand, very badly')],
   say:L(`bonnie: Somebody has taken fingerprints from our wine glasses, here in the pantry.
     > any
     > st_clair: There is powder on these glasses. Somebody has taken our fingerprints. The New York police used to do that to me.
   clyde: That must be the detective. Who can go in and out of the pantry without being noticed?
     > any
     > if party 2`)},
  {type:'interact',at:at('plantation_house',-6,-5,'cellar'),prompt:'Look in the wine cellar',hold:0,objective:'There is a light in the wine cellar. Look inside',say:L(`clyde: There's a camera down here, and a telephone. And a photograph of a young woman, with a black ribbon round it.
     > any
   bonnie: There's a police report with it. "Louisa Varner, maid. Last seen in the house of A. Rook, Natchez, 1930." The detective thinks Rook killed her.
     > any
     > blanche: There's a police report with it. "Louisa Varner, maid. Last seen in the house of A. Rook, Natchez, 1930." Somebody ironed this ribbon. I think the detective is her family.`)},
  label('toast'),
  {type:'choice',prompt:'Rook says: "Somebody in this house has been telephoning the police from my cellar. Tell me who it is, or none of you will leave." What do you answer?',options:[
   {id:'pell',text:'"It\'s Dr. Quarles. His signature is false."',goto:'pell'},
   {id:'lou',text:'"It\'s Lou Marchetti. He has a bus ticket in his pocket."',goto:'lou'},
   {id:'agnes',text:'"It\'s Agnes, the maid. She takes fingerprints from the glasses."',goto:'agnes',effects:{flags:{bounty_agnes_exposed:true},money:300,sympathy:-8}},
   {id:'rook',text:'Tell the guests about Louisa Varner. "What did you do to her, Rook?"',goto:'rook',effects:{flags:{bounty_agnes_ally:true},sympathy:6}}]},
  label('pell'),
  talk(L(`doc_quarles: I'm no detective! My right hand has been paralyzed for two years, so I have to sign with my left!
   dutch_annie: That's true. I've known him for ten years.
   rook: Then you've lied to me. Shoot them!`)),
  jump('blown'),
  label('lou'),
  talk(L(`sweet: I'm no detective! I bought that ticket because I want to go home to my daughters and quit this business!
   rook: I believe him. So you've lied to me, Mr. Barrow. Shoot them!
     > any: I believe him. So you've lied to me, {name}. Shoot them!`)),
  label('blown'),
  {type:'survive',seconds:30,objective:'Somebody has put out the lights. Stay alive',music:'shootout',say:L(`agnes: Get down! Get behind the sideboard!
   bonnie: Agnes, how did you get a pistol?
     > any
     > kelly: The maid has a gun! Where did the maid get a gun?
   agnes: I brought it with me. I'm a detective, and my name is Agnes Varner. Rook killed my sister Louisa, and I've come to arrest him.`)},
  jump('together'),
  label('rook'),
  talk(L(`rook: I don't know that name.
   agnes: Yes, you do. She was my sister, and she worked in your house. I'm a detective, Rook, and you're under arrest for her murder.
   sweet: You killed a servant girl? I have three daughters, Rook. I'm not going to help you.
   rook: Footmen! Kill them all!`)),
  label('together'),
  {type:'eliminate',keys:['house_a','house_b','house_c','house_d'],objective:'Fight Rook\'s footmen',music:'shootout',checkpoint:true,failIf:[{dead:'agnes'}],spawn:[foe('house_c','Rook\'s footman',at('plantation_house',-20,-15),'thompson',{behavior:'hostile'}),foe('house_d','Rook\'s footman',at('plantation_house',20,-17),'revolver',{behavior:'hostile'})]},
  {type:'chase',key:'rook',distance:8,path:[at('plantation_house',-30,-28),'cole_house'],objective:'Rook is running away through the garden. Catch him alive',say:L(`agnes: Don't kill him! I want him to stand trial!`),failIf:[{dead:'rook'}]},
  talk(L(`agnes: Thank you. Now he'll be tried for what he did to Louisa. My office also pays nine thousand dollars for him, and I'll buy the house she always wanted.
   clyde: And what about us? You have our fingerprints on those glasses.
     > any
   agnes: I'll wash the glasses. You helped me, so I never saw you here. Go before the sheriffs come.`),{with:'agnes',onDone:{places:{plantation_house:{boarded:true}},sympathy:2}}),
  jump('silver'),
  label('agnes'),
  talk(L(`agnes: You've told him who I am. He killed my sister, and now he'll kill me.
   rook: Take her down to the cellar. And here are your three hundred dollars, Mr. Barrow. Thank you.
     > any: Take her down to the cellar. And here are your three hundred dollars, {name}. Thank you.
   bonnie: Clyde, he's going to murder her, and it's our fault.
     > any: He's going to murder her, and it's our fault.
     > bonnie: {other}, he's going to murder her, and it's our fault.
     > floyd: She's a hired girl who lost her sister, and he's going to murder her because of us. We ought to go back.
     > nelson: He's going to murder her, and it's my fault. I don't feel good about that.
     > kelly: He's going to murder her? I didn't want that. I want to go home.`)),
  {type:'choice',prompt:'Rook\'s men are taking Agnes to the cellar to kill her. What will you do?',options:[{id:'back',text:'Give up the money and save her',goto:'blown',effects:{flags:{bounty_agnes_exposed:false,bounty_agnes_ally:true},money:-300,sympathy:9}},{id:'leave',text:'Take the money and leave',goto:'silver'}]},
  label('silver'),
  {type:'collect',keys:['adler_silver'],failMessage:'Rook has gone, and the silver with him.',objective:'Collect Sol Adler\'s silver',spawn:[item('adler_silver',at('plantation_house',5,-4),'Sol Adler\'s table silver, with one fork missing')],timeLimit:120,heat:3},
  {type:'steal',vehicle:'sher_car',objective:'Sheriffs from six parishes are on the lawn, and they do not know each other. Take one of their cars and drive away',music:'chase',checkpoint:true,spawn:[car('sher_car','ford_police',at('plantation_house',30,34),0,{locked:false}),ped('sheriffs','deputy','Sheriff of somewhere',at('plantation_house',22,30),'idle',{count:6,spread:9,faction:'civilian'})],say:L(`sheriffs_0: Hands up! I'm the sheriff!
   sheriffs_1: No, I'm the sheriff! Who are you?
   clyde: I'm a sheriff too. The people you want are inside the house.
     > any: The people you want are inside the house, Sheriff!
     > clyde: I'm a sheriff too. The people you want are inside the house.`)},
  jump('boat','bounty_nate_river'),
  jump('sol'),
  label('boat'),
  {type:'goto',at:'shreveport_docks',radius:18,objective:'Somebody is signaling with a lantern at the Red River Docks. It looks like Remy Thibodeaux',spawn:[who('remy_thibodeaux','moonshiner','Remy Thibodeaux',at('shreveport_docks',-9,7))]},
  talk(L(`remy_thibodeaux: Nate and me, we saw the police cars go to Belle Rive, and we thought of you. So I put a big log across the road behind you. Nobody can follow you now.`),{with:'remy_thibodeaux'}),
  label('sol'),
  {type:'goto',at:'dallas_pawn',radius:9,objective:'Bring Sol Adler his silver'},
  talk(L(`sol_adler: Twelve knives, twelve spoons, eleven forks. One fork is missing.
   clyde: I'm sorry, Sol. The sheriffs came, and we had to leave quickly.
     > any: I'm sorry, Mr. Adler. The sheriffs came, and I had to leave quickly.
     > clyde: I'm sorry, Sol. The sheriffs came, and we had to leave quickly.
     > blanche: I'm sorry, Mr. Adler. The sheriffs came, and I had no time to look for it. I cleaned the rest as well as I could.
   sol_adler: Never mind the fork. You came back alive. Sit down, and I'll bring you something to eat.`),{with:'sol_adler',onDone:{opinions:{sol_adler:20},places:{dallas_pawn:{priceFactor:.85}}}})],
 rewards:{money:160,sympathy:1,fame:7,items:{silverware:1,necklace:1}},
 medals:[{id:'manners',text:'Finish unhurt',test:'noDamage'},{id:'courses',text:'Finish in under 16 minutes',test:'time<960'},{id:'knives',text:'Accuracy over 60%',test:'accuracy>60'}],
 news:{headline:'SHOOTING AT SUPPER OF FALSE "BARON"',body:'Shots were fired last night at Belle Rive House, where a man calling himself Baron Ansel Rook had invited guests to supper. Officers found stolen goods in the cellar. Rook had no title. He had rented the house from Mrs. Eugenia Thorne, who was away.'},
 epilogue:'Lou Marchetti used his bus ticket and went home to his daughters.'};

const blackBlizzard={
 id:'sm_bounty_black_blizzard',title:'The Patient in the Dust',kind:'side',theme:'bounty',date:'Cimarron County, March 1934',
 giver:{name:'Wes Tolliver',preset:'man_town',location:'enid_airfield',resident:'wes_tolliver'},
 requires:{missions:[],flags:{},heatMax:2,afterDay:730},
 blurb:'Two men have kidnapped Nurse June Hadley from the relief camp to treat a wounded outlaw. Bounty hunters are on their way to kill him, and a dust storm is coming.',
 setup:{hour:13,weather:'cloudy'},
 stages:[
  talk(L(`wes_tolliver: I saw it from my plane. Two men took June Hadley, the nurse from the relief camp, away in a truck. They drove her to the abandoned dust farm.
   bonnie: Why would anybody kidnap a nurse?
     > any
   wes_tolliver: She had her medical bag with her, so somebody there must be badly hurt. And three more cars were following them, full of men with rifles.
   clyde: Can't you land there and pick her up?
     > any
     > nelson: You've got a plane. Why don't you land there and get her?
   wes_tolliver: Not now. See that brown line? That's a dust storm, and it's coming this way. You'll have to drive there. When the storm is over, light a fire, and I'll find you from the air.`),{with:'wes_tolliver',spawn:[who('wes_tolliver','man_town','Wes Tolliver','enid_airfield')]}),
  {type:'goto',at:'relief_camp',radius:20,objective:'Ask at the Migrant Relief Camp what June needs',checkpoint:true,spawn:[ped('camp_ma','woman_town','Mrs. Adah Binns',at('relief_camp',7,8),'idle',{essential:true}),{...ped('migrant','farmer','Camp man',at('relief_camp',-8,7),'idle'),count:4,spread:5}]},
  talk(L(`camp_ma: June left us a note. "I need laudanum for a man in pain. Don't send the sheriff, send somebody with sense."
   bonnie: We'll take it to her. Where can we get laudanum?
     > any
     > blanche: I'll take it to her. I've nursed people before, so I can help her. Where can we get laudanum?
   camp_ma: At the store in Boise City. Here's eight dollars. It's everything we have.`),{with:'camp_ma',onDone:{money:8}}),
  {type:'buy',item:'laudanum',objective:'Buy laudanum at the store in Boise City, or at any drugstore',checkpoint:true},
  ...recall('store','bounty_clem_photo',L(`Hattie Yoder: Is the laudanum for June Hadley? Then take it, and take these goggles for the dust.
   Clem Yoder: I still have our photograph on the wall, you know. Drive carefully.
     > any: The storm is almost here. Drive carefully.`),L(`Hattie Yoder: Laudanum is two dollars and twenty cents. Is it for June Hadley? Then hurry. The storm is almost here.`)),
  {type:'goto',at:'dust_farm',radius:20,inVehicle:true,timeLimit:480,failMessage:'The storm has closed the road.',objective:'Reach the abandoned dust farm before the storm gets worse',weather:'duststorm',checkpoint:true,
   spawn:[who('june_hadley','woman_town','June Hadley',at('dust_farm',2,1)),ped('patient','man_town','The patient',at('dust_farm',-1,-1),'sit',{essential:true,health:60}),ped('kid','drifter','The brother',at('dust_farm',5,4),'guard',{weapon:'rifle',faction:'criminal',essential:true})],
   say:L(`clyde: I can't see the road any more!
     > any
   bonnie: Look for the tops of the fence posts, and follow them. They run beside the road.
     > any
     > floyd: See those little posts? That's the top of a fence. There's five feet of dust on top of somebody's farm. Follow them, they run beside the road.
     > if party 2`)},
  {type:'deliver',item:'laudanum',at:'dust_farm',objective:'Bring June the laudanum'},
  talk(L(`june_hadley: You've brought the laudanum. Good. Wash your hands, and then you can help me.
   bonnie: Miss Hadley, we came to take you home. Those men kidnapped you.
     > any
   june_hadley: I can't leave now. This man has a bullet in his stomach. If I stop, he'll die. I need forty more minutes.`),{with:'june_hadley'}),
  ...recall('serum','dust_serum',L(`june_hadley: I remember you. You brought us the serum in the last dust storm. I'm glad it's you.`),null),
  jump('jonah_talk','bounty_jonah_spared'),
  jump('jonah_robbed','bounty_jonah_robbed'),
  jump('jonah_fooled','bounty_harbins_fooled'),
  talk(L(`clyde: Who is he?
     > any
   patient: My name is Jonah Harbin. I shot a man in January, when I robbed a payroll. He died, and now there's five hundred dollars on my head.
   june_hadley: Don't talk. You're bleeding again.`)),
  jump('jonah_done'),
  label('jonah_fooled'),
  say('patient',`patient: I know you. You gave my brother and me a sack of washers.
   clyde: You're Jonah Harbin. Where's your brother Cobb?
     > any
   patient: He's dead. We tried another robbery after that, and a man shot him. Then in January I shot a man myself, when I robbed a payroll. Now there's five hundred dollars on my head.
   june_hadley: Don't talk. You're bleeding again.`),
  jump('jonah_done'),
  label('jonah_robbed'),
  talk(L(`patient: I know you. You killed my brother in the mine, and you took my money.
   clyde: You're Jonah Harbin. What happened to you?
     > any
   patient: I had nothing left, so I robbed a payroll in January, and I shot a man. He died. Now there's five hundred dollars on my head.
   june_hadley: Don't talk. You're bleeding again.`)),
  jump('jonah_done'),
  label('jonah_talk'),
  talk(L(`patient: I know you. You let me take my brother's body home from the mine.
   clyde: You're Jonah Harbin. I thought you wanted to stop robbing people.
     > any
   patient: I did want to. But I couldn't find any work, so I robbed a payroll in January, and I shot a man. He died. Now there's five hundred dollars on my head.
   june_hadley: Don't talk. You're bleeding again.`)),
  label('jonah_done'),
  {type:'collect',keys:['fs1','fs2','fs3','fs4'],timeLimit:50,onFail:{flags:{bounty_porch_open:true}},objective:'The bounty hunters are coming. Carry four sacks of feed to the porch for cover',spawn:[{key:'fs1',type:'pickup',item:'sandbag',label:'Sack of feed',at:at('dust_farm',22,-8),quest:true},{key:'fs2',type:'pickup',item:'sandbag',label:'Sack of feed',at:at('dust_farm',28,4),quest:true},{key:'fs3',type:'pickup',item:'sandbag',label:'Sack of feed',at:at('dust_farm',-22,6),quest:true},{key:'fs4',type:'pickup',item:'sandbag',label:'Sack of feed',at:at('dust_farm',-26,-10),quest:true},prop('sacks_a','sandbags',at('dust_farm',14,15)),prop('sacks_b','sandbags',at('dust_farm',-12,15))]},
  {type:'wait',seconds:8,objective:'Listen to the bounty hunters',say:L(`Coy Latham: You in the house! I'm Coy Latham, and I've come for Jonah Harbin! There's five hundred dollars on him, dead or alive!
   bonnie: What about the nurse?
     > any
   Coy Latham: She can go home! Send Harbin out, and I'll give you half the money, two hundred and fifty dollars!`)},
  {type:'choice',prompt:'June Hadley says: "If you give him to them, they\'ll kill him." What will you do?',options:[
   {id:'hold',text:'Defend the house until she has finished',goto:'hold',effects:{flags:{bounty_june_kept:true},sympathy:6,opinions:{june_hadley:25}}},
   {id:'trade',text:'Hand Jonah Harbin over for the money, and take June home',goto:'trade',effects:{flags:{bounty_june_sold:true},money:250,sympathy:-9,opinions:{june_hadley:-50,wes_tolliver:-20}}}]},
  label('hold'),
  {type:'defend',at:'dust_farm',seconds:55,objective:'Defend the farmhouse while June operates',music:'shootout',checkpoint:true,failIf:[{dead:'june_hadley'},{dead:'patient'}],
   say:L(`june_hadley: Keep them away from the windows! I need this lamp, or I can't see what I'm doing!`),
   waves:[{delay:2,spawn:[foe('latham_a','Latham\'s man',at('dust_farm',46,34),'rifle',{behavior:'hostile'}),foe('latham_b','Latham\'s man',at('dust_farm',40,42),'shotgun',{behavior:'hostile'})]},
    {delay:30,spawn:[foe('latham_c','Latham\'s man',at('dust_farm',-44,30),'revolver',{behavior:'hostile'}),foe('latham_d','Latham\'s man',at('dust_farm',-48,20),'rifle',{behavior:'hostile'}),foe('latham_e','Latham\'s man',at('dust_farm',-40,-36),'shotgun',{behavior:'hostile'})]}]},
  {type:'interact',at:at('dust_farm',1,0),prompt:'Hold the lantern over the table',hold:9,timeLimit:50,onFail:{flags:{bounty_june_dark:true}},objective:'They have shot out the lamp. Hold a lantern for June, and keep Coy Latham off the porch',checkpoint:true,music:'shootout',
   spawn:[prop('spare_lamp','lantern',at('dust_farm',1,1)),foe('latham','Coy Latham',at('dust_farm',38,-40),'thompson',{behavior:'hostile',health:170}),foe('latham_f','Latham\'s man',at('dust_farm',46,-32),'revolver',{behavior:'hostile'})],
   say:L(`june_hadley: Hold it higher, and keep it still. I have to see the wound.
   clyde: They're shooting at the light!
     > any
     > ma_barker: They're shooting at the light, but I won't drop it. You go on with your work, dear.
   june_hadley: I only need one more minute.`)},
  {type:'eliminate',keys:['latham','latham_f'],objective:'Fight Coy Latham and his last man',failIf:[{dead:'june_hadley'},{dead:'patient'}]},
  ...recall('dark','bounty_june_dark',L(`june_hadley: The light went out, so I had to do the last part in the dark. He'll live, but the scar will hurt him.`),null),
  talk(L(`june_hadley: I've finished. That took me forty-one minutes.
   kid: Is my brother going to live, miss?
   june_hadley: Yes, if we get him to a hospital. And after that he has to go to court, because he killed a man.`),{with:'june_hadley'}),
  {type:'plant',item:'molotov',at:at('dust_farm',-52,-30),fuse:4,objective:'Set the haystack on fire, so that Wes can see you from his plane',weather:'cloudy',checkpoint:true,spawn:[item('molotov',at('dust_farm',-12,-15),'Lamp oil and a rag'),prop('hay','haystack',at('dust_farm',-52,-31))]},
  {type:'rescue',key:'patient',at:'enid_airfield',failMessage:'Jonah needed a hospital sooner.',objective:'Wes cannot land here. Drive Jonah and June to Enid Airfield, and drive gently, or his wound will open',timeLimit:540,checkpoint:true,failIf:[{fragile:'patient',label:'Pain',message:'Jonah\'s wound has opened.'},{dead:'patient'}],say:L(`june_hadley: Please drive slowly over the bumps, or his wound will open.
   Wes Tolliver: (Shouting from the plane.) I can't land here! Follow me to the airfield!`)},
  talk(L(`wes_tolliver: I can take both of them. We'll be at the hospital in an hour.
   june_hadley: Thank you for your help. If you're ever hurt, come to the relief camp. I won't ask you for your names.
     > any: Thank you for your help. If you're ever hurt, come to the relief camp. I won't ask you for your name.`),{with:'wes_tolliver',onDone:{places:{relief_camp:{guarded:false}}}}),
  ending('hold','Jonah Harbin lived, and was sentenced to twenty years for killing the payroll man. June Hadley went back to work at the relief camp.'),
  jump('done'),
  label('trade'),
  {type:'wait',seconds:8,objective:'Let the bounty hunters take Jonah Harbin',music:'sorrow',say:L(`kid: You said you came to help! They're going to kill my brother!
   patient: It's all right, Abe. Go home and tell Ma I'm sorry.
   june_hadley: Get out of my way. I want to stay with him until they take him.`)},
  {type:'escort',key:'june_hadley',at:'relief_camp',objective:'Take June Hadley back to the relief camp',checkpoint:true,failIf:[{dead:'june_hadley'}]},
  talk(L(`june_hadley: You sold a helpless man for two hundred and fifty dollars.
   bonnie: He had killed somebody, Miss Hadley.
     > any
   june_hadley: Then he should have gone before a judge. Now let me go in, I have sixty patients waiting. Don't come back here.`),{with:'june_hadley'}),
  ending('trade','Coy Latham collected five hundred dollars for Jonah Harbin\'s body. He said that Harbin had tried to fight. June Hadley wrote to the newspaper that this was a lie.'),
  label('done')],
 rewards:{money:75,sympathy:3,fame:4,items:{doctor_bag:1,bandage:3}},
 medals:[{id:'gentle',text:'Keep the car above 70%',test:'vehicleHealth>70'},{id:'forty',text:'Finish in under 18 minutes',test:'time<1080'},{id:'sterile',text:'Finish unhurt',test:'noDamage'}],
 news:{headline:'NURSE "KIDNAPPED" IN BLACK BLIZZARD RETURNS TO SHIFT',body:'Miss June Hadley of the Migrant Relief Camp was missing for most of a day, in the worst dust of the year. She said that she had been treating a wounded man, and would not say where.'},
 epilogue:'Abe Harbin, the younger brother, went home to his mother.'};

// Which crews may play, Bonnie's limp after the burn, and what other crews read. See "Any crew" in docs/ARCHITECTURE.md.
export default withCrew([deadOnly,receipts,paidInFull,theCount,dollarPosse,nobodyDown,blueCypress,bayouKeeps,wrongMan,belleRive,blackBlizzard],{
 sm_bounty_the_count:{text:{
  'Moses Tate\'s brother':'Moses Tate\'s brother slipped out of Eastham prison farm for one night, because their mother has died. Moses wants you to take him back before the guards count the prisoners.',
  'Clyde knows the ditch':'One of you has to lead the way up the ditch'}},
 sm_bounty_dollar_posse:{text:{
  'Clem Yoder bought a tin badge':'Clem Yoder bought a tin badge from a radio show and has gone out to arrest outlaws. His wife Hattie is afraid he will get hurt.',
  'Bonnie takes the microphone':'Take the microphone and read out the list of houses he plans to rob',
  'Bonnie speaks on the radio':'Speak on the radio',
  'The photograph hangs':'The photograph hangs by the till at the Cimarron Mercantile. It shows Clem arresting an outlaw. Both of them are smiling.'}},
 sm_bounty_blue_cypress:{text:{
  'Play the saxophone while':'Pick up a saxophone and play for Lila while she watches the audience'}},
 sm_bounty_paid_in_full:{limp:true},
 sm_bounty_last_supper:{limp:true},
 sm_bounty_black_blizzard:{limp:true},
});
