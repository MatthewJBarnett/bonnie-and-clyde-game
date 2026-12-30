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
 giver:{name:'Tully Banks',preset:'worker',location:'west_dallas_scrap',resident:'tully_banks'},requires:{afterDay:20,heatMax:2},
 blurb:'A buyer in Joplin wants two cars, and it is Tuesday. Tully has written down what they look like. He has not written down whose they are, or what one of them does on Tuesdays.',
 setup:{hour:21,weather:'clear'},
 spawn:[res('tully','worker','Tully Banks','tully_banks',at('west_dallas_scrap',2,1),{behavior:'work'})],
 stages:[
  {type:'dialogue',with:'tully',lines:[
   ['tully',"Evening. Don't lean on that fender, it's sold. Now. I got a gentleman in Joplin who buys motor cars like my wife buys hats."],
   ['clyde','What kind of hats?',{any:true,blanche:'What kind of hats?',ma_barker:'What does she do with them?'}],
   ['tully',"One roadster, cream, from in front of the Adolphus Annex. One Packard, black, from behind the Blue Lantern. I wrote it on a pork chop wrapper. Don't lose it, my supper's on the other side."],
   ['bonnie',"There's a word crossed out by the Packard.",{any:true,nelson:'What\'s this? Something\'s scratched out by the Packard. What\'s it say?'}],
   ['tully',"So there is. It said 'hurry'."]]},
  {type:'goto',at:'dallas_hotel',radius:22,objective:'Drive to the Hotel Adolphus Annex',spawn:[
    car('buick','buick_roadster',road('dallas_hotel',14,12),{locked:true,color:0xe6d9b4}),
    res('valet','man_town','Cecil Monroe','cecil_monroe','dallas_hotel',{behavior:'guard'})],
   say:[['bonnie','Richest street in Texas and the poorest, and you can walk it in two minutes.',{any:true,st_clair:'Two minutes\' walk from that camp to this carpet. It\'s the same in New York, but there you need a train.'}],['clyde','I never could. They always sent somebody to walk me back.']]},
  {type:'choice',prompt:'The cream roadster is at the kerb. The doorman has the key.',checkpoint:true,options:[
   {id:'charm',text:'Bonnie asks for her car',goto:'charm'},
   {id:'wires',text:"Clyde doesn't need a key",goto:'wires'}]},
  label('charm'),
  {type:'dialogue',with:'valet',lines:[
   ['bonnie',"Be a lamb and bring round my husband's roadster. The cream one. If he comes down first he'll want to drive, and he's had the oysters.",{any:'Be so good as to bring round Mr. Hargrove\'s roadster. The cream one. If he comes down first he\'ll want to drive, and he\'s had the oysters.',dillinger:'Bring round the Hargrove roadster, would you, chief? The cream one. He\'s upstairs with the oysters, and she\'s in a hurry.',nelson:'The cream one. It\'s mine. What, I don\'t look like it\'s mine?',kelly:'Bring round the cream roadster, my good man. You may recognise me. No? It\'s Mr. Hargrove\'s.',ma_barker:'Young man, bring my son\'s motor car. The cream one. If he comes down first he\'ll want to drive, and he\'s had the oysters.',st_clair:'Mr. Hargrove\'s roadster, please. The cream one. He has had the oysters, and I don\'t mean to be driven by oysters.',as:'owner'}],
   ['valet',"Mr. Hargrove's car, madam? Mr. Hargrove gave me to understand that his wife was in Galveston.",{any:'Mr. Hargrove\'s car? Mr. Hargrove gave me to understand that he was alone in Dallas, and that his wife was in Galveston.'}],
   ['bonnie','Did he. Well, thank you, Cecil. That\'s very interesting to know.',{any:true,as:'owner'}],
   ['valet',"Nineteen years I have held this door, madam, and it is remarkable how little I have seen from it. The key is in her. I would go now.",{any:'Nineteen years I have held this door, and it is remarkable how little I have seen from it. The key is in her. I would go now.'}]]},
  jump('drive'),
  label('wires'),
  {type:'minigame',game:'hotwire',opts:{difficulty:1,vehicle:'buick'},objective:'Start the roadster before the doorman turns round',onDone:{heat:.6}},
  label('drive'),
  {type:'steal',vehicle:'buick',deliver:'west_dallas_scrap',objective:'Take the roadster over the viaduct to Tully',checkpoint:true,failIf:[{vehicleDestroyed:'buick'}],
   say:[['clyde',"Straight eight. Hear that? That's a sewing machine with a temper.",{any:true,buck:'Listen at that engine. My brother\'d propose to it.',nelson:'Straight eight. Listen to that. Oh, listen to that. Nobody talk to me for a mile.'}],['bonnie',"It has a lipstick in the glovebox. Not a Galveston sort of lipstick.",{any:true,blanche:'There\'s a lipstick in the glovebox. I\'m sorry I looked. It\'s not a married sort of lipstick.'}]]},
  {type:'dialogue',with:'tully',lines:[['tully','Oh, she\'s pretty. She was never here. Now the other one, and mind: the fellow who owns it doesn\'t take taxis.'],['clyde','Who owns it, Tully?',{any:true,nelson:'Whose is it? No, Tully. Whose IS it?'}],['tully',"A public servant. That's all I'm paid to know."]]},
  {type:'goto',at:'dallas_speakeasy',radius:40,objective:'Go to the Blue Lantern and leave the car a little way off',checkpoint:true,spawn:[
    car('packard','packard',road('dallas_speakeasy',-16,-12),{locked:true,color:0x0c0c0e}),
    ped('wheelman','deputy','Officer Burl Stacey',road('dallas_speakeasy',-10,-9),{behavior:'guard',weapon:'revolver'}),
    ped('bouncer','gangster','Neck Hollis','dallas_speakeasy',{behavior:'guard',weapon:'revolver'})]},
  {type:'choice',prompt:'The driver is a policeman, asleep with his hat over his eyes and the window down. The doorman of the Blue Lantern is watching you cross the street.',timeLimit:20,options:[
   {id:'round',text:'Bang on the roof. "Captain wants her round the back. Now. He\'s got company."',goto:'ask_him',effects:{flags:{dr_told_stacey:true}}},
   {id:'wash',text:'Take off your coat, find a bucket, and start washing the car',goto:'wash'}]},
  label('ask_him'),
  {type:'dialogue',with:'wheelman',lines:[['wheelman','Huh? Company? What, HER? Lord. Mind the car, will you, bud, I have to go and hide his other hat.'],['clyde','Take your time.',{any:true}]]},
  jump('in_packard'),
  label('wash'),
  {type:'collect',keys:['pk_bucket','pk_rag'],objective:'Nobody ever stopped a person who was washing a car. A bucket from the alley, a rag off the line',spawn:[{key:'pk_bucket',type:'pickup',item:'milk_can',label:'A bucket',at:road('dallas_speakeasy',-24,-10),quest:true},{key:'pk_rag',type:'pickup',item:'bandana',label:'A rag. It was somebody\'s shirt',at:road('dallas_speakeasy',-6,-14),quest:true}],say:[['bouncer','Get behind the ears. He looks behind the ears.'],['wheelman','(Without opening his eyes.) Don\'t scratch her.'],['bonnie','Lift your elbow, Officer.',{any:true}],['wheelman','(He lifts it. Presently he gets out, to give you room, and goes in for a beer.)']]},
  label('in_packard'),
  {type:'dialogue',lines:[['bonnie',"Clyde. The driver's got a badge on.",{any:'The driver\'s got a badge on.',bonnie:'{other}. The driver\'s got a badge on.',nelson:'The driver\'s a cop. I\'m not stopping. I\'m just telling you he\'s a cop.'}],['clyde','Then he ought to know better than to leave the window down.',{any:true,dillinger:'Then he\'ll be happy to know where it went. In a while.',if:{party:2}}]]},
  {type:'minigame',game:'hotwire',opts:{difficulty:2,vehicle:'packard'},objective:'Wire the Packard'},
  {type:'enter',vehicle:'packard',objective:'Get in the Packard',onDone:{heat:1.6}},
  {type:'lose',key:'beatcar',distance:150,objective:'Shake off the police car. It keeps saluting',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'packard'}],spawn:[ped('beatcop','deputy','Patrolman',road('dallas_speakeasy',-40,-14),{behavior:'drive'}),car('beatcar','ford_police',road('dallas_speakeasy',-42,-14),{driver:'beatcop'})],
   say:[['bonnie','They\'re awful upset for one motor car.',{any:true,dillinger:'That\'s a lot of siren for one Packard.',kelly:'Is this about me? It might be about me.'}],['A voice from the back','Thirteen.'],['clyde','What did you say?',{any:'What was that?',nelson:'Who said that? WHO SAID THAT?',kelly:'Who said thirteen?'}],['bonnie',"I didn't say anything.",{any:'Nobody said anything.',if:{party:2}}],['A voice from the back',"Thirteen salutes since Elm Street. I counted. I can't help it."]]},
  {type:'interact',at:DRAIN,prompt:'Lift out the back seat',hold:2.5,objective:'Pull in at the mouth of the storm drain and see who is talking',music:'tension'},
  {type:'dialogue',with:'arlo',checkpoint:true,spawn:[ped('arlo','man_town','Arlo Finney',road('dallas_boxing',-66,26),{essential:true,behavior:'follow',resident:'arlo_finney'})],lines:[
   ['arlo',"Thank you. Arlo Finney. I keep the books at the Blue Lantern. Kept. Captain Teller was going to show me the river."],
   ['clyde',"This is Roy Teller's car?",{any:true,bonnie:'This is Roy Teller\'s car?',st_clair:'This is a captain\'s car. I\'ll be. And you\'re what he keeps under the seat.'}],['arlo',"Licence 14-802, two thousand miles on it, nine of them with me under the seat."],
   ['bonnie','What did you do to him?',{any:true,nelson:'What\'d you do to him? Whatever it was, good.',ma_barker:'What did you do, you poor thing?'}],
   ['arlo',"Nothing. He burned the ledger last night. Then somebody told him I don't need one. Fifty dollars Tuesdays from the Lantern. Fifteen from the pawn shop. Ten from the barber on Crowdus, and a window. I've got four years of it. I've got it by date."],
   ['clyde','What day is it?',{any:true}],['arlo','Tuesday. ...Oh. Oh, my. It will be just about time. He never gets out, you see. He stops, he dips the lamps twice, and a hand comes out of the dark with an envelope in it. Nobody has ever looked to see who is driving.']]},
  {type:'collect',keys:['env_a','env_b','env_c','env_d'],timeLimit:270,music:'tension',checkpoint:true,failIf:[{vehicleDestroyed:'packard'}],objective:'Captain Teller\'s Tuesday round, in Captain Teller\'s car, half an hour before Captain Teller can find a taxi. Four doors, in any order. Dip the lamps. Do not say thank you, he never does',onFail:{flags:{dr_teller_taxi:true}},
   spawn:[pick('env_a','registered_mail',road('dallas_pawn',4,14),'Envelope from the pawn shop: $15'),pick('env_b','registered_mail',road('dallas_barber',4,14),'Envelope from the barber: $10, and $2.25 for a window'),pick('env_c','registered_mail',road('dallas_market',6,24),'Envelope from the market: $20, damp'),pick('env_d','registered_mail',road('dallas_jazz',4,16),'Envelope from the Jazz Hall: $25, in dimes')].map(p=>({...p,quest:true})),
   say:L(`arlo: Twice. Dip them twice. ...There's the hand.
A voice in a doorway: That's all there is this week, Captain. The kid's been sick.
bonnie: He sat outside there every Tuesday for four years. He heard that every Tuesday.
> any`)},
  jump('taxi','dr_teller_taxi'),
  {type:'dialogue',lines:L(`arlo: Seventy-two dollars and a quarter, before eleven. He never did it under the hour. You drive a good round.
clyde: Don't tell anybody.
> any`)},
  jump('counted'),
  label('taxi'),
  {type:'lose',key:'taxi_car',distance:170,music:'chase',objective:'There is a taxi in the mirror, with a police captain leaning out of it, and the meter is running',failIf:[{vehicleDestroyed:'packard'}],spawn:[ped('cabbie','man_town','Taxi driver',road('dallas_jazz',-60,16),{behavior:'drive',essential:true}),car('taxi_car','ford_model_a',road('dallas_jazz',-62,16),{driver:'cabbie',color:0xd9a520})],say:L(`Captain Teller, from the taxi: THAT'S MY CAR! THAT'S MY TUESDAY!
Taxi driver: That's forty cents, Captain! You want me to go faster, it's fifty!`)},
  label('counted'),
  {type:'choice',prompt:"There is a crooked captain's whole career sitting on the back seat, polishing its spectacles, with four envelopes in its lap. Where does Arlo go?",checkpoint:true,options:[
   {id:'opal',text:'To Opal Reeves at the Dispatch. Print it.',goto:'opal',effects:{flags:{dr_arlo_paper:true},sympathy:5}},
   {id:'dunning',text:'To Sergeant Dunning. The one straight cop they have.',goto:'dunning',effects:{flags:{dr_arlo_dunning:true},sympathy:2}},
   {id:'freight',text:'Out of Texas, in a boxcar, tonight',goto:'freight',effects:{flags:{dr_arlo_freight:true}}}]},
  label('opal'),
  {type:'escort',key:'arlo',at:'dallas_paper',objective:'Take Arlo to the Dallas Dispatch',failIf:[{dead:'arlo'}],spawn:[res('opal','woman_town','Opal Reeves','opal_reeves','dallas_paper')]},
  {type:'dialogue',with:'opal',lines:[
   ['opal',"Envelopes. In their own handwriting. That's something. But I can't print a man's memory. Any lawyer would... what was the third of March?"],['arlo','Thursday. He was two days late. Fifty from us, fifteen from Adler, and he had the crab.'],
   ['opal',"...Get him a chair. Get him a typewriter. Oh, you beautiful, terrible people.",{any:true,st_clair:'...Get him a chair. Get him a typewriter. Madame St. Clair, I believe this is how you began.'}]]},
  jump('home'),
  label('dunning'),
  {type:'escort',key:'arlo',at:'dallas_barber',objective:"Bring Arlo to Moses Tate's back room to meet Sergeant Dunning",failIf:[{dead:'arlo'}],spawn:[res('dunning','deputy','Sgt. Walt Dunning','walt_dunning',at('dallas_barber',1,-2),{behavior:'sit',weapon:'revolver'}),res('moses','man_town','Moses Tate','moses_tate',at('dallas_barber',-1,1),{behavior:'work'})]},
  {type:'dialogue',with:'dunning',lines:[
   ['moses',"Shop's closed, the Sergeant's getting his neck done, and I have gone deaf. It comes and goes."],
   ['dunning','I ought to put cuffs on you, Barrow.',{any:'I ought to put cuffs on you, {name}.'}],['clyde','You ought to ask him about this window first.',{any:true,st_clair:'You ought to ask him about this window first, Sergeant. I collect that kind of story.'}],
   ['arlo','Broken on the ninth of February. Charged to the barber. Two dollars and a quarter, and he wanted a receipt.'],
   ['dunning',"...He charged Moses for it. All right. Mr. Finney is going to stay with my sister. She has a great deal of knitting and a shotgun. Go home, Barrow, before I remember what I am.",{any:'...He charged Moses for it. All right. Mr. Finney is going to stay with my sister. She has a great deal of knitting and a shotgun. Go home, all of you, before I remember what I am.'}]]},
  jump('home'),
  label('freight'),
  {type:'escort',key:'arlo',at:'dallas_station',objective:'Get Arlo to the freight yard behind Union Terminal',failIf:[{dead:'arlo'}],spawn:[ped('bull','guard','Railroad bull',at('dallas_station',24,12),{behavior:'wander',weapon:'bat'})]},
  {type:'dialogue',with:'arlo',lines:[
   ['arlo',"Thirty-eight cars. The nineteenth is open and dry. I'd have liked to be a railroad man."],['bonnie','What will you do up north?',{any:true,ma_barker:'What\'ll you do up there? You\'ll want a proper coat.'}],
   ['arlo',"Count something honest. Mr. Barrow, the safe in the Lantern is 9, 31, 14. They'll have changed it. But Neck Hollis can't remember numbers, so it'll be on the underside of the bar.",{any:'Count something honest. If you ever need it, the safe in the Lantern is 9, 31, 14. They\'ll have changed it. But Neck Hollis can\'t remember numbers, so it\'ll be on the underside of the bar.'}]],onDone:{money:90}},
  label('home'),
  {type:'choice',prompt:'Four envelopes, seventy-two dollars and a quarter. Arlo has written on the back of each one what it was for.',options:[
   {id:'back',text:'Drive the round again, backwards, and hand them out of the window',goto:'give_back',effects:{flags:{dr_tuesday_returned:true},sympathy:6,opinions:{sol_adler:8,moses_tate:8,lila_fontaine:6}}},
   {id:'keep',text:'It is stolen money. That makes it ours',goto:'keep_it',effects:{flags:{dr_tuesday_kept:true},money:72,sympathy:-4}}]},
  label('give_back'),
  {type:'race',checkpoints:[road('dallas_jazz',4,16),road('dallas_market',6,24),road('dallas_barber',4,14),road('dallas_pawn',4,14)],laps:1,rivals:[],inVehicle:true,timeLimit:260,objective:'The round again, the other way about. Dip the lamps, put an envelope into the hand, and go before it can ask',music:'town',
   say:L(`A voice in a doorway: Captain? That's all I... What's this? What do you want me to DO with it?
bonnie: Get the kid some oranges.
> any`)},
  label('keep_it'),
  {type:'enter',vehicle:'packard',objective:'Get back in the Packard'},
  {type:'deliver',vehicle:'packard',at:'west_dallas_scrap',objective:'Deliver the Packard to the scrapyard',checkpoint:true,failIf:[{vehicleDestroyed:'packard'}]},
  {type:'dialogue',with:'tully',lines:[
   ['tully','You took your time. Anything in it?'],['clyde','Why, what would be in it?',{any:true,dillinger:'Not a thing. Why, are you missing somebody?'}],
   ['tully',"The word I crossed out was 'Teller'. I thought about it all through supper, and I figured you'd rather be paid than warned."],
   ['bonnie',"Next time, Tully, write smaller and tell bigger.",{any:true,nelson:'Next time, write it BIG. You got a pencil? I\'ll hold your hand.',st_clair:'I pay for information, Tully. You ought to try selling it.'}]],onDone:{flags:{dr_tully_paid:true}}}],
 rewards:{money:140,fame:4,items:{spare_plates:2},opinions:{tully_banks:10},places:{dallas_speakeasy:{guarded:true}},unlock:{flags:{dr_shopping_list_done:true}}},
 medals:[{id:'time',text:'Both cars delivered in under 16 minutes',test:'time<960'},{id:'paint',text:'Not a scratch worth mentioning',test:'vehicleHealth>80'},{id:'clean',text:'Nobody killed',test:'noKills'}],
 news:{headline:"POLICE CAPTAIN'S PACKARD TAKEN FROM OUTSIDE CAFE",body:'Capt. R. Teller of the Dallas force reports the theft of his automobile from an address on the west side, which he had visited, he says, to use the telephone. Asked if there had been anything in the car, he said no. He was asked twice.'},
 epilogue:'The Packard was painted green before breakfast. It is still in Joplin, driven by a dentist.'};

