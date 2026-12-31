// Side missions: driving. Getaways, races, cars stolen to order, chases and deliveries against the clock.
// Flags left behind (dr_*) are read by later missions here and may be read by any other file; see the list at the bottom.
// Positions: 'id' = outside that place's door. at(id,dx,dz) = a small offset from the centre of its lot, so indoors where there is a building.
// Extra optional fields used here: setup.freezeTime (hold the clock), stage.hour (set it), stage.remove [keys], places and opinion patches (life system).
// road(...) also carries snap:'road': put it on the nearest road, facing along it. Without snap support the raw offset still lands in open ground.
import {withCrew,L} from './_story_kit.js';
const at=(loc,dx=0,dz=0)=>({loc,dx,dz}),road=(loc,dx=0,dz=0)=>({loc,dx,dz,snap:'road'});
const ped=(key,preset,name,where,o={})=>({key,type:'ped',preset,name,at:where,behavior:'idle',...o});
const res=(key,preset,name,resident,where,o={})=>ped(key,preset,name,where,{resident,essential:true,...o});
const car=(key,model,where,o={})=>({key,type:'vehicle',model,at:where,...o});
const pick=(key,item,where,label)=>({key,type:'pickup',item,at:where,label});
const label=name=>({type:'label',name}),jump=(to,flag)=>flag?{type:'jump',to,if:{flag}}:{type:'jump',to};
const shot=(where,from,look,dur,lines=[],o={})=>({cam:{at:where,from,look,fov:o.fov||42,move:o.move||[0,0,0]},dur,lines});
// The mouth of the storm drain that runs from Downtown to the Trinity, below the boxing gym.
const DRAIN=road('dallas_boxing',-70,30);

const m01={id:'sm_driving_01',title:"Tully's Shopping List",kind:'side',theme:'driving',date:'March 1932',
 giver:{name:'Tully Banks',preset:'worker',location:'west_dallas_scrap',resident:'tully_banks'},requires:{afterDay:0,heatMax:2},
 blurb:'A buyer in Joplin wants two cars tonight. Tully Banks has a list of them, but he does not say who owns the second one.',
 setup:{hour:21,weather:'clear'},
 spawn:[res('tully','worker','Tully Banks','tully_banks',at('west_dallas_scrap',2,1),{behavior:'work'})],
 stages:[
  {type:'dialogue',with:'tully',lines:[
   ['tully',"I need two cars stolen tonight. A man in Joplin has already agreed to buy them from me, and I'll share the money with you."],
   ['clyde','Which two cars does he want?',{any:true}],
   ['tully',"The first is a cream roadster, parked in front of the Adolphus Annex hotel. The second is a black Packard, parked behind a bar called the Blue Lantern. I wrote it all down for you."],
   ['bonnie',"You've crossed out a word next to the Packard. What did it say?",{any:true}],
   ['tully',"It said 'hurry'. That's all."]]},
  {type:'goto',at:'dallas_hotel',radius:22,objective:'Drive to the Hotel Adolphus Annex',spawn:[
    car('buick','buick_roadster',road('dallas_hotel',14,12),{locked:true,color:0xe6d9b4}),
    res('valet','man_town','Cecil Monroe','cecil_monroe','dallas_hotel',{behavior:'guard'})],
   say:[['clyde',"I'll need the key to that roadster, or a minute alone with the wires. The hotel doorman keeps the keys.",{any:true,st_clair:"I'll ask the doorman for the key myself. If I speak as if I own the car, he won't argue.",nelson:"The doorman has the key to that roadster. But I don't need a key, I can start any car in a minute."}]]},
  {type:'choice',prompt:'The cream roadster is parked at the curb. The doorman has the key.',checkpoint:true,options:[
   {id:'charm',text:'Bonnie asks for her car',goto:'charm'},
   {id:'wires',text:"Clyde doesn't need a key",goto:'wires'}]},
  label('charm'),
  {type:'dialogue',with:'valet',lines:[
   ['bonnie',"Please bring me the key to my husband's roadster. It's the cream one. He's ill, and I have to drive him home.",{any:"Please bring me the key to Mr. Hargrove's roadster. It's the cream one. He's ill, and I have to drive him home.",nelson:"Give me the key to the cream roadster. It's mine. What, I don't look like I could own it?",ma_barker:"Young man, bring me the key to my son's car. It's the cream one. He's ill, and I have to take him home.",as:'owner',dillinger:"Bring me the key to Mr. Hargrove's roadster, would you, chief? It's the cream one. He's ill, and his wife asked me to drive him home.",kelly:"Please bring me the key to Mr. Hargrove's roadster. It's the cream one. You may have heard my name in Memphis, but please don't tell anybody that I was here.",st_clair:"The key to Mr. Hargrove's roadster, please. It's the cream one. He is ill, and he has asked me to have the car sent round."}],
   ['valet',"That is Mr. Hargrove's car, madam. He told me that his wife was away in Galveston.",{any:"That is Mr. Hargrove's car. He told me that he was staying here alone."}],
   ['bonnie','Then he lied to you.',{any:true,as:'owner'}],
   ['valet',"I don't believe you, madam, but Mr. Hargrove has never been polite to me. The key is in the car. Please go before he comes down.",{any:"I don't believe you, but Mr. Hargrove has never been polite to me. The key is in the car. Please go before he comes down."}]]},
  jump('drive'),
  label('wires'),
  {type:'minigame',game:'hotwire',opts:{difficulty:1,vehicle:'buick'},objective:'Start the roadster without a key',onDone:{heat:.6}},
  label('drive'),
  {type:'steal',vehicle:'buick',deliver:'west_dallas_scrap',objective:'Take the roadster over the viaduct to Tully',checkpoint:true,failIf:[{vehicleDestroyed:'buick'}],
   say:[['clyde',"This car has an eight-cylinder engine. It's worth a lot more than Tully is paying us.",{any:true,nelson:"This car has an eight-cylinder engine. Listen to it! I'd like to keep this one.",buck:'This car has an eight-cylinder engine. My brother Clyde would never want to give it back.'}]]},
  {type:'dialogue',with:'tully',lines:[['tully','Good work. Now I need the Packard from behind the Blue Lantern. Be careful, because the owner has a driver who stays with the car.'],['clyde','Who owns the Packard, Tully?',{any:true,nelson:'Who owns the Packard, Tully? Tell me now, before I lose my temper.'}],['tully',"He works for the city. I don't want to say more than that."]]},
  {type:'goto',at:'dallas_speakeasy',radius:40,objective:'Go to the Blue Lantern and park a little way off',checkpoint:true,spawn:[
    car('packard','packard',road('dallas_speakeasy',-16,-12),{locked:true,color:0x0c0c0e}),
    ped('wheelman','deputy','Officer Burl Stacey',road('dallas_speakeasy',-10,-9),{behavior:'guard',weapon:'revolver'}),
    ped('bouncer','gangster','Neck Hollis','dallas_speakeasy',{behavior:'guard',weapon:'revolver'})]},
  {type:'choice',prompt:'The Packard\'s driver is a policeman, asleep at the wheel with the window down. The doorman of the Blue Lantern is watching you.',timeLimit:20,options:[
   {id:'round',text:'Wake the driver and tell him that the captain wants him inside',goto:'ask_him',effects:{flags:{dr_told_stacey:true}}},
   {id:'wash',text:'Pretend that you were hired to wash the car',goto:'wash'}]},
  label('ask_him'),
  {type:'dialogue',with:'wheelman',lines:[['wheelman','The captain wants me inside? All right. Please watch the car for me.'],['clyde',"I'll stay right here with it.",{any:true}]]},
  jump('in_packard'),
  label('wash'),
  {type:'collect',keys:['pk_bucket','pk_rag'],objective:'Pretend to wash the car. Get the bucket from the alley and the rag from the washing line',spawn:[{key:'pk_bucket',type:'pickup',item:'milk_can',label:'A bucket',at:road('dallas_speakeasy',-24,-10),quest:true},{key:'pk_rag',type:'pickup',item:'bandana',label:'A rag',at:road('dallas_speakeasy',-6,-14),quest:true}],say:[['bouncer','Wash the wheels too. The captain gets angry if the wheels are dirty.'],['wheelman','(With his eyes closed.) Don\'t scratch the paint.'],['bonnie','Could you get out for a few minutes, Officer? I have to wash the inside too.',{any:true}],['wheelman','All right. I\'ll be in the bar.']]},
  label('in_packard'),
  {type:'dialogue',lines:[['bonnie',"That driver was a policeman, Clyde. I think this is a police captain's car.",{any:"That driver was a policeman. I think this is a police captain's car.",bonnie:"That driver was a policeman, {other}. I think this is a police captain's car.",nelson:"That driver was a cop, so this must be a captain's car. Now I want to steal it even more."}],['clyde',"Tully should have told us that. We'll take it anyway.",{any:true,if:{party:2},dillinger:"Good. The police won't stop a car that belongs to their own captain.",ma_barker:"Tully should have told us that. I'll have a word with that man when we get back."}]]},
  {type:'minigame',game:'hotwire',opts:{difficulty:2,vehicle:'packard'},objective:'Wire the Packard'},
  {type:'enter',vehicle:'packard',objective:'Get in the Packard',onDone:{heat:1.6}},
  {type:'lose',key:'beatcar',distance:150,objective:'Lose the police car that is following you',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'packard'}],spawn:[ped('beatcop','deputy','Patrolman',road('dallas_speakeasy',-40,-14),{behavior:'drive'}),car('beatcar','ford_police',road('dallas_speakeasy',-42,-14),{driver:'beatcop'})],
   say:[['bonnie','That policeman keeps saluting us. He must think that the captain is in the car.',{any:true,kelly:'That policeman is saluting us. Do you think that he has recognized me?'}],['clyde',"Then he'll stop saluting when he gets close enough to see us.",{any:true,if:{party:2}}],['A voice from the back',"Please help me! I'm locked under the back seat!"]]},
  {type:'interact',at:DRAIN,prompt:'Lift out the back seat',hold:0,objective:'Somebody is hidden under the back seat. Stop at the mouth of the storm drain and let him out',music:'tension'},
  {type:'dialogue',with:'arlo',checkpoint:true,spawn:[ped('arlo','man_town','Arlo Finney',road('dallas_boxing',-66,26),{essential:true,behavior:'follow',resident:'arlo_finney'})],lines:[
   ['arlo',"Thank you. My name is Arlo Finney, and I'm the bookkeeper at the Blue Lantern. Captain Roy Teller of the Dallas police locked me in here. He was going to drown me in the river tonight."],
   ['clyde',"So this is Captain Teller's car? Why does he want to kill you?",{any:true,st_clair:"So this is Captain Teller's car? I told the newspapers in New York about captains like him. Why does he want to kill you?",ma_barker:'Captain Teller did this to you? You poor man! Why does he want to kill you?',nelson:"So this is Captain Teller's car? I hate cops like that. Why does he want to kill you?"}],
   
   ['arlo',"Because I know about his bribes. Captain Teller makes businesses pay him every Tuesday. The Blue Lantern pays fifty dollars, the pawn shop pays fifteen, and the barber pays ten. I remember four years of payments, with all the dates."],
   ['clyde','Has he collected the money for this week yet?',{any:true}],['arlo','No, he was just about to start. He never gets out of the car. He dips the headlamps, and somebody brings out an envelope. If we go in his car, they\'ll think that we\'re him, and we\'ll have the envelopes as proof.']]},
  {type:'collect',keys:['env_a','env_b','env_c','env_d'],timeLimit:270,music:'tension',checkpoint:true,failIf:[{vehicleDestroyed:'packard'}],objective:'Collect Captain Teller\'s bribes in his own car, before he can find a taxi and follow. Four places, in any order. Stop at the door, dip the lamps and take the envelope',onFail:{flags:{dr_teller_taxi:true}},
   spawn:[pick('env_a','registered_mail',road('dallas_pawn',4,14),'Envelope from the pawn shop: $15'),pick('env_b','registered_mail',road('dallas_barber',4,14),'Envelope from the barber: $12.25'),pick('env_c','registered_mail',road('dallas_market',6,24),'Envelope from the market: $20'),pick('env_d','registered_mail',road('dallas_jazz',4,16),'Envelope from the Jazz Hall: $25')].map(p=>({...p,quest:true})),
   say:L(`arlo: Dip the headlamps twice. That's his signal. Now somebody will bring out the envelope.
A voice in a doorway: This is all that I can pay you this week, Captain. My son has been sick.
bonnie: These people can't afford this. Captain Teller has been robbing them for four years.
> any`)},
  jump('taxi','dr_teller_taxi'),
  {type:'dialogue',lines:L(`arlo: That's all four envelopes. There are seventy-two dollars and a quarter in them.
clyde: And Captain Teller is still looking for his car. Let's get you somewhere safe, Arlo.
> any`)},
  jump('counted'),
  label('taxi'),
  {type:'lose',key:'taxi_car',distance:170,music:'chase',objective:'Captain Teller has found a taxi, and he is right behind you. Lose him',failIf:[{vehicleDestroyed:'packard'}],spawn:[ped('cabbie','man_town','Taxi driver',road('dallas_jazz',-60,16),{behavior:'drive',essential:true}),car('taxi_car','ford_model_a',road('dallas_jazz',-62,16),{driver:'cabbie',color:0xd9a520})],say:L(`Captain Teller, from the taxi: STOP! That's MY car, and that's MY money!
Taxi driver: Do you want me to drive faster, Captain? That costs ten cents more!`)},
  label('counted'),
  {type:'dialogue',with:'arlo',lines:[['arlo',"There is one thing I never understood. Every Tuesday at ten he puts half of it into a brown envelope, and writes two letters on it: H.W. Then he mails it. He looks sick when he does that."]]},
  {type:'choice',prompt:"Arlo remembers every bribe that Captain Teller has taken, and he now has four envelopes as proof. Captain Teller will try to kill him. Where do you take Arlo?",checkpoint:true,options:[
   {id:'opal',text:'To Opal Reeves, a reporter at the Dallas Dispatch, so that she can print his story',goto:'opal',effects:{flags:{dr_arlo_paper:true},sympathy:5}},
   {id:'dunning',text:'To Sergeant Dunning, an honest policeman',goto:'dunning',effects:{flags:{dr_arlo_dunning:true},sympathy:2}},
   {id:'freight',text:'To a freight train, so that he can leave Texas tonight',goto:'freight',effects:{flags:{dr_arlo_freight:true}}}]},
  label('opal'),
  {type:'escort',key:'arlo',at:'dallas_paper',objective:'Take Arlo to the Dallas Dispatch',failIf:[{dead:'arlo'}],spawn:[res('opal','woman_town','Opal Reeves','opal_reeves','dallas_paper')]},
  {type:'dialogue',with:'opal',lines:[
   ['opal',"The envelopes are good proof, because the shop owners wrote on them. But the paper's lawyer will say that nobody can remember four years of payments. Mr. Finney, what did Captain Teller collect on the fourteenth of January?"],['arlo','That was a Thursday, because he came two days late. He took fifty dollars from us and fifteen from Mr. Adler at the pawn shop. Then he had the crab for supper and didn\'t pay for it.'],
   ['opal',"That's good enough for me. Sit down at my desk, Mr. Finney, and tell me everything. You'll be safe here."]]},
  jump('home'),
  label('dunning'),
  {type:'escort',key:'arlo',at:'dallas_barber',objective:"Bring Arlo to Moses Tate's back room to meet Sergeant Dunning",failIf:[{dead:'arlo'}],spawn:[res('dunning','deputy','Sgt. Walt Dunning','walt_dunning',at('dallas_barber',1,-2),{behavior:'sit',weapon:'revolver'}),res('moses','man_town','Moses Tate','moses_tate',at('dallas_barber',-1,1),{behavior:'work'})]},
  {type:'dialogue',with:'dunning',lines:[
   ['moses',"I've closed the shop so that you can talk. Sergeant Dunning is waiting for you in the back."],
   ['dunning','You stole a police car, Barrow. I ought to arrest you.',{any:'You stole a police car. I ought to arrest you.'}],['clyde','First listen to Mr. Finney, Sergeant. Captain Teller has been taking bribes, and he can prove it.',{any:true,st_clair:"First listen to Mr. Finney, Sergeant. I've known police captains who took bribes, so I believe him. And he can prove it."}],
   ['arlo','On the ninth of February Captain Teller broke this shop\'s window himself. Then he made Moses Tate pay him two dollars and a quarter for it.'],
   ['dunning',"I saw that broken window, and Moses was afraid to tell me who did it. Mr. Finney can hide at my sister's house while I write this up. Go home, Barrow. I won't arrest you tonight.",{any:"I saw that broken window, and Moses was afraid to tell me who did it. Mr. Finney can hide at my sister's house while I write this up. Go home, all of you. I won't arrest you tonight."}]]},
  jump('home'),
  label('freight'),
  {type:'escort',key:'arlo',at:'dallas_station',objective:'Get Arlo to the freight yard behind Union Terminal',failIf:[{dead:'arlo'}],spawn:[ped('bull','guard','Railroad bull',at('dallas_station',24,12),{behavior:'wander',weapon:'bat'})]},
  {type:'dialogue',with:'arlo',lines:[
   ['arlo',"The nineteenth car on that train is open and empty. I can hide in there until I'm out of Texas."],['bonnie','What will you do up north, Arlo?',{any:true,ma_barker:"What will you do up north, Arlo? You'll need a warmer coat."}],
   ['arlo',"I'll look for work as a bookkeeper, with somebody honest. Please take this ninety dollars. It's from the Blue Lantern, and you saved my life."]],onDone:{money:90}},
  label('home'),
  {type:'choice',prompt:'You still have the four envelopes, with seventy-two dollars and a quarter in them. Arlo has written on each one who paid it.',options:[
   {id:'back',text:'Take the money back to the people who paid it',goto:'give_back',effects:{flags:{dr_tuesday_returned:true},sympathy:6,opinions:{sol_adler:8,moses_tate:8,lila_fontaine:6}}},
   {id:'keep',text:'Keep the money',goto:'keep_it',effects:{flags:{dr_tuesday_kept:true},money:72,sympathy:-4}}]},
  label('give_back'),
  {type:'race',checkpoints:[road('dallas_jazz',4,16),road('dallas_market',6,24),road('dallas_barber',4,14),road('dallas_pawn',4,14)],laps:1,rivals:[],inVehicle:true,timeLimit:260,failMessage:'Teller\'s men have come for the money.',objective:'Take the money back. Stop at each of the four doors, dip the lamps and hand over the envelope',music:'town',
   say:L(`A voice in a doorway: Captain Teller? You're giving me my money back? Why?
bonnie: I'm not Captain Teller. It's your money. Buy something for your son.
> any`)},
  label('keep_it'),
  {type:'enter',vehicle:'packard',objective:'Get back in the Packard'},
  {type:'deliver',vehicle:'packard',at:'west_dallas_scrap',objective:'Deliver the Packard to the scrapyard',checkpoint:true,failIf:[{vehicleDestroyed:'packard'}]},
  {type:'dialogue',with:'tully',lines:[
   ['tully','That took you a long time. Was there anything in the car?'],['clyde',"There was a man under the seat, Tully. This is Captain Teller's car.",{any:true}],
   ['tully',"I know. The word that I crossed out was 'Teller'. I was afraid that you wouldn't steal it if I told you."],
   ['bonnie','Next time, tell us who owns the car before we steal it.',{any:true,nelson:'Next time you tell me BEFORE I steal it, Tully!',st_clair:'I pay well for information, Tully. Next time, tell me who owns the car before we steal it.'}]],onDone:{flags:{dr_tully_paid:true}}}],
 rewards:{money:140,fame:4,items:{spare_plates:2},opinions:{tully_banks:10},places:{dallas_speakeasy:{guarded:true}},unlock:{flags:{dr_shopping_list_done:true}}},
 medals:[{id:'time',text:'Both cars delivered in under 16 minutes',test:'time<960'},{id:'paint',text:'Deliver the Packard almost undamaged',test:'vehicleHealth>80'},{id:'clean',text:'Nobody killed',test:'noKills'}],
 news:{headline:"POLICE CAPTAIN'S PACKARD TAKEN FROM OUTSIDE CAFE",body:'Capt. R. Teller of the Dallas police reports that his automobile was stolen from outside a bar on the west side. He says that he had only stopped there to use the telephone. Asked if there had been anything in the car, he said no.'},
 epilogue:'Tully\'s buyer painted the Packard green and sold it to a dentist in Joplin.'};