const m02={id:'sm_driving_02',title:"Three O'Clock at Crane's",kind:'side',theme:'driving',date:'June 1932',
 giver:{name:'Hattie Yoder',preset:'woman_town',location:'dallas_pawn',resident:'hattie_yoder'},requires:{afterDay:110,heatMax:2},
 blurb:"Hattie Yoder has three hundred and sixty dollars, a bus that broke down, and until three o'clock to put the money in a banker's hand on the other side of the map.",
 setup:{hour:14,weather:'heat'},
 spawn:[res('hattie','woman_town','Hattie Yoder','hattie_yoder',at('dallas_pawn',2,2),{behavior:'follow'}),res('sol','man_town','Sol Adler','sol_adler',at('dallas_pawn',1,-1),{behavior:'work'})],
 stages:[
  {type:'dialogue',with:'hattie',lines:[
   ['sol',"Three hundred and sixty. For a pump organ. I don't play, my wife doesn't play, I have no idea what came over me."],
   ['hattie',"It was my mother's. It's money now. You two. You have the look of people who drive too fast.",{any:'It was my mother\'s. It\'s money now. You there. You have the look of somebody who drives too fast.'}],
   ['bonnie',"We've been told.",{any:'That\'s been mentioned.',nelson:'Too fast for what?',ma_barker:'I don\'t. I only sit beside it.'}],
   ['hattie',"The note on our store is due at Mr. Silas Crane's window in Boise City by three today. Not a minute after. He told me so himself, and he smiled. I had a bus ticket. The bus is on fire."],
   ['clyde','Three o\'clock. That\'s an hour and a half to cross the whole country.',{any:true,nelson:'Hour and a half. I\'ll do it in an hour ten. Get in. What\'s she got, a hat? Hold the hat.'}],['hattie','I can hold my own hat.']]},
  {type:'collect',keys:['money'],objective:'Pick up the envelope',spawn:[pick('money','yoder_money',at('dallas_pawn',-1,1),"The Yoders' $360")]},
  {type:'enter',vehicle:'any',objective:'Get Hattie into a fast car',checkpoint:true},
  {type:'goto',at:'grapevine_store',radius:16,inVehicle:true,timeLimit:240,objective:'Get over the viaduct and up to Grapevine',music:'chase',failIf:[{dead:'hattie'}],
   say:[['hattie',"Clem and I drove out here in a wagon in 1906. It took nine days. I'd like you to know I thought that was hasty."],['clyde',"Ma'am, are you all right back there?",{any:true,blanche:'Mrs. Yoder, have you got something to hold on to?',nelson:'You okay back there, lady?'}],['hattie','I\'m having a very nice time. Mind that chicken.']],
   spawn:[ped('pell','man_town','Mr. Lionel Tweed','grapevine_store'),car('pellcar','plymouth',road('grapevine_store',14,8),{color:0x1b2a22,locked:true})]},
  {type:'collect',keys:['pit_gas','pit_water','pit_oil'],timeLimit:45,onFail:{flags:{dr_slow_pit:true}},objective:'Gas, water, oil, all three at once. The old man who does it is asleep, and Hattie is reading out the time',checkpoint:true,spawn:[{key:'pit_gas',type:'pickup',item:'jerrycan',label:'Can of gasoline',at:at('grapevine_store',8,12),quest:true},{key:'pit_water',type:'pickup',item:'radiator_water',label:'Bucket for the radiator',at:at('grapevine_store',-7,12),quest:true},{key:'pit_oil',type:'pickup',item:'motor_oil',label:'Quart of oil',at:at('grapevine_store',2,16),quest:true}],say:[['hattie',"Twenty-nine minutes past. I am not hurrying you. I am only reading it."]]},
  {type:'dialogue',with:'pell',lines:[
   ['pell',"Might I have a word with the driver, out of the lady's hearing? I represent Mr. Crane. He would so much rather have the store than the money. There is a hundred dollars in this for a flat tyre.",{any:true}],
   ['clyde','Whose tyre?',{any:true,nelson:'What\'d you just say to me?'}],['pell','Yours. Somewhere scenic.']]},
  {type:'choice',prompt:'A hundred dollars to be ten minutes late.',options:[
   {id:'keep',text:"Take the hundred, and drive like you hadn't",goto:'keep',effects:{flags:{dr_pell_fleeced:true},money:100}},
   {id:'tyre',text:"Give Mr. Tweed the flat tyre instead",goto:'tyre',effects:{flags:{dr_pell_flat:true},sympathy:2}}]},
  label('tyre'),
  {type:'interact',at:road('grapevine_store',14,8),prompt:"Let the air out of Tweed's tyres",hold:2,timeLimit:30,objective:"See to Mr. Tweed's Plymouth",say:[['pell',"I say. I say! That's scenic enough!"]]},
  label('keep'),
  {type:'goto',at:'enid_armory',radius:30,inVehicle:true,timeLimit:125,objective:'Over the Red River and north',checkpoint:true,failIf:[{dead:'hattie'}],
   say:[['hattie',"What did that man want?"],['bonnie','To buy our tyres.',{any:true,floyd:'He\'s buying farms, ma\'am. One tyre at a time.'}],['hattie',"That's Lionel Tweed. His mother would be ashamed, if she hadn't raised him to it."]]},
  {type:'goto',at:'boise_bank',radius:12,timeLimit:120,objective:'Get Hattie to the Cimarron State Bank',checkpoint:true,failIf:[{dead:'hattie'}],
   spawn:[res('crane','banker','Mr. Silas Crane','silas_crane','boise_bank'),res('clem','farmer','Clem Yoder','clem_yoder',at('boise_store',2,0))]},
  {type:'dialogue',with:'crane',checkpoint:true,lines:[
   ['crane',"What a shame. We closed four minutes ago, Mrs. Yoder. See for yourself: the clock over the counter. Four minutes past three."],
   ['bonnie',"I've thirteen minutes to.",{any:'It\'s thirteen minutes to.',dillinger:'I\'ve got thirteen minutes to, sport, and I\'m fussy about clocks in banks.',ma_barker:'I have thirteen minutes to three, and this watch was my mother\'s.',st_clair:'It is thirteen minutes to three, Mr. Crane. I once closed a book early on a man. I never did it with a chair.'}],['crane','Then I should have that seen to, miss. This is the only clock in town, so it is the only time in town.',{any:'Then I should have that seen to. This is the only clock in town, so it is the only time in town.'}],
   ['hattie',"You've moved it. You wicked old man. You got up on a chair and you moved it."],
   ['crane','Prove it by three.']]},
  {type:'choice',prompt:"The bank's wireless is playing dance music to the empty lobby. It is thirteen minutes to three, whatever the wall says.",options:[
   {id:'radio',text:'The border station gives the time on the air. Get them to give it NOW.',goto:'radio',effects:{flags:{dr_clock_radio:true},sympathy:7}},
   {id:'gun',text:"Help Mr. Crane set his clock, at gunpoint",goto:'gun',effects:{flags:{dr_clock_gun:true},heat:1.5,sympathy:2}}]},
  label('radio'),
  {onFail:{flags:{dr_clock_gun:true,dr_clock_radio:false},heat:1},type:'goto',at:'radio_mast',radius:14,timeLimit:110,objective:'Race out to the Border Radio Station',music:'chase',say:[['clyde','If they shut that door on me I\'m going through it.',{any:true,nelson:'They shut that door, I\'ll drive in.'}]],spawn:[ped('sparks','worker','Sparks Delgado',at('radio_mast',-2,1),{behavior:'work',resident:'sparks_delgado'})]},
  jump('three','dr_clock_gun'),
  {type:'dialogue',with:'sparks',lines:[['sparks','The time? We do it on the hour. Everybody sets by us, from here to Canada.'],['bonnie',"Could you do it at nine minutes to? For a lady with a pump organ?",{any:true,kelly:'Now, son, you don\'t know who\'s asking. I\'m not going to say. It\'s for a lady with a pump organ.'}],['sparks',"...Is this about Crane? He foreclosed my uncle. Hold this wire. Don't lick your fingers."]]},
  {type:'interact',at:at('radio_mast',-2,-1),prompt:'Hold the wire to the terminal',hold:4,objective:'Help Sparks break into the dance music'},
  {type:'cutscene',title:'Nine minutes to three',shots:[
   shot(at('radio_mast',0,0),[4,1.7,4],at('radio_mast',-2,0),5,[['sparks','"We interrupt the Hotel Crystal Orchestra. The correct time is two fifty-one."']],{fov:36}),
   shot('boise_bank',[5,1.7,6],'boise_bank',6,[['sparks','"Mr. Silas Crane of Boise City, your clock is seventeen minutes fast. There is a lady at your window. Everybody say hello to Hattie."']],{fov:44,move:[-.8,0,-.8]})]},
  {type:'goto',at:'boise_bank',radius:12,objective:'Go back to the bank',music:'town'},
  {type:'dialogue',with:'crane',lines:[['crane',"The whole street is looking in at the window."],['hattie',"So they are. Wave, Silas. And count it."],['clem','Hm.'],['hattie',"That's right, Clem. In front of everybody."]]},
  jump('pay'),
  label('three'),
  {type:'dialogue',with:'hattie',lines:L(`hattie: That's gone three. That's gone three by the honest clock, too.
clyde: Ma'am, how do you feel about a dishonest one?
> any
hattie: I was brought up strict. I'll look at the ceiling.`)},
  label('gun'),
  {type:'hold_up',key:'crane',objective:'Persuade Mr. Crane that it is ten to three'},
  {type:'dialogue',with:'crane',lines:[['crane','This is robbery!'],['bonnie',"No, sir. We're putting money IN. I want you to remember that, because I don't believe it's ever been done.",{any:'No, sir. We\'re putting money IN. Remember that, because I don\'t believe it\'s ever been done.',dillinger:'No, sir, it\'s a deposit. I\'ve never made one before. Is there a form?',floyd:'No, sir. We\'re putting it IN. I came to a bank to pay a farm off once before, only they wouldn\'t open the drawer.'}]]},
  label('pay'),
  {type:'deliver',item:'yoder_money',at:'boise_bank',objective:"Put $360 in Mr. Crane's hand and take the note",checkpoint:true},
  {type:'dialogue',with:'hattie',lines:[['hattie',"Paid. Well. Thirty years I've played that organ badly, and it never sounded so good."],['bonnie','What do we owe you for the company?',{any:true,blanche:'Thank you for coming with us, Mrs. Yoder. I enjoyed the chicken. I mean that we missed it.'}],['hattie',"Come by the store. You don't pay on Mondays. If anybody asks, I'll say Clem's bad with sums."]],onDone:{flags:{dr_yoders_clear:true}}},
  {type:'interact',at:at('boise_bank',5,-6),prompt:'Climb on the crate and move the hands',hold:3,timeLimit:50,checkpoint:true,objective:'Mr. Crane has two clocks. The big one over the street door is still seventeen minutes fast, and he is reading it out to the sheriff on the telephone. Get up there, and give the town its seventeen minutes back',onFail:{heat:1,flags:{dr_clock_left_fast:true}},
   say:L(`crane: ...at a quarter past three exactly, Sheriff! By the clock over my own door!
bonnie: What does it say now, Mr. Crane?
> any
crane: It says... two minutes to. ...Disregard that, Sheriff. It has not happened yet.`)}],
 rewards:{money:25,fame:3,items:{pie:1,canned_beans:3},opinions:{hattie_yoder:20,clem_yoder:15,silas_crane:-25},places:{boise_store:{priceFactor:.7}},unlock:{flags:{dr_clock_done:true}}},
 medals:[{id:'time',text:'Paid in full in under 12 minutes',test:'time<720'},{id:'clean',text:'No interest charged in blood',test:'noKills'},{id:'whole',text:'Hattie never spilled her hat',test:'vehicleHealth>70'}],
 news:{headline:'BANK CLOCK FOUND TO BE SEVENTEEN MINUTES FAST',body:'Mr. S. Crane, of the Cimarron State Bank, blames the vibration of passing trucks. The clock has since been corrected. The town has taken to asking it the time anyway, loudly, through the door.'},
 epilogue:'In September a crate came to the Mercantile from a pawnshop in Dallas. It took four men to lift. The label said NOBODY HERE CAN PLAY IT. S.A.'};

const m03={id:'sm_driving_03',title:'Flare Path',kind:'side',theme:'driving',date:'September 1932',
 giver:{name:'Hattie Yoder',preset:'woman_town',location:'enid_airfield',resident:'hattie_yoder'},requires:{afterDay:185},
 blurb:"Wes Tolliver is up in the dark with an empty tank, no lamps on the field, and a passenger half of Boise City would like a word with.",
 setup:{hour:22,freezeTime:true,weather:'cloudy'},
 spawn:[res('hattie','woman_town','Hattie Yoder','hattie_yoder','enid_airfield')],
 stages:[
  jump('friend','dr_clock_done'),
  jump('field'),
  label('friend'),
  {type:'dialogue',with:'hattie',lines:[['hattie',"You two again. Good. You were late last time too, and it came out all right.",{any:'You again. Good. You were late last time too, and it came out all right.'}]]},
  label('field'),
  {type:'dialogue',with:'hattie',lines:[
   ['hattie',"Hush. Hear it? Third time round. That's Wes, and that's his engine coughing."],['clyde','Why has he not come down, Mrs. Yoder?',{any:true,nelson:'So why don\'t he land?'}],
   ['hattie',"Onto what? It's black as a boot out there. There are three oil pots in the hangar. I'm fifty-three and I can carry one. You have a motor car."],
   ['bonnie','What is he carrying that makes a man fly at night?',{any:true,st_clair:'Nobody flies in the dark for a wage, Mrs. Yoder. What\'s in the machine?'}],['hattie',"My two hundred and twelve dollars. Get him down, and then I'll be polite."]]},
  {type:'collect',keys:['pot_a','pot_b','pot_c'],checkpoint:true,timeLimit:75,onFail:{flags:{dr_wes_rough:true}},objective:'Collect the three oil pots from the hangar',music:'tension',spawn:[
    pick('pot_a','flare_pot',at('enid_airfield',-6,-4),'Oil pot'),pick('pot_b','flare_pot',at('enid_airfield',0,-6),'Oil pot'),pick('pot_c','flare_pot',at('enid_airfield',7,-3),'Oil pot')]},
  jump('rough','dr_wes_rough'),
  {onFail:{flags:{dr_wes_rough:true}},type:'interact',at:at('enid_airfield',-90,34),prompt:'Set and light the pot',hold:1.2,timeLimit:60,objective:'Light the west end of the strip',checkpoint:true,say:[['hattie','West end first! He comes in off the wind!']]},
  {onFail:{flags:{dr_wes_rough:true}},type:'interact',at:at('enid_airfield',0,34),prompt:'Set and light the pot',hold:1.2,timeLimit:45,objective:'Light the middle',say:[['clyde','He just stopped coughing.',{any:true,nelson:'That\'s no cough. That\'s no fuel.'}],['bonnie','That\'s not better, is it.',{any:true,blanche:'That\'s not better, is it? I don\'t think that\'s better.',if:{party:2}}]]},
  {onFail:{flags:{dr_wes_rough:true}},type:'interact',at:at('enid_airfield',90,34),prompt:'Set and light the pot',hold:1.2,timeLimit:45,objective:'Light the east end'},
  jump('rough','dr_wes_rough'),
  {onFail:{flags:{dr_wes_rough:true}},type:'goto',at:at('enid_airfield',104,20),radius:14,inVehicle:true,timeLimit:50,objective:'Park with your headlamps shining down the strip',say:[['bonnie','Lamps on! Give him an end to stop at!',{any:true,nelson:'Lamps! LAMPS! Give the guy a wall to stop at!'}]]},
  jump('rough','dr_wes_rough'),
  {type:'cutscene',title:'Down',shots:[
   shot(at('enid_airfield',60,34),[0,1.4,9],at('enid_airfield',-90,34),4,[['clyde',"I don't hear nothing.",{any:'I don\'t hear anything.',floyd:'I don\'t hear nothing.'}],['bonnie','He\'s gliding.',{any:true}]],{fov:50}),
   shot(at('enid_airfield',20,34),[10,2,7],at('enid_airfield',0,30),5,[['Wes Tolliver','Whoo! Did you see that? I didn\'t! I had my eyes shut!']],{fov:38,move:[-1,0,0]})]},
  jump('ground'),
  label('rough'),
  {type:'rescue',key:'wes',at:at('enid_airfield',40,20),timeLimit:100,checkpoint:true,music:'chase',objective:'He came down blind, on his nose, past the end of the strip. Get Wes out before the oil catches',
    spawn:[res('wes','worker','Wes Tolliver','wes_tolliver',at('enid_airfield',122,44),{behavior:'cower'}),res('rusk','man_town','Jack Rusk','jack_rusk',at('enid_airfield',118,46),{behavior:'follow'}),{key:'wreckfire',type:'prop',prop:'campfire',at:at('enid_airfield',124,47)}],
    say:L(`Wes Tolliver: Is that the ground? I've been looking all over for it.
hattie: Leave the machine! Leave it! Get HIM!
Wes Tolliver: She's all I've got. She's not paid for.`),onDone:{opinions:{wes_tolliver:-8}}},
  label('ground'),
  {type:'dialogue',with:'wes',checkpoint:true,spawn:[res('wes','worker','Wes Tolliver','wes_tolliver',at('enid_airfield',8,26)),res('rusk','man_town','Jack Rusk','jack_rusk',at('enid_airfield',11,27),{behavior:'follow'})],lines:[
   ['rusk',"Friends! Jack Rusk, Rusk Petroleum. You've just saved the most valuable man in East Texas."],
   ['hattie',"Jack Rusk. You sold me and Clem a sixteenth of an oil well."],['rusk','Mrs. Yoder! And how is...'],
   ['hattie',"You sold that same sixteenth to the Lutherans."],['wes','He told me he was a dentist.']]},
  {type:'wait',seconds:4,objective:'Headlamps, on the Enid road',spawn:[
    ped('hired_a','gangster','Kilgore collector',road('enid_armory',20,8),{behavior:'drive',weapon:'shotgun'}),ped('hired_b','preacher','Pastor Aune, of the Lutherans',road('enid_armory',34,14),{behavior:'drive'}),
    car('hunt_a','ford_v8_sedan',road('enid_armory',22,8),{driver:'hired_a',color:0x14161a}),car('hunt_b','chevrolet_confederate',road('enid_armory',36,14),{driver:'hired_b',color:0x3a2020})],
  say:[['rusk',"Ah. Those would be the other investors. They're less religious."],['hattie',"The second car's the Lutherans."],['rusk',"...One of them is less religious."]]},
  {type:'enter',vehicle:'any',objective:'Get Rusk into the car',onDone:{flags:{dr_met_rusk:true}}},
  {type:'lose',key:'hunt_a',distance:190,objective:'Lose the collectors in the dark',music:'chase',checkpoint:true,failIf:[{dead:'rusk'}],
   say:[['rusk','They only shoot at the tyres. Generally. I\'ve had this explained to me.'],['clyde','Get your head down, Mr. Petroleum.',{any:true,dillinger:'Keep your head down, Mr. Petroleum. You\'re the merchandise.'}]]},
  {type:'goto',at:'ghost_town',radius:22,inVehicle:true,objective:'Hide at Old Calico',music:'explore',checkpoint:true,say:[['bonnie',"Whole town went for silver and there wasn't any. You'll feel right at home, Mr. Rusk.",{any:true}]]},
  {type:'dialogue',with:'rusk',lines:[
   ['rusk',"All right. I salted nothing. I oversold, which is arithmetic, not theft. But there's oil under that lease. I've smelled it. I've eighteen hundred feet of hole and four hundred feet of money left."],
   ['clyde',"How much in the satchel?",{any:true,st_clair:'And how much is in the satchel? You looked at it twice while you said that.'}],['rusk','Nine hundred. Other people\'s. Tell you what. Roll me. You win, you say where it goes. I win, you still say, but you say it nicely.']]},
  {type:'minigame',game:'dice',opts:{stake:10,rounds:3,opponent:'Jack Rusk'},optional:true,objective:'Roll Rusk for it in the old saloon. Somebody is singing, a long way off'},
  {type:'wait',seconds:9,remove:['hired_b','hunt_b'],checkpoint:true,music:'tension',objective:'One car is coming up the canyon with its lamps on. The people in it are singing a hymn, in parts',spawn:[
    ped('aune','preacher','Pastor Aune',road('ghost_town',22,16),{essential:true}),ped('luth','farmer','Lutheran with a pick handle',road('ghost_town',26,20),{count:4,spread:4,weapon:'bat'}),car('luthcar','chevrolet_confederate',road('ghost_town',32,22),{color:0x3a2020})],
   say:L(`Pastor Aune: Mr. Rusk! We have come about our sixteenth! There are eleven of us, and we are very disappointed!
rusk: They sing at you. All the way from Kilgore. Four-part harmony. It gets in behind the teeth.`)},
  {type:'choice',prompt:"Jack Rusk, nine hundred dollars and a dry hole. The front door is full of Lutherans. What happens to him?",checkpoint:true,options:[
   {id:'home',text:"Walk him out to them. Everybody drives to the Yoders' counter, and he pays the lot of them, face to face",goto:'home',effects:{flags:{dr_rusk_home:true},sympathy:6}},
   {id:'loose',text:'Hold the door while he goes out by the back, to drill his last four hundred feet',goto:'loose',effects:{flags:{dr_rusk_loose:true}}},
   {id:'rob',text:'Take the satchel, leave him the hat, and leave both to the Lutherans',goto:'rob',effects:{flags:{dr_rusk_robbed:true},money:900,sympathy:-10}}]},
  label('home'),
  {type:'escort',key:'rusk',at:'boise_store',objective:'Drive Rusk to Cimarron Mercantile. The Lutherans are right behind you, on the second verse',failIf:[{dead:'rusk'}],spawn:[res('clem','farmer','Clem Yoder','clem_yoder',at('boise_store',0,-2),{behavior:'work'}),ped('aune','preacher','Pastor Aune',road('boise_store',12,10),{essential:true})],
   say:L(`rusk: I could be ill. I could be taken ill, quite suddenly, near a railroad.
clyde: You could sit still.
> any
> nelson: You could be taken ill right NOW.`)},
  {type:'dialogue',with:'clem',lines:[['rusk',"Two hundred and twelve for the Yoders. Six hundred for the Lutherans. And ten for their trouble."],['Pastor Aune',"We were no trouble, Mr. Rusk. We sang."],['clem',"Hm."],['rusk',"He's a hard man to read."],['clem',"Leave us the paper, Rusk. The sixteenth. I'd as soon own a hole as nothing."],['bonnie',"Mr. Yoder, I believe you're a gambling man.",{any:true,dillinger:'Mr. Yoder, I\'d hate to play cards with you.'}],['clem','Hm.']],onDone:{flags:{dr_yoders_sixteenth:true}}},
  jump('done'),
  label('loose'),
  {type:'dialogue',with:'rusk',lines:[['rusk',"Four hundred feet. I'll name it for you. No? The Hattie Yoder Number One, then. She'll like that when she's stopped being angry, in or about 1950.",{any:true}],['clyde',"If it's dry, Rusk, don't let it be us that finds you.",{any:'If it\'s dry, Rusk, don\'t be anywhere we can find you.',floyd:'If it\'s dry, Rusk, you go and tell them so to their faces. All of them. Lutherans, too.'}]]},
  {type:'survive',seconds:40,checkpoint:true,music:'tension',objective:'Stand in the saloon door until Rusk is over the ridge. They are a church. Do not hurt anybody much',failIf:[{kills:1}],
   spawn:[ped('luth','farmer','Lutheran with a pick handle',road('ghost_town',14,10),{count:4,spread:4,weapon:'bat',behavior:'hostile'})],
   say:L(`Pastor Aune: Stand aside, please! We do not wish to strike you! Arne, strike him!
clyde: He'll drill it! He says there's oil!
> any
Pastor Aune: He told US that there was oil!`)},
  {type:'dialogue',with:'aune',lines:L(`Pastor Aune: He is gone. Well. Then we shall wait on the Lord, and also on Mr. Rusk. We are used to one of them.
bonnie: I'm sorry about your eye.
> any
Pastor Aune: It is quite all right. It is a very good door you make.`)},
  jump('done'),
  label('rob'),
  {type:'dialogue',with:'rusk',lines:[['rusk',"Well. There's a kind of comfort in it. I've been waiting twelve years for somebody to do that."],['bonnie',"Some of that's Hattie's, Clyde.",{any:'Some of that\'s Hattie\'s.',bonnie:'Some of that\'s Hattie\'s, {other}.',blanche:'Mrs. Yoder\'s money is in there.',floyd:'Two hundred and twelve of that\'s Hattie Yoder\'s.'}],['clyde','I know whose it is.',{any:'Everybody knows whose it is.',nelson:'I KNOW whose it is. Quit looking at me.',if:{party:2}}]],onDone:{opinions:{hattie_yoder:-20,jack_rusk:-25}}},
  {type:'enter',vehicle:'any',objective:'They have seen the satchel. Get to a car'},
  {type:'lose',key:'luthcar',distance:170,checkpoint:true,music:'chase',objective:'Outrun eleven Lutherans',
   spawn:[ped('aune','preacher','Pastor Aune',road('ghost_town',30,20),{essential:true,behavior:'drive'}),car('luthcar','chevrolet_confederate',road('ghost_town',32,22),{driver:'aune',color:0x3a2020})],
   say:L(`bonnie: They're gaining on us. They're SINGING, and they're gaining.
> any
clyde: Don't listen to it.
> any
> if party 2
bonnie: It's "A Mighty Fortress". I know the alto.
> any: It's "A Mighty Fortress". They've got a real good alto.`)},
  label('done')],
 rewards:{money:35,fame:3,items:{road_map:1},opinions:{wes_tolliver:15,hattie_yoder:10},unlock:{flags:{dr_flare_path_done:true,dr_airfield_lamps:true}}},
 medals:[{id:'time',text:'Down and hidden in under 10 minutes',test:'time<600'},{id:'clean',text:'Left the collectors alive and lost',test:'noKills'},{id:'whole',text:'Not hit once',test:'noDamage'}],
 news:{headline:'PILOT LANDS BY LIGHT OF KEROSENE',body:"W. Tolliver, crop-duster, put his machine down at Enid after dark by the light of three oil pots and a motor car. He says he will buy proper lamps. Mr. C. Yoder of Boise City, asked for a comment, said 'Hm.'"},
 epilogue:'The three pots stayed out on the strip. Somebody fills them every evening. Hattie says it is not her.'};

const TRACK=[at('kansas_racetrack',90,0),at('kansas_racetrack',58,-48),at('kansas_racetrack',-58,-48),at('kansas_racetrack',-90,0),at('kansas_racetrack',-58,48),at('kansas_racetrack',58,48)];
const m04={id:'sm_driving_04',title:'The Magpie',kind:'side',theme:'driving',date:'August 1932',
 giver:{name:'Knuckles Doyle',preset:'gangster',location:'dallas_boxing',resident:'knuckles_doyle'},requires:{afterDay:150,heatMax:2},
 blurb:'Knuckles Doyle has a car entered at the County Fairground and wants a driver who can come second.',
 setup:{hour:14,weather:'clear'},
 spawn:[res('doyle','gangster','Knuckles Doyle','knuckles_doyle',at('dallas_boxing',2,1))],
 stages:[
  {type:'dialogue',with:'doyle',lines:[
   ['doyle',"You're quick, kid. I seen quick. Quick is what gets hit. What I need Saturday is a fella who's quick and then, round about the last bend, thoughtful.",{any:'You\'re quick. I seen quick. Quick is what gets hit. What I need Saturday is somebody who\'s quick and then, round about the last bend, thoughtful.'}],
   ['clyde','You want me to lose.',{any:'You want us to lose.',dillinger:'I played ball for money, Mr. Doyle. I know what that sentence costs.',nelson:'You want me to LOSE?',as:'driver'}],['doyle',"I want you to be second. Lose is an ugly word. There's a hundred and twenty in second."],
   ['bonnie','Who\'s first?',{any:true,ma_barker:'Who gets first, then? There\'s always somebody gets first.'}],['doyle',"A dame they call the Magpie. Nobody beats her at the County Fair. So nobody'll be surprised, will they?"]]},
  {type:'goto',at:'kansas_racetrack',radius:45,objective:'Drive to the County Fairground',checkpoint:true,spawn:[
    ped('mag','woman_town','Mags "Magpie" Holloway',at('kansas_racetrack',-12,66),{essential:true,resident:'mags_holloway'}),
    ped('vale','gangster','Eddie Vale',at('kansas_racetrack',14,66)),ped('lyle','worker','Sawdust Ames',at('kansas_racetrack',34,70),{behavior:'work'}),
    ped('crowd','farmer','Fairgoer',at('kansas_racetrack',0,74),{count:8,spread:12,behavior:'wander'}),
    car('racer','ford_v8_b400',at('kansas_racetrack',4,60),{color:0x8a1f1f}),car('magcar','buick_roadster',at('kansas_racetrack',-8,60),{color:0xf2f2ee,locked:true}),car('valecar','chevrolet_confederate',at('kansas_racetrack',16,60),{color:0x2a3f66,locked:true})]},
  {type:'dialogue',with:'mag',lines:[
   ['mag',"Don't step on the feather. Black one, by your boot. That's Tuesday's luck and I'm still using it."],
   ['clyde',"You're the one nobody beats.",{any:true,nelson:'You\'re the one nobody beats. Yeah? Nobody\'s beat ME.',as:'driver'}],['mag',"Nobody has. It's not the same. You brake late. I can tell by the shoes, you've worn the left one.",{any:true}],
   ['bonnie','He brakes when I scream.',{any:'That\'s been said. Usually by a passenger.',nelson:'I don\'t brake late. Everybody else brakes early.',ma_barker:'I\'ve told that one about it till I\'m blue.'}],['mag',"Then stand where he can hear you, honey. Turn two's got a soft edge. I'd not tell Eddie Vale that. I don't care for his moustache.",{any:'Then listen when they say it, honey. Turn two\'s got a soft edge. I\'d not tell Eddie Vale that. I don\'t care for his moustache.'}]]},
  {type:'enter',vehicle:'racer',objective:"Get into Doyle's Ford"},
  {onFail:{flags:{dr_magpie_back_row:true}},type:'race',checkpoints:TRACK,laps:1,rivals:['chevrolet_confederate'],timeLimit:130,objective:'Qualify: one lap against Eddie Vale',music:'chase',checkpoint:true,say:[['mag','Late on the brake! What did I say!']]},
  {type:'goto',at:at('kansas_racetrack',34,68),radius:5,onFoot:true,objective:'The band has stopped, and the music has not. Go and look under the grandstand',music:'tension',checkpoint:true,say:[['bonnie','Clyde. That\'s not carnival music. That\'s a saw.',{any:'That\'s not carnival music. That\'s a saw.',bonnie:'{other}. That\'s not carnival music. That\'s a saw.',dillinger:'I know that tune. That\'s a hacksaw. I\'ve waited up nights for it.'}]]},
  {type:'dialogue',with:'lyle',lines:[
   ['lyle',"Aw, no. Aw, Mr. Barrow. It's only halfway through. It's only her tie-rod.",{any:'Aw, no. Aw, {name}. It\'s only halfway through. It\'s only her tie-rod.'}],
   ['clyde','Doyle told me she was going to win.',{any:true,nelson:'Doyle told me she was going to win. He told ME.',st_clair:'Mr. Doyle told me that she was going to win.'}],
   ['lyle',"He tells everybody something. He's got four hundred on Eddie Vale at nine to one. You ease off, her wheel comes off, and Eddie drives home a gentleman."],
   ['bonnie',"At that speed? Into that fence?",{any:true,nelson:'On turn two? You cut a rod for TURN TWO? I\'ll cut YOU a rod.'}],['lyle','He said she was lucky.']]},
  {type:'choice',prompt:"The Magpie's steering will not last three laps.",options:[
   {id:'warn',text:'Tell her, and race her fair',goto:'warn',effects:{flags:{dr_magpie_warned:true},sympathy:4}},
   {id:'quiet',text:"Say nothing and take Doyle's money",goto:'quiet',effects:{flags:{dr_magpie_hurt:true},money:120,sympathy:-6}}]},
  label('warn'),
  {type:'dialogue',with:'mag',lines:[['mag',"Halfway through. Look at that. Neat, too. He'd have made a nice shelf."],['mag',"I've a spare rod and nine minutes. Clyde Barrow, if you let me win now I'll run you over in the car park.",{any:'I\'ve a spare rod and nine minutes. Now you listen, Texas. If you let me win now I\'ll run you over in the car park.',dillinger:'I\'ve a spare rod and nine minutes. Now you listen, Indiana. If you let me win now I\'ll run you over in the car park.',nelson:'I\'ve a spare rod and nine minutes. Now you listen, Chicago. If you let me win now I\'ll run you over in the car park.',st_clair:'I\'ve a spare rod and nine minutes. Now you listen, New York. If you let me win now I\'ll run you over in the car park.'}]]},
  {onFail:{flags:{dr_magpie_lost:true}},type:'race',checkpoints:TRACK,laps:3,rivals:['buick_roadster','chevrolet_confederate'],timeLimit:330,objective:'Beat the Magpie over three laps',music:'chase',checkpoint:true,
   say:[['mag','Come on, Texas! My grandmother drove a mule faster!',{any:'Come on! My grandmother drove a mule faster!'}],['bonnie','Turn two, Clyde! Turn two!',{any:'Turn two! Turn two!',bonnie:'Turn two, {other}! Turn two!',if:{party:2}}]]},
  jump('second','dr_magpie_lost'),
  {type:'dialogue',with:'mag',lines:[['mag',"Well, I'll be. That's what the back of a Ford looks like."],['mag','Here. The feather. I want it back one day, and I want to take it back, not be given it.']],onDone:{flags:{dr_magpie_feather:true},money:180}},
  jump('paid'),
  label('second'),
  {type:'dialogue',with:'mag',lines:L(`mag: Second. You hear them groaning? That's Doyle's money, dying.
clyde: You beat me fair.
> any: You beat us fair.
> nelson: The track's crooked. The CAR's crooked. ...You beat me. Fine.
> as: driver
mag: I did. Do you know that's the first time in four years I've been sure of it? Take the feather. It's a loan. Lose to me again some time.`),onDone:{flags:{dr_magpie_feather:true},money:60}},
  label('paid'),
  {type:'escort',key:'pickle',at:road('kansas_racetrack',-96,30),timeLimit:75,checkpoint:true,music:'tension',objective:"Doyle's men are at the only gate with bats, reading faces. An old lady with a first prize pickle would be glad of an arm. Two thousand people are making way for her. Nobody looks at who is holding the arm",onFail:{flags:{dr_doyle_saw:true}},spawn:[ped('goon','gangster','Doyle bookmaker',road('kansas_racetrack',-60,24),{behavior:'guard',weapon:'bat',count:3,spread:7}),ped('fairgoer','woman_town','Lady with a prize pickle',road('kansas_racetrack',-30,20),{count:6,spread:12,behavior:'wander'}),ped('pickle','woman_town','Mrs. Ottoline Krebs, first prize',road('kansas_racetrack',-14,26),{essential:true})],say:[...[['doyle',"Four hundred bucks! Thoughtful, I said! THOUGHTFUL!"]],['pickle','Eleven years I have been second. You may carry it. Do not tilt it.'],['goon_0','Hold on, you two...'],['pickle','Young man, is that a BAT? Stand up straight.']]},
  jump('doyle_saw','dr_doyle_saw'),
  jump('done'),
  label('doyle_saw'),
  {type:'enter',vehicle:'any',timeLimit:40,music:'chase',objective:'That is torn it. A car, any car, and out across the infield',onFail:{heat:1}},
  jump('done'),
  label('quiet'),
  {type:'enter',vehicle:'racer',objective:'Back to the line'},
  {type:'follow',key:'magcar',path:[...TRACK,...TRACK],min:8,max:90,objective:'Hold second place behind the Magpie',music:'tension',checkpoint:true,
   say:[['bonnie','She waved at us, Clyde. On the straight. She waved.',{any:'She waved, just now. On the straight. She waved.',bonnie:'She waved at us, {other}. On the straight. She waved.',floyd:'She waved at us. Going by. Like you\'d wave from a porch.'}]],onDone:{flags:{dr_magpie_crashed:true}}},
  {type:'rescue',key:'mag',at:'dallas_hospital',objective:'Her wheel is gone and she is through the fence. Get her to Parkland!',timeLimit:320,music:'sorrow',checkpoint:true,failIf:[{dead:'mag'}],
   say:[['mag','It was the feather. Eddie stood on my feather.'],['clyde',"It wasn't the feather, Mags.",{any:true,nelson:'It wasn\'t the feather. ...It wasn\'t the feather, okay?',as:'driver'}],['mag',"...No. You've gone quiet, Texas. You were loud all morning.",{any:'...No. You\'ve gone quiet, honey. You were loud all morning.'}]]},
  {type:'dialogue',with:'voss',spawn:[res('voss','doctor','Dr. Irene Voss','irene_voss','dallas_hospital')],lines:[['voss','The leg I can save. The knee will tell her the weather for the rest of her life.'],['bonnie','Will she drive?',{any:true,blanche:'Will she walk? Will she drive?'}],['voss','I expect she will ask me that herself, at some volume.']]},
  label('done')],
 rewards:{money:30,fame:6,unlock:{flags:{dr_magpie_done:true}},opinions:{knuckles_doyle:-5}},
 medals:[{id:'fair',text:'Finished with the car in one piece',test:'vehicleHealth>65'},{id:'time',text:'Fairground and away in under 11 minutes',test:'time<660'},{id:'clean',text:'Nobody killed',test:'noKills'}],
 news:{headline:'SAW FOUND UNDER GRANDSTAND AT COUNTY FAIR',body:'The stewards have opened an inquiry into the running of Saturday\'s motor race. Mr. E. Vale, asked if he had expected to win, said that he had been told to, and was then advised by a friend to stop talking.'},
 epilogue:'There is a gap in the fence at turn two. They have never got around to mending it.'};