const m02={id:'sm_driving_02',title:"Three O'Clock at Crane's",kind:'side',theme:'driving',date:'June 1932',
 giver:{name:'Hattie Yoder',preset:'woman_town',location:'dallas_pawn',resident:'hattie_yoder'},requires:{afterDay:111,heatMax:2},
 blurb:"Hattie Yoder owes a bank in Boise City three hundred and sixty dollars. If she does not pay by three o'clock today, the banker takes her store. Her bus has broken down.",
 setup:{hour:14,weather:'heat'},
 spawn:[res('hattie','woman_town','Hattie Yoder','hattie_yoder',at('dallas_pawn',2,2),{behavior:'follow'}),res('sol','man_town','Sol Adler','sol_adler',at('dallas_pawn',1,-1),{behavior:'work'})],
 stages:[
  jump('again','rob_yoder_done'),
  {type:'dialogue',with:'hattie',lines:[
   ['sol',"Here is three hundred and sixty dollars for your organ, Mrs. Yoder. I hope that it's enough to save your store."],
   ['hattie','It has to be. You two, do you have a fast car? I need help, and I need it now.',{any:'It has to be. You there, do you have a fast car? I need help, and I need it now.'}],
   ['bonnie',"Yes, we do. What's the matter?",{any:"Yes. What's the matter?",nelson:"I've got the fastest car in Texas. What's the matter, lady?",floyd:"Yes, ma'am. I come from a farm, and I know what it is to owe a bank money. What's the matter?",ma_barker:"Yes, but I don't drive it myself. I'll see that you get there. What's the matter, dear?"}],
   ['hattie',"My husband and I have a store in Boise City. We owe the bank this money, and it's due at three o'clock today. If I'm late, Mr. Silas Crane, the banker, will take the store. I had a bus ticket, but the bus has caught fire."],
   ['clyde',"It's half past one now, so we have an hour and a half. We can do it if we leave at once. Get in, ma'am.",{any:true,nelson:"It's half past one now, so we have an hour and a half. I can do it in an hour and ten minutes. Get in!",floyd:"It's half past one now, so we have an hour and a half. I won't let a bank take your store, ma'am. Get in."}]]},
  jump('money'),
  label('again'),
  {type:'dialogue',with:'hattie',lines:[
   ['sol',"Here is three hundred and sixty dollars for your organ, Mrs. Yoder. I hope that it's enough to save your store."],
   ['hattie',"It has to be. Oh, it's you! Thank God! You robbed my store in March, and now you can save it. Do you still have that fast car?"],
   ['bonnie',"Yes. What's the matter, Mrs. Yoder?",{any:true}],
   ['hattie',"Mr. Crane has found another paper. We owe the bank this money, and it's due at three o'clock today. If I'm late, he takes the store. I had a bus ticket, but the bus has caught fire."],
   ['clyde',"It's half past one now, so we have an hour and a half. We can do it if we leave at once. Get in, ma'am.",{any:true}]]},
  label('money'),
  {type:'collect',keys:['money'],objective:'Pick up the envelope with Hattie\'s money',spawn:[pick('money','yoder_money',at('dallas_pawn',-1,1),"The Yoders' $360")]},
  {type:'enter',vehicle:'any',objective:'Get Hattie into a fast car',checkpoint:true},
  {type:'goto',at:'grapevine_store',radius:16,inVehicle:true,timeLimit:240,failMessage:'You are too late. Nobody can be there before three any more.',objective:'Drive Hattie over the viaduct and north to Grapevine',music:'chase',failIf:[{dead:'hattie'}],
   say:[['hattie',"My husband Clem and I first made this trip in a wagon, in 1906. It took us nine days."],['clyde',"This will be quicker, ma'am. Are you all right back there?",{any:true,blanche:'This will be quicker, Mrs. Yoder. Please hold on to something.'}],['hattie','I\'m fine. Just get me there by three.']],
   spawn:[ped('pell','man_town','Mr. Lionel Tweed','grapevine_store'),car('pellcar','plymouth',road('grapevine_store',14,8),{color:0x1b2a22,locked:true})]},
  {type:'collect',keys:['pit_gas','pit_water','pit_oil'],timeLimit:45,onFail:{flags:{dr_slow_pit:true}},objective:'The car needs gasoline, water and oil. The attendant is asleep, so find them yourself, and quickly',checkpoint:true,spawn:[{key:'pit_gas',type:'pickup',item:'jerrycan',label:'Can of gasoline',at:at('grapevine_store',8,12),quest:true},{key:'pit_water',type:'pickup',item:'radiator_water',label:'Bucket for the radiator',at:at('grapevine_store',-7,12),quest:true},{key:'pit_oil',type:'pickup',item:'motor_oil',label:'Quart of oil',at:at('grapevine_store',2,16),quest:true}],say:[['hattie',"It's twenty-nine minutes past two already. Please hurry."]]},
  {type:'dialogue',with:'pell',lines:[
   ['pell',"May I speak to you, while Mrs. Yoder is in the car? I work for Mr. Crane, the banker. He wants her store more than he wants her money. If you get a flat tire and she comes too late, I'll pay you a hundred dollars."],
   ['clyde','So you want us to let her lose her store?',{any:true,nelson:'You want me to lose a race on purpose?',floyd:"I've seen men like you take farms from my neighbors. So you want us to let her lose her store?"}],['pell','Yes. Nobody will blame you. Tires go flat every day.']]},
  {type:'choice',prompt:'Mr. Tweed offers you a hundred dollars to bring Hattie to the bank too late.',options:[
   {id:'keep',text:"Take his hundred dollars, and still get her there on time",goto:'keep',effects:{flags:{dr_pell_fleeced:true},money:100}},
   {id:'tyre',text:"Refuse, and let the air out of his own tires",goto:'tyre',effects:{flags:{dr_pell_flat:true},sympathy:2}}]},
  label('tyre'),
  {type:'interact',at:road('grapevine_store',14,8),prompt:"Let the air out of Tweed's tires",hold:2,timeLimit:30,failMessage:'Mr. Tweed has come back to his car.',objective:"Flatten the tires on Mr. Tweed's Plymouth, so that he cannot follow",say:[['pell',"Stop that! How am I supposed to get home?"]]},
  label('keep'),
  {type:'goto',at:'enid_armory',radius:30,inVehicle:true,timeLimit:125,failMessage:'You are too late. Nobody can be there before three any more.',objective:'Cross the Red River and drive north past Enid',checkpoint:true,failIf:[{dead:'hattie'}],
   say:[['hattie',"What did that man want?"],['bonnie','He works for the banker. He wanted to pay us to make you late.',{any:true,floyd:"He works for the banker. He wanted to pay us to make you late, ma'am, so that the bank could take your store. I've seen banks do that to farmers."}],['hattie',"Then Mr. Crane never meant to let us keep the store. Please drive faster."]]},
  {type:'goto',at:'boise_bank',radius:12,timeLimit:120,failMessage:'It is three o\'clock, and the store belongs to the bank.',objective:'Get Hattie to the Cimarron State Bank',checkpoint:true,failIf:[{dead:'hattie'}],
   spawn:[res('crane','banker','Mr. Silas Crane','silas_crane','boise_bank'),res('clem','farmer','Clem Yoder','clem_yoder',at('boise_store',2,0))]},
  {type:'dialogue',with:'crane',checkpoint:true,lines:[
   ['crane',"I'm sorry, Mrs. Yoder, but you are too late. The bank closed at three, and that clock says four minutes past."],
   ['bonnie','That clock is wrong. My watch says thirteen minutes to three.',{any:true,ma_barker:'That clock is wrong, young man. My watch says thirteen minutes to three, and it has never been wrong.',dillinger:"That clock is wrong, sport. I'm always careful about the time when I'm in a bank, and my watch says thirteen minutes to three.",st_clair:"That clock is wrong, Mr. Crane. I've run a business for years, and I know when a man has changed the numbers. It is thirteen minutes to three."}],['crane',"I don't care what your watch says, miss. This is the bank's clock, so this is the time that counts.",{any:"I don't care what your watch says. This is the bank's clock, so this is the time that counts."}],
   ['hattie',"You moved the hands forward, Silas, so that you could take my store!"],
   ['crane','You can\'t prove that, Mrs. Yoder.']]},
  {type:'choice',prompt:"It is really thirteen minutes to three, but Mr. Crane has set his clock forward. The bank's radio is playing dance music from the border station.",options:[
   {id:'radio',text:'Drive to the radio station and ask them to announce the right time',goto:'radio',effects:{flags:{dr_clock_radio:true},sympathy:7}},
   {id:'gun',text:"Make Mr. Crane set his clock right, at gunpoint",goto:'gun',effects:{flags:{dr_clock_gun:true},heat:1.5,sympathy:2}}]},
  label('radio'),
  {onFail:{flags:{dr_clock_gun:true,dr_clock_radio:false},heat:1},type:'goto',at:'radio_mast',radius:14,arriveLate:true,timeLimit:110,objective:'Race to the Border Radio Station, and be back before three',music:'chase',say:[['clyde',"If the radio announces the right time, Mr. Crane can't lie about it any more.",{any:true,nelson:"If the people at that radio station won't help us, I'll make them help us."}]],spawn:[ped('sparks','worker','Sparks Delgado',at('radio_mast',-2,1),{behavior:'work',resident:'sparks_delgado'})]},
  jump('three','dr_clock_gun'),
  {type:'dialogue',with:'sparks',lines:[['sparks','You want me to announce the time? We only do that on the hour.'],['bonnie',"Please do it now. A banker in Boise City, Silas Crane, has set his clock forward so that he can take a woman's store.",{any:true,kelly:"You may have read about me, but I haven't come to rob you. A banker in Boise City, Silas Crane, has set his clock forward so that he can take a woman's store. Please announce the right time now."}],['sparks',"Silas Crane took my uncle's farm. I'll do it. Hold this wire for me while I switch off the music."]]},
  {type:'minigame',game:'hotwire',opts:{difficulty:1,label:'The wire to the mast'},objective:'Sparks is holding the switch. Connect the right wires, so that he can interrupt the music'},
  {type:'cutscene',title:'Nine minutes to three',shots:[
   shot(at('radio_mast',0,0),[4,1.7,4],at('radio_mast',-2,0),7,[['sparks','"We interrupt the Hotel Crystal Orchestra to give you the correct time. It is two fifty-one."']],{fov:36}),
   shot('boise_bank',[5,1.7,6],'boise_bank',11,[['sparks','"Mr. Silas Crane of the bank in Boise City, your clock is seventeen minutes fast. Mrs. Hattie Yoder is there to pay you, and she is on time."']],{fov:44,move:[-.8,0,-.8]})]},
  {type:'goto',at:'boise_bank',radius:12,objective:'Go back to the bank',music:'town'},
  {type:'dialogue',with:'crane',lines:[['crane',"The whole street heard that. They're all looking in at my window."],['hattie',"Then they can watch you take my money, Silas. Count it."],['clem','You did it, Hattie. The store is ours.']]},
  jump('pay'),
  label('three'),
  {type:'dialogue',with:'hattie',lines:L(`hattie: We're too late. It's after three now, by the right time too.
clyde: Then we'll make Mr. Crane set his clock back to ten to three.
> any
hattie: That's not honest, but neither is he. Go ahead.`)},
  label('gun'),
  {type:'hold_up',key:'crane',objective:'Make Mr. Crane set his clock to ten to three'},
  {type:'dialogue',with:'crane',lines:[['crane','This is robbery!'],['bonnie',"No, it isn't. We're giving you money. Mrs. Yoder has come to pay what she owes.",{any:true,dillinger:"No, it isn't. I usually take money out of banks, but today we're bringing you some. Mrs. Yoder has come to pay what she owes.",floyd:"No, it isn't. I've seen banks take farms from people who couldn't pay. Mrs. Yoder can pay, so you're going to take her money."}]]},
  label('pay'),
  {type:'deliver',item:'yoder_money',at:'boise_bank',objective:"Pay Mr. Crane the $360 and take back the note",checkpoint:true},
  {type:'dialogue',with:'hattie',lines:[['hattie',"It's paid. I'm sorry that I had to sell my mother's organ, but we still have the store."],['bonnie',"We're glad that we could help, Mrs. Yoder.",{any:true,blanche:"I'm glad that we could help you, Mrs. Yoder. I prayed the whole way here."}],['hattie',"Come to our store in Boise City whenever you need something. Everything will be cheaper for you."]],onDone:{flags:{dr_yoders_clear:true}}},
  {type:'interact',at:at('boise_bank',5,-6),prompt:'Climb on the crate and move the hands',hold:3,timeLimit:50,checkpoint:true,objective:'The big clock over the bank\'s street door is still seventeen minutes fast. Mr. Crane is on the telephone, telling the sheriff that Hattie paid too late. Climb up and set the clock right',onFail:{heat:1,flags:{dr_clock_left_fast:true}},
   say:L(`crane: Yes, Sheriff, she paid at a quarter past three! You can see it on the clock over my door!
bonnie: Look at that clock again, Mr. Crane. What time is it now?
> any
crane: It says two minutes to three. I'm sorry, Sheriff. I made a mistake.`)}],
 rewards:{money:25,fame:3,items:{pie:1,canned_beans:3},opinions:{hattie_yoder:20,clem_yoder:15,silas_crane:-25},places:{boise_store:{priceFactor:.7}},unlock:{flags:{dr_clock_done:true}}},
 medals:[{id:'time',text:'Paid in full in under 12 minutes',test:'time<720'},{id:'clean',text:'Nobody killed',test:'noKills'},{id:'whole',text:'Get Hattie there with the car in good shape',test:'vehicleHealth>70'}],
 news:{headline:'BANK CLOCK FOUND TO BE SEVENTEEN MINUTES FAST',body:'Mr. S. Crane, of the Cimarron State Bank, says that passing trucks shook the clock and made it run fast. It has since been set right.'},
 epilogue:'In September Sol Adler sent Hattie her organ back from his pawnshop in Dallas. He did not ask for the money.'};

const m03={id:'sm_driving_03',title:'Flare Path',kind:'side',theme:'driving',date:'September 1932',
 giver:{name:'Hattie Yoder',preset:'woman_town',location:'enid_airfield',resident:'hattie_yoder'},requires:{afterDay:185},
 blurb:"Wes Tolliver is flying in the dark with an empty fuel tank, and there are no lamps on the airfield. His passenger has cheated half of Boise City.",
 setup:{hour:22,freezeTime:true,weather:'cloudy'},
 spawn:[res('hattie','woman_town','Hattie Yoder','hattie_yoder','enid_airfield')],
 stages:[
  jump('friend','dr_clock_done'),
  jump('field'),
  label('friend'),
  {type:'dialogue',with:'hattie',lines:[['hattie',"You're the two who drove me to the bank. I'm glad you're here, because I need help again.",{any:"You helped me with the bank. I'm glad you're here, because I need help again."}]]},
  label('field'),
  {type:'dialogue',with:'hattie',lines:[
   ['hattie',"Do you hear that airplane? The pilot is Wes Tolliver. He's flying in circles, and he's nearly out of fuel."],['clyde',"Why doesn't he land, Mrs. Yoder?",{any:true,nelson:"Is he crazy? Why doesn't he land?"}],
   ['hattie',"He can't see the ground, because there are no lamps on the field. There are three oil pots in the hangar. If you light them along the strip, he'll know where to land."],
   ['bonnie','Why is he flying at night?',{any:true,st_clair:'Nobody flies in the dark without a good reason. Is he running away from somebody?'}],['hattie',"He has a passenger called Jack Rusk, who is running away from people he cheated. Rusk cheated me out of two hundred and twelve dollars, so I want him to land alive."]]},
  {type:'collect',keys:['pot_a','pot_b','pot_c'],checkpoint:true,timeLimit:75,onFail:{flags:{dr_wes_rough:true}},objective:'Get the three oil pots from the hangar',music:'tension',spawn:[
    pick('pot_a','flare_pot',at('enid_airfield',-6,-4),'Oil pot'),pick('pot_b','flare_pot',at('enid_airfield',0,-6),'Oil pot'),pick('pot_c','flare_pot',at('enid_airfield',7,-3),'Oil pot')]},
  jump('rough','dr_wes_rough'),
  {onFail:{flags:{dr_wes_rough:true}},type:'interact',at:at('enid_airfield',-90,34),prompt:'Set and light the pot',hold:1.2,timeLimit:60,objective:'Light the west end of the strip',checkpoint:true,say:[['hattie','Light the west end first! That\'s where he\'ll come in!']]},
  {onFail:{flags:{dr_wes_rough:true}},type:'interact',at:at('enid_airfield',0,34),prompt:'Set and light the pot',hold:1.2,timeLimit:45,objective:'Light the middle',say:[['clyde','His engine has stopped.',{any:true}],['bonnie',"Then he's out of fuel, and he has to land now. Hurry!",{any:true,if:{party:2},blanche:"Then he's out of fuel, and he has to land now. Please God, help him. Hurry!"}]]},
  {onFail:{flags:{dr_wes_rough:true}},type:'interact',at:at('enid_airfield',90,34),prompt:'Set and light the pot',hold:1.2,timeLimit:45,objective:'Light the east end'},
  jump('rough','dr_wes_rough'),
  {onFail:{flags:{dr_wes_rough:true}},type:'goto',at:at('enid_airfield',104,20),radius:14,inVehicle:true,timeLimit:50,objective:'Park with your headlamps shining down the strip',say:[['bonnie','Turn the headlamps on! Then he can see where the strip ends!',{any:true,nelson:"Turn the headlamps on! If he can't see where the strip ends, he'll hit my car!"}]]},
  jump('rough','dr_wes_rough'),
  {type:'cutscene',title:'Down',shots:[
   shot(at('enid_airfield',60,34),[0,1.4,9],at('enid_airfield',-90,34),5.5,[['clyde',"I can't hear the engine any more.",{any:true}],['bonnie',"He's gliding in without it.",{any:true}]],{fov:50}),
   shot(at('enid_airfield',20,34),[10,2,7],at('enid_airfield',0,30),5.5,[['Wes Tolliver','I\'m down! I\'m alive! I had my eyes shut the whole time!']],{fov:38,move:[-1,0,0]})]},
  jump('ground'),
  label('rough'),
  {type:'rescue',key:'wes',at:at('enid_airfield',40,20),timeLimit:100,checkpoint:true,music:'chase',failMessage:'The oil has caught fire.',objective:'Wes could not see the strip, and he has crashed past the end of it. Pull him out before the oil catches fire',
    spawn:[res('wes','worker','Wes Tolliver','wes_tolliver',at('enid_airfield',122,44),{behavior:'cower'}),res('rusk','man_town','Jack Rusk','jack_rusk',at('enid_airfield',118,46),{behavior:'follow'}),{key:'wreckfire',type:'prop',prop:'campfire',at:at('enid_airfield',124,47)}],
    say:L(`Wes Tolliver: My leg is stuck! Help me!
hattie: Leave the airplane, Wes! Come out of there!
Wes Tolliver: But I haven't finished paying for it!`),onDone:{opinions:{wes_tolliver:-8}}},
  label('ground'),
  {type:'dialogue',with:'wes',checkpoint:true,spawn:[res('wes','worker','Wes Tolliver','wes_tolliver',at('enid_airfield',8,26)),res('rusk','man_town','Jack Rusk','jack_rusk',at('enid_airfield',11,27),{behavior:'follow'})],lines:[
   ['rusk',"Thank you, friends. My name is Jack Rusk, and I own an oil company in East Texas."],
   ['hattie',"I know who you are. You sold my husband Clem and me a sixteenth of an oil well."],['rusk','Mrs. Yoder! I didn\'t expect to see you here.'],
   ['hattie',"And then you sold the same sixteenth to the Lutheran church in Kilgore."],['wes','He told me that he was a dentist.']]},
  {type:'wait',seconds:4,objective:'Headlamps are coming up the Enid road. Wait and see who it is',spawn:[
    ped('hired_a','gangster','Kilgore collector',road('enid_armory',20,8),{behavior:'drive',weapon:'shotgun'}),ped('hired_b','preacher','Pastor Aune, of the Lutherans',road('enid_armory',34,14),{behavior:'drive'}),
    car('hunt_a','ford_v8_sedan',road('enid_armory',22,8),{driver:'hired_a',color:0x14161a}),car('hunt_b','chevrolet_confederate',road('enid_armory',36,14),{driver:'hired_b',color:0x3a2020})],
  say:[['rusk',"Those headlamps are coming for me. The men in the first car bought shares in my well too, and they have guns."],['hattie',"And the second car belongs to the Lutherans."],['rusk',"Please, get me out of here!"]]},
  {type:'enter',vehicle:'any',objective:'Get Rusk into the car',onDone:{flags:{dr_met_rusk:true}}},
  {type:'lose',key:'hunt_a',distance:190,objective:'Lose the armed men in the dark',music:'chase',checkpoint:true,failIf:[{dead:'rusk'}],
   say:[['rusk','They won\'t kill me. They want their money back first.'],['clyde','Get your head down anyway, Mr. Rusk.',{any:true,dillinger:"Get your head down anyway, Mr. Rusk. Frightened men don't aim well, and they might hit you by mistake."}]]},
  {type:'goto',at:'ghost_town',radius:22,inVehicle:true,objective:'Hide at Old Calico',music:'explore',checkpoint:true,say:[['bonnie',"Nobody has lived in this town for years. They won't look for you here, Mr. Rusk.",{any:true}]]},
  {type:'dialogue',with:'rusk',lines:[
   ['rusk',"It's true that I sold the same shares to several people. But there really is oil under that land. I've drilled eighteen hundred feet, and I need money for four hundred more."],
   ['clyde','How much money is in that satchel?',{any:true,st_clair:'You keep looking at that satchel, Mr. Rusk. How much money is in it?'}],['rusk','Nine hundred dollars, and all of it belongs to people who bought shares. Play dice with me while we wait. Then you can decide what I should do with it.']]},
  {type:'minigame',game:'dice',opts:{stake:10,rounds:3,opponent:'Jack Rusk'},optional:true,objective:'Play dice with Rusk in the old saloon'},
  {type:'wait',seconds:9,remove:['hired_b','hunt_b'],checkpoint:true,music:'tension',objective:'A car is coming up the canyon. The people in it are singing a hymn. Wait and see who they are',spawn:[
    ped('aune','preacher','Pastor Aune',road('ghost_town',22,16),{essential:true}),ped('luth','farmer','Lutheran with a pick handle',road('ghost_town',26,20),{count:4,spread:4,weapon:'bat'}),car('luthcar','chevrolet_confederate',road('ghost_town',32,22),{color:0x3a2020})],
   say:L(`Pastor Aune: Mr. Rusk! We are the Lutherans from Kilgore! You sold us a share that you had already sold!
rusk: They've followed me all the way from Kilgore, and they sing the whole time.`)},
  {type:'choice',prompt:"Rusk has nine hundred dollars that he owes to other people. The Lutherans are at the front door. What do you do with him?",checkpoint:true,options:[
   {id:'home',text:"Drive him to the Yoders' store, with the Lutherans, and make him pay everybody back",goto:'home',effects:{flags:{dr_rusk_home:true},sympathy:6}},
   {id:'loose',text:'Help him escape by the back door, so that he can finish drilling his well',goto:'loose',effects:{flags:{dr_rusk_loose:true}}},
   {id:'rob',text:'Take the nine hundred dollars and leave him to the Lutherans',goto:'rob',effects:{flags:{dr_rusk_robbed:true},money:900,sympathy:-10}}]},
  label('home'),
  {type:'escort',key:'rusk',at:'boise_store',objective:'Drive Rusk to the Yoders\' store, Cimarron Mercantile. The Lutherans are following you',failIf:[{dead:'rusk'}],spawn:[res('clem','farmer','Clem Yoder','clem_yoder',at('boise_store',0,-2),{behavior:'work'}),ped('aune','preacher','Pastor Aune',road('boise_store',12,10),{essential:true})],
   say:L(`rusk: You could let me out near a railroad, and tell them that I got away.
clyde: No, Rusk. You're going to pay them back.
> any
> nelson: No, Rusk! You're going to PAY them!`)},
  {type:'dialogue',with:'clem',lines:[['rusk',"Here is two hundred and twelve dollars for the Yoders, and six hundred and ten for the Lutherans. That's everything I took from you."],['Pastor Aune',"Thank you, Mr. Rusk. We forgive you."],['rusk',"Is that all right, Mr. Yoder?"],['clem',"Yes. But leave us the paper for our sixteenth of the well, too."],['bonnie','Why, Mr. Yoder? The well is dry.',{any:true}],['clem','Maybe it is. But if he does find oil, I want our share.']],onDone:{flags:{dr_yoders_sixteenth:true}}},
  jump('done'),
  label('loose'),
  {type:'dialogue',with:'rusk',lines:[['rusk',"Thank you. I'll drill those last four hundred feet, and I'll name the well after Hattie Yoder."],['clyde','If you find oil, Rusk, you pay all of these people back.',{any:true,floyd:"If you find oil, Rusk, you pay all of these people back. They're farmers, and they worked hard for that money.",nelson:"If you find oil, Rusk, you pay these people back. If you don't, I'll come and find you."}]]},
  {type:'survive',seconds:40,checkpoint:true,music:'tension',objective:'Hold the saloon door until Rusk has got away over the ridge. Do not kill anybody',failIf:[{kills:1}],
   spawn:[ped('luth','farmer','Lutheran with a pick handle',road('ghost_town',14,10),{count:4,spread:4,weapon:'bat',behavior:'hostile'})],
   say:L(`Pastor Aune: Please let us in! We do not want to hit you! Arne, hit him!
clyde: Rusk is going to finish the well! He says that there's oil!
> any
Pastor Aune: He told us that too!`)},
  {type:'dialogue',with:'aune',lines:L(`Pastor Aune: He has got away. Then we will go home and wait for him to find his oil.
bonnie: I'm sorry that we hit you, Pastor.
> any
Pastor Aune: I am sorry that we hit you, too.`)},
  jump('done'),
  label('rob'),
  {type:'dialogue',with:'rusk',lines:[['rusk',"Take it. I cheated a lot of people to get that money, so I can't complain."],['bonnie',"Some of that money is Hattie's, Clyde.",{any:"Some of that money is Hattie's.",bonnie:"Some of that money is Hattie's, {other}.",blanche:"Mrs. Yoder's money is in there.",floyd:"Two hundred and twelve dollars of that is Hattie Yoder's."}],['clyde',"I know it is. We're keeping it.",{any:true,if:{party:2},nelson:"I know it is. Stop looking at me like that. We're keeping it.",floyd:"I know it is, and I'm ashamed of it. But we're keeping it."}]],onDone:{opinions:{hattie_yoder:-20,jack_rusk:-25}}},
  {type:'enter',vehicle:'any',objective:'The Lutherans have seen you take the satchel. Get to a car'},
  {type:'lose',key:'luthcar',distance:170,checkpoint:true,music:'chase',objective:'Lose the Lutherans',
   spawn:[ped('aune','preacher','Pastor Aune',road('ghost_town',30,20),{essential:true,behavior:'drive'}),car('luthcar','chevrolet_confederate',road('ghost_town',32,22),{driver:'aune',color:0x3a2020})],
   say:L(`bonnie: They're still behind us, and they're still singing!
> any
clyde: They want that money back. Hold on, I'm going to go faster.
> any`)},
  label('done')],
 rewards:{money:35,fame:3,items:{road_map:1},opinions:{wes_tolliver:15,hattie_yoder:10},unlock:{flags:{dr_flare_path_done:true,dr_airfield_lamps:true}}},
 medals:[{id:'time',text:'Finish in under 10 minutes',test:'time<600'},{id:'clean',text:'Nobody killed',test:'noKills'},{id:'whole',text:'Not hit once',test:'noDamage'}],
 news:{headline:'PILOT COMES DOWN IN THE DARK AT ENID',body:"W. Tolliver, a crop-duster, came down at Enid after dark with an empty fuel tank. He was not badly hurt. He says that he will buy proper lamps for the field."},
 epilogue:'The three oil pots are still on the airfield. Somebody fills them every evening, so that Wes can find his way down.'};

const TRACK=[at('kansas_racetrack',90,0),at('kansas_racetrack',58,-48),at('kansas_racetrack',-58,-48),at('kansas_racetrack',-90,0),at('kansas_racetrack',-58,48),at('kansas_racetrack',58,48)];
const m04={id:'sm_driving_04',title:'The Magpie',kind:'side',theme:'driving',date:'August 1932',
 giver:{name:'Knuckles Doyle',preset:'gangster',location:'dallas_boxing',resident:'knuckles_doyle'},requires:{afterDay:150,heatMax:2},
 blurb:'Knuckles Doyle has a car in the race at the County Fairground. He wants a driver who will come second on purpose.',
 setup:{hour:14,weather:'clear'},
 spawn:[res('doyle','gangster','Knuckles Doyle','knuckles_doyle',at('dallas_boxing',2,1))],
 stages:[
  {type:'dialogue',with:'doyle',lines:[
   ['doyle',"I have a car in the next race at the County Fairground, and I need somebody fast to drive it. But I don't want you to win."],
   ['clyde','You want me to lose on purpose?',{any:true,nelson:'You want me to LOSE?',as:'driver',dillinger:'You want me to lose on purpose? I used to play baseball, and I saw games that were fixed. Somebody always got hurt.'}],['doyle',"I want you to come second. If you do, I'll pay you a hundred and twenty dollars."],
   ['bonnie','Who is going to win?',{any:true,ma_barker:'If my driver comes second, then who is going to win?'}],['doyle',"Mags Holloway. People call her the Magpie. She has won every race there for four years, so nobody will be surprised if she beats you."]]},
  {type:'goto',at:'kansas_racetrack',radius:45,objective:'Drive to the County Fairground',checkpoint:true,spawn:[
    ped('mag','woman_town','Mags "Magpie" Holloway',at('kansas_racetrack',-12,66),{essential:true,resident:'mags_holloway'}),
    ped('vale','gangster','Eddie Vale',at('kansas_racetrack',14,66)),ped('lyle','worker','Sawdust Ames',at('kansas_racetrack',34,70),{behavior:'work'}),
    ped('crowd','farmer','Fairgoer',at('kansas_racetrack',0,74),{count:8,spread:12,behavior:'wander'}),
    car('racer','ford_v8_b400',at('kansas_racetrack',4,60),{color:0x8a1f1f}),car('magcar','buick_roadster',at('kansas_racetrack',-8,60),{color:0xf2f2ee,locked:true}),car('valecar','chevrolet_confederate',at('kansas_racetrack',16,60),{color:0x2a3f66,locked:true})]},
  {type:'dialogue',with:'mag',lines:[
   ['mag',"Please don't step on that black feather. It's mine. I wear it for luck when I race."],
   ['clyde',"You're the Magpie, aren't you? I hear that nobody has ever beaten you here.",{any:true,as:'driver',nelson:"You're the Magpie, aren't you? They say that nobody has ever beaten you here. Nobody has ever beaten me, either."}],['mag',"That's true. I saw you drive in. You brake too late in the turns."],
   ['bonnie','I tell him that all the time.',{any:'Some people say that.',nelson:"I don't brake too late. Everybody else brakes too early.",ma_barker:'I say that all the time, but nobody listens to me.'}],['mag','Then be careful in turn two today. The ground is soft on the outside, and a car can slide off there.']]},
  {type:'enter',vehicle:'racer',objective:"Get into Doyle's Ford"},
  {onFail:{flags:{dr_magpie_back_row:true}},type:'race',checkpoints:TRACK,laps:1,rivals:['chevrolet_confederate'],timeLimit:130,objective:'Qualify for the race: drive one lap against Eddie Vale',music:'chase',checkpoint:true,say:[['mag','You\'re still braking too late!']]},
  {type:'goto',at:at('kansas_racetrack',34,68),radius:5,onFoot:true,objective:'You can hear a saw under the grandstand. Go and see who is there',music:'tension',checkpoint:true,say:[['bonnie','Do you hear that, Clyde? Somebody is sawing metal under the grandstand.',{any:'Do you hear that? Somebody is sawing metal under the grandstand.',bonnie:'Do you hear that, {other}? Somebody is sawing metal under the grandstand.',dillinger:"Do you hear that? I've been in prison, so I know that sound. Somebody is sawing metal under the grandstand."}]]},
  {type:'dialogue',with:'lyle',lines:[
   ['lyle',"Please don't hit me, Mr. Barrow! Mr. Doyle paid me to do it. I'm sawing through the Magpie's tie-rod, so that she can't steer.",{any:"Please don't hit me! Mr. Doyle paid me to do it. I'm sawing through the Magpie's tie-rod, so that she can't steer."}],
   ['clyde','But Doyle told me that the Magpie was going to win.',{any:true,nelson:'But Doyle told me that the Magpie was going to win! He lied to me!',st_clair:'Mr. Doyle told me that the Magpie was going to win. I run a betting business myself, and I can see that he has fixed this race.'}],
   ['lyle',"He lied to you. He has bet four hundred dollars on Eddie Vale. You slow down, the Magpie crashes, and then Eddie wins."],
   ['bonnie','She could be killed!',{any:true,nelson:"She could be killed! I'm a driver too, and nobody should ever do that to a driver!"}],['lyle','Mr. Doyle said that she was lucky and would be all right.']]},
  {type:'choice',prompt:"The Magpie's steering will break during the race. She does not know.",options:[
   {id:'warn',text:'Warn her, and race her fairly',goto:'warn',effects:{flags:{dr_magpie_warned:true},sympathy:4}},
   {id:'quiet',text:"Say nothing, and come second for Doyle's money",goto:'quiet',effects:{flags:{dr_magpie_hurt:true},money:120,sympathy:-6}}]},
  label('warn'),
  {type:'dialogue',with:'mag',lines:[['mag',"He has sawed halfway through my tie-rod. I would have crashed. Thank you for telling me."],['mag',"I have a spare rod, and nine minutes to put it on. Then we'll race. Don't let me win because you feel sorry for me, Clyde Barrow.",{any:"I have a spare rod, and nine minutes to put it on. Then we'll race. Don't let me win because you feel sorry for me."}]]},
  {onFail:{flags:{dr_magpie_lost:true}},type:'race',checkpoints:TRACK,laps:3,rivals:['buick_roadster','chevrolet_confederate'],timeLimit:330,objective:'Beat the Magpie over three laps',music:'chase',checkpoint:true,
   say:[['mag','Come on! Is that as fast as you can go?'],['bonnie','Be careful in turn two, Clyde!',{any:'Be careful in turn two!',bonnie:'Be careful in turn two, {other}!',if:{party:2}}]]},
  jump('second','dr_magpie_lost'),
  {type:'dialogue',with:'mag',lines:[['mag',"You beat me. Nobody has done that in four years."],['mag','Take my feather. You won it. But I want to race you again one day and win it back.']],onDone:{flags:{dr_magpie_feather:true},money:180}},
  jump('paid'),
  label('second'),
  {type:'dialogue',with:'mag',lines:L(`mag: I won, and you came second. But Doyle bet on Eddie Vale, so he has lost all his money.
clyde: You beat me fairly.
> any: You beat us fairly.
> nelson: I hate losing. But you beat me fairly.
> as: driver
mag: Thank you. And you saved my life today, so I want to lend you my lucky feather. Come back and race me again some time.`),onDone:{flags:{dr_magpie_feather:true},money:60}},
  label('paid'),
  {type:'escort',key:'pickle',at:road('kansas_racetrack',-96,30),timeLimit:75,checkpoint:true,music:'tension',objective:"Doyle's men are at the only gate, and they are looking for you. Walk out beside the old lady who has won first prize for her pickles. Everybody is looking at her",onFail:{flags:{dr_doyle_saw:true}},spawn:[ped('goon','gangster','Doyle bookmaker',road('kansas_racetrack',-60,24),{behavior:'guard',weapon:'bat',count:3,spread:7}),ped('fairgoer','woman_town','Lady with a prize pickle',road('kansas_racetrack',-30,20),{count:6,spread:12,behavior:'wander'}),ped('pickle','woman_town','Mrs. Ottoline Krebs, first prize',road('kansas_racetrack',-14,26),{essential:true})],say:[...[['doyle',"I lost four hundred dollars! Find that driver! Don't let anybody out!"]],['pickle','I won first prize for my pickles! Would you carry the jar for me? It\'s heavy.'],['goon_0','Wait a minute. Let me see your face.'],['pickle','Young man, put down that bat and let us through. We\'re carrying my pickles.']]},
  jump('doyle_saw','dr_doyle_saw'),
  jump('done'),
  label('doyle_saw'),
  {type:'enter',vehicle:'any',timeLimit:40,music:'chase',objective:'Doyle has recognized you. Get into any car and drive out across the field',onFail:{heat:1}},
  jump('done'),
  label('quiet'),
  {type:'enter',vehicle:'racer',objective:'Get back into Doyle\'s Ford for the race'},
  {type:'follow',key:'magcar',path:[...TRACK,...TRACK],min:8,max:90,objective:'Hold second place behind the Magpie',music:'tension',checkpoint:true,
   say:[['bonnie',"The Magpie just waved at us, Clyde. She doesn't know what's going to happen.",{any:"The Magpie just waved at us. She doesn't know what's going to happen.",bonnie:"The Magpie just waved at us, {other}. She doesn't know what's going to happen.",floyd:"The Magpie just waved at us, like a neighbor. She doesn't know what's going to happen. I don't like this."}]],onDone:{flags:{dr_magpie_crashed:true}}},
  {type:'rescue',key:'mag',at:'dallas_hospital',failMessage:'She did not reach the hospital in time.',objective:'The Magpie has lost her wheel and crashed through the fence. Drive her to Parkland Hospital',timeLimit:320,music:'sorrow',checkpoint:true,failIf:[{dead:'mag'}],
   say:[['mag','I crashed because I lost my lucky feather. Eddie Vale stepped on it.'],['clyde',"It wasn't the feather, Mags.",{any:true,as:'driver',nelson:"It wasn't the feather, all right? Please stop talking about the feather."}],['mag','Then what was it? Do you know something about this?']]},
  {type:'dialogue',with:'voss',spawn:[res('voss','doctor','Dr. Irene Voss','irene_voss','dallas_hospital')],lines:[['voss','I can save her leg. But the knee is badly broken, and it will always hurt her.'],['bonnie','Will she be able to race again?',{any:true,blanche:"I'll pray for her, Doctor. Will she be able to race again?"}],['voss','No. She\'ll need a stick to walk.']]},
  label('done')],
 rewards:{money:30,fame:6,unlock:{flags:{dr_magpie_done:true}},opinions:{knuckles_doyle:-5}},
 medals:[{id:'fair',text:'Keep the car in good shape',test:'vehicleHealth>65'},{id:'time',text:'Finish in under 11 minutes',test:'time<660'},{id:'clean',text:'Nobody killed',test:'noKills'}],
 news:{headline:'SAW FOUND UNDER GRANDSTAND AT COUNTY FAIR',body:'The stewards are investigating the last motor race, because a saw was found under the grandstand. Mr. E. Vale, one of the drivers, says that a friend had told him he was sure to win.'},
 epilogue:'Nobody has mended the gap in the fence at turn two.'};