const m05={id:'sm_driving_05',title:'Soup',kind:'side',theme:'driving',date:'November 1932',
 giver:{name:'Big Stan Kowalski',preset:'worker',location:'joplin_quarry',resident:'stan_kowalski'},requires:{afterDay:245,heatMax:1},
 blurb:"There is an oil well burning at Kilgore with two men under it. The only thing that will blow it out is in Big Stan's powder shed, and it does not like corners.",
 setup:{hour:7,weather:'fog'},
 spawn:[res('stan','worker','Big Stan Kowalski','stan_kowalski','joplin_quarry'),ped('josef','worker','Little Josef Nowak',at('joplin_quarry',6,4),{essential:true,behavior:'follow',resident:'josef_nowak'}),car('truck','truck_flatbed',at('joplin_quarry',14,10),{health:45,color:0x5b4a30})],
 stages:[
  jump('knows','dr_met_rusk'),
  {type:'dialogue',with:'stan',lines:[['stan','A man named Rusk telephones. Well is on fire. He says, Stan, send soup. I say, Rusk, I do not know you. He says, there are two men in the cellar of the rig, alive, knocking on the pipe. So now I know him.']]},
  jump('brief'),
  label('knows'),
  {type:'dialogue',with:'stan',lines:[['stan','Jack Rusk telephones. He says you know him.'],['clyde',"I know him. What's he selling?",{any:'That name I know. What\'s he selling?',st_clair:'Mr. Rusk. What is he selling this time?'}],['stan','Nothing. This is how I know it is bad. Well is on fire, two men are under it, alive, knocking on the pipe.']]},
  label('brief'),
  {type:'dialogue',with:'stan',lines:[
   ['stan','Soup is nitroglycerin. Two crates, fifty quarts. You do not drop. You do not brake hard. You do not sing, this is not chemistry, I just do not like singing.'],
   ['bonnie','And if we hit a bump?',{any:true,floyd:'And if the road\'s got a hole in it? They\'ve all got a hole in them.',kelly:'And if we hit a, a bump? Hypothetically?'}],['stan','Then you will not have to worry about the next bump. Josef rides with you. He has hauled soup six years.'],
   ['josef',"Used to be three of us."]]},
  {type:'interact',at:at('joplin_quarry',9,7),prompt:'Lift the first crate. Slowly.',hold:4,objective:'Load the first crate of nitroglycerin',music:'tension'},
  {type:'interact',at:at('joplin_quarry',9,7),prompt:'Lift the second crate. Slower.',hold:5,timeLimit:40,onFail:{flags:{dr_quarry_dog:true}},objective:'The second crate, before the quarry dog finishes his bone. He likes to jump up at people',spawn:[ped('qdogman','worker','Night man, calling a dog',at('joplin_quarry',22,18),{behavior:'wander',essential:true})],say:[['qdogman','Biscuit! Where are you, you fool dog? ...Is somebody there?'],['josef','Straw under. Straw over. Then we do not talk about it.']]},
  {type:'enter',vehicle:'truck',objective:'Take the wheel, gently',checkpoint:true},
  {type:'choice',prompt:'Two ways to Kilgore. The knocking on the pipe has been going since four this morning.',options:[
   {id:'hills',text:'The mountain road by Hot Springs: short, crooked, nobody on it',goto:'hills'},
   {id:'highway',text:'The highway through Dallas: smooth, longer, and full of police',goto:'highway'}]},
  label('hills'),
  {type:'goto',at:'fayetteville_store',radius:22,inVehicle:true,timeLimit:215,objective:"Take the hill road south to Brown's Grocery",failIf:[{vehicleDestroyed:'truck'}],
   say:[['josef',"Left side is the drop. Right side is the rock. Middle is nice."],['bonnie','Clyde, I\'ve written a poem about this. It\'s very short.',{any:'There\'s a poem in this somewhere. It\'s very short.',bonnie:'{other}, I\'ve written a poem about this. It\'s very short.',blanche:'I\'m on the second verse of a hymn. In my head. He said no singing.',kelly:'I\'d like to walk. I\'d like to walk to Kilgore.',ma_barker:'If I\'m to be blown up, I\'d as soon it was after dinner.'}]]},
  {type:'goto',at:'hot_springs',radius:24,inVehicle:true,timeLimit:95,checkpoint:true,objective:'Hot Springs. Easy through the bends.',failIf:[{vehicleDestroyed:'truck'}],
   say:[['josef','She is sweating. The crate. When it sweats it is... how do I say. Interested.']]},
  {type:'interact',at:'hot_springs',prompt:'Wrap the crate in wet towels from the bathhouse',hold:3,objective:'Cool the crate down'},
  {type:'chase',key:'truck',distance:12,path:['kilgore_saloon'],checkpoint:true,music:'chase',objective:'Two boys have stolen the truck, and they are driving it very fast. Take any car. Get alongside. Do NOT touch it',failIf:[{vehicleDestroyed:'truck'}],
   spawn:[ped('dub','drifter','Dub Tansley',road('hot_springs',44,14),{essential:true,behavior:'drive'}),car('truck','truck_flatbed',road('hot_springs',46,14),{driver:'dub',health:45,color:0x5b4a30}),car('loaner','ford_model_a',road('hot_springs',14,12),{color:0x26303a})],
   say:L(`josef: The truck is not here.
clyde: What do you mean, it's not here?
> any
josef: Two boys. They saw a tarpaulin and nobody watching. They are thinking it is whiskey.
bonnie: Do they know what's in it?
> any
josef: They are doing fifty. So, no.`)},
  {type:'dialogue',with:'dub',checkpoint:true,lines:L(`dub: Finders keepers! What is it, anyhow? Whiskey?
josef: It is soup.
dub: ...Well, we like soup.
josef: Nitroglycerin.
Lonnie Tansley: (From the back.) Dub? I been sitting on it. I been sitting on it since the bathhouse.
clyde: Don't get up.
> any
dub: Mister, I don't know how to stop so it don't notice!
josef: Slowly. Like you are apologizing.`)},
  {type:'enter',vehicle:'truck',objective:'Climb into the truck while Dub climbs out. One at a time',spawn:[ped('dub','drifter','Dub Tansley',{spawn:'truck',dx:4,dz:2},{behavior:'cower',essential:true}),ped('lonnie','drifter','Lonnie Tansley',{spawn:'truck',dx:5,dz:4},{behavior:'cower',essential:true})]},
  jump('last'),
  label('highway'),
  {type:'goto',at:'stringtown_dance',radius:28,inVehicle:true,timeLimit:270,objective:'Take the highway south to Stringtown',failIf:[{vehicleDestroyed:'truck'}],
   say:[['josef','Good road. Smooth. I do not trust it.']],spawn:[ped('check_a','deputy','Deputy Orland Pike',road('stringtown_jail',10,14),{behavior:'guard',weapon:'shotgun'}),car('checkcar','ford_police',road('stringtown_jail',16,18))]},
  {type:'goto',at:road('stringtown_jail',10,14),radius:9,objective:'Pull up at the checkpoint. Do not brake hard.',checkpoint:true,failIf:[{vehicleDestroyed:'truck'}]},
  {type:'dialogue',with:'check_a',lines:[['check_a',"What's under the tarpaulin?"],['josef','Nitroglycerin.'],['check_a',"Funny man. I asked you..."],['bonnie','He\'s not a funny man, officer. Would you care to thump the side and see?',{any:true,dillinger:'He\'s no comedian, officer. Give the side a thump, and see who laughs.',nelson:'Go on, kick it. Kick it! I\'ll be over there.'}],['check_a',"...Drive on. Drive on real slow. Vernon! Move the car! PUSH it, Vernon, don't START it!"]]},
  {type:'goto',at:road('dallas',0,0),radius:35,inVehicle:true,timeLimit:220,checkpoint:true,objective:'Through Dallas without a dent',failIf:[{vehicleDestroyed:'truck'},{heatAbove:3}],say:[['clyde',"First time I ever drove through Dallas hoping for a red light.",{any:true,nelson:'Everybody\'s passing me. I\'m being passed. By a MILKMAN.'}]]},
  label('last'),
  {type:'goto',at:'kilgore_field',radius:34,inVehicle:true,timeLimit:170,checkpoint:true,objective:'Reach the burning well at Kilgore',music:'tension',failIf:[{vehicleDestroyed:'truck'}],
   say:[['bonnie','I thought it was the sun coming up.',{any:'That looked like the sun coming up.'}],['josef','No. That is Kilgore.']],
   spawn:[res('rusk','man_town','Jack Rusk','jack_rusk',at('kilgore_field',22,22)),ped('hand','worker','Roughneck',at('kilgore_field',14,18),{count:4,spread:7,behavior:'work'}),ped('trap_a','worker','Lew Mayhew',at('kilgore_field',-8,-6),{behavior:'cower',essential:true}),ped('trap_b','worker','Ansel Poe',at('kilgore_field',-10,-4),{behavior:'cower',essential:true})]},
  {type:'dialogue',with:'rusk',lines:[
   ['rusk',"God bless you. Now, listen. She came in. At eighteen hundred and ninety feet, she came in, the biggest in the county, and then she lit. Every minute that burns is a hundred dollars."],
   ['clyde','And the two under it?',{any:true,floyd:'And them two boys?'}],['rusk',"The cellar door's jammed. Digging is ten minutes, right beside the flame, and the casing may go. If I shoot her now I save the well. If I wait..."],
   ['josef','They stopped knocking when they heard the truck. They are listening.']]},
  {type:'choice',prompt:"The charge will kill the fire. It will also bring the cellar down.",checkpoint:true,options:[
   {id:'dig',text:'Dig them out first',goto:'dig',effects:{flags:{dr_well_dug:true},sympathy:8}},
   {id:'blow',text:'Shoot the well now',goto:'blow',effects:{flags:{dr_well_blown:true},money:350,sympathy:-14}}]},
  label('dig'),
  {type:'interact',at:at('kilgore_field',-8,-3),prompt:'Lever the cellar door',hold:6,timeLimit:60,objective:'Break open the cellar door beside the fire',music:'chase',say:[['bonnie','The paint on the truck is blistering! Josef, get it back!',{any:true,ma_barker:'The paint\'s coming up on that truck! Josef, move it back! Now, not presently!'}]]},
  {type:'rescue',key:'trap_a',at:at('kilgore_field',24,24),objective:'Drag Lew Mayhew clear',timeLimit:60},
  {type:'rescue',key:'trap_b',at:at('kilgore_field',26,22),objective:'Go back for Ansel Poe',timeLimit:45,onFail:{flags:{dr_ansel_lost:true},sympathy:-3},say:[['josef','Casing is going! Go! Go!']]},
  label('blow'),
  {type:'plant',item:'dynamite',at:at('kilgore_field',-10,-8),fuse:9,objective:'Set the soup at the wellhead and run',music:'tension'},
  {type:'survive',seconds:11,objective:'Get down!'},
  {type:'cutscene',title:'Quiet',shots:[shot(at('kilgore_field',20,20),[5,1.6,6],at('kilgore_field',-10,-8),6,[['rusk',"She's out. Listen to that. That's the sound of nothing on fire."]],{fov:48,move:[-1,.4,-1]})]},
  jump('mourn','dr_well_blown'),
  jump('one','dr_ansel_lost'),
  {type:'dialogue',with:'rusk',lines:[['rusk',"I wouldn't have done it. I'd have shot her and been sorry in a nice suit."],['josef','Six years. First time I bring the soup and everybody goes home.'],['rusk','Clem Yoder owned a sixteenth of nothing. Now he owns a sixteenth of that. I\'d better go and tell him myself, and duck.']],onDone:{flags:{dr_yoders_rich:true}}},
  jump('done'),
  label('one'),
  {type:'dialogue',with:'josef',lines:L(`josef: One came home. Every other time it was none. So.
bonnie: What was the other man's name?
> any
josef: Ansel Poe. Lew says he had hold of the ladder, and he let go of it, and he said, "You first, you've got the kids." He did not have to say that. Lew has only the one kid.
rusk: I'll name the well for him. No. No, I'll name it for him and I'll PAY for him. Somebody write that down before I'm feeling better.`),onDone:{flags:{dr_yoders_rich:true,dr_poe_well:true}}},
  jump('done'),
  label('mourn'),
  {type:'dialogue',with:'josef',lines:[['josef','I will tell Stan. No. You keep the money, I do not want to hold it.'],['bonnie','What were their names?',{any:true,floyd:'Tell me what they was called.'}],['josef','Lew Mayhew. Ansel Poe. You should know them. Somebody should who is not me.']],onDone:{opinions:{stan_kowalski:-35}}},
  label('done')],
 rewards:{money:160,fame:5,items:{salve:3},opinions:{stan_kowalski:18,jack_rusk:15},places:{kilgore_field:{open:true}},unlock:{weapons:['dynamite'],flags:{dr_soup_done:true,dr_josef_friend:true}}},
 medals:[{id:'gentle',text:'Truck barely marked',test:'vehicleHealth>80'},{id:'time',text:'Quarry to quiet in under 11 minutes',test:'time<660'},{id:'whole',text:'Not singed',test:'noDamage'}],
 news:{headline:'KILGORE GUSHER SNUFFED BY MYSTERY HAULERS',body:'The Rusk well, which burned for nine hours, was shot out Tuesday with nitroglycerin brought from Joplin by road. Truck drivers of the district, asked if they would have taken the job, removed their hats.'},
 epilogue:'Little Josef gave up hauling soup that winter. He opened a bakery. He says dough is also alive, but it is slower to anger.'};