const m05={id:'sm_driving_05',title:'Soup',kind:'side',theme:'driving',date:'November 1932',
 giver:{name:'Big Stan Kowalski',preset:'worker',location:'joplin_quarry',resident:'stan_kowalski'},requires:{afterDay:245,heatMax:1},
 blurb:"An oil well is burning at Kilgore, and two men are trapped under it. Only an explosion can put it out. Big Stan has the nitroglycerin, and it has to be driven there without a bump.",
 setup:{hour:7,weather:'fog'},
 spawn:[res('stan','worker','Big Stan Kowalski','stan_kowalski','joplin_quarry'),ped('josef','worker','Little Josef Nowak',at('joplin_quarry',6,4),{essential:true,behavior:'follow',resident:'josef_nowak'}),car('truck','truck_flatbed',at('joplin_quarry',14,10),{health:45,color:0x5b4a30})],
 stages:[
  jump('knows','dr_met_rusk'),
  {type:'dialogue',with:'stan',lines:[['stan','A man named Jack Rusk telephoned me from Kilgore. His oil well is on fire, and two men are trapped in the cellar under it. They are alive. He can hear them knocking on a pipe.']]},
  jump('brief'),
  label('knows'),
  {type:'dialogue',with:'stan',lines:[['stan','Jack Rusk telephoned me from Kilgore. He says that you know him.'],['clyde','I know Jack Rusk. He sells shares in an oil well. What does he want now?',{any:true,st_clair:'I know Jack Rusk. He sells the same shares to everybody. What does he want now?'}],['stan','Help. His oil well is on fire, and two men are trapped in the cellar under it. They are alive. He can hear them knocking on a pipe.']]},
  label('brief'),
  {type:'dialogue',with:'stan',lines:[
   ['stan','A big explosion will blow out the fire. For this we use nitroglycerin. We call it soup. I need you to drive two crates of it to Kilgore. Do not drop it, and do not brake hard.'],
   ['bonnie','What happens if we hit a bump?',{any:true,kelly:"I'm not frightened, I'm only asking. What happens if we hit a bump?"}],['stan','It can explode and kill you. Little Josef will go with you. He has driven nitroglycerin for six years.'],
   ['josef',"There were three of us who did this job. The other two are dead. So please drive as I tell you."]]},
  {type:'interact',at:at('joplin_quarry',9,7),prompt:'Lift the crates. Slowly.',hold:5,timeLimit:40,music:'tension',onFail:{flags:{dr_quarry_dog:true}},objective:'Load the two crates of nitroglycerin before the quarry dog comes back. He likes to jump up at people',spawn:[ped('qdogman','worker','Night man, calling a dog',at('joplin_quarry',22,18),{behavior:'wander',essential:true})],say:[['qdogman','Biscuit! Come here, boy! Where has that dog gone?'],['josef','Put straw under the crates and over them, so that they cannot knock together.']]},
  {type:'enter',vehicle:'truck',objective:'Get behind the wheel of the truck',checkpoint:true},
  {type:'choice',prompt:'There are two ways to Kilgore. The men have been trapped since four this morning.',options:[
   {id:'hills',text:'The mountain road by Hot Springs: shorter, but full of bends',goto:'hills'},
   {id:'highway',text:'The highway through Dallas: smoother, but longer, and full of police',goto:'highway'}]},
  label('hills'),
  {type:'goto',at:'fayetteville_store',radius:22,inVehicle:true,timeLimit:215,failMessage:'The men in the cellar could not wait so long.',objective:"Take the hill road south to Brown's Grocery",failIf:[{vehicleDestroyed:'truck'}],
   say:[['josef',"On the left there is a cliff, and on the right there is rock. Please stay in the middle."],['bonnie',"I'm frightened, Clyde. Please go slower.",{any:"I'm frightened. Please go slower.",bonnie:"I'm frightened, {other}. Please go slower.",kelly:"I'd like to get out and walk to Kilgore, please.",blanche:"I'm frightened, so I'm praying. Please go slower.",ma_barker:"I'm too old for roads like this. Please go slower.",nelson:"I hate driving slowly! But I don't want to be blown up, so I'll go slower."}]]},
  {type:'goto',at:'hot_springs',radius:24,inVehicle:true,timeLimit:95,checkpoint:true,objective:'Drive to Hot Springs. Go gently through the bends',failMessage:'The men in the cellar could not wait so long.',failIf:[{fragile:'truck',label:'Shaking',message:'The nitroglycerin has exploded.'},{vehicleDestroyed:'truck'}],
   say:[['josef','The crates are getting too warm. When nitroglycerin is warm, it explodes more easily. We must stop and cool it.']]},
  {type:'interact',at:'hot_springs',prompt:'Wrap the crate in wet towels from the bathhouse',hold:0,objective:'Cool the crate down'},
  {type:'chase',key:'truck',distance:12,path:['kilgore_saloon'],checkpoint:true,music:'chase',objective:'Two boys have stolen the truck while you were in the bathhouse. Take any car and get alongside them, but do not hit the truck',failIf:[{vehicleDestroyed:'truck'}],
   spawn:[ped('dub','drifter','Dub Tansley',road('hot_springs',44,14),{essential:true,behavior:'drive'}),car('truck','truck_flatbed',road('hot_springs',46,14),{driver:'dub',health:45,color:0x5b4a30}),car('loaner','ford_model_a',road('hot_springs',14,12),{color:0x26303a})],
   say:L(`josef: The truck is gone!
clyde: Who took it?
> any
josef: Two boys. They must think that there is whiskey under the cover.
bonnie: So they don't know that it could explode?
> any
josef: No. And they are driving very fast.`)},
  {type:'dialogue',with:'dub',checkpoint:true,lines:L(`dub: We've got your truck, and you can't have it back! What's in the crates, whiskey?
josef: No! It is nitroglycerin!
dub: What's that?
josef: It explodes if you shake it!
Lonnie Tansley: (From the back.) Dub, stop the truck! I'm sitting on the crates!
clyde: Stay where you are, son. Don't move. Dub, slow down.
> any
dub: How do I stop without shaking it?
josef: Take your foot off the gas, and let the truck roll until it stops. Do not touch the brake.`)},
  {type:'enter',vehicle:'truck',objective:'Get into the truck when Dub has climbed out',spawn:[ped('dub','drifter','Dub Tansley',{spawn:'truck',dx:4,dz:2},{behavior:'cower',essential:true}),ped('lonnie','drifter','Lonnie Tansley',{spawn:'truck',dx:5,dz:4},{behavior:'cower',essential:true})]},
  jump('last'),
  label('highway'),
  {type:'goto',at:'stringtown_dance',radius:28,inVehicle:true,timeLimit:270,failMessage:'The men in the cellar could not wait so long.',objective:'Take the highway south to Stringtown',failIf:[{vehicleDestroyed:'truck'}],
   say:[['josef','This road is smooth. But I think that there is a police checkpoint at Stringtown.']],spawn:[ped('check_a','deputy','Deputy Orland Pike',road('stringtown_jail',10,14),{behavior:'guard',weapon:'shotgun'}),car('checkcar','ford_police',road('stringtown_jail',16,18))]},
  {type:'goto',at:road('stringtown_jail',10,14),radius:9,objective:'Stop at the police checkpoint. Do not brake hard',checkpoint:true,failIf:[{fragile:'truck',label:'Shaking',message:'The nitroglycerin has exploded.'},{vehicleDestroyed:'truck'}]},
  {type:'dialogue',with:'check_a',lines:[['check_a',"Stop there. What's in the back of that truck?"],['josef','Nitroglycerin.'],['check_a',"Don't make jokes with me. Open it up."],['bonnie',"It's true, officer. There's an oil well on fire at Kilgore, and this will put it out. Please don't bang on the side.",{any:true,nelson:"It's true! There's an oil well on fire at Kilgore, and this will put it out. If you want to open that crate, wait until I'm a mile away!",dillinger:"He isn't joking, officer. There's an oil well on fire at Kilgore, and this will put it out. You can open it if you like, but I wouldn't."}],['check_a',"Then get that truck away from here! Drive on, slowly! Vernon, move our car out of their way!"]]},
  {type:'goto',at:road('dallas',0,0),radius:35,inVehicle:true,timeLimit:220,checkpoint:true,failMessage:'The men in the cellar could not wait so long.',objective:'Drive gently through Dallas. The nitroglycerin must not be shaken',failIf:[{fragile:'truck',label:'Shaking',message:'The nitroglycerin has exploded.'},{vehicleDestroyed:'truck'},{heatAbove:3}],say:[['clyde',"I've never driven through Dallas this slowly. I hope that nobody recognizes us.",{any:"I've never driven through Dallas this slowly.",nelson:"I've never driven this slowly in my life. A milk wagon just passed me!"}]]},
  label('last'),
  {type:'goto',at:'kilgore_field',radius:34,inVehicle:true,timeLimit:170,checkpoint:true,failMessage:'The men in the cellar could not wait so long.',objective:'Reach the burning well at Kilgore',music:'tension',failIf:[{vehicleDestroyed:'truck'}],
   say:[['bonnie','I can see a light over there. Is the sun coming up?',{any:true}],['josef','No, that is the fire at Kilgore.']],
   spawn:[res('rusk','man_town','Jack Rusk','jack_rusk',at('kilgore_field',22,22)),ped('hand','worker','Roughneck',at('kilgore_field',14,18),{count:4,spread:7,behavior:'work'}),ped('trap_a','worker','Lew Mayhew',at('kilgore_field',-8,-6),{behavior:'cower',essential:true}),ped('trap_b','worker','Ansel Poe',at('kilgore_field',-10,-4),{behavior:'cower',essential:true})]},
  {type:'dialogue',with:'rusk',lines:[
   ['rusk',"Thank God you're here. I struck oil yesterday, more than anybody else in the county, and then the well caught fire. I'm losing a hundred dollars every minute."],
   ['clyde','What about the two men in the cellar?',{any:true,floyd:"I don't care about your money, Rusk. What about the two men in the cellar?",ma_barker:'Those two men have mothers, Mr. Rusk. What about them?'}],['rusk',"The cellar door is jammed. It would take ten minutes to dig them out, right beside the fire, and the well could blow up while you do it. If we set off the nitroglycerin now, I save the well, but those men will die."],
   ['josef','They have stopped knocking. They heard our truck, so they think that somebody is coming for them.']]},
  {type:'choice',prompt:"The nitroglycerin will put out the fire. It will also bring down the cellar on the two men.",checkpoint:true,options:[
   {id:'dig',text:'Dig them out first',goto:'dig',effects:{flags:{dr_well_dug:true},sympathy:8}},
   {id:'blow',text:'Set off the nitroglycerin now, for $350, and let the men die',goto:'blow',effects:{flags:{dr_well_blown:true},money:350,sympathy:-14}}]},
  label('dig'),
  {type:'interact',at:at('kilgore_field',-8,-3),prompt:'Lever the cellar door',hold:6,timeLimit:60,failMessage:'The fire has reached the cellar.',objective:'Break open the cellar door beside the fire',music:'chase',say:[['bonnie',"Josef, move the truck back! It's getting too hot!",{any:true,ma_barker:"Josef, it's getting too hot! Move that truck back this minute!"}]]},
  {type:'rescue',key:'trap_a',at:at('kilgore_field',24,24),failMessage:'The fire has reached the cellar.',objective:'Drag Lew Mayhew clear',timeLimit:60},
  {type:'rescue',key:'trap_b',at:at('kilgore_field',26,22),objective:'Go back for Ansel Poe',timeLimit:45,onFail:{flags:{dr_ansel_lost:true},sympathy:-3},say:[['josef','The well is going to blow up! Get away from it!']]},
  label('blow'),
  {type:'plant',item:'dynamite',at:at('kilgore_field',-10,-8),fuse:9,objective:'Put the nitroglycerin at the wellhead and run',music:'tension'},
  {type:'survive',seconds:11,objective:'Take cover and wait for the explosion'},
  {type:'cutscene',title:'Quiet',shots:[shot(at('kilgore_field',20,20),[5,1.6,6],at('kilgore_field',-10,-8),6,[['rusk',"The fire is out! You've saved the well!"]],{fov:48,move:[-1,.4,-1]})]},
  jump('mourn','dr_well_blown'),
  jump('one','dr_ansel_lost'),
  {type:'dialogue',with:'rusk',lines:[['rusk',"I would have let those two men die to save my well. I'm glad that you didn't let me."],['josef','In six years this is the first time that everybody goes home alive.'],['rusk','Clem Yoder owns a sixteenth of this well. It\'s worth a lot of money now. I\'ll go to Boise City and tell him myself.']],onDone:{flags:{dr_yoders_rich:true}}},
  jump('done'),
  label('one'),
  {type:'dialogue',with:'josef',lines:L(`josef: We saved Lew Mayhew. The other man died.
bonnie: What was his name?
> any
josef: Ansel Poe. Lew says that they had only one ladder. Ansel let Lew climb it first, because Lew has a child.
rusk: I'll name the well after Ansel Poe, and I'll send his family a share of the oil money. The Yoders will get their sixteenth, too.`),onDone:{flags:{dr_yoders_rich:true,dr_poe_well:true}}},
  jump('done'),
  label('mourn'),
  {type:'dialogue',with:'josef',lines:[['josef','You keep the money. I do not want any of it. I will tell Stan what we did here.'],['bonnie','What were the names of the two men?',{any:true,floyd:'I want to remember those two men. What were their names?'}],['josef','Lew Mayhew and Ansel Poe. They were alive when we came, and we killed them.']],onDone:{opinions:{stan_kowalski:-35}}},
  label('done')],
 rewards:{money:160,fame:5,items:{salve:3},opinions:{stan_kowalski:18,jack_rusk:15},places:{kilgore_field:{open:true}},unlock:{weapons:['dynamite'],flags:{dr_soup_done:true,dr_josef_friend:true}}},
 medals:[{id:'gentle',text:'Bring the truck through almost undamaged',test:'vehicleHealth>80'},{id:'time',text:'Finish in under 11 minutes',test:'time<660'},{id:'whole',text:'Not hurt once',test:'noDamage'}],
 news:{headline:'KILGORE GUSHER SNUFFED BY MYSTERY HAULERS',body:'The Rusk well at Kilgore, which had burned for nine hours, was put out yesterday with nitroglycerin. It had been brought from Joplin by road. The names of the drivers are not known.'},
 epilogue:'Little Josef opened a small bakery in Joplin that winter. He bakes before dawn, and he still works at the quarry by day.'};

const m06={id:'sm_driving_06',title:'Midnight on the Border Station',kind:'side',theme:'driving',date:'December 1932',
 giver:{name:'Moses Tate',preset:'man_town',location:'dallas_barber',resident:'moses_tate'},requires:{afterDay:275,heatMax:2},
 blurb:"At midnight Lila Fontaine will sing one song on the border radio station, live. The police have arrested her saxophone player, and she needs somebody to drive her there.",
 setup:{hour:22.5,weather:'clear'},
 spawn:[res('moses','man_town','Moses Tate','moses_tate',at('dallas_barber',1,1),{behavior:'work'})],
 stages:[
  {type:'dialogue',with:'moses',lines:[
   ['moses',"Do you know Lila Fontaine, the singer at the Jazz Hall? Tonight at midnight the border radio station will let her sing one song. People can hear that station from Canada to Cuba."],
   ['bonnie','That could make her famous, Moses!',{any:'That could make her famous!',st_clair:'That could make her famous! In Harlem I know singers who have waited years for a chance like that.'}],
   ['moses',"Yes, but a man called Vance Cutter wants to stop her. He says that he owns her songs. An hour ago he had two of Captain Teller's policemen arrest Deacon Shaw, who plays the saxophone for her."],
   ['clyde','I can play the saxophone a little. And I can drive her there.',{any:'Somebody else can play the saxophone. And Lila needs a driver.',clyde:'I can play the saxophone a little. And I can drive her there.',nelson:'I can drive her there. And how hard can a saxophone be? You blow in it.',kelly:'I can drive her there. And I learned the clarinet at college.',blanche:'Somebody else can drive her. I learned to play the organ at Sunday school, so maybe I can play a saxophone.',dillinger:"I can drive her there fast. I've never played a saxophone, but I'll try."}],['moses','Good. You can borrow a saxophone from Sol Adler at the pawn shop. Then pick up Lila at the Jazz Hall.']]},
  {type:'goto',at:'dallas_pawn',radius:9,onFoot:true,objective:"Get a saxophone from Sol Adler at the pawn shop",spawn:[res('sol','man_town','Sol Adler','sol_adler',at('dallas_pawn',1,-1),{behavior:'work'}),pick('horn','saxophone',at('dallas_pawn',-2,-4),"Deacon Shaw's saxophone")]},
  {type:'dialogue',with:'sol',lines:[['sol',"You need a saxophone? I have Deacon Shaw's own one here. He pawns it every Monday and buys it back every Friday."],['sol','You can borrow it for nothing, because it\'s for Lila. But bring it back without any new dents.']]},
  {type:'collect',keys:['horn'],objective:'Take the saxophone'},
  {type:'goto',at:'dallas_jazz',radius:14,objective:'Pick up Lila at the stage door',checkpoint:true,spawn:[
    res('lila','woman_town','Lila Fontaine','lila_fontaine','dallas_jazz',{behavior:'follow'}),
    ped('cutter','gangster','Vance Cutter',road('dallas_jazz',30,16),{behavior:'drive',weapon:'revolver'}),car('cutcar','packard',road('dallas_jazz',32,16),{driver:'cutter',color:0x4a1020})]},
  {type:'dialogue',with:'lila',lines:[['lila',"Are you the driver? You're Clyde Barrow! Moses told me that he would find somebody quiet.",{any:"Are you the driver? I know what you do for a living! Moses told me that he would find somebody quiet.",st_clair:"Are you the driver? You're Madame St. Clair, from New York! Moses told me that he would find somebody quiet."}],['bonnie','He needed somebody fast, Miss Fontaine. We have to be there by midnight.',{any:true,kelly:'Nobody will hear a word from me, Miss Fontaine. But we have to hurry, to be there by midnight.'}],['lila',"Then we should leave now. That's Vance Cutter in the Packard across the street, and he'll follow us."]]},
  {type:'enter',vehicle:'any',objective:'Get Lila into the car'},
  {type:'lose',key:'cutcar',distance:170,objective:"Lose Vance Cutter's Packard",music:'chase',checkpoint:true,failIf:[{dead:'lila'}],
   say:[['Vance Cutter',"Stop that car! Lila Fontaine belongs to me!"],['lila',"He says that I signed a contract with him six years ago. I never did."]]},
  {type:'goto',at:'radio_mast',radius:26,inVehicle:true,timeLimit:330,failMessage:'It is midnight, and the program has begun without Lila.',objective:'Reach the Border Radio Station before midnight',music:'tension',checkpoint:true,failIf:[{dead:'lila'}],
   say:[['lila','Can you really play the saxophone?',{any:'Can anybody here really play the saxophone?'}],['clyde','Well enough to play one song.',{any:true,nelson:"Well enough to play one song. If anybody laughs at me, he'll be sorry."}],['bonnie',"I can see the red lights on the radio mast. We're nearly there.",{any:true,floyd:"I can see the red lights on the radio mast. A farmer could find his way home by those from miles away. We're nearly there."}]],
   spawn:[ped('crail','banker','Hobart Crail',at('radio_mast',2,1),{role:'manager'}),ped('tech','worker','Sparks Delgado',at('radio_mast',-3,-2),{behavior:'work',resident:'sparks_delgado'})]},
  jump('sparky','dr_clock_radio'),
  jump('booth'),
  label('sparky'),
  {type:'dialogue',with:'tech',lines:[['tech',"You're the people who asked me for the right time, for Mrs. Yoder! I'm glad to see you again. Be careful with my boss, Mr. Crail. He only cares about the company that pays for the show."]]},
  label('booth'),
  {type:'dialogue',with:'crail',checkpoint:true,lines:[
   ['crail',"Welcome, Miss Fontaine. There is one small change. The company that pays for this show doesn't want a black singer on its show. So you will stand behind a curtain, and I will announce you as Miss Betty Vance, from Cincinnati."],
   ['lila','Who is Betty Vance?'],['crail',"She doesn't exist. We have a photograph of a white girl that we send to the listeners."],
   ['bonnie',"But it's Lila's voice! You can't give somebody else's name!",{any:true,st_clair:"But it's Lila's voice! I've heard men like you say that all my life, Mr. Crail. You can't take her name away from her!",ma_barker:"But it's Lila's voice! That's a lie, young man, and you should be ashamed of it!",nelson:"But it's Lila's voice! Say her name, or I'll make you say it!"}]]},
  {type:'choice',prompt:"It is four minutes to midnight. Which name will the radio announce?",options:[
   {id:'lila',text:"Let Lila talk to Mr. Crail herself",goto:'lila',effects:{flags:{dr_lila_name:true},sympathy:6}},
   {id:'gun',text:'Point a gun at Mr. Crail until he agrees to say Lila\'s name',goto:'gun',effects:{flags:{dr_lila_name:true,dr_radio_heldup:true},heat:1.5}},
   {id:'curtain',text:'Agree to the false name and take $150',goto:'curtain',effects:{flags:{dr_lila_curtain:true},money:150,sympathy:-5}}]},
  label('lila'),
  {type:'dialogue',with:'lila',lines:[
   ['lila',"Mr. Crail, I saw your telephone switchboard when I came in. You have thirty lines, and nobody is calling. Your listeners are bored with this station."],
   ['lila',"If you announce me as Lila Fontaine, I'll sing, and people will call. If you don't, I'll go home, and you'll have no show at midnight."],
   ['tech',"She's right, Mr. Crail. Nobody has called us since Thanksgiving."],['crail','All right. I\'ll announce you as Lila Fontaine.']]},
  jump('air'),
  label('gun'),
  {type:'hold_up',key:'crail',objective:'Hold up the station manager'},
  {type:'dialogue',with:'lila',lines:[['lila',"You didn't have to use a gun. I could have talked him into it."],['bonnie',"I'm sorry, Lila. There wasn't much time.",{any:"I'm sorry. There wasn't much time.",nelson:'My way was faster.',kelly:"I'm sorry. I don't really like guns either, but there wasn't much time."}],['lila',"Put that gun away now, please. I have to sing."]],onDone:{opinions:{lila_fontaine:-6}}},
  jump('air'),
  label('curtain'),
  {type:'dialogue',with:'lila',lines:[['lila',"I've had to sing behind a curtain before. But I thought that you were on my side."]],onDone:{opinions:{lila_fontaine:-25}}},
  label('air'),
  {type:'minigame',game:'sax',opts:{song:'deep_ellum_lament',difficulty:2},objective:'Play the saxophone while Lila sings',music:null,say:[['tech','We\'re on the air in ten seconds. Please be quiet, because the microphone picks up everything.']]},
  {type:'defend',at:'radio_mast',seconds:34,objective:'Vance Cutter\'s men have come to cut the power line. Keep them away while Lila sings',music:'shootout',checkpoint:true,waves:[
    {delay:2,spawn:[ped('cut_a','gangster',"Cutter's man",road('radio_mast',45,20),{count:3,spread:6,behavior:'hostile',weapon:'revolver'})]}],
   say:[['tech','Keep those men away from the building! The listeners can hear the shooting!']]},
  {type:'interact',at:at('radio_mast',-6,-9),prompt:'Crank the spare generator',hold:12,timeLimit:55,checkpoint:true,objective:'Cutter\'s men have cut the power line. Turn the crank of the spare generator and do not stop. If there are more of you, the others keep the men away',onFail:{flags:{dr_lila_cut:true}},
   spawn:[ped('cut_b','gangster',"Cutter's man",road('radio_mast',-45,24),{count:2,spread:5,behavior:'hostile',weapon:'shotgun'})],
   say:L(`tech: It's working! She's still on the air! Keep turning!
Vance Cutter: Stop that song! I own it! I have a contract!`)},
  jump('cut','dr_lila_cut'),
  jump('fame','dr_lila_name'),
  {type:'dialogue',with:'tech',lines:[['tech','All thirty lines are ringing. Everybody wants to know who Betty Vance is.'],['lila','Betty Vance doesn\'t exist. That was me, and they\'ll never know it.']]},
  jump('done'),
  label('cut'),
  {type:'dialogue',with:'tech',lines:L(`tech: We lost the power, and the song stopped in the middle. But look at the switchboard! Everybody is calling to ask how it ends.
lila: Do these telephones all work?
tech: Yes, all thirty.
lila: Then connect them to me, one at a time. I'll sing them the end of it.`)},
  jump('done'),
  label('fame'),
  {type:'dialogue',with:'tech',lines:[['tech','All thirty lines are ringing! There\'s a lady calling from Canada, and a ship at sea that wants to hear it again. They\'re asking for the singer\'s name.'],['lila',"Tell them that it's Lila Fontaine, and spell it for them."]],onDone:{flags:{dr_lila_famous:true}}},
  label('done')],
 rewards:{money:60,fame:6,opinions:{moses_tate:15,lila_fontaine:15,sol_adler:5},unlock:{flags:{dr_border_song_done:true}}},
 medals:[{id:'time',text:'Finish in under 13 minutes',test:'time<780'},{id:'clean',text:'Nobody killed',test:'noKills'},{id:'whole',text:'Not hurt once',test:'noDamage'}],
 news:{headline:'BORDER STATION SWITCHBOARD FAILS UNDER CALLS',body:'So many listeners telephoned the border station after a midnight song that its switchboard broke down. Some complained that they had heard gunfire. Most asked for the song to be played again.'},
 epilogue:'The Jazz Hall has bought a radio for the bar, so that people can hear Lila\'s song.'};

const m07={id:'sm_driving_07',title:'Sister Odessa Learns to Drive',kind:'side',theme:'driving',date:'February 1933',
 giver:{name:'Sister Odessa',preset:'woman_town',location:'gibsland_church',resident:'sister_odessa'},requires:{afterDay:340,heatMax:2},
 blurb:"The Mount Zion church has bought a truck. Sister Odessa wants to learn to drive it before dark, and she will not say why.",
 setup:{hour:17,weather:'cloudy'},
 spawn:[res('odessa','woman_town','Sister Odessa','sister_odessa','gibsland_church'),car('ziontruck','truck_flatbed',road('gibsland_church',14,12),{color:0x2f4a3a,driver:'odessa'})],
 stages:[
  {type:'dialogue',with:'odessa',lines:[
   ['odessa',"I'm Sister Odessa, from this church. We've bought a truck, but nobody here can drive it. Can you drive?"],['clyde',"Yes, ma'am.",{any:true,nelson:'Can I DRIVE? Lady, I drive for a living!',ma_barker:'No. But I know how it ought to be done.'}],
   ['odessa',"Then please teach me. I have to be able to drive it by the time it gets dark."],
   ['bonnie','Why does it have to be today?',{any:true}],['odessa',"I'll tell you when I can drive. Which pedal do I press first?"]]},
  {type:'enter',vehicle:'any',objective:'Get in your car and follow Sister Odessa. Leave some space'},
  {type:'follow',key:'ziontruck',path:['gibsland_store','gibsland_cafe','cole_house'],min:9,max:60,objective:'Follow Sister Odessa while she practises, and do not get in her way',music:'town',checkpoint:true,
   say:[['odessa',"It's moving! I'm driving!"],['clyde','Turn left, Sister! Left!',{any:true,nelson:"Turn LEFT! There's a TREE!"}],['odessa',"I'm trying! This wheel is heavy!"],['bonnie','She has knocked down that gatepost.',{any:true}],['clyde',"But she didn't stop. Now change to second gear, Sister!",{any:true,if:{party:2}}]]},
  {type:'dialogue',with:'odessa',checkpoint:true,lines:[
   ['clyde',"You stalled the engine four times, but you're driving, Sister.",{any:true,nelson:"You stalled the engine four times, and I nearly lost my temper. But you're driving, Sister."}],['odessa',"Thank you. Now teach me to drive with the headlamps off."],
   ['clyde','Why would you want to drive with the headlamps off?',{any:true,kelly:'On that road, in the dark? Why would you want to drive with the headlamps off?'}],
   ['odessa',"Two families are being held at the Piney Woods lumber mill. They owe the owner, Mr. Rourke, thirty dollars. He writes new debts in his book every payday, so they can never pay it off. If they try to leave, he sends men with dogs after them. That's against the law, but the deputy is his friend."],
   ['bonnie','And you want to bring them out tonight, in the truck? By yourself?',{any:true,ma_barker:"You're as stubborn as I am, Sister. You want to bring them out tonight, by yourself, after one lesson?",st_clair:'And you want to bring them out tonight, by yourself? I admire you, Sister. But you need help.'}],['odessa',"Yes. But now that I've met you, I hope that you'll come with me."]]},
  {type:'wait',seconds:14,hour:20.5,objective:'Sit with Sister Odessa until it is dark',music:'romance',checkpoint:true,say:L(`odessa: We have to wait until it's dark. My mother was a slave, and she ran away at night. She told me that the waiting was the hardest part.
bonnie: Are you frightened, Sister?
> any
odessa: Yes, I am. But those families are expecting me, so I'm going.`)},
  {type:'choice',prompt:"It is dark now. How do you want to do this?",options:[
   {id:'quiet',text:'Bring out the two families quietly, without waking the dogs',goto:'quiet',effects:{flags:{dr_mill_quiet:true}}},
   {id:'book',text:"Steal Mr. Rourke's debt book first. Without it he cannot prove that anybody owes him money",goto:'book',effects:{flags:{dr_mill_book:true},sympathy:6}}]},
  label('book'),
  {type:'goto',at:'lumber_mill',radius:45,objective:'Drive to the Piney Woods Lumber Mill',checkpoint:true,spawn:[
    ped('hand_a','guard','Night rider',at('lumber_mill',16,12),{behavior:'guard',weapon:'shotgun'}),ped('hand_b','guard','Night rider',at('lumber_mill',-20,14),{behavior:'wander',weapon:'rifle'}),
    pick('book','commissary_book',at('lumber_mill',2,-2),'The commissary book')]},
  {type:'collect',keys:['cm_top','cm_back','cm_barrel'],timeLimit:80,music:'tension',objective:"The debt book is in Mr. Rourke's desk, in the mill's store. Keep the two storemen busy: ask for things from the top shelf, from the back and from the bottom of the barrel",onFail:{heat:1},spawn:[{key:'cm_top',type:'pickup',item:'work_boots',label:'Child\'s shoes, from the top shelf',at:at('lumber_mill',5,-4),quest:true},{key:'cm_back',type:'pickup',item:'lantern',label:'A lamp, from the back of the store',at:at('lumber_mill',-3,-6),quest:true},{key:'cm_barrel',type:'pickup',item:'crackers',label:'The last crackers in the barrel',at:at('lumber_mill',1,3),quest:true}],say:L(`hand_a: Are these the shoes that you want?
bonnie: Do you have them in brown?
> any
hand_a: Those are brown.
bonnie: Then I'd like to see them in black. And a lamp, please, from the back.
> any`)},
  {type:'minigame',game:'lockpick',opts:{difficulty:2},objective:"Pick the lock of Mr. Rourke's desk"},
  {type:'collect',keys:['book'],objective:'Take the debt book',say:[['bonnie',"He charged them four dollars for a child's shoes. They cost one dollar in town. He even charged a family for a coffin.",{any:true,floyd:"He charged them four dollars for a child's shoes. They cost one dollar in town. My father had to sign a book like this one.",st_clair:"He charged them four dollars for a child's shoes. They cost one dollar in town. My own business is against the law, but I've never cheated poor people like this."}],['clyde','How many people are in the book?',{any:true,if:{party:2}}],['bonnie','Fifty-two. None of them will owe him anything now.',{any:true,if:{party:2}}]]},
  label('quiet'),
  {type:'goto',at:road('lumber_mill',60,30),radius:18,inVehicle:true,objective:'Meet Sister Odessa\'s truck on the logging road below the mill. Keep your headlamps off',music:'tension',checkpoint:true,spawn:[
    ped('ephraim','farmer','Ephraim Cole',road('lumber_mill',64,34),{essential:true}),ped('viney','woman_town','Viney Cole',road('lumber_mill',66,36),{essential:true}),ped('kin','farmer','Family from the mill camp',road('lumber_mill',68,34),{count:4,spread:4})]},
  {type:'dialogue',with:'ephraim',lines:[['ephraim','Sister Odessa told us that she would bring help. She said that you would come in a fast car.'],['bonnie',"Yes, that's us. We're here to get you out. Please get on the truck, quickly.",{any:"Never mind that. We're here to get you out. Please get on the truck, quickly.",kelly:"She didn't tell you my name? I'll tell you later. We're here to get you out. Please get on the truck, quickly."}],['ephraim',"I've wanted to leave this place for nine years."],['viney',"Ephraim, help me with the baby. I can see a lamp by the saws. Somebody is coming."]]},
  {type:'lose',key:'ridercar',distance:170,objective:'Mr. Rourke\'s men are coming. Make them follow you instead of the truck, and then lose them',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'ziontruck'}],spawn:[
    ped('rourke','gangster','Mr. Dabney Rourke',road('lumber_mill',14,24),{behavior:'drive',weapon:'shotgun'}),car('ridercar','chevrolet_confederate',road('lumber_mill',16,26),{driver:'rourke',color:0x4a4436})],
   say:[['clyde','Turn our headlamps on and blow the horn. If they chase us, Sister Odessa can get away.',{any:true,dillinger:'Turn our headlamps on and blow the horn. Men like that always chase the car that they can see, so Sister Odessa can get away.'}],['bonnie',"It's working! They're all following us!",{any:true,kelly:"It's working! They're all following us! Oh no, they're all following us!"}]]},
  {type:'escort',key:'ziontruck',at:'shreveport_docks',objective:"Catch up with Sister Odessa and protect the truck as far as the Red River Docks",checkpoint:true,failIf:[{vehicleDestroyed:'ziontruck'}],
   say:[['clyde',"She's driving very well now.",{any:true,nelson:"Look how she took that bend! I couldn't have done it better myself."}],['bonnie','She learned it all today.',{any:true,if:{party:2}}]],
   spawn:[res('remy','drifter','Remy Thibodeaux','remy_thibodeaux','shreveport_docks')]},
  {type:'dialogue',with:'remy',lines:[['remy',"Are these the people for my boat? I'll take them up the river. There's a man at the rail yard near Shreveport who will give them work. He pays every Friday, in cash."],['viney',"Did you hear that, Ephraim? They pay in cash, and we can keep it."],['odessa',"Get on the boat now, before Mr. Rourke finds us. God bless you."]]},
  jump('burn','dr_mill_book'),
  {type:'dialogue',with:'odessa',lines:[['odessa',"There are five more families at that mill. I'm going back for them next week."],['clyde','You only learned to drive today, Sister.',{any:true,nelson:'But you stalled the engine four times today, Sister!'}],['odessa',"Then I have a week to practice."]],onDone:{flags:{dr_mill_again:true}}},
  jump('done'),
  label('burn'),
  {type:'interact',at:'shreveport_docks',prompt:'Put the commissary book in the fire barrel',hold:0,objective:'Burn the book',say:[['ephraim',"Please let me burn it. My family's debt is in there, on page nineteen."]]},
  {type:'dialogue',with:'odessa',lines:[['odessa',"Now nobody at that mill owes Mr. Rourke anything. I'm going to drive back and tell them all that they can leave."],['bonnie','Are you going to drive there by yourself?',{any:true,blanche:"I'd be afraid for you, Sister. Are you going to drive there by yourself?"}],['odessa',"Yes. And this time I'll have the headlamps on."]],onDone:{flags:{dr_mill_empty:true},places:{lumber_mill:{boarded:true}}}},
  label('done')],
 rewards:{money:10,fame:3,items:{red_beans:2},opinions:{sister_odessa:25,remy_thibodeaux:8},unlock:{flags:{dr_odessa_drives:true}}},
 medals:[{id:'quiet',text:'Nobody killed',test:'noKills'},{id:'steady',text:'Keep your own car in good shape',test:'vehicleHealth>60'},{id:'time',text:'Finish in under 17 minutes',test:'time<1020'}],
 news:{headline:'GIBSLAND CHURCH ACQUIRES MOTOR TRUCK',body:"The Mount Zion church now has a motor truck, driven by one of its own sisters. Sheriff A. Kern met it on the Sailes road. He says that it has knocked down his gatepost, but that he will not complain."},
 epilogue:"By summer Sister Odessa could change a tire in six minutes."};