const m06={id:'sm_driving_06',title:'Midnight on the Border Station',kind:'side',theme:'driving',date:'December 1932',
 giver:{name:'Moses Tate',preset:'man_town',location:'dallas_barber',resident:'moses_tate'},requires:{afterDay:275,heatMax:2},
 blurb:"At midnight a hundred-thousand-watt station will give Lila Fontaine one song, live, from Canada to Cuba. It is on the other side of the map, and somebody has already arrested her saxophone.",
 setup:{hour:22.5,weather:'clear'},
 spawn:[res('moses','man_town','Moses Tate','moses_tate',at('dallas_barber',1,1),{behavior:'work'})],
 stages:[
  {type:'dialogue',with:'moses',lines:[
   ['moses',"Sit down, look like a haircut. You know Lila Fontaine, up at the Jazz Hall. Tonight at midnight the border station gives her one number. That mast talks to half the world."],
   ['bonnie',"Oh, Moses. That's everything.",{any:true,st_clair:'That is worth more than a contract, Mr. Tate. That\'s a name.'}],
   ['moses',"It is, and Vance Cutter knows it. Cutter says he owns her contract, her songs and the dress. An hour ago two of Captain Teller's boys took Deacon Shaw off the bandstand for 'loitering'. A saxophone player. On a bandstand."],
   ['clyde',"I play a little saxophone.",{any:'A little saxophone could be found. In a manner of speaking.',clyde:'I play a little saxophone.',blanche:'I played the pump organ for the Sunday school. It\'s all just air.',dillinger:'I know which end you blow in. It\'s a start.',nelson:'I can do a saxophone. How hard can it be? You blow in the thing.',kelly:'I had a semester of clarinet.'}],['moses',"I have heard about it from people who were in jail with you.",{any:'Now you see why I am asking the Lord as well as you.',clyde:'I have heard about it from people who were in jail with you.'}]]},
  {type:'goto',at:'dallas_pawn',radius:9,onFoot:true,objective:"Get a horn from Sol Adler's back room",spawn:[res('sol','man_town','Sol Adler','sol_adler',at('dallas_pawn',1,-1),{behavior:'work'}),pick('horn','saxophone',at('dallas_pawn',-2,-4),"Deacon Shaw's second-best horn")]},
  {type:'dialogue',with:'sol',lines:[['sol',"A saxophone, at ten at night. Do I ask? I don't ask. That one is Deacon's own. He pawns it Mondays, he redeems it Fridays, we are practically married, him and me and the horn."],['sol','Bring it back with the same number of dents. There are seven. I know them by name.']]},
  {type:'collect',keys:['horn'],objective:'Take the saxophone'},
  {type:'goto',at:'dallas_jazz',radius:14,objective:'Pick up Lila at the stage door',checkpoint:true,spawn:[
    res('lila','woman_town','Lila Fontaine','lila_fontaine','dallas_jazz',{behavior:'follow'}),
    ped('cutter','gangster','Vance Cutter',road('dallas_jazz',30,16),{behavior:'drive',weapon:'revolver'}),car('cutcar','packard',road('dallas_jazz',32,16),{driver:'cutter',color:0x4a1020})]},
  {type:'dialogue',with:'lila',lines:[['lila',"You're the driver? You're Clyde Barrow. Moses said he'd found somebody discreet.",{any:'You\'re the driver? You\'re in the newspaper. Moses said he\'d found somebody discreet.',kelly:'You\'re the driver? You\'re... no, don\'t tell me. Moses said he\'d found somebody discreet.',st_clair:'You\'re Madame St. Clair. I read what you wrote about those captains. Moses only said he\'d found somebody discreet.'}],['bonnie','He found somebody fast.',{any:true,kelly:'Discreet! I can be discreet. MACHINE GUN Kelly can be... I see. Yes.'}],['lila',"Then I'll warm up in the car. If I hit a high note on a corner, don't look round. And that's Vance across the street, so I'd start now."]]},
  {type:'enter',vehicle:'any',objective:'Get Lila into the car'},
  {type:'lose',key:'cutcar',distance:170,objective:"Lose Vance Cutter's Packard",music:'chase',checkpoint:true,failIf:[{dead:'lila'}],
   say:[['Vance Cutter',"That's my voice you've got in that car!"],['lila',"Six years he's been saying that. Never once hummed."]]},
  {type:'goto',at:'radio_mast',radius:26,inVehicle:true,timeLimit:330,objective:'Reach the Border Radio Station before midnight',music:'tension',checkpoint:true,failIf:[{dead:'lila'}],
   say:[['lila','You really play, or do you hold it nicely?',{any:'Does anybody here really play, or do you just hold it nicely?'}],['clyde','I hold it real nicely.',{any:'It gets held real nicely.',nelson:'I\'ll hold it. Anybody laughs, I\'ll hold something else.'}],['bonnie',"There. The red lights. It goes up forever.",{any:true,floyd:'Look there. Red lights, clear up to heaven. You could steer home by that from two counties off.'}]],
   spawn:[ped('crail','banker','Hobart Crail',at('radio_mast',2,1),{role:'manager'}),ped('tech','worker','Sparks Delgado',at('radio_mast',-3,-2),{behavior:'work',resident:'sparks_delgado'})]},
  jump('sparky','dr_clock_radio'),
  jump('booth'),
  label('sparky'),
  {type:'dialogue',with:'tech',lines:[['tech',"It's the pump organ people! Hattie Yoder still sends me jam. Watch out for the boss, he's in a sponsoring mood.",{any:true}]]},
  label('booth'),
  {type:'dialogue',with:'crail',checkpoint:true,lines:[
   ['crail',"Miss Fontaine. Marvellous. Now, a detail. Our sponsor makes a liver tonic for a certain class of customer. So you'll sing from behind the curtain, and I'll announce it as Miss Betty Vance, of Cincinnati."],
   ['lila','Who\'s Betty Vance?'],['crail',"She's a photograph. She's very popular."],
   ['bonnie','Clyde, hold my coat.',{any:'Somebody hold my coat.',bonnie:'{other}, hold my coat.',nelson:'Hold my coat.',ma_barker:'Hold my bag. No, hold it. I want both hands.',st_clair:'Hold my gloves. No, I\'ll be civil. I\'m always civil. Hold them anyway.'}]]},
  {type:'choice',prompt:"Four minutes to midnight. Whose name goes out?",options:[
   {id:'lila',text:"It's Lila's voice. Ask Lila.",goto:'lila',effects:{flags:{dr_lila_name:true},sympathy:6}},
   {id:'gun',text:'Persuade Mr. Crail about the announcement',goto:'gun',effects:{flags:{dr_lila_name:true,dr_radio_heldup:true},heat:1.5}},
   {id:'curtain',text:'Take the fee. A song is a song.',goto:'curtain',effects:{flags:{dr_lila_curtain:true},money:150,sympathy:-5}}]},
  label('lila'),
  {type:'dialogue',with:'lila',lines:[
   ['lila',"Mr. Crail, I came in through your back door, so I passed your switchboard. It has thirty lines on it, all dark. You haven't had a caller since Thanksgiving."],
   ['lila',"I go on as Lila Fontaine, and those light up. Or I go home, and you can play Betty's photograph."],
   ['tech',"She's right about the board, Mr. Crail. I've been doing crosswords on it."],['crail','...Say it quickly. And do not mention Deep Ellum.'],['lila','I may let it slip.']]},
  jump('air'),
  label('gun'),
  {type:'hold_up',key:'crail',objective:'Convince the station manager'},
  {type:'dialogue',with:'lila',lines:[['lila',"I'd have talked him round, you know. I was one sentence away."],['bonnie','I\'m sorry. We only know the one trick.',{any:'Sorry. It\'s the one trick we know.',nelson:'My way was faster.',kelly:'I never even had to say my name.'}],['lila',"Well. Put it where I can't see it. I'm about to sing about love."]],onDone:{opinions:{lila_fontaine:-6}}},
  jump('air'),
  label('curtain'),
  {type:'dialogue',with:'lila',lines:[['lila',"I see. No, I see. I've stood behind curtains before. I just thought tonight the driver was on my side.",{any:'I see. No, I see. I\'ve stood behind curtains before. I just thought tonight somebody was on my side.'}]],onDone:{opinions:{lila_fontaine:-25}}},
  label('air'),
  {type:'minigame',game:'sax',opts:{song:'deep_ellum_lament',difficulty:2},objective:'Play behind Lila, live to half the world',music:null,say:[['tech','Ten seconds. If you cough, they\'ll hear it in Havana.']]},
  {type:'defend',at:'radio_mast',seconds:34,objective:'Cutter has come for the power line, in the first verse. Keep the song on the air!',music:'shootout',checkpoint:true,waves:[
    {delay:2,spawn:[ped('cut_a','gangster',"Cutter's man",road('radio_mast',45,20),{count:3,spread:6,behavior:'hostile',weapon:'revolver'})]}],
   say:[['tech','Whatever that noise is, keep it outside! They\'re going to think it\'s drums!']]},
  {type:'interact',at:at('radio_mast',-6,-9),prompt:'Crank the spare generator',hold:12,timeLimit:55,checkpoint:true,objective:'They have cut the line. One of you turn the crank, and do not stop turning. The rest of you keep them off the one who is turning',onFail:{flags:{dr_lila_cut:true}},
   spawn:[ped('cut_b','gangster',"Cutter's man",road('radio_mast',-45,24),{count:2,spread:5,behavior:'hostile',weapon:'shotgun'})],
   say:L(`tech: That's the second verse! That's the second verse, and she's coming through like a bell!
Vance Cutter: That is my VOICE! I have a PAPER!`)},
  jump('cut','dr_lila_cut'),
  jump('fame','dr_lila_name'),
  {type:'dialogue',with:'tech',lines:[['tech','Board is lit up like Christmas. They all want to know who Betty Vance is.'],['lila','So do I, honey.']]},
  jump('done'),
  label('cut'),
  {type:'dialogue',with:'tech',lines:L(`tech: Dead air. Forty seconds of it. And look at the board. Every light. They all want to know how it ends.
lila: Have you a telephone there that works?
tech: I've thirty.
lila: Then put them on, baby. One at a time. I'll sing it to them till breakfast.`)},
  jump('done'),
  label('fame'),
  {type:'dialogue',with:'tech',lines:[['tech','Thirty lines. Every one. A lady in Saskatchewan is crying. A ship wants it again. They want to know who\'s on the saxophone.'],['lila',"Tell them it's a barber's friend. And tell them Lila Fontaine. Spell it.",{any:true}]],onDone:{flags:{dr_lila_famous:true}}},
  label('done')],
 rewards:{money:60,fame:6,opinions:{moses_tate:15,lila_fontaine:15,sol_adler:5},unlock:{flags:{dr_border_song_done:true}}},
 medals:[{id:'time',text:'Crowdus Street to the last note in under 13 minutes',test:'time<780'},{id:'clean',text:'No blood on the broadcast',test:'noKills'},{id:'whole',text:'Not a scratch',test:'noDamage'}],
 news:{headline:'BORDER STATION SWITCHBOARD FAILS UNDER CALLS',body:'Listeners from Saskatchewan to the Gulf telephoned after a midnight song on the border station Friday. Several complained of gunfire. Rather more asked for it to be played again.'},
 epilogue:'The Jazz Hall has a wireless on the bar now. When the song comes round, nobody orders.'};

const m07={id:'sm_driving_07',title:'Sister Odessa Learns to Drive',kind:'side',theme:'driving',date:'February 1933',
 giver:{name:'Sister Odessa',preset:'woman_town',location:'gibsland_church',resident:'sister_odessa'},requires:{afterDay:340,heatMax:2},
 blurb:"Mount Zion has bought a truck, and Sister Odessa needs to learn to drive it by dark. She will not say why by dark.",
 setup:{hour:17,weather:'cloudy'},
 spawn:[res('odessa','woman_town','Sister Odessa','sister_odessa','gibsland_church'),car('ziontruck','truck_flatbed',road('gibsland_church',14,12),{color:0x2f4a3a,driver:'odessa'})],
 stages:[
  {type:'dialogue',with:'odessa',lines:[
   ['odessa',"I don't ask who folks are. I ask can they drive."],['clyde',"Yes, ma'am.",{any:true,nelson:'Can I DRIVE?',ma_barker:'Not so you\'d get in with me. But I know how it ought to be done.'}],
   ['odessa',"Then you can teach. I'm fifty-eight, I've buried two husbands and raised a roof, and that machine and I are going to come to an understanding before the sun goes down."],
   ['bonnie','What happens when the sun goes down?',{any:true,floyd:'What happens at sundown, Sister?'}],['odessa',"It gets dark, child. Clutch first or gas first?"]]},
  {type:'enter',vehicle:'any',objective:'Get in your car and follow her. Not closely.'},
  {type:'follow',key:'ziontruck',path:['gibsland_store','gibsland_cafe','cole_house'],min:9,max:60,objective:'First lesson: keep up with Sister Odessa, and stay out of her way',music:'town',checkpoint:true,
   say:[['odessa',"IT'S GOING!"],['clyde','Left! Your other left!',{any:true,nelson:'CLUTCH! Clutch! The one on the... that\'s a TREE!'}],['odessa',"I have only the one left, Mr. Barrow, and I'm USING it!",{any:'I have only the one left, and I\'m USING it!'}],['bonnie',"She took the gatepost.",{any:true,blanche:'She got the gatepost. Lord bless her, she never looked back at it.'}],['clyde',"She took it well. Second gear, Sister! SECOND!",{any:true,if:{party:2}}]]},
  {type:'dialogue',with:'odessa',checkpoint:true,lines:[
   ['clyde',"You stalled it four times and you never cussed.",{any:true,nelson:'You stalled it four times and you never cussed. I cussed. I cussed for you.'}],['odessa',"I was thinking it. Now show me how to do it with the lamps out."],
   ['clyde','...Why would you want the lamps out?',{any:true,kelly:'...With the lamps out? On that road? Whatever for?'}],
   ['odessa',"Because there's two families in the camp at the Piney Woods mill who have been working off the same thirty dollars for nine years. Every payday Mr. Rourke opens the commissary book and it's sixty. They can't leave owing. He has dogs, and a deputy who hunts with him. The law calls it peonage, and says it's over."],
   ['bonnie','And you were going to fetch them. Alone. On your first day.',{any:true,ma_barker:'And you\'d have gone up there by yourself, with one lesson. I\'d have done the same, and I\'d have been a fool, too.'}],['odessa',"I wasn't going to be alone. I was going to be with you. I just hadn't said."]]},
  {type:'wait',seconds:14,hour:20.5,objective:'Sit on the running board with Sister Odessa, and a pie, until it is dark',music:'romance',checkpoint:true,say:L(`odessa: Now we sit. That's most of it, you know. Most of getting free was sitting still till dark. My mother told me that.
bonnie: Weren't you ever frightened?
> any
odessa: Child, I'm frightened now. I'm eating pie so that I don't have to say it.`)},
  {type:'choice',prompt:"Tonight there is no moon. How do you want to do this?",options:[
   {id:'quiet',text:'Two families, lamps out, and gone before the dogs wake',goto:'quiet',effects:{flags:{dr_mill_quiet:true}}},
   {id:'book',text:"Get the families, and the commissary book too. Nobody owes a debt that isn't written down.",goto:'book',effects:{flags:{dr_mill_book:true},sympathy:6}}]},
  label('book'),
  {type:'goto',at:'lumber_mill',radius:45,objective:'Drive to the Piney Woods Lumber Mill after dark',checkpoint:true,spawn:[
    ped('hand_a','guard','Night rider',at('lumber_mill',16,12),{behavior:'guard',weapon:'shotgun'}),ped('hand_b','guard','Night rider',at('lumber_mill',-20,14),{behavior:'wander',weapon:'rifle'}),
    pick('book','commissary_book',at('lumber_mill',2,-2),'The commissary book')]},
  {type:'collect',keys:['cm_top','cm_back','cm_barrel'],timeLimit:80,music:'tension',objective:"It is payday, and the commissary is open late, to get it all back. Be the worst customers they ever had. Ask for what is on the top shelf, and at the back, and in the bottom of the barrel, until both storemen are up ladders",onFail:{heat:1},spawn:[{key:'cm_top',type:'pickup',item:'work_boots',label:'Child\'s shoes, top shelf',at:at('lumber_mill',5,-4),quest:true},{key:'cm_back',type:'pickup',item:'lantern',label:'A lamp chimney, right at the back',at:at('lumber_mill',-3,-6),quest:true},{key:'cm_barrel',type:'pickup',item:'crackers',label:'The LAST cracker in the barrel',at:at('lumber_mill',1,3),quest:true}],say:L(`hand_a: These?
bonnie: Have you got them in a brown?
> any
hand_a: Those ARE brown.
bonnie: In a sadder brown.
> any`)},
  {type:'minigame',game:'lockpick',opts:{difficulty:2},objective:"Open Mr. Rourke's desk"},
  {type:'collect',keys:['book'],objective:'Take the commissary book',say:[['bonnie',"'One pair child's shoes, four dollars.' They're a dollar in town. 'One coffin, on account.' On account, Clyde.",{any:'\'One pair child\'s shoes, four dollars.\' They\'re a dollar in town. \'One coffin, on account.\' On account.',bonnie:'\'One pair child\'s shoes, four dollars.\' They\'re a dollar in town. \'One coffin, on account.\' On account, {other}.',floyd:'\'One pair child\'s shoes, four dollars.\' My daddy signed a book like this. He couldn\'t read it, neither.',st_clair:'\'One coffin, on account.\' I\'ve been called a racketeer in two languages, and I never carried a coffin on account.'}],['clyde','How many names?',{any:true,floyd:'How many\'s in it?',if:{party:2}}],['bonnie','Fifty-two.',{any:true,if:{party:2}}]]},
  label('quiet'),
  {type:'goto',at:road('lumber_mill',60,30),radius:18,inVehicle:true,objective:'Meet the truck on the logging road below the mill, with your lamps out',music:'tension',checkpoint:true,spawn:[
    ped('ephraim','farmer','Ephraim Cole',road('lumber_mill',64,34),{essential:true}),ped('viney','woman_town','Viney Cole',road('lumber_mill',66,36),{essential:true}),ped('kin','farmer','Family from the mill camp',road('lumber_mill',68,34),{count:4,spread:4})]},
  {type:'dialogue',with:'ephraim',lines:[['ephraim',"Sister said there'd be somebody. She didn't say it'd be you. You're in the paper.",{any:true}],['bonnie','So we are. Can you get up on that truck?',{any:'So they tell us. Can you get up on that truck?',kelly:'You saw it? Which... no. Later. Can you get up on that truck?'}],['ephraim',"I've been getting up on that truck in my mind since nineteen and twenty-four."],['viney',"Hush, and hand me the baby's things. There's a lamp moving up by the saws."]]},
  {type:'lose',key:'ridercar',distance:170,objective:'Night riders. Draw them off the truck and lose them.',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'ziontruck'}],spawn:[
    ped('rourke','gangster','Mr. Dabney Rourke',road('lumber_mill',14,24),{behavior:'drive',weapon:'shotgun'}),car('ridercar','chevrolet_confederate',road('lumber_mill',16,26),{driver:'rourke',color:0x4a4436})],
   say:[['clyde',"Lamps ON. Horn. Let them see us.",{any:true,dillinger:'Lamps on, everybody. Horn, too. Let\'s have the whole park looking at us.'}],['bonnie','They\'re coming! All of them!',{any:true,kelly:'They\'re coming! It worked! Oh, no, it WORKED!'}],['clyde','Good. Then none of them are looking the other way.',{any:true,if:{party:2}}]]},
  {type:'escort',key:'ziontruck',at:'shreveport_docks',objective:"Catch up with Sister Odessa and see her to the Red River Docks",checkpoint:true,failIf:[{vehicleDestroyed:'ziontruck'}],
   say:[['clyde',"Where'd she learn to take a bend like that?",{any:true,nelson:'Where\'d she learn THAT? That was a good bend. I\'d have been proud of that bend.'}],['bonnie','You taught her.',{any:'From us. Today.',if:{party:2}}],['clyde',"I taught her at four miles an hour.",{any:'That was at four miles an hour.',if:{party:2}}]],
   spawn:[res('remy','drifter','Remy Thibodeaux','remy_thibodeaux','shreveport_docks')]},
  {type:'dialogue',with:'remy',lines:[['remy',"All these for the boat? Bon. She's carried worse people and better whiskey. Up by Shreveport there's a man at the rail yard who pays on Fridays, in money."],['viney',"In money. Ephraim, he said in money."],['odessa',"Go on, now. Go on, before I sing."]]},
  jump('burn','dr_mill_book'),
  {type:'dialogue',with:'odessa',lines:[['odessa',"Two families. There's five more up there. Well. I have a truck."],['clyde',"Sister, you stalled it four times.",{any:true,nelson:'You stalled it four TIMES.'}],['odessa',"Today."]],onDone:{flags:{dr_mill_again:true}}},
  jump('done'),
  label('burn'),
  {type:'interact',at:'shreveport_docks',prompt:'Put the commissary book in the fire barrel',hold:2,objective:'Burn the book',say:[['ephraim',"Let me. Please. Page nineteen. I'd like to do page nineteen."]]},
  {type:'dialogue',with:'odessa',lines:[['odessa',"Fifty-two people woke up owing this morning. I'm going to drive back and knock on every door, slow, and tell them what they weigh now."],['bonnie','In the truck?',{any:true,blanche:'You\'ll drive there? By yourself?'}],['odessa',"With the lamps ON."]],onDone:{flags:{dr_mill_empty:true},places:{lumber_mill:{boarded:true}}}},
  label('done')],
 rewards:{money:10,fame:3,items:{red_beans:2},opinions:{sister_odessa:25,remy_thibodeaux:8},unlock:{flags:{dr_odessa_drives:true}}},
 medals:[{id:'quiet',text:'Nobody killed',test:'noKills'},{id:'steady',text:'Kept your own car presentable',test:'vehicleHealth>60'},{id:'time',text:'School to river in under 17 minutes',test:'time<1020'}],
 news:{headline:'GIBSLAND CHURCH ACQUIRES MOTOR TRUCK',body:"The congregation of Mount Zion now runs a truck, driven by one of its own sisters. Sheriff A. Kern, who met it on the Sailes road, says that he has no complaint to make and will be moving his gatepost."},
 epilogue:"By summer Sister Odessa could change a tyre in six minutes. She never did find out what the horn was for. She thought it was for joy."};