const m08={id:'sm_driving_08',title:'The Southbound Bus',kind:'side',theme:'driving',date:'May 1933',
 giver:{name:'Nell Ortega',preset:'woman_town',location:'west_dallas_store',resident:'nell_ortega'},requires:{afterDay:425,heatMax:2},
 blurb:"The county is putting people with Mexican names on a bus and sending them to Mexico, even if they were born here. Nell Ortega's brother is on that bus.",
 setup:{hour:15,weather:'clear'},
 spawn:[res('nell','woman_town','Nell Ortega','nell_ortega',at('west_dallas_store',1,1),{behavior:'work'})],
 stages:[
  {type:'dialogue',with:'nell',lines:[
   ['nell',"I need your help, Clyde. Your mother owes me four dollars for groceries, and I've never asked her for it. Now I'm asking you for a favor instead.",{any:"I need your help. I've sold Cumie Barrow groceries on credit for years, so I hope that a friend of hers will do me a favor.",clyde:"I need your help, Clyde. Your mother owes me four dollars for groceries, and I've never asked her for it. Now I'm asking you for a favor instead.",buck:"I need your help, Buck. Your mother owes me four dollars for groceries, and I've never asked her for it. Now I'm asking you for a favor instead.",blanche:"I need your help, Blanche. Your mother-in-law owes me four dollars for groceries, and I've never asked her for it. Now I'm asking you for a favor instead."}],['clyde','What happened, Nell?',{any:true,ma_barker:"Sit down first, Nell. You're shaking. What happened?"}],
   ['nell',"They've arrested my brother Tomás, at the mine in Joplin, with eleven other men. They have Mexican names, so the county is sending them to Mexico. A bus will take them to Union Terminal, and from there they go by train to the border."],
   ['bonnie','But Tomás was born here, in Dallas!',{any:true,floyd:"But Tomás was born here! They can't send a man out of his own country!"}],['nell',"Yes, on Eagle Ford Road. I was there. There's a paper that proves it. Pastor Greer keeps it in the chapel for me. If you show it to them, they have to let him go."]]},
  {type:'goto',at:'west_dallas_church',radius:9,onFoot:true,objective:'Get Tomás\'s birth paper from Pastor Greer at the chapel',spawn:[res('greer','preacher','Pastor Eli Greer','eli_greer',at('west_dallas_church',1,-2))]},
  {type:'dialogue',with:'greer',lines:[['greer',"It's under the third floorboard from the stove. After the flood of 1908, a lot of people asked me to keep their papers safe."],['greer',"Take it. And when you find the man who arrested Tomás, please show him the paper first. Don't use a gun unless you must."]]},
  {type:'collect',keys:['tomas_paper'],objective:"Find Tomás Ortega's birth paper, under the third board from the stove",spawn:[{key:'tomas_paper',type:'pickup',item:'registered_mail',label:'Birth paper, in a tobacco tin',at:at('west_dallas_church',0,-4),quest:true}],say:[['bonnie',"'Tomás Ortega, a son, born in Dallas County, Texas.' This proves that he's an American.",{any:true}]]},
  {type:'goto',at:'stringtown_dance',radius:40,inVehicle:true,timeLimit:260,failMessage:'The bus has gone through Stringtown.',objective:'Get to Stringtown before the bus comes through',music:'tension',checkpoint:true,
   say:[['clyde',"The bus left Joplin at three o'clock. It has to come down this highway to get to Dallas, so we'll wait for it at the dance platform.",{any:true,nelson:"The bus left Joplin at three o'clock. It has to come down this highway to get to Dallas, so we'll wait at the dance platform. A bus can't get away from me."}]],
   spawn:[ped('busdrv','man_town','Bus driver',road('stringtown_dance',10,-150),{behavior:'drive'}),car('bus','bus',road('stringtown_dance',10,-154),{driver:'busdrv',color:0x3c5a3a}),
    ped('tripp','banker','Mr. Gordon Tripp',road('stringtown_dance',14,-150),{role:'county agent'}),ped('tomas','worker','Tomás Ortega',road('stringtown_dance',12,-158),{essential:true,behavior:'sit',resident:'tomas_ortega'}),ped('rider','worker','Miner',road('stringtown_dance',16,-160),{count:5,spread:3,behavior:'sit'})]},
  {type:'chase',key:'bus',distance:200,path:['stringtown_dance','love_field','dallas','dallas_station'],objective:'Catch the bus and force it over before Union Terminal',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'bus'},{dead:'tomas'}],
   say:[['bonnie',"Drive alongside, Clyde! I'll wave at the driver to stop!",{any:'Get alongside, and wave at the driver to stop!',bonnie:"Drive alongside, {other}! I'll wave at the driver to stop!",nelson:'Get ALONGSIDE! Get closer! Make him stop!'}],['clyde',"If he won't stop, show him the shotgun!",{any:true,if:{party:2},dillinger:"If he won't stop, show him the shotgun! But don't shoot, he's only the driver!"}]]},
  {type:'dialogue',with:'tripp',checkpoint:true,lines:[
   ['tripp',"You can't stop this bus! These men are going to Mexico of their own free will. They all signed a paper."],['Tomás Ortega','They told me that I was signing for my pay!'],
   ['bonnie',"This is Tomás Ortega's birth paper. He was born in Dallas County, so he's an American. You have to let him go.",{any:true,st_clair:"This is Tomás Ortega's birth paper. He was born in Dallas County, so he's an American. I came to this country with papers of my own, sir, and I know that this one is good. You have to let him go."}],
   ['tripp',"That paper seems to be in order. You may take him. But I was told to send twelve men, so I will have to arrest another one in Dallas."],
   ['clyde',"You'd arrest somebody else, just to have twelve? What about the men on this bus?",{any:true,floyd:"You talk about them as if they were cattle! You'd arrest somebody else, just to have twelve? What about the men on this bus?",st_clair:"You'd arrest an innocent man, just to have twelve? These are people, Mr. Tripp, not numbers. What about the others on this bus?"}],['tripp',"If they have no papers, they have to go."],['Tomás Ortega',"They do have papers, at home in Joplin! He arrested us at work, and he wouldn't let us go home to get them!"]]},
  {type:'choice',prompt:'Tomás is free to go. There are eleven more men on the bus.',options:[
   {id:'one',text:'Take Tomás home, and leave the others',goto:'one',effects:{flags:{dr_bus_one:true}}},
   {id:'all',text:'Steal the bus and free them all',goto:'all',effects:{flags:{dr_bus_all:true},sympathy:10}}]},
  label('one'),
  {type:'dialogue',with:'tomas',lines:[['tomas',"My friend Ignacio is still on that bus. We've worked together for four years. I don't want to talk now. Please just drive me home."]]},
  {type:'escort',key:'tomas',at:'west_dallas_store',objective:'Drive Tomás home to Nell',music:'sorrow',failIf:[{dead:'tomas'}]},
  {type:'dialogue',with:'nell',lines:[['nell','Tomás! You\'re home!'],['tomas','They still have the other eleven, Nell.'],['nell',"I'll write to their families today, so that they can send the papers. Thank you, Clyde. Your mother doesn't owe me anything now.",{any:"I'll write to their families today, so that they can send the papers. Thank you for bringing him home. Tell Cumie Barrow that she doesn't owe me anything now.",buck:"I'll write to their families today, so that they can send the papers. Thank you, Buck. Your mother doesn't owe me anything now."}]]},
  jump('done'),
  label('all'),
  {type:'hold_up',key:'tripp',objective:"Make Mr. Tripp hand over the bus"},
  {type:'dialogue',with:'tripp',lines:[['tripp',"You can't steal a county bus!"],['bonnie',"We're taking these men home, Mr. Tripp. Get out.",{any:true,nelson:"I can steal anything with wheels! We're taking these men home. Get out!"}]]},
  {type:'enter',vehicle:'bus',objective:"Put on Mr. Tripp's cap and get behind the wheel",say:[['tomas',"The police know this bus. They wave at it every week. If they see that cap, they won't look at your face."]]},
  {type:'sneak',at:road('west_dallas_store',-40,0),radius:18,inVehicle:true,amongPeople:true,checkpoint:true,music:'tension',detectors:['bus_cop'],failIf:[{detected:true},{vehicleDestroyed:'bus'}],failGoto:'bus_chase',onFail:{heat:3},objective:'A police car is standing beside the road ahead. Drive past it at the speed of an ordinary bus',
   spawn:[car('bus_cops','ford_police',road('west_dallas_store',55,8),{locked:true}),ped('bus_cop','deputy','Highway patrolman',road('west_dallas_store',55,12),{behavior:'guard',faction:'civilian'})],
   say:[['bus_cop',"Morning, Tripp! How many have you got today?"],['tomas',"(Quietly.) Hold up your fingers. He always says twelve."]]},
  jump('bus_past'),
  label('bus_chase'),
  {type:'escape',heatBelow:1,objective:'The patrolman has seen that you are not Mr. Tripp. Lose the police in the bus',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'bus'}],
   say:[['clyde','This bus is so heavy that I can hardly turn it!',{any:true,nelson:"I hate this bus! It's so heavy that I can hardly turn it!"}],['tomas','Everybody, lean to the side when it turns! That will help!']]},
  label('bus_past'),
  jump('walt','dr_arlo_dunning'),
  {type:'deliver',vehicle:'bus',at:'wd_camp',objective:'Take them to the Trinity River Camp',checkpoint:true,failIf:[{vehicleDestroyed:'bus'}]},
  jump('camp'),
  label('walt'),
  {type:'deliver',vehicle:'bus',at:'wd_camp',objective:'Take the men to the Trinity River Camp. Sergeant Dunning is on the road, and he is letting you through',checkpoint:true,failIf:[{vehicleDestroyed:'bus'}],
   say:[['Sgt. Walt Dunning',"The bridge is clear, and I'll send the other policemen the wrong way. Drive on, quickly."]]},
  label('camp'),
  {type:'dialogue',with:'nell_c',remove:['nell','greer'],spawn:[res('nell_c','woman_town','Nell Ortega','nell_ortega','wd_camp'),res('greer_c','preacher','Pastor Eli Greer','eli_greer',at('wd_camp',5,3))],lines:[
   ['tomas',"Nell! They got all of us out."],['nell_c',"All twelve of you? Thank God. You must be hungry. I'll cook some beans, and tomorrow I'll send somebody to Joplin to get everybody's papers."],
   ['greer_c',"Did you show that man the paper before you took the bus?"],['bonnie','Yes, Pastor. He would only let Tomás go.',{any:true,blanche:'Yes, Pastor. I wanted us to do it without a gun. But he would only let Tomás go.'}],['greer_c','Then I think you did the right thing.']],onDone:{flags:{dr_bus_families:true}}},
  label('done')],
 rewards:{money:15,fame:5,items:{groceries:2,red_beans:1},opinions:{nell_ortega:25,eli_greer:10,cumie_barrow:8},places:{west_dallas_store:{priceFactor:.7}},unlock:{flags:{dr_bus_done:true}}},
 medals:[{id:'clean',text:'Nobody killed',test:'noKills'},{id:'time',text:'Under 14 minutes',test:'time<840'},{id:'whole',text:'Not hit once',test:'noDamage'}],
 news:{headline:'COUNTY BUS STOPPED ON HIGHWAY; AGENT CANNOT EXPLAIN LIST',body:"Mr. G. Tripp, of the county relief office, had put twelve men on a bus to be sent to Mexico. The Dispatch has learned that at least nine of them are American citizens. Mr. Tripp says that he did not know this."},
 epilogue:"Nell keeps her brother's birth paper in the store now, where she can find it quickly."};

const m09={id:'sm_driving_09',title:'Professional Courtesy',kind:'side',theme:'driving',date:'March 1933',
 giver:{name:'Ruby Lamar',preset:'waitress',location:'joplin_saloon',resident:'ruby_lamar'},requires:{afterDay:370,heatMax:2},
 blurb:'Three hog farmers are going to rob a jewelry store in Joplin. Ruby Lamar wants somebody experienced to drive their car.',
 setup:{hour:16,weather:'clear'},
 spawn:[res('ruby','waitress','Ruby Lamar','ruby_lamar',at('joplin_saloon',1,-1),{behavior:'work'}),
  ped('hollis','farmer','Hollis Sugg',at('joplin_saloon',-2,2),{essential:true,behavior:'follow'}),ped('virgil','farmer','Virgil Sugg',at('joplin_saloon',-3,1),{essential:true,behavior:'follow'}),ped('orville','farmer','Orville Sugg',at('joplin_saloon',-1,3),{essential:true,behavior:'follow'}),
  car('getaway','ford_v8_sedan',road('joplin_saloon',14,10),{color:0x26303a})],
 stages:[
  {type:'dialogue',with:'ruby',lines:[
   ['ruby',"These are the Sugg brothers: Hollis, Virgil and Orville. They want to rob a jewelry store today, and they've never done it before. I told them that you would drive the car."],
   ['hollis',"Pleased to meet you. I'm the leader, because I'm the oldest."],
   ['ruby',"It's Neosho Milling Jewelers, here in Joplin, at half past four. They go in and take the jewels, and you wait outside with the engine running. I'll pay you fifty dollars."],
   ['bonnie','Why do you boys want to rob a store?',{any:true,ma_barker:"You look like good boys, and I've raised four of my own. Why do you want to rob a store?",floyd:"I can see that you're farm boys, like me. Why do you want to rob a store?"}],['hollis','We raise hogs. We owed the bank money, and we couldn\'t pay it.'],['virgil',"So the bank took all our hogs. If we get two hundred dollars, we can buy them back."]]},
  {type:'enter',vehicle:'getaway',objective:'Get behind the wheel of the getaway car'},
  {type:'goto',at:'joplin_jeweler',radius:16,inVehicle:true,objective:'Drive the brothers to Neosho Milling Jewelers',checkpoint:true,failIf:[{vehicleDestroyed:'getaway'}],
   say:[['hollis','Put your masks on, boys.'],['virgil',"I can't see anything, Hollis."],['clyde','You have it on the wrong way round, Virgil. The holes go in front.',{any:true,nelson:'You have it on the wrong way round, Virgil! The holes go in FRONT! Am I the only one here who has done this before?'}]]},
  {type:'wait',seconds:22,remove:['hollis','virgil','orville'],objective:'Wait outside with the engine running',music:'tension',say:[
   ['bonnie',"Is this how you feel when I'm in a bank and you're waiting outside, Clyde?",{any:"I don't like waiting out here. They're taking a long time.",bonnie:"Is this how you feel when I'm in there and you're waiting outside, {other}?",nelson:'I hate waiting! What are they DOING in there?',if:{party:2}}],['clyde',"It's worse when it's you. I count the seconds until you come out.",{any:"Keep the engine running. They'll come out in a minute.",if:{party:2},dillinger:"Keep the engine running. I've done this often, and it only takes a few minutes. They'll come out soon."}],['Orville Sugg',"(Inside.) EVERYBODY LIE DOWN, PLEASE! THIS IS A ROBBERY!"]],
   onDone:{heat:1.5}},
  {type:'cutscene',title:'Two out of three',spawn:[ped('hollis','farmer','Hollis Sugg','joplin_jeweler',{essential:true,behavior:'follow'}),ped('virgil','farmer','Virgil Sugg',road('joplin_jeweler',8,6),{essential:true,behavior:'follow'}),ped('orville','farmer','Orville Sugg',at('joplin_jeweler',0,3),{essential:true})],shots:[
   shot('joplin_jeweler',[6,1.7,7],'joplin_jeweler',7,[['hollis','We\'ve got the jewels! Drive!'],['bonnie',"Where's your brother Orville?",{any:true,ma_barker:"There were three of you! I have four sons, and I'd never leave one behind. Where's your brother Orville?"}],['virgil',"He's stuck in the revolving door!"]],{fov:44}),
   shot('joplin_jeweler',[-5,1.5,5],'joplin_jeweler',4,[['orville',"I can't get out! The door won't open!"]],{fov:34})]},
  {type:'choice',prompt:"Chief Maddox's policemen are two blocks away. Orville is still stuck in the door.",checkpoint:true,options:[
   {id:'back',text:'Go back and get Orville out',goto:'back',effects:{flags:{dr_orville_saved:true},sympathy:3}},
   {id:'go',text:'Drive away without Orville',goto:'run',effects:{flags:{dr_orville_jailed:true},sympathy:-3}}]},
  label('back'),
  {onFail:{flags:{dr_orville_saved:false,dr_orville_jailed:true}},type:'interact',at:'joplin_jeweler',prompt:'Kick the door loose',hold:3,timeLimit:50,objective:'Free Orville from the door',music:'chase',say:[['orville',"Thank you! I thought that you'd left without me!"]]},
  jump('waved','dr_orville_jailed'),
  {type:'rescue',key:'orville',at:road('joplin_jeweler',10,8),objective:'Get Orville to the car',failIf:[{dead:'orville'}]},
  jump('run'),
  label('waved'),
  {type:'dialogue',lines:L(`orville: It's too late! The police are here! Drive away without me, Mr. Barrow!
> any: It's too late! The police are here! Drive away without me!
maddox: Stand still, son. You're under arrest.`),spawn:[res('maddox','deputy','Chief Orrin Maddox','orrin_maddox',at('joplin_jeweler',2,6),{weapon:'revolver'})]},
  label('run'),
  {type:'enter',vehicle:'getaway',objective:'Get in the car and drive away',onDone:{heat:1.2},spawn:[ped('cop_a','deputy','Joplin officer',road('joplin_police',8,-10),{behavior:'drive',weapon:'revolver'}),car('copcar','ford_police',road('joplin_police',10,-10),{driver:'cop_a'})]},
  {type:'lose',key:'copcar',distance:160,objective:"Shake Chief Maddox's patrol car",music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'getaway'}],
   say:[['virgil',"I'm going to be sick!"],['hollis',"Take your mask off first, Virgil!"],['clyde',"Be quiet, both of you! I'm trying to drive!",{any:true,nelson:"Be QUIET, both of you! It's hard enough to drive with the police behind me!"}]]},
  {type:'goto',at:'commerce_mine',radius:28,inVehicle:true,objective:'Hide the car in the old mine tunnel',checkpoint:true,failIf:[{vehicleDestroyed:'getaway'}],
   spawn:[car('milk','truck_flatbed',at('commerce_mine',18,14),{color:0xe8e8e2})],say:[['clyde',"The police know this car now, so we'll leave it here. We'll drive back in that white truck.",{any:true}]]},
  {type:'escape',heatBelow:1,objective:'Wait in the dark until the police stop looking',music:'tension'},
  {type:'interact',at:at('commerce_mine',14,12),prompt:'Open the sack by lantern light',hold:0,objective:'Open the sack and look at the jewels'},
  {type:'dialogue',with:'hollis',lines:[
   ['bonnie',"These aren't jewels. They're all made of glass!",{any:true,st_clair:"These aren't jewels. I own some real ones, so I know the difference. They're all made of glass!"}],['hollis',"The safe was already open when we went in. The man in the store didn't look frightened at all."],
   ['clyde','So he knew that you were coming. Somebody told him.',{any:true,dillinger:"So he knew that you were coming. I've robbed a lot of places, and people are always frightened. Somebody told him."}],['virgil','Only we knew about it, and Miss Ruby.'],['bonnie',"Then Ruby planned this with the jeweler. They hid the real jewels first. Now he'll say that you stole them, and the insurance company will pay him.",{any:true}]],checkpoint:true},
  {type:'enter',vehicle:'milk',objective:'Get into the white truck'},
  {type:'goto',at:'joplin_saloon',radius:9,onFoot:true,objective:'Go back to the House of Lords saloon and talk to Ruby',spawn:[res('jeweler','banker','Septimus Clore','septimus_clore',at('joplin_saloon',3,-3),{behavior:'sit'})]},
  {type:'dialogue',with:'ruby',lines:[['ruby','I didn\'t think that you\'d come back here.'],['bonnie','You lied to us, Ruby. The jewels were glass. Is this man the jeweler?',{any:true}],['clyde','And were the Suggs supposed to go to jail for it?',{any:true,nelson:'And were the Suggs supposed to go to jail for it? Was I supposed to go to jail too?'}],['jeweler','I have never seen any of you before!'],['ruby',"Yes, all right. He gets the insurance money on Friday, and I get half. I didn't want anybody hurt. How much do you want, to keep quiet?"]]},
  {type:'choice',prompt:"Ruby used the Sugg brothers to cheat the insurance company. What do you ask her for?",checkpoint:true,options:[
   {id:'hogs',text:'Two hundred dollars for the Sugg brothers, so that they can buy back their hogs',goto:'hogs',effects:{flags:{dr_purvis_hogs:true},sympathy:7}},
   {id:'split',text:'Two hundred dollars for yourself',goto:'split',effects:{flags:{dr_ruby_squeezed:true},money:200,sympathy:-3}},
   {id:'favour',text:'No money. She owes you a favor instead',goto:'favour',effects:{flags:{dr_ruby_favour:true}}}]},
  label('hogs'),
  {type:'dialogue',with:'hollis',lines:[['hollis',"Thank you! That's enough to buy back all our hogs. Even Eleanor!"],['bonnie','Who is Eleanor?',{any:true}],['virgil',"She's our best sow. She won first prize at the fair."]]},
  jump('jail'),
  label('split'),
  {type:'dialogue',with:'ruby',lines:[['ruby',"Here's your two hundred dollars. I thought that you might ask for something for those three boys.",{any:true}],['virgil',"Don't we get any of that, Mr. Barrow? We still don't have our hogs.",{any:"Don't we get any of that? We still don't have our hogs."}]]},
  jump('jail'),
  label('favour'),
  {type:'dialogue',with:'ruby',lines:[['ruby',"All right, I owe you a favor. If the police are after you, come to the cellar door in the alley. I'll always leave it unlocked for you."]],onDone:{places:{joplin_saloon:{open:true}},opinions:{ruby_lamar:12}}},
  label('jail'),
  jump('free','dr_orville_saved'),
  {type:'dialogue',with:'virgil',lines:[['virgil',"Orville was sentenced to ninety days in jail. He writes that they're treating him well."]]},
  jump('done'),
  label('free'),
  {type:'dialogue',with:'orville',lines:[['orville',"I don't want to rob anybody ever again, Mr. Barrow.",{any:"I don't want to rob anybody ever again."}],['clyde','Good, Orville. Go home and look after your farm.',{any:true,ma_barker:'Good, Orville. Go home to your mother, and look after your farm.'}]]},
  label('done')],
 rewards:{money:50,fame:4,items:{brooch:1},opinions:{ruby_lamar:-4},places:{joplin_jeweler:{guarded:true}},unlock:{flags:{dr_courtesy_done:true}}},
 medals:[{id:'wheel',text:'Keep the getaway car in good shape',test:'vehicleHealth>60'},{id:'clean',text:"Nobody killed",test:'noKills'},{id:'time',text:'Under 9 minutes',test:'time<540'}],
 news:{headline:'THIEVES IN FEED SACKS ROB JOPLIN JEWELER',body:"Chief O. Maddox says that the men who robbed Neosho Milling Jewelers wore feed sacks and were very polite. Mr. S. Clore, the owner, says that he has lost four thousand dollars' worth of jewels."},
 epilogue:'Mr. Clore has replaced the revolving door of his shop with an ordinary one.'};

const m10={id:'sm_driving_10',title:'What Lou Sells',kind:'side',theme:'driving',date:'November 1933',
 giver:{name:'Mags "Magpie" Holloway',preset:'woman_town',location:'kilgore_saloon',resident:'mags_holloway'},requires:{missions:['sm_driving_04'],afterDay:610,heatMax:2},
 blurb:"Mags Holloway's little sister Lou says that she sells brushes from door to door. Last month she came home with four hundred dollars. Mags wants to know what she really does.",
 setup:{hour:20,weather:'fog'},
 spawn:[ped('mag','woman_town','Mags "Magpie" Holloway',at('kilgore_saloon',2,1),{essential:true,resident:'mags_holloway',behavior:'sit'})],
 stages:[
  jump('hurt','dr_magpie_hurt'),
  {type:'dialogue',with:'mag',lines:[['mag',"Sit down. You told me that my car had been sawed, even though it cost you money. So I trust you, and I need your help.",{any:true}]]},
  jump('ask'),
  label('hurt'),
  {type:'dialogue',with:'mag',lines:[['mag',"I need this stick to walk, because of that crash. You knew about my car, and you didn't warn me. You owe me a favor.",{any:true}],['clyde','Yes, I do. What do you need?',{any:true,as:'driver',floyd:"Yes, ma'am, I do. I should have warned you, and I'm sorry. What do you need?"}]]},
  label('ask'),
  {type:'dialogue',with:'mag',lines:[
   ['mag',"It's about my sister Lou. She's twenty-four, and she drives even better than I do. She says that she sells brushes, but last month she came home with four hundred dollars. I think that she's driving stolen cars."],
   ['bonnie','Where does she go?',{any:true}],['mag',"She goes to the Red River Docks every Tuesday night. I can't follow her myself, because she'd recognize the way I drive. Find out what she's doing, and bring her home to me."]]},
  {type:'goto',at:'shreveport_docks',radius:55,objective:'Go to the Red River Docks and wait for Lou',checkpoint:true,spawn:[
    ped('lou','woman_town','Lou Holloway',road('shreveport_docks',22,16),{essential:true,behavior:'drive',resident:'lou_holloway'}),
    car('loucar','ford_v8_sedan',road('shreveport_docks',24,16),{driver:'lou',color:0x3a4c5e}),
    res('remy','drifter','Remy Thibodeaux','remy_thibodeaux','shreveport_docks')]},
  {type:'dialogue',with:'remy',lines:[['remy',"Every Tuesday night a boat brings six stolen cars here. They get new license plates, and then young drivers take them to Joplin. Lou Holloway is one of the drivers."],['clyde','Who is in charge of it?',{any:true,st_clair:"Those drivers don't earn the real money. Who is in charge of it?"}],['remy',"A man called Everett Sayles, who sells cars in Joplin. If the police are looking for one of the cars, he tells them where it is, so that they arrest the driver and not him. Two drivers have gone to jail already."],['bonnie','Which car is Lou driving tonight?',{any:true}],['remy',"The blue Ford over there. And the police are looking for that one."]]},
  {type:'photograph',key:'loucar',optional:true,timeLimit:45,objective:'Photograph the blue Ford while Mr. Sayles\' man gives Lou the key',music:'tension',onDone:{flags:{dr_lou_photo:true}},onFail:{flags:{dr_lou_no_photo:true}},
   spawn:[ped('keyman','gangster','Mr. Sayles\' man',road('shreveport_docks',21,14),{weapon:'revolver'})]},
  {onFail:{flags:{dr_lou_spooked:true}},type:'follow',key:'loucar',path:['shreveport_docks','kilgore_field'],min:18,max:130,objective:'Follow Lou west without letting her notice you',checkpoint:true,
   say:[['clyde',"She's very fast. She hardly brakes at all.",{any:true,nelson:'Look at her go! She hardly touches the brake! I like her!'}],['bonnie',"I think she's seen us, Clyde.",{any:"I think she's seen us.",bonnie:"I think she's seen us, {other}.",blanche:"I think she's seen us. The poor girl must be frightened."}],['clyde',"Then stay close, or we'll lose her.",{any:true}]]},
  jump('spooked','dr_lou_spooked'),
  jump('up'),
  label('spooked'),
  {type:'dialogue',lines:L(`bonnie: She's noticed us. She has turned her headlamps off.
> any
clyde: She's trying to get away. Hold on, I'm going faster.
> any
`)},
  label('up'),
  {type:'chase',key:'loucar',distance:220,path:['hot_springs','fayetteville_store','joplin'],objective:'Lou thinks that you are the police. The real police are waiting for her at a roadblock. Catch her before she gets there',music:'chase',checkpoint:true,failIf:[{dead:'lou'},{vehicleDestroyed:'loucar'}],
   say:[['bonnie','LOU! STOP! YOUR SISTER SENT US!',{any:true,nelson:"STOP, LOU! YOUR SISTER SENT US! YOU'RE A GREAT DRIVER!"}],['Lou Holloway',"I don't believe you! You're the police!"]]},
  {type:'dialogue',with:'lou',checkpoint:true,lines:[
   ['lou',"All right, I've stopped! You're a good driver. Are you really from Mags?",{any:true}],
   ['bonnie',"Yes. There's a police roadblock at the bottom of this hill. They're waiting for this blue Ford, because Mr. Sayles told them that you were coming.",{any:true}],
   ['lou',"Everett Sayles wouldn't do that to me! He's always so friendly. He gave me a turkey last Thanksgiving."],['clyde',"He's done it to two other drivers already. They're both in jail.",{any:true,floyd:"A banker was that friendly to my neighbors once, and then he took their farm. Sayles has done this to two other drivers already. They're both in jail."}],['lou','He told me that they\'d been careless. He told me to say that I sold brushes, too. I believed everything he said.']]},
  {type:'choice',prompt:"The police are looking for the blue Ford. Sayles thinks that Lou will be arrested in it.",checkpoint:true,options:[
   {id:'gift',text:"Leave the blue Ford in Sayles' own garage, and tell the police that it is there",goto:'gift',effects:{flags:{dr_sayles_caught:true},sympathy:5}},
   {id:'list',text:"Make Sayles pay you $350 and take Lou's name off his list",goto:'list',effects:{flags:{dr_sayles_squeezed:true},money:350,sympathy:-3}}]},
  label('gift'),
  {type:'enter',vehicle:'loucar',objective:'Get into the blue Ford, with Lou beside you',checkpoint:true,spawn:[ped('lou','woman_town','Lou Holloway',{spawn:'loucar',dx:2,dz:1},{essential:true,behavior:'follow',resident:'lou_holloway'})]},
  {type:'race',checkpoints:['joplin_station','joplin_saloon','platte_doctor',road('commerce_garage',12,10)],laps:1,rivals:[],inVehicle:true,timeLimit:250,music:'chase',heat:2,checkpoint:true,failIf:[{vehicleDestroyed:'loucar'}],
   failMessage:'The police have stopped looking, and Mr. Sayles is safe.',objective:'Drive the blue Ford past the depot, the House of Lords and Main Street, so that the police chase you. Then lose them and leave the car in Mr. Sayles\' garage',
   say:[['clyde',"The police have to see this car all over town. Then they'll believe us when we say where it is.",{any:true,nelson:"The police have to see this car all over town. I like that. Let them try to catch me! Then they'll believe us when we say where it is."}],['lou',"Turn left at the depot! You're braking too early!"]]},
  {type:'interact',at:at('commerce_garage',2,-2),prompt:"Use Sayles' telephone",hold:0,checkpoint:true,objective:'Call the police and tell them where the blue Ford is',say:[['bonnie','"Hello, police? You\'re looking for a stolen blue Ford. It\'s in the garage at Commerce Motor Company. The owner is Mr. Everett Sayles."',{any:true,dillinger:'"Hello, police? I\'m an honest citizen, and I want to report a stolen blue Ford. It\'s in the garage at Commerce Motor Company. The owner is Mr. Everett Sayles."',ma_barker:'"Hello, is that the police? I\'m only an old woman, but I\'ve seen that stolen blue Ford. It\'s in the garage at Commerce Motor Company. The owner is Mr. Everett Sayles."'}]]},
  {type:'photograph',key:'sayles',optional:true,timeLimit:70,objective:'Cross the street and photograph Mr. Sayles as the police arrest him. Mags will want to see it',onDone:{flags:{dr_lou_two_hands:true}},onFail:{flags:{dr_lou_left_early:true}},
   spawn:[ped('sayles','banker','Everett Sayles',road('commerce_garage',6,4),{essential:true}),res('maddox','deputy','Chief Orrin Maddox','orrin_maddox',road('commerce_garage',8,5),{weapon:'revolver'})],
   say:L(`sayles: Chief Maddox! I was just going to call you about that car!
maddox: Somebody else called me first, Everett. That blue Ford is stolen, and it's in your garage.
sayles: This is a mistake! Let's shake hands and talk about it.
maddox: Yes, give me your hands. Both of them. I'm putting handcuffs on you.`)},
  jump('home'),
  label('list'),
  {type:'goto',at:'commerce_garage',radius:9,onFoot:true,objective:'Call on Mr. Sayles at Commerce Motor Co.',checkpoint:true,spawn:[ped('sayles','banker','Everett Sayles',at('commerce_garage',1,-1)),ped('mech','gangster','Shop hand',at('commerce_garage',-3,1),{count:2,spread:3,behavior:'guard',weapon:'bat'})]},
  {type:'hold_up',key:'sayles',objective:'Hold up Mr. Sayles'},
  {type:'dialogue',with:'sayles',lines:[
   ['sayles',"Please, put that gun away! There's no need for it. What do you want?",{any:true}],
   ['clyde','You told the police to arrest Lou Holloway. We want three hundred and fifty dollars, and we want her name taken off your list.',{any:true}],['bonnie','And two of your other drivers are in jail because of you.',{any:true,ma_barker:'And two of those young people are in jail because of you. Think of their mothers, Mr. Sayles.'}],['sayles',"I'm sorry about them. Here's your money, and I've crossed out Miss Holloway's name. Now let's shake hands, so that there are no hard feelings."]]},
  {type:'choice',prompt:'Mr. Sayles is holding out both his hands. Behind him the telephone is off the hook. Somebody is listening.',checkpoint:true,options:[
   {id:'shake',text:'Shake hands with him',goto:'shake'},
   {id:'no',text:'Pick up the telephone and find out who is listening',goto:'hangup'}]},
  label('shake'),
  {type:'dialogue',lines:L(`sayles: It's a pleasure to do business with you.
bonnie: Let go of my hands! He's holding me here!
> any
sayles: Police! Come in, quickly! I'm holding one of them!`)},
  {type:'survive',seconds:25,heat:3,checkpoint:true,music:'shootout',objective:'Mr. Sayles had the police on the telephone, and they have heard everything. Fight your way to the car. Do not kill anybody',failIf:[{kills:1}],
   spawn:[ped('mech','gangster','Shop hand',at('commerce_garage',-3,1),{count:2,spread:3,behavior:'hostile',weapon:'bat'})]},
  {type:'race',checkpoints:[road('commerce_garage',50,10),road('joplin_station',10,16),road('joplin_station',-80,16)],laps:1,rivals:[],inVehicle:true,arriveLate:true,timeLimit:75,checkpoint:true,music:'chase',objective:'The police are at the front of the garage. Drive out by the back door and get over the depot crossing before the freight train comes',onFail:{heat:1.5}},
  jump('home'),
  label('hangup'),
  {type:'dialogue',lines:L(`Voice on the telephone: Mr. Sayles? This is the police. Are the robbers still there? We're just round the corner.
clyde: Mr. Sayles wants to confess. He sells stolen cars. If you look in his garage, you'll find some.
> any
> kelly: This is Machine Gun Kel... Never mind who this is. Mr. Sayles sells stolen cars. If you look in his garage, you'll find some.
sayles: Give me that telephone!
bonnie: The police will be here in a minute, Mr. Sayles. You can explain it to them.
> any`)},
  label('home'),
  {type:'escort',key:'lou',at:'kilgore_saloon',objective:'Drive Lou back to her sister',music:'explore',failIf:[{dead:'lou'}]},
  {type:'dialogue',with:'mag',lines:[
   ['mag','You told me that you sold brushes, Lou. You were driving stolen cars!'],['lou','I know. I\'m sorry, Mags. I was good at it, and we needed the money.'],['mag',"You could have gone to jail for five years. You're finished with that man."],
   ['lou','I am. I promise.'],['mag',"Thank you for bringing her home. There's going to be a big race in the spring, with a lot of prize money. I hope that you'll drive in it, because I want to race against you."]]},
  jump('letters','dr_lou_photo'),
  jump('done'),
  label('letters'),
  {type:'dialogue',with:'lou',lines:L(`lou: Two drivers are in jail because of Mr. Sayles. In your photograph his man is giving me the key, so it proves that he was behind it. I'll take it to their lawyer tomorrow.
mag: Good. But don't drive fast, Lou. The police know your face now.
lou: I'll take the train.`),onDone:{flags:{dr_drivers_freed:true},sympathy:4}},
  label('done')],
 rewards:{money:60,fame:5,items:{camera_film:1,spare_plates:2},opinions:{remy_thibodeaux:8},places:{commerce_garage:{guarded:true}},unlock:{flags:{dr_lou_home:true}}},
 medals:[{id:'clean',text:'Nobody killed',test:'noKills'},{id:'car',text:'Keep the car in good shape',test:'vehicleHealth>65'},{id:'time',text:'Under 14 minutes',test:'time<840'}],
 news:{headline:'POLICE SEEK OWNERS OF SIX MOTOR CARS',body:'The police have found six stolen automobiles between the Red River and Joplin. All of them had been repainted and given new plates. The owners are asked to come forward.'},
 epilogue:'Lou Holloway took a job selling brushes after that. She gave it up after four days.'};