const m08={id:'sm_driving_08',title:'The Southbound Bus',kind:'side',theme:'driving',date:'May 1933',
 giver:{name:'Nell Ortega',preset:'woman_town',location:'west_dallas_store',resident:'nell_ortega'},requires:{afterDay:425,heatMax:2},
 blurb:"The county has found a way to save on relief: put people on a bus and call it going home. Nell's brother was born four streets from here.",
 setup:{hour:15,weather:'clear'},
 spawn:[res('nell','woman_town','Nell Ortega','nell_ortega',at('west_dallas_store',1,1),{behavior:'work'})],
 stages:[
  {type:'dialogue',with:'nell',lines:[
   ['nell',"Your mother owes me four dollars, Clyde, and I have never once said so. I'm saying so.",{any:'You\'re a friend of Cumie Barrow\'s, or you know somebody who is. That\'s good enough. That woman owes me four dollars and I have never once said so.',clyde:'Your mother owes me four dollars, Clyde, and I have never once said so. I\'m saying so.',buck:'Your mother owes me four dollars, Buck, and I have never once said so. I\'m saying so.',blanche:'You\'re a Barrow now, honey, so this is yours too. Your mother-in-law owes me four dollars, and I have never once said so. I\'m saying so.'}],['clyde',"What's happened, Nell?",{any:true,ma_barker:'Sit down before you fall down. What\'s happened?'}],
   ['nell',"They took Tomás. Out of the mine at Joplin, at the shift change. Him and eleven more. Anybody with the wrong kind of name. A bus to the Union Terminal, a train to the border, and good luck to you in a country he has never seen."],
   ['bonnie','He was born here.',{any:true,floyd:'But he\'s from here.'}],['nell',"On Eagle Ford Road! In the rain! I was there, I boiled the water! The paper is in the chapel. Pastor Greer keeps what people are afraid to keep."]]},
  {type:'goto',at:'west_dallas_church',radius:9,onFoot:true,objective:'Get the birth paper from Pastor Greer at the chapel',spawn:[res('greer','preacher','Pastor Eli Greer','eli_greer',at('west_dallas_church',1,-2))]},
  {type:'dialogue',with:'greer',lines:[['greer',"Third board from the pulpit. Deeds, wedding lines, one glass eye, I've never asked. When the water came up in '08 folks lost every paper they had. They don't trust drawers now."],['greer',"Take it, son. And if you meet the man who's doing this, try the paper before you try the other thing. For me.",{any:'Take it. And if you meet the man who\'s doing this, try the paper before you try the other thing. For me.'}]]},
  {type:'collect',keys:['tomas_paper'],objective:"Find Tomás Ortega's birth paper, under the third board from the stove",spawn:[{key:'tomas_paper',type:'pickup',item:'registered_mail',label:'Birth paper, in a tobacco tin',at:at('west_dallas_church',0,-4),quest:true}],say:[['bonnie',"'Tomás Ortega, a son, six pounds, Dallas County, Texas.' There's a thumbprint. It's hers.",{any:true,blanche:'\'Tomás Ortega, a son, six pounds, Dallas County, Texas.\' There\'s her thumb. She\'ll have had flour on it, look.'}]]},
  {type:'goto',at:'stringtown_dance',radius:40,inVehicle:true,timeLimit:260,objective:'Get to Stringtown before the bus comes through',music:'tension',checkpoint:true,
   say:[['clyde',"Bus out of Joplin at three. It'll come down the highway past the dance platform. We only get the one look at it.",{any:true,nelson:'Bus out of Joplin at three. Forty foot long, bad brakes. I get one look at it. One\'s plenty.'}]],
   spawn:[ped('busdrv','man_town','Bus driver',road('stringtown_dance',10,-150),{behavior:'drive'}),car('bus','bus',road('stringtown_dance',10,-154),{driver:'busdrv',color:0x3c5a3a}),
    ped('tripp','banker','Mr. Gordon Tripp',road('stringtown_dance',14,-150),{role:'county agent'}),ped('tomas','worker','Tomás Ortega',road('stringtown_dance',12,-158),{essential:true,behavior:'sit',resident:'tomas_ortega'}),ped('rider','worker','Miner',road('stringtown_dance',16,-160),{count:5,spread:3,behavior:'sit'})]},
  {type:'chase',key:'bus',distance:200,path:['stringtown_dance','love_field','dallas','dallas_station'],objective:'Catch the bus and force it over before Union Terminal',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'bus'},{dead:'tomas'}],
   say:[['bonnie','Get alongside! Let him see my face, I\'m going to smile at him!',{any:'Get alongside! Let him see a face, and smile at him!',bonnie:'Get alongside! Let him see my face, I\'m going to smile at him!',nelson:'Get ALONGSIDE! Closer! I could strike a match on him, get CLOSER!'}],['clyde','Smile at him with the shotgun!',{any:true,dillinger:'Smile, everybody! And somebody show him the shotgun!',if:{party:2}}],['bonnie',"I'll start with teeth.",{any:'Start with teeth.',ma_barker:'You\'ll start with manners!',if:{party:2}}]]},
  {type:'dialogue',with:'tripp',checkpoint:true,lines:[
   ['tripp',"This is a voluntary repatriation. They have all signed."],['Tomás Ortega','I signed for my pay!'],
   ['bonnie',"This is his birth paper. Dallas County. Read it.",{any:true,st_clair:'This is his birth paper. Dallas County. I am an immigrant, sir, and I know a paper when I see one. Read it.'}],
   ['tripp',"...Well. That does appear to be in order. One. You may take one. I have a requisition for twelve, and I will need to find another in Dallas to make the number."],
   ['clyde','To make the number.',{any:true,floyd:'To make the number. Like calves.',st_clair:'To make the number. I ran numbers. They weren\'t people.'}],['tripp',"One name, one man. The others haven't a paper."],['Tomás Ortega',"They have. They have papers in Joplin, in their other trousers. Nobody let us go home for our trousers."]]},
  {type:'choice',prompt:'Tomás is free to go. There are eleven more on the bus.',options:[
   {id:'one',text:'Take Tomás home. You did what you came for.',goto:'one',effects:{flags:{dr_bus_one:true}}},
   {id:'all',text:'Take the bus.',goto:'all',effects:{flags:{dr_bus_all:true},sympathy:10}}]},
  label('one'),
  {type:'dialogue',with:'tomas',lines:[['tomas',"There's a man in the third seat, Ignacio. He held the lamp for me four years. I'm going to sit in your car now. Don't talk to me until the river."]]},
  {type:'escort',key:'tomas',at:'west_dallas_store',objective:'Drive Tomás home to Nell',music:'sorrow',failIf:[{dead:'tomas'}]},
  {type:'dialogue',with:'nell',lines:[['nell','Tomás! Flaco, look at you!'],['tomas','There were twelve of us, Nell.'],['nell',"...I know. I'll write to Ignacio's wife. Clyde. Your mother's four dollars. It's paid.",{any:'...I know. I\'ll write to Ignacio\'s wife. You tell Cumie Barrow her four dollars is paid.',clyde:'...I know. I\'ll write to Ignacio\'s wife. Clyde. Your mother\'s four dollars. It\'s paid.',buck:'...I know. I\'ll write to Ignacio\'s wife. Buck. Your mother\'s four dollars. It\'s paid.'}]]},
  jump('done'),
  label('all'),
  {type:'hold_up',key:'tripp',objective:"Relieve Mr. Tripp of his bus"},
  {type:'dialogue',with:'tripp',lines:[['tripp',"You can't steal a county bus!"],['bonnie',"He says that as if we'd never tried.",{any:true,dillinger:'Mister, you\'d be surprised. There\'s only a trick to the clutch.',nelson:'Watch me.'}]]},
  {type:'enter',vehicle:'bus',objective:'Drive the bus',onDone:{heat:3}},
  {type:'escape',heatBelow:1,objective:'Lose the police. In a bus.',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'bus'}],
   say:[['clyde',"It steers like a church!",{any:true,nelson:'It\'s like driving a hotel! Why\'s it so LONG?'}],['tomas','Lean! Everybody, when he turns, lean!'],['bonnie','I count twelve people having the best afternoon of their lives, and one sick.',{any:'There\'s twelve people back there having the best afternoon of their lives, and one sick.',blanche:'I\'m holding a bucket for one, and the rest are singing!'}]]},
  jump('walt','dr_arlo_dunning'),
  {type:'deliver',vehicle:'bus',at:'wd_camp',objective:'Take them to the Trinity River Camp',checkpoint:true,failIf:[{vehicleDestroyed:'bus'}]},
  jump('camp'),
  label('walt'),
  {type:'deliver',vehicle:'bus',at:'wd_camp',objective:'Take them to the river camp. There is a policeman on the road, and he is waving you through.',checkpoint:true,failIf:[{vehicleDestroyed:'bus'}],
   say:[['Sgt. Walt Dunning',"Viaduct's clear for ten minutes. I'm looking for a stolen bus. That's a chapel outing. Drive on."]]},
  label('camp'),
  {type:'dialogue',with:'nell_c',remove:['nell','greer'],spawn:[res('nell_c','woman_town','Nell Ortega','nell_ortega','wd_camp'),res('greer_c','preacher','Pastor Eli Greer','eli_greer',at('wd_camp',5,3))],lines:[
   ['tomas',"Nell. I brought some friends."],['nell_c',"How many is some? Madre de Dios. All right. Beans. I'll need the big pot, and somebody to go to Joplin for eleven pairs of trousers."],
   ['greer_c',"Did you try the paper first?"],['bonnie','We did, Pastor.',{any:true,blanche:'We tried it first, Pastor. I was proud of us, for about a minute.'}],['greer_c','Then I expect that is all right.']],onDone:{flags:{dr_bus_families:true}}},
  label('done')],
 rewards:{money:15,fame:5,items:{groceries:2,red_beans:1},opinions:{nell_ortega:25,eli_greer:10,cumie_barrow:8},places:{west_dallas_store:{priceFactor:.7}},unlock:{flags:{dr_bus_done:true}}},
 medals:[{id:'clean',text:'Everybody on the bus goes home, and everybody else too',test:'noKills'},{id:'time',text:'Under 14 minutes',test:'time<840'},{id:'whole',text:'Not hit once',test:'noDamage'}],
 news:{headline:'COUNTY BUS STOPPED ON HIGHWAY; AGENT CANNOT EXPLAIN LIST',body:"Mr. G. Tripp, of the relief office, was asked by this paper how many of the twelve persons on his 'voluntary' list were American citizens. He undertook to find out. The Dispatch has since found out for him: at least nine."},
 epilogue:"Nell's credit book has a new page headed 'Trousers'. Nobody has ever been asked to settle it."};

const m09={id:'sm_driving_09',title:'Professional Courtesy',kind:'side',theme:'driving',date:'March 1933',
 giver:{name:'Ruby Lamar',preset:'waitress',location:'joplin_saloon',resident:'ruby_lamar'},requires:{afterDay:370,heatMax:2},
 blurb:'For once it is not your robbery. Three brothers who raise hogs are going to hit the Joplin jeweler, and all you have to do is keep the engine running.',
 setup:{hour:16,weather:'clear'},
 spawn:[res('ruby','waitress','Ruby Lamar','ruby_lamar',at('joplin_saloon',1,-1),{behavior:'work'}),
  ped('hollis','farmer','Hollis Sugg',at('joplin_saloon',-2,2),{essential:true,behavior:'follow'}),ped('virgil','farmer','Virgil Sugg',at('joplin_saloon',-3,1),{essential:true,behavior:'follow'}),ped('orville','farmer','Orville Sugg',at('joplin_saloon',-1,3),{essential:true,behavior:'follow'}),
  car('getaway','ford_v8_sedan',road('joplin_saloon',14,10),{color:0x26303a})],
 stages:[
  {type:'dialogue',with:'ruby',lines:[
   ['ruby',"Clyde Barrow, Bonnie Parker, meet the Sugg brothers. Boys, this is what it looks like when somebody's done it before.",{any:'Boys, look here. This is what it looks like when somebody\'s done it before.'}],
   ['hollis',"Pleased to meet you, ma'am. I'm the brains.",{any:'Pleased to meet you. I\'m the brains.'}],['virgil','We voted.'],['orville',"I didn't get a vote."],
   ['ruby',"Neosho Jewelers, four thirty. They go in, they come out, you drive. Fifty dollars for sitting in a car. I'd do it myself, but I'm known."],
   ['bonnie','What do you boys do when you\'re not robbing jewelers?',{any:true,floyd:'You boys got the look of a farm about you. What do you raise?',ma_barker:'And what do you boys do for a living?'}],['hollis','Hogs.'],['virgil',"Bank's got the hogs now."]]},
  {type:'enter',vehicle:'getaway',objective:'Get behind the wheel'},
  {type:'goto',at:'joplin_jeweler',radius:16,inVehicle:true,objective:'Drive the brothers to Neosho Milling Jewelers',checkpoint:true,failIf:[{vehicleDestroyed:'getaway'}],
   say:[['hollis','Masks on.'],['orville',"These are feed sacks."],['hollis',"They're masks now."],['virgil',"I can't see."],['clyde','You cut the holes in the back, Virgil.',{any:true,nelson:'You cut the holes in the BACK!'}]]},
  {type:'wait',seconds:22,remove:['hollis','virgil','orville'],objective:'Keep the engine running',music:'tension',say:[
   ['bonnie',"Is this what it's like for you? Out here?",{any:'Is this what it\'s like, being the one outside?',nelson:'I hate this. I hate sitting. What are they DOING in there?',if:{party:2}}],['clyde',"No. When it's you in there, I count.",{any:'You count.',dillinger:'You count. A hundred and sixty, usually. I don\'t like how quiet they are.',if:{party:2}}],['bonnie','Count what?',{any:true,if:{party:2}}],['clyde',"Just count.",{any:true,if:{party:2}}],['Orville Sugg',"...EVERYBODY PLEASE LIE DOWN IF IT'S CONVENIENT!"]],
   onDone:{heat:1.5}},
  {type:'cutscene',title:'Two out of three',spawn:[ped('hollis','farmer','Hollis Sugg','joplin_jeweler',{essential:true,behavior:'follow'}),ped('virgil','farmer','Virgil Sugg',road('joplin_jeweler',8,6),{essential:true,behavior:'follow'}),ped('orville','farmer','Orville Sugg',at('joplin_jeweler',0,3),{essential:true})],shots:[
   shot('joplin_jeweler',[6,1.7,7],'joplin_jeweler',5,[['hollis','Go! Go go go!'],['bonnie',"There's two of you.",{any:true,ma_barker:'There\'s two of you. I had four, and I never once came home with two.'}],['virgil',"Orville's stuck in the revolving door!"]],{fov:44}),
   shot('joplin_jeweler',[-5,1.5,5],'joplin_jeweler',4,[['orville',"It only goes the ONE WAY, Hollis!"]],{fov:34})]},
  {type:'choice',prompt:"Chief Maddox's men are two blocks away. Orville is still in there.",checkpoint:true,options:[
   {id:'back',text:'Nobody gets left. Go and get him.',goto:'back',effects:{flags:{dr_orville_saved:true},sympathy:3}},
   {id:'go',text:'Two out of three is a good day. Drive.',goto:'run',effects:{flags:{dr_orville_jailed:true},sympathy:-3}}]},
  label('back'),
  {onFail:{flags:{dr_orville_saved:false,dr_orville_jailed:true}},type:'interact',at:'joplin_jeweler',prompt:'Kick the door loose',hold:3,timeLimit:50,objective:'Free Orville from the door',music:'chase',say:[['orville',"Oh, thank you, Mr. Barrow. I'd been round fourteen times.",{any:'Oh, thank you. I\'d been round fourteen times.'}]]},
  jump('waved','dr_orville_jailed'),
  {type:'rescue',key:'orville',at:road('joplin_jeweler',10,8),objective:'Get Orville to the car',failIf:[{dead:'orville'}]},
  jump('run'),
  label('waved'),
  {type:'dialogue',lines:L(`orville: Go on, Mr. Barrow! Go on without me! It's warm in here!
> any: Go on! Go on without me! It's warm in here!
maddox: Evening, son. Keep pushing. You'll come round to me presently.`),spawn:[res('maddox','deputy','Chief Orrin Maddox','orrin_maddox',at('joplin_jeweler',2,6),{weapon:'revolver'})]},
  label('run'),
  {type:'enter',vehicle:'getaway',objective:'Drive!',onDone:{heat:1.2},spawn:[ped('cop_a','deputy','Joplin officer',road('joplin_police',8,-10),{behavior:'drive',weapon:'revolver'}),car('copcar','ford_police',road('joplin_police',10,-10),{driver:'cop_a'})]},
  {type:'lose',key:'copcar',distance:160,objective:"Shake Chief Maddox's patrol car",music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'getaway'}],
   say:[['virgil',"I'm going to be sick."],['hollis',"Not in the mask!"],['clyde',"Would somebody let me DRIVE.",{any:true,nelson:'SHUT UP! Everybody! I\'m driving! It\'s MY car!'}]]},
  {type:'goto',at:'commerce_mine',radius:28,inVehicle:true,objective:'Take the car down into the old mine tunnel',checkpoint:true,failIf:[{vehicleDestroyed:'getaway'}],
   spawn:[car('milk','truck_flatbed',at('commerce_mine',18,14),{color:0xe8e8e2})],say:[['clyde',"Rule one. You never go home in the car you left in.",{any:true,nelson:'Rule one. Never go home in the car you left in. Rule two, don\'t throw up in either.'}],['hollis','Virgil, write that down.']]},
  {type:'escape',heatBelow:1,objective:'Sit in the dark until the law gives up',music:'tension'},
  {type:'interact',at:at('commerce_mine',14,12),prompt:'Open the sack by lantern light',hold:2,objective:'Count the take'},
  {type:'dialogue',with:'hollis',lines:[
   ['bonnie',"Glass. This is glass. This one says 'Souvenir of Eureka Springs'.",{any:true,st_clair:'Glass. And poor glass. This one says \'Souvenir of Eureka Springs\'.'}],['hollis',"The safe was open when we come in. Empty as a church on Monday. The man just stood there, smiling at us."],
   ['clyde',"He was expecting you.",{any:true,dillinger:'He was waiting on you. I\'ve walked into some banks early, but I never had one meet me at the door.'}],['virgil','Who knew, besides us and Miss Ruby?'],['bonnie',"Oh, Ruby. Insured to the ceiling, robbed by three hogs in feed sacks, and the diamonds in somebody's garter all along.",{any:true,st_clair:'Insured to the ceiling, robbed by three hog farmers, and the diamonds asleep in somebody\'s garter. Miss Lamar, I\'d have hired you.'}]],checkpoint:true},
  {type:'enter',vehicle:'milk',objective:'Swap to the white truck'},
  {type:'goto',at:'joplin_saloon',radius:9,onFoot:true,objective:'Go back to the House of Lords and talk to Ruby',spawn:[res('jeweler','banker','Septimus Clore','septimus_clore',at('joplin_saloon',3,-3),{behavior:'sit'})]},
  {type:'dialogue',with:'ruby',lines:[['ruby','You were meant to be in Kansas by now.'],['bonnie',"We were meant to be shot by now. This gentleman I take to be the new jeweler.",{any:'We were meant to be shot by now. This gentleman is the new jeweler, I take it.'}],['clyde','What became of the old one?',{any:true,nelson:'What happened to the old one? I\'m just asking. Everybody\'s so jumpy.'}],['ruby','Stocktaking. In Tulsa.'],['jeweler','I have never seen any of you, and one of you I have seen in a door.'],['ruby',"All right. Nobody was to be hurt. The insurance pays on Friday. Name a number."]]},
  {type:'choice',prompt:"Ruby set up three hog farmers to take the fall. What does she owe, and to whom?",checkpoint:true,options:[
   {id:'hogs',text:'Two hundred, to the Sugg brothers. Buy back the hogs.',goto:'hogs',effects:{flags:{dr_purvis_hogs:true},sympathy:7}},
   {id:'split',text:'Two hundred, to the driver',goto:'split',effects:{flags:{dr_ruby_squeezed:true},money:200,sympathy:-3}},
   {id:'favour',text:'Nothing. She owes you a favour, and she knows it.',goto:'favour',effects:{flags:{dr_ruby_favour:true}}}]},
  label('hogs'),
  {type:'dialogue',with:'hollis',lines:[['hollis',"Ma'am, that's all of them. That's every hog. That's Eleanor."],['bonnie','Who\'s Eleanor?',{any:true,ma_barker:'And which one\'s Eleanor?'}],['virgil',"She's the brains."]]},
  jump('jail'),
  label('split'),
  {type:'dialogue',with:'ruby',lines:[['ruby',"There. And here's me thinking you were the romantic kind.",{any:true,st_clair:'There. A woman of business. I ought to have known by the gloves.'}],['virgil',"Mr. Barrow? How do we... we came in your car.",{any:'Pardon me? How do we... we came in your car.'}]]},
  jump('jail'),
  label('favour'),
  {type:'dialogue',with:'ruby',lines:[['ruby',"I'd rather have paid. All right. The cellar door on the alley side is never locked to you. Not ever. Don't make me regret it in front of customers."]],onDone:{places:{joplin_saloon:{open:true}},opinions:{ruby_lamar:12}}},
  label('jail'),
  jump('free','dr_orville_saved'),
  {type:'dialogue',with:'virgil',lines:[['virgil',"Orville got ninety days. He writes that the food's good and the doors are regular."]]},
  jump('done'),
  label('free'),
  {type:'dialogue',with:'orville',lines:[['orville',"I don't believe I'm suited to crime, Mr. Barrow.",{any:'I don\'t believe I\'m suited to crime.'}],['clyde',"No, Orville. You keep hold of that.",{any:true,nelson:'No, Orville. You\'re not. Go home.',ma_barker:'No, son. And your mother\'ll be glad of it.'}]]},
  label('done')],
 rewards:{money:50,fame:4,items:{brooch:1},opinions:{ruby_lamar:-4},places:{joplin_jeweler:{guarded:true}},unlock:{flags:{dr_courtesy_done:true}}},
 medals:[{id:'wheel',text:'Never lost a wheel, a wing or a Sugg',test:'vehicleHealth>60'},{id:'clean',text:"It wasn't your robbery and it wasn't your shooting",test:'noKills'},{id:'time',text:'Under 9 minutes',test:'time<540'}],
 news:{headline:'JEWEL THIEVES IN FEED SACKS ELUDE JOPLIN POLICE',body:"Chief O. Maddox describes the robbers of Neosho Jewelers as 'polite'. Mr. S. Clore, the proprietor, values his loss at four thousand dollars and has it written down already, with carbon copies."},
 epilogue:'The jeweler has replaced the revolving door with an ordinary one. It opens both ways, and has a small brass plate that says so.'};