const m11={id:'sm_driving_11',title:'The Dawn Run',kind:'side',theme:'driving',date:'April 1934',
 giver:{name:'Mags "Magpie" Holloway',preset:'woman_town',location:'white_rock',resident:'mags_holloway'},requires:{missions:['sm_driving_04','sm_driving_10'],afterDay:770,heatMax:2},
 blurb:'A secret car race starts at White Rock Lake before dawn. It goes over the mountains and ends at Love Field, and the winner gets two thousand dollars. Nobody knows who is paying the prize.',
 setup:{hour:4,weather:'clear'},
 spawn:[ped('mag','woman_town','Mags "Magpie" Holloway','white_rock',{essential:true,resident:'mags_holloway'}),ped('lou','woman_town','Lou Holloway',road('white_rock',16,6),{resident:'lou_holloway'}),
  ped('purvis','farmer','Hollis Sugg',road('white_rock',18,8),{essential:true}),ped('vale','gangster','Eddie Vale',road('white_rock',24,14)),ped('watcher','man_town','Early riser',road('white_rock',10,14),{count:6,spread:9}),
  car('runner','ford_v8_b400',road('white_rock',20,10),{color:0x2b2b2e}),car('magcar','buick_roadster',road('white_rock',28,12),{color:0xf2f2ee,locked:true}),car('hogcar','ford_model_a',road('white_rock',36,14),{color:0x6b5535,locked:true})],
 stages:[
  jump('limp','dr_magpie_hurt'),
  {type:'dialogue',with:'mag',lines:[['mag','You came! And you still have my lucky feather.',{any:true}],['clyde','Yes. Beat me today, and you can have it back.',{any:true,as:'driver',nelson:"Yes. You can have it back if you beat me today, but you won't."}],['mag',"I will. The winner also gets two thousand dollars. I don't know who is paying it, and that worries me. But I need the money.",{any:true}]]},
  jump('line'),
  label('limp'),
  {type:'dialogue',with:'mag',lines:[['mag',"You're looking at my stick. I can still drive, even with this knee."],['clyde',"Mags, I have to tell you something. I knew that your car had been sawed, and I didn't warn you.",{any:true,as:'driver',nelson:"Mags, I'm no good at saying sorry. I knew that your car had been sawed, and I didn't warn you. I should have."}],['mag',"I know. The man who sawed it told me so in the hospital. I'm still angry with you. But I want to race against you, so get in your car. The winner gets two thousand dollars, and nobody knows who is paying it.",{any:true}]],onDone:{flags:{dr_magpie_told:true}}},
  label('line'),
  jump('hogs','dr_purvis_hogs'),
  {type:'dialogue',with:'purvis',lines:[['purvis','Good morning, Miss Parker. Do you remember me? Hollis Sugg, from Joplin. The bank still has our hogs, so my brothers and I entered the race to win the money.',{any:'Good morning. Do you remember me? Hollis Sugg, from Joplin. The bank still has our hogs, so my brothers and I entered the race to win the money.'}]]},
  jump('rules'),
  label('hogs'),
  {type:'dialogue',with:'purvis',lines:[['purvis',"Good morning, Miss Parker. Do you remember me? Hollis Sugg, from Joplin. We bought our hogs back, thanks to you. We're in the race too, and we brought Eleanor for luck.",{any:"Good morning. Do you remember me? Hollis Sugg, from Joplin. We bought our hogs back, thanks to you. We're in the race too, and we brought Eleanor for luck."}],['bonnie',"Hollis, there's a hog on your back seat.",{any:true,ma_barker:'Hollis, why is there a sow on your back seat?',floyd:"Hollis, that's a fine sow on your back seat. Is that the one you told us about?"}],['purvis',"Yes, that's Eleanor. She likes riding in the car."]]},
  label('rules'),
  {type:'dialogue',with:'mag',lines:[['mag',"This is the route. We drive east to Kilgore, then through Hot Springs and over the mountains to the depot in Joplin. That's halfway. Then we come back by the mine road and Stringtown. The first car to reach Love Field wins."]]},
  {type:'enter',vehicle:'runner',objective:'Take your place on the line',checkpoint:true},
  {type:'race',checkpoints:['kilgore_field','hot_springs','fayetteville_store','joplin_station'],laps:1,rivals:['buick_roadster','ford_model_a','chevrolet_confederate'],timeLimit:480,failMessage:'The others are too far ahead.',objective:'First half of the race: over the mountains to Joplin Depot',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'runner'}],
   say:[['mag',"You're still braking too late!"],['bonnie',"She's right behind us, Clyde!",{any:"She's right behind us!",bonnie:"She's right behind us, {other}!",if:{party:2},kelly:"She's right behind us! Could we go a little slower? I feel sick!",blanche:"She's right behind us! I've had my eyes shut since Hot Springs!"}],['clyde',"Eddie Vale has crashed into the bathhouse! He's out of the race!",{any:true}]]},
  {type:'dialogue',with:'josef',checkpoint:true,spawn:[ped('josef','worker','Little Josef Nowak','joplin_station',{essential:true,resident:'josef_nowak'}),res('wes','worker','Wes Tolliver','wes_tolliver',at('joplin_station',6,20))],lines:[
   ['josef',"Stop for a minute! I'm giving all the drivers something to eat. But I must also tell you something important. This race is a trap."],
   ['bonnie','A trap? Who set it?',{any:true}],
   ['wes',"The police. I flew over Love Field an hour ago. Nine police cars are hidden behind the hangars, with their lamps off. A police captain was putting up a banner that says FINISH."],
   ['clyde',"That's Captain Roy Teller, from Dallas.",{any:true}]]},
  jump('grudge','dr_shopping_list_done'),
  {type:'dialogue',with:'josef',lines:[['clyde','So there is no prize. Captain Teller invented this race, to arrest all the drivers he could never catch.',{any:true,dillinger:"So there is no prize. Captain Teller invented this race, to arrest all the drivers he could never catch. It's a good trap. I'd have driven right into it."}]]},
  jump('decide'),
  label('grudge'),
  {type:'dialogue',with:'josef',lines:[['bonnie',"He's still angry because we stole his Packard, Clyde.",{any:"He's still angry because his Packard was stolen.",bonnie:"He's still angry because we stole his Packard, {other}."}],['clyde','So there is no prize. He invented this race, to arrest all the drivers he could never catch.',{any:true}]]},
  label('decide'),
  {type:'choice',prompt:'Nine police cars are waiting at the finish. The other eight drivers do not know. Mags is ahead of you, and she did not stop in Joplin.',checkpoint:true,options:[
   {id:'warn',text:'Get ahead of the others and stop them at Stringtown',goto:'warn',effects:{flags:{dr_dawn_warned:true},sympathy:8}},
   {id:'win',text:'Tell nobody, and win the race',goto:'win',effects:{flags:{dr_dawn_won:true}}}]},
  label('warn'),
  jump('tunnel','gang_mine_open'),jump('tunnel','dr_josef_friend'),
  {type:'goto',at:'commerce_mine',radius:30,inVehicle:true,timeLimit:95,failMessage:'The others are too far ahead.',objective:'Take the mine road to get ahead of the other drivers',music:'chase',failIf:[{vehicleDestroyed:'runner'}],say:[['bonnie','Can you get to Stringtown before they do?',{any:true,if:{party:2}}],['clyde',"Yes, if we take the mine road. It's shorter.",{any:true,nelson:"Of course I can. The mine road is shorter, and I'm faster than all of them."}]]},
  jump('block'),
  label('tunnel'),
  {type:'goto',at:'commerce_mine',radius:30,inVehicle:true,timeLimit:105,failMessage:'The others are too far ahead.',objective:'Drive through the old mine tunnel under the hill, to get ahead of the other drivers',music:'chase',failIf:[{vehicleDestroyed:'runner'}],
   say:[['josef',"The old mine tunnel goes under the hill, and it's much shorter! Tell the men at the gate that Josef sent you!"],['Big Stan Kowalski','Turn your headlamps on, and do not hit the wooden props! They hold up the roof!']]},
  label('block'),
  {type:'goto',at:'stringtown_dance',radius:26,inVehicle:true,timeLimit:150,failMessage:'The others are too far ahead.',objective:'Reach Stringtown before the other drivers',checkpoint:true,failIf:[{vehicleDestroyed:'runner'}]},
  {type:'interact',at:'stringtown_dance',prompt:'Wave the red lantern',hold:0,objective:'Stop the other drivers',say:[['Mags "Magpie" Holloway',"Why did you stop us? You were winning!"]]},
  {type:'dialogue',with:'mag2',remove:['mag','purvis'],spawn:[ped('mag2','woman_town','Mags "Magpie" Holloway',road('stringtown_dance',12,8),{essential:true,resident:'mags_holloway'}),ped('purvis2','farmer','Hollis Sugg',road('stringtown_dance',16,10),{essential:true})],lines:[
   ['mag2',"So the police were waiting for us at Love Field. Thank you. You could have let us drive into it."],['purvis2','What do we do now, Miss Parker?',{any:'What do we do now?'}],
   ['mag2',"Everybody goes home on the back roads. But if nobody crosses the finish line, Captain Teller will come and look for us."],['clyde',"Then I'll drive to Love Field, and he'll chase me. That gives you time to get away.",{any:true,floyd:"Those people have families. I'll drive to Love Field, and he'll chase me. That gives everybody time to get away."}],['bonnie',"We'll both go.",{any:true,if:{party:2},kelly:"Do I have to come too? All right. We'll all go together."}]]},
  {type:'goto',at:'love_field',radius:40,inVehicle:true,timeLimit:260,failMessage:'The police have gone after the others.',objective:'Drive to Love Field alone, so that the police chase you and not the others',music:'tension',checkpoint:true,failIf:[{vehicleDestroyed:'runner'}],onDone:{heat:4},
   spawn:[res('teller','deputy','Capt. Roy Teller','roy_teller',at('love_field',12,20),{weapon:'revolver',behavior:'guard'})]},
  jump('trap'),
  label('win'),
  {type:'race',checkpoints:['commerce_mine','stringtown_dance','love_field'],laps:1,rivals:['buick_roadster','ford_model_a'],timeLimit:400,failMessage:'Somebody else has reached Love Field.',objective:'Second half of the race: be the first to reach Love Field',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'runner'}],
   spawn:[res('teller_w','deputy','Capt. Roy Teller','roy_teller',at('love_field',12,20),{weapon:'revolver',behavior:'guard'})],
   say:[['bonnie',"Aren't you going to warn Mags?",{any:"Isn't anybody going to warn Mags?",if:{party:2}}],['clyde',"No. If she knew, she'd turn round, and the police would only have us to chase.",{any:true}],['bonnie','She would have warned us.',{any:true,if:{party:2},blanche:"That's wrong, and you know it. She would have warned us."}]],onDone:{heat:4}},
  label('trap'),
  {type:'cutscene',title:'The banner',shots:[
   shot('love_field',[10,2.2,14],'love_field',6,[['Capt. Roy Teller',"Stop there, Clyde Barrow! There is no prize! You're under arrest!",{any:"Stop there! There is no prize! You're under arrest!"}]],{fov:46,move:[-1,0,-1]}),
   shot('love_field',[-7,1.4,6],'love_field',7,[['bonnie',"They've stretched a rope across the road, behind the banner!",{any:true}],['clyde',"Then I'll drive round it! Hold on!",{any:true}]],{fov:36})]},
  {type:'race',checkpoints:[at('love_field',24,-10),at('love_field',-40,-60),road('love_field',-140,10)],laps:1,rivals:[],inVehicle:true,timeLimit:55,objective:"Nine police cars are all round you. Wes Tolliver has opened both ends of his hangar. Drive in at one end and out at the other",music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'runner'}],onFail:{heat:2,flags:{dr_hangar_slow:true}},say:L(`Wes Tolliver: DRIVE THROUGH MY HANGAR! WATCH OUT FOR THE AIRPLANE!
Capt. Roy Teller: They're going through the hangar! Drive round it and stop them!`)},
  jump('alone','dr_dawn_won'),
  {type:'goto',at:'white_rock',radius:18,objective:'Go back to the lake',music:'romance',remove:['mag2','purvis2'],spawn:[ped('mag3','woman_town','Mags "Magpie" Holloway','white_rock',{essential:true,resident:'mags_holloway'})]},
  {type:'dialogue',with:'mag3',lines:[['mag3',"All eight drivers got home safely, because you warned us."],['mag3',"There was no prize, so I want to give you something. Take my white Buick. I've stopped racing. I'm going to teach other people to drive fast, and my sister Lou is my first pupil."]],onDone:{flags:{dr_magpie_buick:true}}},
  jump('stick','dr_magpie_hurt'),
  {type:'dialogue',with:'mag3',lines:[['clyde','Do you want your lucky feather back?',{any:true,as:'driver'}],['mag3',"No, keep it. The police will be looking for you after this, so I'd like you to have some luck.",{any:true}]]},
  jump('dawn'),
  label('stick'),
  {type:'dialogue',with:'mag3',lines:[['clyde','Have you forgiven me for your knee?',{any:true,as:'driver',nelson:"I know that I can't mend your knee. Have you forgiven me?"}],['mag3',"Not completely. But today you could have kept quiet again, and you didn't. Please drive carefully.",{any:true}]]},
  label('dawn'),
  {type:'dialogue',with:'mag3',lines:[['mag3',"Do you know what day it is? It's Tuesday. Captain Teller has nobody to show for his nine police cars, so he'll want his envelopes more than ever. He begins in Deep Ellum, at nine o'clock."]]},
  {type:'goto',at:road('dallas_pawn',4,14),radius:14,checkpoint:true,music:'town',objective:"Captain Teller always begins his round at Sol Adler's pawn shop in Deep Ellum. Drive there",spawn:[res('sol_tue','banker','Sol Adler','sol_adler',at('dallas_pawn',1,14)),res('moses_tue','man_town','Moses Tate','moses_tate',at('dallas_pawn',3,15))]},
  {type:'dialogue',with:'moses_tue',lines:[['sol_tue',"He telephoned at seven. This week he wants double."],['moses_tue',"I have paid him every Tuesday for nine years. I added it up last night. It comes to one barbershop."],
   ['clyde',"What happens if nobody comes out?",{any:true}],['sol_tue',"If one of us does not come out, he breaks a window."],['moses_tue',"And if none of us comes out? He has only the one stick."]]},
  {type:'collect',keys:['tue_a','tue_b','tue_c','tue_d'],timeLimit:200,checkpoint:true,music:'tension',objective:"The envelopes are already lying on four doorsteps. Pick them up, push the money back under the doors, and tell everybody to stay inside before Captain Teller comes",failMessage:'Captain Teller has taken the first envelope, and the others have lost their courage.',
   spawn:[pick('tue_a','registered_mail',road('dallas_pawn',4,14),'Envelope from the pawn shop: $30'),pick('tue_b','registered_mail',road('dallas_barber',4,14),'Envelope from the barber: $24.50'),pick('tue_c','registered_mail',road('dallas_market',6,24),'Envelope from the market: $40'),pick('tue_d','registered_mail',road('dallas_jazz',4,16),'Envelope from the Jazz Hall: $50')].map(p=>({...p,quest:true})),
   say:[['A voice behind a door',"Stay inside? All of us? Then tell the next one that I am staying in, too."]]},
  {type:'cutscene',title:'Tuesday',shots:[
   shot('dallas_pawn',[9,1.8,20],road('dallas_pawn',-6,12),7,[['Capt. Roy Teller',"(He dips his headlamps twice.) Adler! It's Tuesday!"],['Sol Adler',"(Behind the door.) Yes, Captain. It is."]],{fov:40}),
   shot('dallas_barber',[-8,1.7,18],'dallas_barber',7,[['Capt. Roy Teller',"(He dips them again.) Tate! I'm waiting!"],['Moses Tate',"(Behind the shade.) Then you will have to wait, Captain. I am shaving a customer."]],{fov:36}),
   shot('dallas_barber',[2,9,26],road('dallas_barber',0,12),5,[],{fov:52,move:[0,3,4]}),
   shot('dallas_barber',[4,1.6,16],road('dallas_barber',-3,12),10,[['Man with a brown envelope',"Captain Teller? I come from Mr. Harlan Whitlock. He asks me to remind you that it's Tuesday."],['Capt. Roy Teller',"I haven't got it."],['Man with a brown envelope',"Then he will have the house, please. Both houses."]],{fov:30})]},
  {type:'ending',id:'dawn_run_warned',text:'There had never been any prize money. Captain Teller had invented it, because he needed a famous arrest. On the next Tuesday nobody paid him either.'},
  jump('done'),
  label('alone'),
  {type:'goto',at:'white_rock',radius:18,objective:'Go back to the lake and find out who got away',music:'sorrow',remove:['purvis'],spawn:[ped('purvis3','farmer','Hollis Sugg','white_rock',{essential:true})]},
  {type:'dialogue',with:'purvis3',lines:[['purvis3',"The police arrested Mags. She was in front of us. When she saw them, she turned back to warn the rest of us, and they caught her."],['bonnie','Did she say anything about us?',{any:true}],['purvis3','She said that you knew about it, because you had stopped in Joplin. She wanted you to know that there was no prize.',{any:true}]],onDone:{flags:{dr_magpie_jailed:true},money:80}},
  {type:'ending',id:'dawn_run_won',text:'He was first onto Love Field, but there was no prize.'},
  label('done')],
 rewards:{money:60,fame:10,items:{road_map:1,tyre_kit:2},opinions:{wes_tolliver:8},places:{love_field:{guarded:true}},unlock:{flags:{dr_dawn_run_done:true}}},
 medals:[{id:'clean',text:'Nobody killed',test:'noKills'},{id:'car',text:'Keep the Ford in good shape',test:'vehicleHealth>50'},{id:'time',text:'Finish in under 18 minutes',test:'time<1080'}],
 news:{headline:'POLICE WAIT ALL NIGHT AT LOVE FIELD',body:"Capt. R. Teller will not say why nine police cars waited behind a hangar at Love Field until sunrise. People who live near White Rock Lake say that they heard racing cars before dawn."},
 epilogue:'The banner that says FINISH now hangs on the boathouse at White Rock Lake.'};

const PACK=[m01,m02,m03,m04,m05,m06,m07,m08,m09,m10,m11];
// Options of one choice exclude each other: picking one clears the flags of the rest, so a retry or replay never keeps two answers.
for(const m of PACK)for(const s of m.stages)if(s.type==='choice'){const all=s.options.flatMap(o=>Object.keys(o.effects?.flags||{}));for(const o of s.options){const e=o.effects||={};e.flags={...Object.fromEntries(all.map(k=>[k,false])),...e.flags}}}
// Which crews may play, Bonnie's limp after the burn, and what other crews read. See "Any crew" in docs/ARCHITECTURE.md.
export default withCrew(PACK,{
 sm_driving_01:{text:{
  'Bonnie asks for her car':'Ask the doorman for the car as if it were yours',
  'Clyde doesn\'t need a key':'Never mind the key. There are wires'}},
 sm_driving_11:{limp:true,text:{
  'He was first':'The first to reach Love Field. There was no prize.'}},
 sm_driving_10:{limp:true},
});
/* Flags other files can read:
 dr_arlo_paper | dr_arlo_dunning | dr_arlo_freight    where Captain Teller's human ledger ended up; dr_shopping_list_done
 dr_clock_radio | dr_clock_gun, dr_yoders_clear, dr_pell_fleeced | dr_pell_flat     the Yoders' store note is paid
 dr_met_rusk, dr_rusk_home | dr_rusk_loose | dr_rusk_robbed, dr_yoders_sixteenth, dr_yoders_rich
 dr_airfield_lamps      three oil pots burn on the Enid strip at night
 dr_magpie_warned (dr_magpie_feather) | dr_magpie_hurt (dr_magpie_crashed), later dr_magpie_buick | dr_magpie_jailed
 dr_well_dug | dr_well_blown, dr_josef_friend
 dr_lila_famous | dr_lila_curtain, dr_radio_heldup
 dr_odessa_drives, dr_mill_quiet | dr_mill_book, dr_mill_again | dr_mill_empty   debt peonage at the lumber mill
 dr_bus_one | dr_bus_all (dr_bus_families: eleven more people live in the river camp)
 dr_orville_saved | dr_orville_jailed, dr_purvis_hogs | dr_ruby_squeezed | dr_ruby_favour
 dr_sayles_caught | dr_sayles_squeezed, dr_lou_home, dr_dawn_warned | dr_dawn_won
 dr_wes_rough, dr_lila_cut, dr_ansel_lost (dr_poe_well), dr_magpie_lost: a task was lost and the story went on
 dr_lou_photo, dr_drivers_freed, dr_lou_two_hands
 Reads from other files: gang_mine_open (the tunnel under the Joplin hill). */