const m10={id:'sm_driving_10',title:'What Lou Sells',kind:'side',theme:'driving',date:'November 1933',
 giver:{name:'Mags "Magpie" Holloway',preset:'woman_town',location:'kilgore_saloon',resident:'mags_holloway'},requires:{missions:['sm_driving_04'],afterDay:610,heatMax:2},
 blurb:"The Magpie's little sister says she sells brushes door to door. Last month she came home with grease under her nails and four hundred dollars.",
 setup:{hour:20,weather:'fog'},
 spawn:[ped('mag','woman_town','Mags "Magpie" Holloway',at('kilgore_saloon',2,1),{essential:true,resident:'mags_holloway',behavior:'sit'})],
 stages:[
  jump('hurt','dr_magpie_hurt'),
  {type:'dialogue',with:'mag',lines:[['mag',"Sit. Not there, that's the sad chair. You told me about my tie-rod when it cost you money, so I'm going to tell you something that costs me.",{any:true}]]},
  jump('ask'),
  label('hurt'),
  {type:'dialogue',with:'mag',lines:[['mag',"That's a stick, yes. I walk on it and I hit people with it, and I haven't decided about you. You owe me a knee, Texas. I'm calling in a piece of it.",{any:'That\'s a stick, yes. I walk on it and I hit people with it, and I haven\'t decided about you. You owe me a knee. I\'m calling in a piece of it.'}],['clyde','Name it.',{any:true,floyd:'Yes, ma\'am. I expect I do. Name it.',nelson:'Yeah. Okay. What do you want?',as:'driver'}]]},
  label('ask'),
  {type:'dialogue',with:'mag',lines:[
   ['mag',"My sister Lou. Twenty-four, quicker than me, and don't ever tell her. She says she sells brushes. Nobody buys four hundred dollars of brushes."],
   ['bonnie','Where does she go?',{any:true,ma_barker:'And where does she say she sleeps, Tuesdays?'}],['mag',"Red River Docks, Tuesdays, after dark. I can't tail her. She knows how I drive. She'd know me by the sound of my lifting off."]]},
  {type:'goto',at:'shreveport_docks',radius:55,objective:'Go to the Red River Docks and wait for Lou',checkpoint:true,spawn:[
    ped('lou','woman_town','Lou Holloway',road('shreveport_docks',22,16),{essential:true,behavior:'drive',resident:'lou_holloway'}),
    car('loucar','ford_v8_sedan',road('shreveport_docks',24,16),{driver:'lou',color:0x3a4c5e}),
    res('remy','drifter','Remy Thibodeaux','remy_thibodeaux','shreveport_docks')]},
  {type:'dialogue',with:'remy',lines:[['remy',"Every Tuesday, cher, a barge. Six motor cars under canvas. They go across, they get new numbers, a nice young person drives each one to Joplin. Me, I only sell them coffee."],['clyde','Who runs it?',{any:true,st_clair:'And whose operation is it? Somebody buys the canvas.'}],['remy',"A Mr. Sayles. Shakes your hand with both hands. When a car gets too warm to sell, somebody telephones the police where to find it. And the police find it with the nice young person inside. Two so far."],['bonnie','What car is Lou driving?',{any:'And what car is Lou driving?',nelson:'Which one\'s she in?'}],['remy',"The blue one. It's very warm, that one."]]},
  {type:'photograph',key:'loucar',optional:true,timeLimit:45,objective:'Photograph the car, its numbers and the man who is handing over the key, while it is still standing',music:'tension',onDone:{flags:{dr_lou_photo:true}},onFail:{flags:{dr_lou_no_photo:true}},
   spawn:[ped('keyman','gangster','Mr. Sayles\' man',road('shreveport_docks',21,14),{weapon:'revolver'})]},
  {onFail:{flags:{dr_lou_spooked:true}},type:'follow',key:'loucar',path:['shreveport_docks','kilgore_field'],min:18,max:130,objective:'Tail Lou west, and stay out of her mirror',checkpoint:true,
   say:[['clyde',"Look at that line. She doesn't brake at all, she just leans on it.",{any:true,nelson:'Look at that. LOOK at that. She don\'t touch the brake. I\'d marry that line.'}],['bonnie','She has seen us, Clyde. She waved.',{any:'She has seen us. She waved.',bonnie:'She has seen us, {other}. She waved.',blanche:'She\'s seen us. She waved. She\'s got nice manners, for a thief.'}],['clyde','...Runs in the family.',{any:true}]]},
  jump('spooked','dr_lou_spooked'),
  jump('up'),
  label('spooked'),
  {type:'dialogue',lines:L(`bonnie: She's put her lamps out.
> any
clyde: Then she's not lost us. She's started.
> any
> nelson: OH, she's good. She's put her lamps out. Hang on.`)},
  label('up'),
  {type:'chase',key:'loucar',distance:220,path:['hot_springs','fayetteville_store','joplin'],objective:'She thinks you are the law. Catch her before the roadblock does!',music:'chase',checkpoint:true,failIf:[{dead:'lou'},{vehicleDestroyed:'loucar'}],
   say:[['bonnie','LOU! WE KNOW YOUR SISTER!',{any:true,nelson:'PULL OVER! I\'m a FAN!'}],['Lou Holloway',"That's what the LAST policeman said!"],['clyde',"I've been running from people five years. I never knew how annoying it was.",{any:'So this is what it\'s like to be the police. It\'s annoying.',clyde:'I\'ve been running from people five years. I never knew how annoying it was.',buck:'I been chased by all kinds. I never knew it was this much work from the back.',dillinger:'I\'m chasing somebody. Me. Wait till I tell the fellows.'}]]},
  {type:'dialogue',with:'lou',checkpoint:true,lines:[
   ['lou',"All right! All right. You're good. You're not as good as Mags. Who ARE you? ...Oh, my stars.",{any:true}],
   ['bonnie',"There are three police cars at the bottom of that hill, waiting for a blue Ford with your number on it. Mr. Sayles rang them up.",{any:true,nelson:'Three cop cars, bottom of the hill, and they want a blue Ford with your number on it. Your Mr. Sayles dropped a nickel on you.'}],
   ['lou',"Everett wouldn't. He gave me a turkey."],['clyde','Did he shake with both hands?',{any:true,floyd:'Did he take your hand in both of his? I had a banker do that.'}],['lou','...He said brushes was a good story. He said nobody ever asks to see the brushes.']]},
  {type:'choice',prompt:"The police are waiting for a blue Ford. Everett Sayles is waiting to hear that they got one.",checkpoint:true,options:[
   {id:'gift',text:"Put the blue Ford in Sayles' own showroom, and use his telephone",goto:'gift',effects:{flags:{dr_sayles_caught:true},sympathy:5}},
   {id:'list',text:"Make Sayles buy you out: his whole list, and Lou's name off it",goto:'list',effects:{flags:{dr_sayles_squeezed:true},money:350,sympathy:-3}}]},
  label('gift'),
  {type:'enter',vehicle:'loucar',objective:'Take the hot Ford yourself, with Lou beside you',checkpoint:true,spawn:[ped('lou','woman_town','Lou Holloway',{spawn:'loucar',dx:2,dz:1},{essential:true,behavior:'follow',resident:'lou_holloway'})]},
  {type:'race',checkpoints:['joplin_station','joplin_saloon','platte_doctor',road('commerce_garage',12,10)],laps:1,rivals:[],inVehicle:true,timeLimit:250,music:'chase',heat:2,checkpoint:true,failIf:[{vehicleDestroyed:'loucar'}],
   objective:'Let every policeman in Joplin see a blue Ford: at the depot, at the House of Lords, on Main Street. Then lose it, in Mr. Sayles\' own showroom',
   say:[['clyde',"They want a blue Ford. Let's not disappoint them until we get there.",{any:true,nelson:'They want a blue Ford? Here comes a blue Ford. Try and keep up with it.'}],['lou',"Left at the depot. Not yet. Not yet. NOW. And you LIFTED. Why did you lift?"]]},
  {type:'interact',at:at('commerce_garage',2,-2),prompt:"Use Sayles' telephone",hold:2,checkpoint:true,objective:'Report a stolen car',say:[['bonnie','"Hello, police? I should like to tell you where to find a motor car. Oh, you were expecting a call? How nice."',{any:true,dillinger:'"Hello, Chief? Concerned citizen. I\'d like to report a blue Ford. Oh, you were waiting up for it? That\'s swell."',ma_barker:'"Is that the police? I\'m only an old woman, but there\'s a motor car here that I don\'t like the look of. Oh, you were expecting a call? How nice."'}]]},
  {type:'photograph',key:'sayles',optional:true,timeLimit:70,objective:'Get across the street and watch. Mr. Sayles is greeting the police himself. Get a picture for Mags',onDone:{flags:{dr_lou_two_hands:true}},onFail:{flags:{dr_lou_left_early:true}},
   spawn:[ped('sayles','banker','Everett Sayles',road('commerce_garage',6,4),{essential:true}),res('maddox','deputy','Chief Orrin Maddox','orrin_maddox',road('commerce_garage',8,5),{weapon:'revolver'})],
   say:L(`sayles: Chief! This is an honour! I was just this moment about to telephone...
maddox: Everett. That's a handsome blue Ford. Anyways, I've been looking for it since Tuesday.
sayles: You will have your little joke. Let me shake your...
maddox: That's it. Now the other one. That's right, Everett. Both hands.`)},
  jump('home'),
  label('list'),
  {type:'goto',at:'commerce_garage',radius:9,onFoot:true,objective:'Call on Mr. Sayles at Commerce Motor Co.',checkpoint:true,spawn:[ped('sayles','banker','Everett Sayles',at('commerce_garage',1,-1)),ped('mech','gangster','Shop hand',at('commerce_garage',-3,1),{count:2,spread:3,behavior:'guard',weapon:'bat'})]},
  {type:'hold_up',key:'sayles',objective:'Do not shake his hand'},
  {type:'dialogue',with:'sayles',lines:[
   ['sayles',"Mr. Barrow! This is an honour. Do you know, I believe I've sold two of yours. A cream roadster, and a Packard, a lovely thing...",{any:'This is an honour! Do you know, I have had two very nice things from your friends in Dallas. A cream roadster, and a Packard, a lovely thing...'}],
   ['clyde',"Tully's buyer. The gentleman in Joplin.",{any:true}],['sayles',"I do so like repeat custom."],['bonnie','Two of your drivers are doing five years.',{any:true,ma_barker:'Two of those young people are doing five years, and you gave them each a turkey.'}],['sayles',"Well, one can't keep everybody. Three hundred and fifty, and I never met Miss Holloway. There. Now, let us shake on it, like friends."]]},
  {type:'choice',prompt:'He is holding out both his hands, and smiling. There is a telephone behind him with its receiver lying on the desk.',checkpoint:true,options:[
   {id:'shake',text:'Shake',goto:'shake'},
   {id:'no',text:'Pick up the receiver instead',goto:'hangup'}]},
  label('shake'),
  {type:'dialogue',lines:L(`sayles: People think it's warmth. It isn't warmth. It takes two hands to hold a person.
bonnie: He's not letting go.
> any
sayles: Is that you, officers? Do come in! I have hold of one!`)},
  {type:'survive',seconds:25,heat:3,checkpoint:true,music:'shootout',objective:'He has you by the hand, and the police have heard every word. Fight your way to the car',failIf:[{kills:1}],
   spawn:[ped('mech','gangster','Shop hand',at('commerce_garage',-3,1),{count:2,spread:3,behavior:'hostile',weapon:'bat'})]},
  {type:'race',checkpoints:[road('commerce_garage',50,10),road('joplin_station',10,16),road('joplin_station',-80,16)],laps:1,rivals:[],inVehicle:true,timeLimit:75,checkpoint:true,music:'chase',objective:'The police who were listening are in front. There is a car on the hoist, a back door, and a freight train due over the depot crossing. Be on the far side of it',onFail:{heat:1.5}},
  jump('home'),
  label('hangup'),
  {type:'dialogue',lines:L(`Voice on the telephone: Mr. Sayles? Have you still got them there? We're only just round the corner, sir.
clyde: He's changed his mind. He's giving himself up. He'd like you to bring a pen.
> any
> kelly: This is Machine Gun Kel... This is nobody. He's giving himself up. Bring a pen.
sayles: That's hardly friendly.
bonnie: Good night, Mr. Sayles. Wash your hands.
> any`)},
  label('home'),
  {type:'escort',key:'lou',at:'kilgore_saloon',objective:'Drive Lou back to her sister',music:'explore',failIf:[{dead:'lou'}]},
  {type:'dialogue',with:'mag',lines:[
   ['mag','Brushes.'],['lou','I was good at it, Mags.'],['mag',"I know you were. I heard you come down the hill just now. You lifted off too early."],
   ['lou','I did NOT.'],['mag',"...She didn't. She was perfect. Lord help me. Texas, somebody's getting up a run in the spring. Biggest purse I ever heard of. You and I aren't finished.",{any:'...She didn\'t. She was perfect. Lord help me. And you, somebody\'s getting up a run in the spring. Biggest purse I ever heard of. You and I aren\'t finished.'}]]},
  jump('letters','dr_lou_photo'),
  jump('done'),
  label('letters'),
  {type:'dialogue',with:'lou',lines:L(`lou: Those two that went to jail in his cars. That's his man in your picture, with the key in his hand. I'm driving it to their lawyer in the morning.
mag: At forty miles an hour.
lou: At forty miles an hour. ...About forty.`),onDone:{flags:{dr_drivers_freed:true},sympathy:4}},
  label('done')],
 rewards:{money:60,fame:5,items:{camera_film:1,spare_plates:2},opinions:{remy_thibodeaux:8},places:{commerce_garage:{guarded:true}},unlock:{flags:{dr_lou_home:true}}},
 medals:[{id:'clean',text:'Nobody killed over a used car',test:'noKills'},{id:'car',text:'Handed the Ford over in showroom order',test:'vehicleHealth>65'},{id:'time',text:'Under 14 minutes',test:'time<840'}],
 news:{headline:'POLICE SEEK OWNERS OF SIX MOTOR CARS',body:'Six automobiles, all of them blue on Tuesday and black on Wednesday, have come to light between the Red River and Joplin. Owners are asked to describe their vehicles without looking at them.'},
 epilogue:'Lou Holloway did take a job selling brushes after that. She lasted four days. They said she was frightening the horses.'};

const m11={id:'sm_driving_11',title:'The Dawn Run',kind:'side',theme:'driving',date:'April 1934',
 giver:{name:'Mags "Magpie" Holloway',preset:'woman_town',location:'white_rock',resident:'mags_holloway'},requires:{missions:['sm_driving_04','sm_driving_10'],afterDay:770,heatMax:2},
 blurb:'White Rock Lake to Love Field the long way round, over the mountains, before sunup. No rules, no stewards, and a purse that is a little too big.',
 setup:{hour:4,weather:'clear'},
 spawn:[ped('mag','woman_town','Mags "Magpie" Holloway','white_rock',{essential:true,resident:'mags_holloway'}),ped('lou','woman_town','Lou Holloway',road('white_rock',16,6),{resident:'lou_holloway'}),
  ped('purvis','farmer','Hollis Sugg',road('white_rock',18,8),{essential:true}),ped('vale','gangster','Eddie Vale',road('white_rock',24,14)),ped('watcher','man_town','Early riser',road('white_rock',10,14),{count:6,spread:9}),
  car('runner','ford_v8_b400',road('white_rock',20,10),{color:0x2b2b2e}),car('magcar','buick_roadster',road('white_rock',28,12),{color:0xf2f2ee,locked:true}),car('hogcar','ford_model_a',road('white_rock',36,14),{color:0x6b5535,locked:true})],
 stages:[
  jump('limp','dr_magpie_hurt'),
  {type:'dialogue',with:'mag',lines:[['mag',"There's my feather. Still in your hatband. You look ridiculous.",{any:'There\'s my feather. You\'ve kept it. You look ridiculous.'}],['clyde','Come and take it back.',{any:true,nelson:'You want it? Come and get it.',as:'driver'}],['mag',"I intend to. Two thousand dollars, Texas, somebody's put up. I don't know who, and I don't like that. But I like two thousand dollars.",{any:'I intend to. Two thousand dollars somebody\'s put up. I don\'t know who, and I don\'t like that. But I like two thousand dollars.'}]]},
  jump('line'),
  label('limp'),
  {type:'dialogue',with:'mag',lines:[['mag',"Don't look at the stick. Look at me."],['clyde','Mags. I knew about the rod. Before.',{any:true,nelson:'Look. The rod. I knew. Before. That\'s it. I knew.',as:'driver'}],['mag',"I know you did. Sawdust Ames cried in my hospital room, and it wasn't over me. I've had twenty months to think what I'd say. It's this: get in the car. Two thousand dollars, somebody's put up, and nobody knows who.",{any:true}]],onDone:{flags:{dr_magpie_told:true}}},
  label('line'),
  jump('hogs','dr_purvis_hogs'),
  {type:'dialogue',with:'purvis',lines:[['purvis',"Morning, Miss Parker. We entered. We figured, what with having no hogs, we had the time.",{any:'Morning, {sir|ma\'am}. We entered. We figured, what with having no hogs, we had the time.'}]]},
  jump('rules'),
  label('hogs'),
  {type:'dialogue',with:'purvis',lines:[['purvis',"Morning, Miss Parker. We entered. Eleanor's in the back, for weight.",{any:'Morning, {sir|ma\'am}. We entered. Eleanor\'s in the back, for weight.'}],['bonnie','Hollis, that\'s a hog.',{any:true,floyd:'Hollis, she\'s looking fine. She\'s wearing your scarf.',ma_barker:'Hollis, that is a sow in a motor car.'}],['purvis',"She corners lovely."]]},
  label('rules'),
  {type:'dialogue',with:'mag',lines:[['mag',"East to Kilgore. Up through Hot Springs, over the mountains, and into Joplin Depot: that's the half. Then the mine road, Stringtown, and the first one onto Love Field in daylight takes it. If you break down, wave. Nobody'll stop."]]},
  {type:'enter',vehicle:'runner',objective:'Take your place on the line',checkpoint:true},
  {type:'race',checkpoints:['kilgore_field','hot_springs','fayetteville_store','joplin_station'],laps:1,rivals:['buick_roadster','ford_model_a','chevrolet_confederate'],timeLimit:480,objective:'First half: over the mountains to Joplin Depot',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'runner'}],
   say:[['mag','Late on the brake, Texas!',{any:'Late on the brake, honey!'}],['bonnie',"I haven't screamed once. I want that noted.",{any:'Nobody\'s screamed once. I want that noted.',blanche:'I\'ve had my eyes shut since Hot Springs. Are we winning?',kelly:'I haven\'t screamed once! I want that... AAH!',if:{party:2}}],['clyde','There goes Eddie Vale. Into the bathhouse.',{any:true,nelson:'There goes Eddie Vale! Into the bathhouse! HA! Into the BATHHOUSE!'}]]},
  {type:'dialogue',with:'josef',checkpoint:true,spawn:[ped('josef','worker','Little Josef Nowak','joplin_station',{essential:true,resident:'josef_nowak'}),res('wes','worker','Wes Tolliver','wes_tolliver',at('joplin_station',6,20))],lines:[
   ['josef',"Every driver gets a hot roll. I have a bakery now. Yours you should break open."],
   ['bonnie',"There's a note in it. 'Nine cars, lamps out, behind the hangars.'",{any:true,dillinger:'There\'s a note in it. That\'s nice, usually it\'s a file. \'Nine cars, lamps out, behind the hangars.\''}],
   ['wes',"I flew over Love Field an hour ago. I count things from up there, it passes the time. Nine police cars, a rope for a finish line, and a banner. Real nice banner. The fella tying it had captain's braid on."],
   ['clyde','Teller.',{any:true,st_clair:'Captain Teller.'}]]},
  jump('grudge','dr_shopping_list_done'),
  {type:'dialogue',with:'josef',lines:[['clyde',"Every driver who ever outran him, in one field, at sunup. It's a good trap. I'd have liked to think of it.",{any:true,dillinger:'Every driver who ever outran him, on one field, at sunup, with bunting. That\'s a good trap. I\'d have liked to think of it.'}]]},
  jump('decide'),
  label('grudge'),
  {type:'dialogue',with:'josef',lines:[['bonnie','We did steal his Packard, Clyde.',{any:'We did steal his Packard.',bonnie:'We did steal his Packard, {other}.',nelson:'I\'d steal it again. Nice car.'}],['clyde',"And his bookkeeper. Now he gets every driver who ever outran him, in one field, at sunup. It's a good trap. I'd have liked to think of it.",{any:'And his bookkeeper. Now he gets every driver who ever outran him, in one field, at sunup. It\'s a good trap. Somebody should have thought of it sooner.'}]]},
  label('decide'),
  {type:'choice',prompt:'Nine police cars at the finish. Eight drivers who do not know. The Magpie never stops for rolls.',checkpoint:true,options:[
   {id:'warn',text:'Get ahead of them and stop the race at Stringtown',goto:'warn',effects:{flags:{dr_dawn_warned:true},sympathy:8}},
   {id:'win',text:'Two thousand dollars. Win it, and keep going.',goto:'win',effects:{flags:{dr_dawn_won:true}}}]},
  label('warn'),
  jump('tunnel','gang_mine_open'),jump('tunnel','dr_josef_friend'),
  {type:'goto',at:'commerce_mine',radius:30,inVehicle:true,timeLimit:95,objective:'Get ahead of the field by the mine road',music:'chase',failIf:[{vehicleDestroyed:'runner'}],say:[['bonnie',"Can you catch them?",{any:true,if:{party:2}}],['clyde','I can catch them. I don\'t know if I can make them listen.',{any:'Catching them\'s easy. I don\'t know about making them listen.',nelson:'Catch them? I\'ll be waiting for them with a sandwich. Making them LISTEN, that\'s something else.'}]]},
  jump('block'),
  label('tunnel'),
  {type:'goto',at:'commerce_mine',radius:30,inVehicle:true,timeLimit:105,objective:'Cut under the hill through the old mine tunnel',music:'chase',failIf:[{vehicleDestroyed:'runner'}],
   say:[['josef',"Tell the gate Josef sent you! The old level goes under the hill and comes out on the other side! Fold in the mirrors!"],['Big Stan Kowalski','Lamps on! Horn off! And do not touch the props, they are only there for encouragement!']]},
  label('block'),
  {type:'goto',at:'stringtown_dance',radius:26,inVehicle:true,timeLimit:150,objective:'Reach Stringtown before the pack',checkpoint:true,failIf:[{vehicleDestroyed:'runner'}]},
  {type:'interact',at:'stringtown_dance',prompt:'Swing the red lantern across the road',hold:3,objective:'Flag down the racers',say:[['Mags "Magpie" Holloway',"You had it WON! What are you doing, you had it... Oh. Oh, that's not a good face."]]},
  {type:'dialogue',with:'mag2',remove:['mag','purvis'],spawn:[ped('mag2','woman_town','Mags "Magpie" Holloway',road('stringtown_dance',12,8),{essential:true,resident:'mags_holloway'}),ped('purvis2','farmer','Hollis Sugg',road('stringtown_dance',16,10),{essential:true})],lines:[
   ['mag2',"Nine cars. For us. Well, I'm flattered."],['purvis2',"We can't be arrested, Miss Parker. It's market day.",{any:'We can\'t be arrested. It\'s market day.'}],
   ['mag2',"Everybody goes home by the dirt. But he'll want to see somebody cross that line, or he'll come looking."],['clyde',"Then somebody'll cross it.",{any:true,floyd:'Then I guess somebody better.'}],['bonnie',"He means us. He always means us.",{any:'That means us. It always means us.',kelly:'Who? Who will? ...Oh, no.',if:{party:2}}]]},
  {type:'goto',at:'love_field',radius:40,inVehicle:true,timeLimit:260,objective:'Take the flag at Love Field, alone, with nine police cars watching',music:'tension',checkpoint:true,failIf:[{vehicleDestroyed:'runner'}],onDone:{heat:4},
   spawn:[res('teller','deputy','Capt. Roy Teller','roy_teller',at('love_field',12,20),{weapon:'revolver',behavior:'guard'})]},
  jump('trap'),
  label('win'),
  {type:'race',checkpoints:['commerce_mine','stringtown_dance','love_field'],laps:1,rivals:['buick_roadster','ford_model_a'],timeLimit:400,objective:'Second half: first onto Love Field',music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'runner'}],
   spawn:[res('teller_w','deputy','Capt. Roy Teller','roy_teller',at('love_field',12,20),{weapon:'revolver',behavior:'guard'})],
   say:[['bonnie','You\'re not going to tell her?',{any:'Nobody\'s going to tell her?',blanche:'You have to tell her. Somebody has to tell her.',if:{party:2}}],['clyde',"She'd do the same.",{any:true}],['bonnie','No, she wouldn\'t. That\'s what\'s the matter with you this morning.',{any:'No, she wouldn\'t. That\'s what\'s the matter with this morning.',blanche:'She would not. And you know it, or you wouldn\'t have gone red.',if:{party:2}}]],onDone:{heat:4}},
  label('trap'),
  {type:'cutscene',title:'The banner',shots:[
   shot('love_field',[10,2.2,14],'love_field',5,[['Capt. Roy Teller',"Clyde Barrow! First again! Hold it right there and have your picture taken!",{any:'First again! Hold it right there and have your picture taken!'}]],{fov:46,move:[-1,0,-1]}),
   shot('love_field',[-7,1.4,6],'love_field',4,[['bonnie',"It really is a nice banner.",{any:true,blanche:'It\'s a very nice banner. Somebody\'s hemmed it.',kelly:'That\'s for me! Is that... oh. It\'s rope. Behind the banner, that\'s rope.'}],['clyde',"Grab it.",{any:true,nelson:'Grab it! GRAB it! I\'m not coming round again!'}]],{fov:36})]},
  {type:'race',checkpoints:[at('love_field',24,-10),at('love_field',-40,-60),road('love_field',-140,10)],laps:1,rivals:[],inVehicle:true,timeLimit:55,objective:"Nine squad cars in a ring, and one hole in it. Wes Tolliver has just opened both doors of his hangar, and is standing in it, bowing. In at one end, out at the other",music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'runner'}],onFail:{heat:2,flags:{dr_hangar_slow:true}},say:L(`Wes Tolliver: MIND THE PROPELLER!
Capt. Roy Teller: Not THROUGH it! You can't go THROUGH it! ...Go round! Somebody go ROUND!`)},
  jump('alone','dr_dawn_won'),
  {type:'goto',at:'white_rock',radius:18,objective:'Go back to the lake',music:'romance',remove:['mag2','purvis2'],spawn:[ped('mag3','woman_town','Mags "Magpie" Holloway','white_rock',{essential:true,resident:'mags_holloway'})]},
  {type:'dialogue',with:'mag3',lines:[['mag3',"Eight started, eight home. I've had prizes I liked less."],['mag3',"No purse. So here. White Buick, new rings, soft on the left. She's yours. I'm done racing. I'm going to teach it. Lou starts Monday."]],onDone:{flags:{dr_magpie_buick:true}}},
  jump('stick','dr_magpie_hurt'),
  {type:'dialogue',with:'mag3',lines:[['clyde',"What about the feather?",{any:true,as:'driver'}],['mag3',"Keep it. You're going to need it more than me, Texas. I'm sorry. I do see things, sometimes.",{any:'Keep it. You\'re going to need it more than me, honey. I\'m sorry. I do see things, sometimes.'}]]},
  jump('dawn'),
  label('stick'),
  {type:'dialogue',with:'mag3',lines:[['clyde',"That square us for the knee?",{any:true,nelson:'So. The knee. Are we square?',as:'driver'}],['mag3',"No. But it's a start, and it's more than the knee ever did for me. Drive careful, Texas. I mean it. I do see things, sometimes.",{any:'No. But it\'s a start, and it\'s more than the knee ever did for me. Drive careful. I mean it. I do see things, sometimes.'}]]},
  label('dawn'),
  {type:'ending',id:'dawn_run_warned',text:'Nobody ever claimed the two thousand dollars. It turned out there had only been a banner.'},
  jump('done'),
  label('alone'),
  {type:'goto',at:'white_rock',radius:18,objective:'Go back to the lake and see who made it',music:'sorrow',remove:['purvis'],spawn:[ped('purvis3','farmer','Hollis Sugg','white_rock',{essential:true})]},
  {type:'dialogue',with:'purvis3',lines:[['purvis3',"They got the Magpie. She stopped to tell the rest of us. She didn't have to. She was in front of us by then."],['bonnie','What did she say?',{any:true}],['purvis3',"She said to tell you the prize was a fake. And that Lou could have beat you.",{any:true}]],onDone:{flags:{dr_magpie_jailed:true},money:80}},
  {type:'ending',id:'dawn_run_won',text:'He was first onto Love Field. It is in the police report, and nowhere else.'},
  label('done')],
 rewards:{money:60,fame:10,items:{road_map:1,tyre_kit:2},opinions:{wes_tolliver:8},places:{love_field:{guarded:true}},unlock:{flags:{dr_dawn_run_done:true}}},
 medals:[{id:'clean',text:'A race, not a war',test:'noKills'},{id:'car',text:'Brought the Ford home',test:'vehicleHealth>50'},{id:'time',text:'Over the mountains and home in under 18 minutes',test:'time<1080'}],
 news:{headline:'POLICE HOLD LOVE FIELD ALL NIGHT, CAPTURE BANNER POLE',body:"Capt. R. Teller declined to say what nine squad cars were doing behind a hangar at sunrise. A hog farmer of the Joplin district, asked if he had seen any motor racing, said that he had been out exercising."},
 epilogue:'The banner is nailed up across the boathouse at White Rock. It says FINISH. People have grown quite fond of it.'};

const PACK=[m01,m02,m03,m04,m05,m06,m07,m08,m09,m10,m11];
// Options of one choice exclude each other: picking one clears the flags of the rest, so a retry or replay never keeps two answers.
for(const m of PACK)for(const s of m.stages)if(s.type==='choice'){const all=s.options.flatMap(o=>Object.keys(o.effects?.flags||{}));for(const o of s.options){const e=o.effects||={};e.flags={...Object.fromEntries(all.map(k=>[k,false])),...e.flags}}}
// Which crews may play, Bonnie's limp after the burn, and what other crews read. See "Any crew" in docs/ARCHITECTURE.md.
export default withCrew(PACK,{
 sm_driving_01:{text:{
  'Bonnie asks for her car':'Ask the doorman for the car as if it were yours',
  'Clyde doesn\'t need a key':'Never mind the key. There are wires'}},
 sm_driving_11:{limp:true,text:{
  'He was first':'First onto Love Field. It is in the police report, and nowhere else.'}},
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
