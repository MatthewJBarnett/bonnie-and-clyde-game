// Side missions: crooked sheriffs, informers, tampered evidence, decoys and the newspapers. Eleven stories, July 1932 to April 1934.
// One chain of three (Whorls and Loops -> The Man on the Line -> Room Nine). The other eight stand alone and remember each other through flags.
//
// Flags written here
//  law_tull_dunning | law_tull_print                      (Somewhere Else at the Time)
//  law_strait_judge | law_tibbs_burned   law_henry_bought  (Fourteen Dollars and Costs)
//  law_whipple_saved | law_whipple_ruined                 (Whorls and Loops)
//  law_stroud_dug_out | law_stroud_walked                 (Eleven Cents)
//  law_stubbs_jailed | law_stubbs_ran   law_edna_hat       (Ten Cents a Look)
//  law_dunning_lamp | law_dunning_tied                    (Everybody Is Bonnie Parker)
//  law_reel_kept | law_reel_burned                        (The Capture of Bonnie and Clyde)
//  law_peck_works | law_peck_gone   law_accused_moses | law_accused_knuckles | law_accused_nell   (Three Stories)
//  law_badge_kept | law_badge_name                        (Acting Sheriff)
//  law_line_open | law_line_cut                           (The Man on the Line)
//  law_pin_true | law_pin_false | law_pin_none            (Room Nine)
//  Added in review: law_market_photo law_tip_missed  law_gage_walked law_stranger_bid  law_peck_spotted  law_line_supper law_mothers_ride  law_dunning_lied
//  Small ones: law_lindqvist_owes  law_tractor_used  law_wore_badge   and law_<mission>_done for every mission
// Read from other packs: bounty_book_judge dust_vogel_saved dust_lion_calico gang_maddox_square gang_dog_ada ms_teller_press rob_teller_exposed
//
// Extras beyond the base contract, safe to ignore: effects/onDone may carry `places:{locationId:placeStatePatch}` and `opinions:{residentId:delta}` (life system).
// Every position is {loc,dx,dz} and also says what it means: side 'front' | 'back' | 'in' | 'road', and layer 'roof' | 'cellar' | 'back' | 'drain'.
// A world builder with other door positions should trust `side` and `layer` and treat dx,dz as an offset within them.
import {LOC} from '../../data/locations.js';
import {F,I,B,R,RH,L,shot,withCrew} from './_story_kit.js';

const r1=v=>Math.round(v*10)/10;
const rel=(id,p,x)=>({loc:id,dx:r1(p.x-LOC[id].x),dz:r1(p.z-LOC[id].z),...x});
const front=(id,right=0,out=3,x)=>rel(id,F(id,right,out),{side:'front',...x});
const inn=(id,right=0,out=0,x)=>rel(id,I(id,right,out),{side:'in',...x});
const back=(id,right=0,out=4,x)=>rel(id,B(id,right,out),{side:'back',...x});
const road=(id,d=0,side=0)=>rel(id,R(id,d,side),{side:'road',snap:'road'});
const open=(loc,dx=0,dz=0,x)=>({loc,dx,dz,...x});

const ped=(key,preset,name,at,behavior='idle',x={})=>({key,type:'ped',preset,name,at,behavior,faction:'civilian',...x});
// A named resident: the living person is used, not a copy.
const who=(resident,name,preset,at,x={})=>({key:resident,type:'ped',resident,preset,name,at,behavior:'idle',faction:'civilian',essential:true,...x});
const foe=(key,name,at,weapon,x={})=>({key,type:'ped',preset:'gangster',name,at,behavior:'hostile',weapon,faction:'criminal',health:90,...x});
const cop=(key,name,at,weapon='revolver',x={})=>({key,type:'ped',preset:'deputy',name,at,behavior:'guard',weapon,faction:'police',...x});
const car=(key,model,id,d=0,x={})=>({key,type:'vehicle',model,at:road(id,d,3),heading:RH(id,d),...x});
const thing=(key,at,label,item='registered_mail')=>({key,type:'pickup',item,at,label,quest:true});
const prop=(key,p,at)=>({key,type:'prop',prop:p,at});

const talk=(who_,text,x={})=>({type:'dialogue',...(who_?{with:who_}:{}),lines:L(text),...x});
const st=(type,objective,x={})=>{const s={type,...(objective?{objective}:{}),...x};if(typeof s.say==='string')s.say=L(s.say);return s};
const go=(at,radius,objective,x)=>st('goto',objective,{at,radius,...x});
const cut=(title,shots,x={})=>({type:'cutscene',title,shots,...x});
const label=name=>({type:'label',name});
const jump=(to,flag)=>flag?{type:'jump',to,if:{flag}}:{type:'jump',to};
const pick=(prompt,options,x={})=>({type:'choice',prompt,options:options.map(([id,text,goto,effects])=>({id,text,goto,effects:effects||{}})),...x});
const ending=(id,text)=>({type:'ending',id,text});
// Different words when a flag from an earlier mission is set.
const recall=(id,flag,w,yes,no)=>[jump(id+'_yes',flag),...(no?[talk(w,no)]:[]),jump(id+'_end'),label(id+'_yes'),talk(w,yes),label(id+'_end')];
const medal=(id,text,test)=>({id,text,test});
const side=(id,title,date,afterDay,giver,blurb,requires={})=>({id:'sm_law_'+id,title,kind:'side',theme:'law',date,giver,blurb,requires:{missions:[],flags:{},heatMax:1,afterDay,...requires}});
const giver=(name,preset,location,resident)=>({name,preset,location,resident});

// 1. The only man who can prove Clyde did not do it is the man he was robbing at the time.
const alibi={
 ...side('alibi','Somewhere Else at the Time','Dallas, July 1932',125,giver('Opal Reeves','woman_town','dallas_paper','opal_reeves'),
  'The police want Clyde Barrow for a murder he did not commit. At the time he was in Kilgore, robbing an oil man at a card game.'),
 setup:{hour:20.5,weather:'clear'},
 stages:[
  talk('opal_reeves',`opal_reeves: Mr. Barrow, the police say you murdered a man on Tuesday. I write for the Dallas Dispatch, and I want to hear your side before I print theirs.
   clyde: Who do they say I killed?
   opal_reeves: Emmett Bligh, the night watchman at the Farmers Market. He was shot on Tuesday at ten past ten. The night foreman, Gil Sprague, says he saw you do it.
   bonnie: Clyde was in Kilgore on Tuesday night. At ten past ten he was robbing an oil man called Jack Rusk at a card game.
     > dillinger: Clyde was in Kilgore on Tuesday night. At ten past ten he was robbing an oil man called Jack Rusk at a card game. I'd told him to stick to banks.
     > st_clair: Clyde was in Kilgore on Tuesday night. At ten past ten he was robbing an oil man called Jack Rusk at a card game. I counted the money myself, and it was thirty-eight dollars.
     > any: Clyde Barrow was in Kilgore on Tuesday night. At ten past ten he was robbing an oil man called Jack Rusk at a card game.
     > clyde: I was in Kilgore on Tuesday night. At ten past ten I was robbing an oil man called Jack Rusk at a card game.
   opal_reeves: Then Mr. Rusk is your alibi. If he swears to that in front of me, I can print that you're innocent. I need him here by midnight, because that's when the paper goes to press.
   clyde: We'll go to Kilgore and get him. First I want to see the place where Bligh was killed.
     > any: We'll go to Kilgore and get him. First we should look at the place where Bligh was killed.`,
   {spawn:[who('opal_reeves','Opal Reeves','woman_town',inn('dallas_paper',1,1))],checkpoint:true,music:'explore'}),
  go(open('dallas_market',10,8),8,'Go to the Farmers Market, where the watchman was killed',{onFoot:true,
   spawn:[ped('sprague','worker','Gil Sprague, night foreman',open('dallas_market',13,5),'work',{essential:true}),prop('crates','crate',open('dallas_market',-14,-9)),{...ped('porters','worker','Market porter',open('dallas_market',-8,10),'work'),count:3,spread:5}],
   say:`bonnie: That man over there must be Gil Sprague, the foreman who says he saw you. He doesn't know your face, so I'll say we're from the newspaper.
     > any: That man over there must be Gil Sprague, the foreman who says he saw Clyde Barrow. Let's say we're from the newspaper.
     > if party 2`}),
  talk('sprague',`sprague: The market's closed. What do you want?
   bonnie: We're from the Dispatch. Are you the man who saw the murder?
     > kelly: I'm the crime reporter from the Dispatch. Are you the man who saw the murder?
     > any
     > ma_barker: I'm from the Dispatch, dear. Are you the man who saw the murder?
   sprague: Yes. It was Clyde Barrow. I saw him as plain as I see you. He's a great big man with big ears.
   bonnie: Was he bigger than my photographer here?
     > ma_barker: Was he bigger than this boy here?
     > any: Was he bigger than me?
   sprague: Oh, a lot bigger. I heard the shot at ten past ten, and I ran straight to the telephone and called the police.
   bonnie: What was Mr. Bligh doing when he was shot?
     > any
   sprague: Walking his round, same as every night. He had to turn a key at nine stations to show he'd been there. His clock's still on the north dock.`),
  st('interact','Find the watchman\'s clock on the north dock',{at:open('dallas_market',-18,-14,{layer:'back'}),prompt:'Open the watchman\'s clock and take the paper disc',hold:0,checkpoint:true,
   say:`clyde: A watchman carries this clock with him. There's a key chained up at every station, and when he turns it, the clock pricks the time into this paper disc.
     > any
   bonnie: So the disc shows where Mr. Bligh was all night, and when. Let's walk his round and compare the times.
     > any`}),
  st('race','Walk Emmett Bligh\'s last round and check each station. Keep away from Sprague\'s loaders',{checkpoints:[open('dallas_market',-24,6),open('dallas_market',-12,24),open('dallas_market',10,30),open('dallas_market',28,14),open('dallas_market',30,-12)],laps:1,rivals:[],onFoot:true,timeLimit:100,failGoto:'late_round',music:'tension',checkpoint:true,
   spawn:[foe('loader_a','Night loader',open('dallas_market',20,-24),'bat',{preset:'worker',behavior:'wander'}),foe('loader_b','Night loader',open('dallas_market',36,-20),'fists',{preset:'worker',behavior:'wander'})],
   say:`bonnie: The disc says he turned the fifth key at ten o'clock. He turned the last one at ten forty-one.
     > any
   clyde: Sprague says Bligh was shot at ten past ten. A dead man can't turn a key half an hour later.
     > any
   bonnie: Then Sprague called the police while Mr. Bligh was still alive. Sprague must have planned the murder himself.
     > any
     > if party 2`}),
  st('sneak','Get to the ninth key, behind the cabbage crates, without the loaders seeing you',{at:open('dallas_market',31,-26),radius:4,detectors:['loader_a','loader_b'],failIf:[{detected:true}],failGoto:'seen_market',spawn:[prop('guard_crate','crate',open('dallas_market',33,-28))]}),
  st('photograph','Photograph the crates at Bligh\'s last station',{at:open('dallas_market',33,-28),onDone:{flags:{law_market_photo:true}},
   say:`bonnie: These crates under the cabbages say STATE GUARD. Those are army rifles.
     > any
   clyde: Sprague is smuggling stolen rifles. Bligh came here to turn his last key and saw them, so Sprague had him shot.
     > any: Sprague is smuggling stolen rifles. Bligh came here to turn his last key and saw them, so Sprague had him shot.`}),
  jump('to_kilgore'),
  label('late_round'),
  label('seen_market'),
  talk(null,`clyde: The loaders have seen us. They're covering up whatever is behind those cabbages, and Sprague is calling the police.
     > any
   bonnie: We still have the paper disc with the times on it. Let's get to Kilgore and find Jack Rusk.
     > any`,{onDone:{heat:1}}),
  label('to_kilgore'),
  go('kilgore_saloon',12,'Find Jack Rusk, the man Clyde robbed, at the Boomtown Dance Hall in Kilgore',{checkpoint:true,
   spawn:[who('jack_rusk','Jack Rusk','man_town',inn('kilgore_saloon',-3,-2,{layer:'back'}),{behavior:'sit'}),ped('pusher','worker','Tool-pusher',inn('kilgore_saloon',-5,-3,{layer:'back'}),'sit'),ped('lease','man_town','Lease man',inn('kilgore_saloon',-1,-4,{layer:'back'}),'sit')],
   say:`bonnie: Will Rusk want to help you, after you robbed him?
     > any: Will Rusk want to help the man who robbed him?
     > if party 2
   clyde: I don't know. I was polite to him.
     > nelson: He'd better. I'll make him want to.
     > any: I don't know. We'll have to ask him politely.
     > if party 2`}),
  talk('jack_rusk',`jack_rusk: Sit down, friends. I'm Jack Rusk, of Rusk Petroleum. Wait. You're the man who robbed me!
     > any: Sit down, friend. I'm Jack Rusk, of Rusk Petroleum. Did Clyde Barrow send you? He's the man who robbed me!
     > clyde: Sit down, friends. I'm Jack Rusk, of Rusk Petroleum. Wait. You're the man who robbed me!
   clyde: Yes, sir. The police think I was killing a man in Dallas that night. I need you to tell a newspaper that I was here, robbing you.
     > any: The police think Clyde was killing a man in Dallas that night. We need you to tell a newspaper that he was here, robbing you.
     > clyde: Yes, sir. The police think I was killing a man in Dallas that night. I need you to tell a newspaper that I was here, robbing you.
   jack_rusk: I can't do that. I told the insurance company that six men took four thousand dollars from me.
   bonnie: It was one man, and he took thirty-eight dollars and a ham sandwich.
     > blanche: It was one man, and he took thirty-eight dollars and a ham sandwich. He confessed it to me.
     > any
   jack_rusk: Please keep your voice down! I owe money to half the men in this room. If they hear I only had thirty-eight dollars, I'm finished.`),
  pick('How will you get Jack Rusk to come to Dallas?',[
   ['cards','"Let\'s play poker. If I win, you come to Dallas."','cards',{opinions:{jack_rusk:10}}],
   ['shout','Shout it, so that his creditors hear. "You only had thirty-eight dollars, Mr. Rusk!"','shout',{opinions:{jack_rusk:-15}}]]),
  label('cards'),
  st('minigame','Beat Jack Rusk at poker',{game:'poker',opts:{stake:10,opponents:['Jack Rusk','Tool-pusher','Lease man'],target:'bust'},music:'speakeasy',say:`jack_rusk: That's all the money I have, and my watch. All right, you won. I'll come to Dallas and tell the newspaper.`}),
  jump('ride'),
  label('shout'),
  st('rescue','Rusk\'s creditors are after him. Get him out the back',{key:'jack_rusk',at:back('kilgore_saloon',4,5),music:'chase',
   spawn:[foe('debt_a','Creditor',inn('kilgore_saloon',4,3),'bat'),foe('debt_b','Creditor',inn('kilgore_saloon',5,1),'fists'),foe('debt_c','Creditor',front('kilgore_saloon',-3,3),'bat')],failIf:[{dead:'jack_rusk'}],
   say:`debt_a: You told my brother you were broke, Rusk! Then you told the insurance you had four thousand dollars!
   jack_rusk: I am broke! I lied to the insurance! Get me out of here and I'll go to Dallas with you!`}),
  label('ride'),
  st('escort','Drive Jack Rusk to the Dallas Dispatch before midnight',{failMessage:'It is midnight, and the newspaper has been printed without him.',key:'jack_rusk',at:'dallas_paper',timeLimit:540,checkpoint:true,music:'chase',
   spawn:[car('tail','ford_model_a','kilgore_field',30,{driver:'tail_a'}),foe('tail_a','Sprague\'s cousin',road('kilgore_field',30,3),'shotgun')],failIf:[{dead:'jack_rusk'}],
   say:`jack_rusk: If Barrow was here with me, who killed the watchman?
   bonnie: We think it was Gil Sprague, the foreman. He told the police about the murder at ten past ten, but the watchman was still turning keys at ten forty-one.
     > any
   jack_rusk: So he reported it half an hour before it happened?
   clyde: Yes. There's a car behind us with its lights off, and I think Sprague sent it. Keep your head down, Mr. Rusk.
     > any`}),
  talk('opal_reeves',`opal_reeves: Mr. Rusk, do you swear that Clyde Barrow robbed you in Kilgore on Tuesday at ten past ten?
   jack_rusk: I swear it. He took thirty-eight dollars and my sandwich.
   bonnie: This is the disc from the watchman's clock. Mr. Bligh turned his last key at ten forty-one, half an hour after Sprague reported him dead.
     > st_clair: I have checked every time on this disc. Mr. Bligh turned his last key at ten forty-one, half an hour after Sprague reported him dead.
     > any
   opal_reeves: Then Sprague is lying. But why would he want Emmett Bligh dead?`,{checkpoint:true}),
  ...recall('crates','law_market_photo','opal_reeves',`opal_reeves: Your photograph answers that. Sprague was hiding stolen army rifles at the market, and Mr. Bligh found them.`,`opal_reeves: You say he's hiding something behind the cabbages, but you have no photograph of it. All we have is the disc.`),
  talk('opal_reeves',`opal_reeves: It's nine minutes to midnight. I can print the story now, but then Sprague will read it and run. Or you can take the disc to Sergeant Dunning, and he can arrest Sprague first.`),
  pick('What will you do with the evidence?',[
   ['dunning','Take the disc to Sergeant Dunning, so that he can arrest Sprague','dunning',{flags:{law_tull_dunning:true},sympathy:4,opinions:{walt_dunning:12}}],
   ['print','Print the story, then catch Sprague when he runs','print',{flags:{law_tull_print:true},fame:3,opinions:{opal_reeves:15}}]]),
  label('dunning'),
  st('sneak','Get to the back door of Police Headquarters without being seen',{checkpoint:true,failIf:[{detected:true}],failMessage:'A policeman has seen you.',at:back('dallas_police',3,5),detectors:['yard_a','yard_b'],
   spawn:[cop('yard_a','Yard patrolman',back('dallas_police',-10,9),'revolver',{behavior:'wander'}),cop('yard_b','Desk officer',front('dallas_police',5,3)),who('walt_dunning','Sgt. Walt Dunning','deputy',back('dallas_police',3,3))]}),
  talk('walt_dunning',`walt_dunning: Clyde Barrow is wanted for murder. Give me one reason not to arrest you.
   clyde: I didn't kill Emmett Bligh, Sergeant. I was in Kilgore, robbing a man called Jack Rusk. He's sworn to it at the Dispatch.
     > any: Clyde Barrow didn't kill Emmett Bligh, Sergeant. He was in Kilgore, robbing a man called Jack Rusk. Rusk has sworn to it at the Dispatch.
     > clyde: I didn't kill Emmett Bligh, Sergeant. I was in Kilgore, robbing a man called Jack Rusk. He's sworn to it at the Dispatch.
   bonnie: And this is the disc from Mr. Bligh's clock. He turned his last key half an hour after Sprague told you he was dead.
     > blanche: It's the truth, Sergeant, and I don't lie. This disc is from Mr. Bligh's clock. He turned his last key half an hour after Sprague told you he was dead.
     > any
   walt_dunning: Bligh and I walked the same beat for six years. He never missed a key. All right, I believe you. I'm going to the market to arrest Sprague.`),
  jump('four_men','law_market_photo'),
  st('eliminate','Sprague\'s loaders will not let Dunning arrest him. Help Dunning fight them, with fists',{keys:['load_a','load_b','load_c'],checkpoint:true,music:'shootout',failIf:[{dead:'walt_dunning'}],spawn:[who('walt_dunning','Sgt. Walt Dunning','deputy',open('dallas_market',11,3),{faction:'police'}),foe('load_a','Night loader',open('dallas_market',20,-6),'bat',{preset:'worker'}),foe('load_b','Night loader',open('dallas_market',22,2),'fists',{preset:'worker'}),foe('load_c','Night loader',open('dallas_market',24,-10),'bat',{preset:'worker'})],
   say:`walt_dunning: Gil Sprague, you're under arrest for the murder of Emmett Bligh. You loaders, stand back and put down those hooks.`}),
  label('four_men'),
  st('photograph','Photograph the arrest for Opal',{key:'sprague',say:`sprague: I didn't kill Bligh! It was Clyde Barrow! I'd know him anywhere!
   walt_dunning: Mr. Sprague, Clyde Barrow is standing right behind you, and you didn't recognize him.
     > any: Mr. Sprague, Clyde Barrow was in Kilgore that night. You're under arrest.
     > clyde: Mr. Sprague, Clyde Barrow is standing right behind you, and you didn't recognize him.`,
   spawn:[cop('officer','Officer',open('dallas_market',9,2)),who('walt_dunning','Sgt. Walt Dunning','deputy',open('dallas_market',11,3),{faction:'police'})],onDone:{places:{dallas_market:{guarded:true}}}}),
  ending('dunning','Gil Sprague was sentenced to ninety-nine years for the murder of Emmett Bligh. The police cleared Clyde Barrow of the murder and charged him with the robbery in Kilgore.'),
  jump('done'),
  label('print'),
  st('chase','Catch Sprague\'s truck before he reaches the river',{key:'sprague_car',distance:14,path:['dallas_market','dallas_station','dallas_speakeasy','hoover_camp'],music:'chase',
   spawn:[car('sprague_car','truck_flatbed','dallas_market',12,{driver:'sprague'})],failIf:[{dead:'sprague'}],say:`clyde: Sprague has read the paper, and he's running. That's his truck.
     > any`}),
  st('hold_up','Hold Sprague at gunpoint until the police come',{key:'sprague',say:`sprague: Who are you? What do you want from me?
   clyde: I'm Clyde Barrow. You told the police you saw me kill Bligh. We're going to wait here for them together.
     > any: You told the police that Clyde Barrow killed Bligh. We're going to wait here for them together.
     > clyde: I'm Clyde Barrow. You told the police you saw me kill Bligh. We're going to wait here for them together.`,onDone:{heat:1}}),
  ending('print','The Dispatch sold thirty thousand copies. The police found Sprague tied to a street lamp and charged him with the murder. Jack Rusk\'s insurance company also read the story, and refused to pay him.'),
  label('done')],
 rewards:{money:75,sympathy:6,fame:6,items:{camera_film:1},unlock:{flags:{law_alibi_done:true}}},
 medals:[medal('deadline','Finish in under 14 minutes','time<840'),medal('sandwich','Kill nobody','noKills'),medal('paint','Keep the car above 70%','vehicleHealth>70')],
 news:{headline:'BARROW CLEARED OF MARKET MURDER',body:'Clyde Barrow, sought for the murder of watchman Emmett Bligh, was in Kilgore at the time, robbing an oil man, who has sworn to it. Night foreman Gil Sprague reported the murder thirty-one minutes before it took place.'},
 epilogue:'Emmett Bligh was night watchman at the Farmers Market for nineteen years. The times on his clock proved who killed him.'};

// 2. Clyde has himself arrested, Bonnie buys him, and the real judge is on the chain gang.
const costs={
 ...side('costs','Fourteen Dollars and Costs','Caldwell, September 1932',192,giver('Cumie Barrow','woman_town','barrow_station','cumie_barrow'),
  'Clyde\'s father went to Caldwell for scrap iron and has not come home. A crooked judge there arrests travelers and makes them pick cotton.'),
 setup:{hour:11,weather:'heat'},
 stages:[
  talk('cumie_barrow',`cumie_barrow: Henry went to Caldwell on Tuesday to buy scrap iron. This morning the mule came home without him.
     > any
   clyde: Did he send any word, Mama?
     > floyd: Did he send any word, ma'am?
     > any: Did he send any word, Mrs. Barrow?
     > clyde: Did he send any word, Mama?
     > buck: Did Daddy send any word, Mama?
   cumie_barrow: This paper was tied to the mule's collar. Read it out loud.
   bonnie: "Henry Barrow. Vagrancy. Fourteen dollars and costs, or forty days' labor at the cotton gin. Signed, Homer Tibbs, Justice of the Peace."
     > st_clair: "Henry Barrow. Vagrancy. Fourteen dollars and costs, or forty days' labor at the cotton gin. Signed, Homer Tibbs, Justice of the Peace." I know the law, and this isn't legal.
     > any
   cumie_barrow: He's no vagrant. He's fifty-eight years old and he owns a filling station. Go and bring him home, Clyde. And don't shoot anybody there. Those are poor people.
     > any: He's no vagrant. He's fifty-eight years old and he owns a filling station. Go and bring him home. And don't shoot anybody there. Those are poor people.`,
   {spawn:[who('cumie_barrow','Cumie Barrow','woman_town',front('barrow_station',2,3)),prop('trough','water_trough',back('barrow_station',5,4))],checkpoint:true}),
  go(open('cotton_gin',34,30),14,'Drive to the crossroads by the Caldwell gin',{inVehicle:true,
   say:`bonnie: Why would they arrest your father for vagrancy? He has a home and a business.
     > any: Why would they arrest Henry Barrow for vagrancy? He has a home and a business.
     > if party 2
   clyde: It's cotton season, and the gin needs workers. So the deputy arrests men on the road, and the judge makes them work for nothing.
     > any
     > floyd: It's cotton season, and the gin needs workers. So the deputy arrests men on the road, and the judge makes them work for nothing. They do it in Oklahoma too.
   bonnie: The gin is guarded. How do we get in to him?
     > any
     > if party 2
   clyde: I'll let them arrest me, so I can find Daddy. Then you come in as a rich widow and buy us out.
     > dillinger: I'll let them arrest me, so I can find him. I've been in jail before, so I know how to behave. Then you come in as a rich farmer who needs workers, and buy us out.
     > any: I'll let them arrest me, so I can find him. Then you come in as a rich farmer who needs workers, and buy us out.
     > clyde: I'll let them arrest me, so I can find Daddy. Then you come in as a rich widow and buy us out.
     > if party 2`}),
  {type:'switch',to:'clyde'},
  st('goto','Leave the car and your gun with Bonnie. Stand at the crossroads until the deputy arrests you',{at:open('cotton_gin',22,24),radius:5,onFoot:true,checkpoint:true,spawn:[cop('renfro','Deputy Cass Renfro',open('cotton_gin',18,20),'shotgun',{essential:true})]}),
  talk('renfro',`renfro: You there. Have you got any money?
   clyde: No, sir.
     > any
     > as: smith
   renfro: Have you got a job?
   clyde: No, sir.
     > any
     > as: smith
   renfro: Then you're a vagrant, and you're under arrest. What's your name?
   clyde: Smith.
     > dillinger: Smith. John Smith, sir.
     > kelly: Machine... I mean Smith. My name is Smith.
     > any
     > nelson: Smith. You want to make something of it?
     > as: smith
   renfro: You're the ninth Smith this week. Come on, the judge is waiting.`),
  cut('The Honorable Homer Tibbs',[
   shot('cotton_gin',[14,3,20],'cotton_gin',4,`tibbs: This court is in session. Bring me the next vagrant.`,{to:[-4,0,-3]}),
   shot('@tibbs',[1.4,1.6,3],'@tibbs',6,`tibbs: Smith, you're guilty of vagrancy. The fine is fourteen dollars and costs. If you can't pay, you work at this gin for forty days.
   clyde: What if I had fourteen dollars?
     > any
     > as: smith
   tibbs: Then I'd fine you nineteen, for lying to my deputy.`,{near:'cotton_gin',fov:32})],
   {spawn:[ped('tibbs','banker','Homer Tibbs, J.P.',open('cotton_gin',4,16),'sit',{essential:true}),prop('scale','cotton_scale',open('cotton_gin',2,18)),cop('gin_a','Gin guard',open('cotton_gin',-14,12),'shotgun'),cop('gin_b','Gin guard',open('cotton_gin',12,-14),'rifle'),
     who('henry_barrow','Henry Barrow','worker',open('cotton_gin',-20,-14),{behavior:'work'}),ped('strait','drifter','Ezekiel Strait',open('cotton_gin',-23,-12),'work',{essential:true}),{...ped('hands','drifter','Forty-day man',open('cotton_gin',-26,-16),'work'),count:5,spread:6}]}),
  st('race','Drag cotton sacks between the scale and the seed house until you reach Henry Barrow',{checkpoints:[open('cotton_gin',2,16),open('cotton_gin',-16,-8),open('cotton_gin',2,16),open('cotton_gin',-18,-12)],laps:1,rivals:[],onFoot:true,say:`renfro: Get to work, Smith! Take that sack to the seed house!`}),
  talk('henry_barrow',`henry_barrow: Clyde! What are you doing here? If they find out who you are, they'll send you to prison.
     > any: Do I know you? Did my wife send you?
     > clyde: Clyde! What are you doing here? If they find out who you are, they'll send you to prison.
     > bonnie: Bonnie! What are you doing here? If they find out who you are, they'll send you to prison.
     > buck: Buck! What are you doing here? If they find out who you are, they'll send you to prison.
   clyde: I came to get you out, Daddy. The mule came home with the paper in its collar.
     > any: Yes. Mrs. Barrow sent us to get you out, Mr. Barrow. The mule came home with the paper in its collar.
     > clyde: I came to get you out, Daddy. The mule came home with the paper in its collar.
     > buck: Mama sent me to get you out, Daddy. The mule came home with the paper in its collar.
     > as: smith
   henry_barrow: There are a dozen other men here, and at night they chain us up in that shed. This man says he's the real judge.
   strait: I am. My name is Ezekiel Strait. I beat Homer Tibbs in the election of 1930 by thirty-one votes. He had me arrested for vagrancy on the way to my swearing-in.
   clyde: That was two years ago. Couldn't you prove you won?
     > floyd: You've been picking cotton for him for two years, Judge? Couldn't you prove you won?
     > any
   strait: There is a certificate of election with my name on it, but Tibbs took it. I believe he keeps it in the cash box in his office.`,{checkpoint:true}),
  {type:'switch',to:'bonnie'},
  go(open('cotton_gin',6,20),6,'Noon. Walk up to Judge Tibbs as Widow Hargrove, a rich farm owner',{onFoot:true,say:`bonnie: I'm Widow Hargrove. I'm rich, and I need workers for my farm. All right, here I go.
     > kelly: I own a big farm, and I need workers. I went to college, so I can talk like a rich man. All right, here I go.
     > any: I own a big farm, and I need workers. All right, here I go.
     > ma_barker: I'm Widow Hargrove. I'm rich, and I need workers for my farm. All right, here I go.
     > st_clair: I'm Widow Hargrove. I'm rich, and I need workers for my farm. All right, here I go.
     > as: widow`}),
  talk('tibbs',`bonnie: Judge Tibbs, I need a man to mend fences on my farm. I'm told I can have one of your prisoners if I pay his fine.
     > any
     > as: widow
   tibbs: That's right, ma'am. Which one would you like?
     > any: That's right. Which one would you like?
   bonnie: That one over there. The one called Smith.
     > ma_barker: That one over there, Smith. I raised four boys, and I can make that one work.
     > any
     > as: widow
   tibbs: Smith? I have to tell you, he limps. He has two toes missing.
     > any: Smith? {He|She} only came in today. I can't say how well {he|she} works.
     > clyde: Smith? I have to tell you, he limps. He has two toes missing.
     > as: smith`),
  pick('Tibbs opens his cash box. Judge Strait\'s certificate is in it, under the change. What do you offer?',[
   ['one','"Nine dollars for Smith."','one',{money:-9}],
   ['pair','"Fourteen dollars for Smith and the old man."','pair',{money:-14,flags:{law_henry_bought:true}}]]),
  label('one'),
  talk('tibbs',`tibbs: Sold, for nine dollars! He's yours for forty days. He finishes work here tonight, and you can collect him after dark.
     > any: Sold, for nine dollars! {He|She} is yours for forty days. {He|She} finishes work here tonight, and you can collect {him|her} after dark.
     > as: smith
   clyde: Good. While I'm still in here tonight, I'll break into the office and get the judge's certificate.
     > any
     > as: smith
     > if party 2`),
  jump('night'),
  label('pair'),
  talk('henry_barrow',`tibbs: Sold, both of them, for fourteen dollars! They finish work here tonight, and you can collect them after dark.
   henry_barrow: Thank you. But we can't leave the other men chained up in that shed.
   clyde: We won't. Tonight I'll break into the office and get the judge's certificate.
     > any
     > as: smith`),
  label('night'),
  {type:'switch',to:'clyde'},
  st('wait','Haul sacks with the other prisoners until the lamps go out in the office',{seconds:12,hour:20.8,music:'sorrow',say:`Mr. Smith, picker: Don't fill your sack to the top. If you do, they give you a bigger one tomorrow.
   clyde: How long have you been here?
     > any
     > as: smith
   Mr. Smith, picker: Since March. Every time I finish my forty days, they arrest me again at the gate.`}),
  st('collect','Bring the last three sacks to the scale beside Tibbs\'s office',{keys:['ls_a','ls_b','ls_c'],checkpoint:true,music:'tension',spawn:[thing('ls_a',open('cotton_gin',20,14),'Full sack','cotton_bale'),thing('ls_b',open('cotton_gin',16,-2),'Full sack','cotton_bale'),thing('ls_c',open('cotton_gin',8,-8,{layer:'back'}),'Full sack','cotton_bale')],say:`bonnie: I'm here, by the scale. The guards think I've come to collect you.
     > st_clair: I'm here, by the scale. The guards think I've come to collect you. You owe me the money I paid for you, and I'll want it back.
     > any
     > as: widow
     > if party 2
   clyde: Keep watch for me. As soon as these sacks are in, I'll open the cash box.
     > any
     > as: smith
     > if party 2`}),
  st('minigame','Open the cash box',{game:'lockpick',opts:{difficulty:2,label:'Tibbs\'s cash box'}}),
  st('collect','Take Judge Strait\'s certificate',{keys:['certificate'],spawn:[thing('certificate',open('cotton_gin',7,-7,{layer:'back'}),'Certificate of Election, 1930: Ezekiel Strait, Justice of the Peace')],
   say:`clyde: Here it is. "Certificate of Election, 1930: Ezekiel Strait." The judge was telling the truth.
     > dillinger: Here it is. "Certificate of Election, 1930: Ezekiel Strait." Tibbs kept it for two years. I would have burned it.
     > any
   bonnie: We could wait for court in the morning and have him sworn in. Or we burn the records and get everybody out tonight.
     > st_clair: I have beaten crooked judges in court, and I'd like to wait for the morning and have him sworn in. Or we burn the records and get everybody out tonight.
     > any
     > if party 2`}),
  pick('Twelve men are chained in the shed, and court opens again at eight. What will you do?',[
   ['swear','Wait for court, and have Judge Strait sworn in in front of everybody','swear',{flags:{law_strait_judge:true},sympathy:7}],
   ['burn','Burn the court records and drive all the men out tonight','burn',{flags:{law_tibbs_burned:true},heat:2,sympathy:4}]],{checkpoint:true}),
  label('swear'),
  st('hold_up','Stop Tibbs at gunpoint in the middle of court',{key:'tibbs',say:`tibbs: Smith! You still have thirty-nine days to work!
   clyde: No, I don't, because you're not a judge. This is Ezekiel Strait. He won the election, and here is his certificate.
     > any
     > as: smith`}),
  st('escort','Judge Strait has to say his whole oath in front of the people. Walk him to the crowd at the cotton scale and protect him from the gin riders',{key:'strait',at:open('cotton_gin',26,18),arriveLate:true,timeLimit:95,checkpoint:true,music:'tension',failIf:[{dead:'strait'}],onFail:{heat:1.5},
   spawn:[ped('pickers','farmer','Mr. Smith, picker',open('cotton_gin',28,20),'idle',{count:7,spread:6}),cop('rider_a','Gin rider',open('cotton_gin',40,34),'lever_rifle'),cop('rider_b','Gin rider',open('cotton_gin',46,28),'revolver')],
   say:`strait: "I, Ezekiel Strait, do solemnly swear..."
   henry_barrow: Read faster, Judge! There are riders coming with guns!
   strait: "...that I will faithfully execute the duties of the office..."
   rider_a: Tibbs says to stop him! Do we shoot?
   pickers_0: Don't you shoot! That man is the real judge, and he's taking his oath!`}),
  talk('strait',`strait: I am now Justice of the Peace. Homer Tibbs, have you any money on you?
   tibbs: Not on me!
   strait: Have you a job?
   tibbs: No. You've just taken it.
   strait: Then you are guilty of vagrancy. Fourteen dollars and costs, or forty days at this gin. Everybody else is free to go.`),
  ending('strait','Judge Strait released the twelve prisoners that morning. Homer Tibbs worked his forty days at the gin.'),
  jump('done'),
  label('burn'),
  st('interact','Burn the court records',{at:open('cotton_gin',7,-7,{layer:'back'}),prompt:'Burn Tibbs\'s court records',hold:0,onDone:{places:{cotton_gin:{guarded:true}}},say:`clyde: These are the records of every man Tibbs sentenced. Without them he can't make anybody stay.
     > floyd: These are the records of every man Tibbs sentenced. When I rob a bank I burn the mortgage papers too, so the bank can't take those folks' farms.
     > any`}),
  st('steal','Drive the twelve men to Sharecropper Row in the cotton truck',{vehicle:'gin_truck',deliver:'sharecropper_row',music:'chase',spawn:[car('gin_truck','truck_flatbed','cotton_gin',8,{locked:false})],failIf:[{vehicleDestroyed:'gin_truck'}],
   say:`henry_barrow: All twelve men are in the back, Judge Strait too. Drive to Sharecropper Row. The farmers there will hide us.`}),
  talk(null,`Gin deputy: Pull over! Those are Judge Tibbs's prisoners!
   strait: They were. The court records have burned, so you have no proof that any of us was ever sentenced.
   Gin deputy: Then what am I supposed to do?
   strait: Go home. Tibbs paid you out of our work, and he won't have any more of it.
   Gin deputy: All right. I never liked this job. Drive on.`),
  ending('burn','Without his records Tibbs could not hold anybody. The gin had to hire its pickers that season and pay them.'),
  label('done')],
 rewards:{money:60,sympathy:7,fame:3,items:{red_beans:1},unlock:{flags:{law_costs_done:true}}},
 medals:[medal('smith','Finish in under 14 minutes','time<840'),medal('poor','Kill nobody','noKills'),medal('hide','Take no damage','noDamage')],
 news:{headline:'WHO IS JUDGE IN CALDWELL?',body:'A dispute over the 1930 election of a Justice of the Peace was reopened this week. The missing certificate was found in the cash box of the losing candidate, Homer Tibbs.'},
 epilogue:'Henry Barrow came home without the scrap iron. He never went back to Caldwell.'};

// 3. Clyde's fingerprints are about to be filed in Washington. So are the captain's, if somebody is careless with envelopes.
const prints={
 ...side('prints','Whorls and Loops','Dallas, December 1932',285,giver('Marco Bellini','man_town','dallas_cafe','marco_bellini'),
  'A fingerprint expert is sending Clyde\'s card to Washington tonight. Marco Bellini wants to put the crooked Captain Teller\'s fingerprints on it instead.'),
 setup:{hour:18,weather:'rain'},
 stages:[
  talk('marco_bellini',`marco_bellini: A fingerprint man has come from Washington. He has made a card with your fingerprints, and it goes to Washington tonight on the nine-forty train.
     > any: A fingerprint man has come from Washington. He has made a card with Clyde Barrow's fingerprints, and it goes to Washington tonight on the nine-forty train.
     > clyde: A fingerprint man has come from Washington. He has made a card with your fingerprints, and it goes to Washington tonight on the nine-forty train.
   clyde: The police in Waco took my fingerprints in 1930. Why does another card matter?
     > dillinger: They took mine in Indiana. The police in Waco took his in 1930. Why does another card matter?
     > any: The police in Waco took his fingerprints in 1930. Why does another card matter?
     > clyde: The police in Waco took my fingerprints in 1930. Why does another card matter?
   marco_bellini: Because Washington sends copies to every state. You can call yourself Smith in Kansas, and they will take your thumb and know you are Barrow.
     > any: Because Washington sends copies to every state. He can call himself Smith in Kansas, and they will take his thumb and know he is Barrow.
   bonnie: Can we stop the card?
     > st_clair: I've had police captains on my payroll in Harlem, and any card can be lost. Can we stop this one?
     > any
   marco_bellini: Better. We change it. Captain Teller has eaten here for three years, and he never pays. I kept his glass from today, with his thumb on it. Put the captain's fingerprints on Barrow's card!
   bonnie: Then the police would arrest their own captain. We'll need all ten of his fingers, and the man from Washington has to help us.
     > any`,
   {spawn:[who('marco_bellini','Marco Bellini','man_town',inn('dallas_cafe',1,1))],checkpoint:true,music:'explore'}),
  ...recall('book','bounty_book_judge','marco_bellini',`marco_bellini: The captain is nervous, because his name was in the receipt book that Sergeant Dunning took to the court. But he still does not pay me.`),
  st('follow','Follow Mr. Whipple, the fingerprint man, without being noticed',{key:'whipple',path:[road('dallas_guns',-20,6),front('dallas_speakeasy',2,4)],min:6,max:45,
   spawn:[ped('whipple','man_town','Mr. Clarence Whipple',front('dallas_guns',0,4),'follow',{essential:true,outfit:'raincoat'})],
   say:`clyde: That's Whipple, the fingerprint man. The satchel he's carrying must have my card in it.
     > dillinger: That's Whipple, the fingerprint man. He looked both ways before he crossed the sidewalk. He's a federal man, all right. The satchel he's carrying must have Clyde's card in it.
     > any: That's Whipple, the fingerprint man. The satchel he's carrying must have Clyde's card in it.
     > clyde: That's Whipple, the fingerprint man. The satchel he's carrying must have my card in it.
   bonnie: He's going into that bar alone. I'll sit down next to him and talk to him.
     > blanche: He's going into that bar alone, and he looks so unhappy. I'll sit down next to him and talk to him.
     > any
     > if party 2`}),
  talk('whipple',`bonnie: Is this seat free? You look worried, sir.
     > floyd: Is this seat took, mister? You look mighty worried.
     > ma_barker: You haven't touched your soup, dear. What's worrying you?
     > any
     > as: friend
   whipple: I am worried. My name is Clarence Whipple. I work for the Identification Division in Washington, and I found something today that I wasn't supposed to find.
   bonnie: What did you find?
     > ma_barker: You can tell me, dear. What did you find?
     > any
     > as: friend
   whipple: Six envelopes at the police station, with bail money missing from all of them. The fingerprints inside are Captain Teller's. He is stealing the money. I told him so, and he laughed at me.
   bonnie: What if somebody put Captain Teller's fingerprints on Clyde Barrow's card? Then the police would arrest him.
     > st_clair: I have paid enough captains like that one, Mr. Whipple. What if somebody put Captain Teller's fingerprints on Clyde Barrow's card? Then the police would arrest him.
     > any
     > as: friend
   whipple: I can't falsify a federal record! But if you brought me all ten of his fingerprints, I could look the other way for a minute. (He sneezes.) Excuse me. I always sneeze when I'm nervous.`,{checkpoint:true,music:'speakeasy'}),
  st('collect','Captain Teller is at the barber\'s with a hot towel over his face. Take three things with his fingerprints on them: his shaving mug, his cigar case and his champagne bottle',{keys:['mug','case','bottle'],timeLimit:80,failGoto:'towel',checkpoint:true,music:'tension',
   spawn:[thing('mug',inn('dallas_barber',2,-2),'Shaving mug, "R. TELLER" in gold'),thing('case',inn('dallas_barber',-3,2),'The captain\'s cigar case'),thing('bottle',inn('dallas_barber',3,1),'The captain\'s champagne bottle'),who('moses_tate','Moses Tate','man_town',inn('dallas_barber',0,1)),who('roy_teller','Captain Roy Teller','deputy',inn('dallas_barber',1,-1),{behavior:'sit'})],
   say:`roy_teller: (Under the towel.) Who just came in?
   moses_tate: Nobody, Captain. The wind opened the door. Please keep still, I am shaving your throat.
   clyde: (Whispers.) Moses is helping us. Take the things by the handle, so we don't spoil the fingerprints.
     > dillinger: (Whispers.) I've stolen wallets and cars, but never a man's fingerprints. Take the things by the handle, so we don't spoil them.
     > any`}),
  jump('mugged'),
  label('towel'),
  st('collect','The captain has noticed you. Take his things and get out',{keys:['mug','case','bottle'],heat:1.5,music:'chase',say:`roy_teller: Somebody's stealing my things! Moses, take this towel off my face!
   moses_tate: One moment, Captain. The knot is stuck.`}),
  label('mugged'),
  st('escort','Walk Mr. Whipple to the back of Union Terminal',{key:'whipple',at:back('dallas_station',6,5),failIf:[{dead:'whipple'}],
   spawn:[cop('mail_a','Railway guard',inn('dallas_station',-6,-2)),cop('mail_b','Railway guard',back('dallas_station',-9,6),'shotgun',{behavior:'wander'})]}),
  talk('whipple',`whipple: I've copied the captain's fingerprints onto a new card, and written Clyde Barrow's name on it. The train takes one card to Washington, and drops copies at the towns on the way.
   clyde: Captain Teller is a foot taller than Clyde Barrow. Won't they notice?
     > nelson: Captain Teller is a foot taller than Clyde Barrow. I notice how tall people are. Won't they?
     > any
     > clyde: Captain Teller is a lot bigger than I am. Won't they notice?
   whipple: They go by the fingerprints. The old card is in the mail room now. I can't go in there, so you'll have to exchange it.`),
  st('collect','Help the railway men load the mail sacks, so that you can get into the mail room',{keys:['rm_a','rm_b','rm_c'],timeLimit:120,checkpoint:true,music:'tension',onFail:{heat:1},spawn:[thing('rm_a',back('dallas_station',4,6),'Mail sack, ST. LOUIS'),thing('rm_b',back('dallas_station',-2,7),'Mail sack, CHICAGO'),thing('rm_c',inn('dallas_station',-8,-5,{layer:'back'}),'Mail sack, WASHINGTON')],say:`mail_a: Who are you? Where's Eddie?
   clyde: Eddie's sick. They sent me to load the mail for him.
     > any
   mail_a: All right. Take those sacks to the mail room, and hurry. The train leaves at nine-forty.`}),
  st('interact','Exchange the fingerprint cards before the train leaves',{at:inn('dallas_station',-8,-5,{layer:'back'}),prompt:'Exchange the cards',hold:1.5,timeLimit:35,failMessage:'The train has left, and the old card is on it.',say:`clyde: That's done. Now Captain Teller's fingerprints are on the card with my name.
     > any: That's done. Now Captain Teller's fingerprints are on the card with Clyde Barrow's name.
     > clyde: That's done. Now Captain Teller's fingerprints are on the card with my name.`}),
  cut('Hot Springs',[
   shot('hot_springs',[18,5,26],'hot_springs',4,`bonnie: The train has dropped a mailbag here, so the Hot Springs police have a copy of the card. And Captain Teller is here too, in that bathhouse.
     > any
   clyde: Is he here with his wife?
     > any
     > if party 2
   bonnie: No, with another woman. So he gave a false name.
     > ma_barker: No, with another woman, and he's a married man. So he gave a false name.
     > any
     > if party 2`,{to:[-5,0,-3]}),
   shot('hot_springs',[5,2,12],'hot_springs',5,`bonnie: He signed in as John Smith. If we take his uniform and his papers, he can't prove who he is.
     > any`,{fov:34})],{weather:'clear',checkpoint:true}),
  talk('attendant',`attendant: Are you the new workers? You're late. Take these towels to the steam room. There's a big man in there called Smith, and he wants his uniform pressed.
   bonnie: Where is Mr. Smith's uniform?
     > any
   attendant: In the back, on the shelf. It's the one with the gold badge.`,{objective:'Go into the bathhouse as new workers',checkpoint:true,music:'town',spawn:[cop('attendant','Bath attendant',inn('hot_springs',1,2),undefined,{preset:'man_town',faction:'guard',behavior:'wander'}),who('roy_teller','Captain Roy Teller','deputy',inn('hot_springs',-3,-3),{outfit:'towel',behavior:'sit'}),thing('trousers',inn('hot_springs',5,-4),'A captain\'s uniform, folded','uniform'),thing('shield',inn('hot_springs',6,-3),'Badge and papers of Captain R. Teller')]}),
  st('collect','Take Captain Teller\'s uniform and his papers',{keys:['trousers','shield'],say:`clyde: Without these he's only a man in a towel. Now we call the police and tell them he's Clyde Barrow.
     > kelly: Without these he's only a man in a towel. He's got his name sewn into his drawers, but nobody will look there. Now we call the police and tell them he's Clyde Barrow.
     > any`}),
  go(front('hot_springs',9,4),7,'Reach the telephone outside the bathhouse',{checkpoint:true,
   spawn:[prop('booth','telephone_booth',front('hot_springs',9,4)),cop('farris','Constable Dub Farris',front('hot_springs',-9,4),'revolver',{essential:true})]}),
  talk(null,`bonnie: Is that Constable Farris? There's a man in the bathhouse who calls himself Smith. I think he's Clyde Barrow. He'll say he's a policeman, but don't believe him.
     > kelly: Is that Constable Farris? I can't tell you my name, but I'm frightened. There's a man in the bathhouse who calls himself Smith. I think he's Clyde Barrow. He'll say he's a policeman, but don't believe him.
     > ma_barker: Is that Constable Farris? I'm an old woman, and I'm frightened. There's a man in the bathhouse who calls himself Smith. I think he's Clyde Barrow. He'll say he's a policeman, but don't believe him.
     > any
   clyde: Tell him to check the fingerprints.
     > any
     > if party 2
   bonnie: You have his fingerprint card there, Constable. It came on the train tonight.
     > any`),
  st('chase','Captain Teller has seen you with his uniform. Chase him toward the constable',{key:'roy_teller',distance:7,path:[front('hot_springs',14,16),road('hot_springs',40,2),road('hot_springs',-20,2),front('hot_springs',-10,8)],music:'chase',checkpoint:true,
   spawn:[who('roy_teller','Captain Roy Teller','deputy',front('hot_springs',2,3),{outfit:'towel'})],
   say:`roy_teller: Stop! They've stolen my uniform! I'm a captain of police!
   clyde: Constable, there he is! That's Clyde Barrow!
     > nelson: Hey, Constable! Barrow's running away! Get him!
     > any
   farris: (Blowing a whistle.) Stop right there, Barrow!`}),
  st('photograph','Photograph the arrest of the notorious Clyde Barrow',{key:'roy_teller',
   say:`roy_teller: Take your hands off me! I'm Captain Teller, of the Dallas police!
   farris: Then where's your badge? You haven't got one. Give me your thumb. It's the same as on this card, and the card says you're Clyde Barrow.
   roy_teller: That card is wrong! Barrow is a small man! Telephone Harlan Whitlock at the Merchants Bank! He knows me! I pay him every week!
   farris: I did telephone him. Mr. Whitlock says that he has never heard of you.
   farris: Fingerprints don't lie. You're under arrest.`}),
  talk('marco_bellini',`marco_bellini: They have locked up Captain Teller! But I have bad news also. A clerk on the train compared the two cards and telephoned Washington. They think that Mr. Whipple exchanged them.
   bonnie: What will they do to him?
     > any
   marco_bellini: He will lose his job, maybe go to prison. He told them nothing about you.
   clyde: Could we prove that it wasn't him?
     > nelson: So who says it was him? Could we prove that it wasn't?
     > any
   marco_bellini: Yes, if you write to them that you did it, with your real fingerprints on the letter. But then Washington has your card, and all this was for nothing.
     > any: Yes, if Clyde writes to them that he did it, with his real fingerprints on the letter. But then Washington has his card, and all this was for nothing.
     > clyde: Yes, if you write to them that you did it, with your real fingerprints on the letter. But then Washington has your card, and all this was for nothing.`,{checkpoint:true,music:'sorrow'}),
  pick('Will you confess, to save Mr. Whipple?',[
   ['ink','Put your own ten fingerprints on a confession and sign it "Clyde Barrow"','ink',{flags:{law_whipple_saved:true},sympathy:8,opinions:{marco_bellini:15}}],
   ['clean','Do nothing, so that Washington does not get your fingerprints','clean',{flags:{law_whipple_ruined:true},sympathy:-5,opinions:{marco_bellini:-10}}]]),
  label('ink'),
  st('deliver','Mail the confession at Union Terminal',{item:'ink_card',at:'dallas_station',spawn:[thing('ink_card',inn('dallas_cafe',1,2),'Clyde\'s confession, with ten fingerprints')],
   say:`bonnie: Now Washington will have your real fingerprints. You can't use a false name any more.
     > any: Now Washington will have the real fingerprints. Clyde can't use a false name any more.
     > bonnie: Now Washington will have your real fingerprints. You can't use a false name any more.
     > if party 2
   clyde: I know. But Whipple helped us, and I won't let him go to prison for it.
     > any
     > if party 2`}),
  ending('ink','Washington now has Clyde\'s real fingerprints. Mr. Whipple was cleared. He kept his job, but he was moved to another department.'),
  jump('done'),
  label('clean'),
  talk(null,`bonnie: Mr. Whipple helped us, and we're letting him take the blame.
     > ma_barker: That poor man has a mother. He helped us, and we're letting him take the blame.
     > any
     > as: friend
   clyde: I know. But if I write that letter, every policeman in the country can identify me.
     > any: I know. But if Clyde writes that letter, every policeman in the country can identify him.
     > clyde: I know. But if I write that letter, every policeman in the country can identify me.
     > if party 2`),
  ending('clean','For a few more months Washington did not have Clyde\'s fingerprints. Mr. Whipple was blamed. He lost his office and his pension, and was moved to another department.'),
  label('done')],
 rewards:{money:90,sympathy:3,fame:5,items:{gold_watch:1},unlock:{flags:{law_prints_done:true}}},
 medals:[medal('sneeze','Finish without being detected','stealth'),medal('train','Finish in under 17 minutes','time<1020'),medal('clean','Kill nobody','noKills')],
 news:{headline:'POLICE CAPTAIN ARRESTED AS CLYDE BARROW',body:'Captain Roy Teller of Dallas spent three days in the Hot Springs jail, because his fingerprints matched a card with Clyde Barrow\'s name on it. Constable Farris said that he had only followed the rules.'},
 epilogue:'Captain Teller was released after three days. He pays for his meals at Marco\'s now.'};

// 4. A penny auction, a hired bidder, and a proud man who bids against his own friends.
const penny={
 ...side('penny','Eleven Cents','Boise City, February 1933',350,giver('Clem Yoder','man_town','boise_store','clem_yoder'),
  'The sheriff is selling Anders Nygaard\'s farm in the street at noon. His neighbors plan to bid only pennies and give the farm back to him. The sheriff has hired a professional bidder to stop them.'),
 setup:{hour:9.5,weather:'cloudy'},
 stages:[
  talk('clem_yoder',`clem_yoder: The bank is taking Anders Nygaard's farm, because he owes nine hundred dollars. Sheriff Haskett is selling it at auction today at noon.
   clyde: What do you want us to do about it?
     > floyd: The banks do that back home in Oklahoma, too. What do you want us to do about it?
     > any
   clem_yoder: All of us neighbors are going to bid one cent for each thing, and nobody will bid more. Then we give it all back to Anders.
   bonnie: Does the sheriff know about your plan?
     > nelson: So you've got a plan. What do you need me for?
     > any
   clem_yoder: Yes. He gets a tenth of the price, so he's hired a bidder from Amarillo called Prentiss Gage. Gage is coming up the Enid road in a Packard at about eleven. We need you to stop him from getting here by noon.
   bonnie: We can do that. We'll turn the signpost on the Enid road, so that he drives the wrong way.
     > dillinger: I've made trains late, Mr. Yoder, so I can make one car late. I'll turn the signpost on the Enid road, so that he drives the wrong way.
     > any
     > nelson: I can stop him. I'll turn the signpost on the Enid road, so that he drives the wrong way.`,
   {spawn:[who('clem_yoder','Clem Yoder','man_town',front('boise_store',2,3))],checkpoint:true,music:'explore'}),
  st('interact','Turn the signpost on the Enid road',{at:road('enid_armory',-60,7),prompt:'Turn the sign the wrong way',hold:0,spawn:[prop('sign','fence_post',road('enid_armory',-60,7))],
   say:`clyde: Now the sign for Boise City points north, and there's no town up there for miles.
     > any
     > floyd: Now the sign for Boise City points north. There ain't no town up there for miles.
   bonnie: Good. Let's wait here in case he stops to ask the way.
     > nelson: What's out there? Nothing? Good. Let's wait here in case he stops to ask the way.
     > any
     > if party 2`}),
  st('wait','Wait beside the road for Prentiss Gage',{seconds:12,spawn:[ped('gage','banker','Prentiss Gage',road('enid_armory',-90,3),'drive',{essential:true}),car('gage_car','packard','enid_armory',-90,{driver:'gage',color:0x1b1f2a})],
   say:`bonnie: That's the Packard. If he asks, we're farmers from around here.
     > floyd: That's the Packard. If he asks, we're farmers from around here. I am one, so let me do the talking.
     > kelly: That's the Packard. If he asks, we're farmers from around here. I studied farming at college for a while, so I know some of the words.
     > any
     > if party 2`}),
  talk('gage',`gage: You there! This sign says Boise City is to the north. My map says it's straight ahead. Which is right?
   clyde: The sign is right, mister. Your map must be an old one.
     > floyd: The sign's right, mister. I farm just over yonder, and I drive this road every day.
     > any
   gage: I have to be there by noon. I'm paid to bid at farm sales. I bought nine farms for the banks last month.
   bonnie: Don't you feel sorry for the families?
     > ma_barker: There are children on those farms, mister. Don't you feel sorry for them?
     > st_clair: I have made a lot of money, sir, but never from people who were losing their homes. Don't you feel sorry for them?
     > any
   gage: No. It's my job. If I didn't do it, the bank would hire somebody else.`),
  pick('Gage has fifty minutes to reach the auction. How will you stop him?',[
   ['ride','Bonnie asks for a lift, and gives him wrong directions','ride',{}],
   ['take','Steal his Packard and leave him on the road','take',{heat:.5,flags:{law_gage_walked:true}}]]),
  label('ride'),
  {type:'switch',to:'bonnie'},
  st('minigame','Keep Mr. Gage listening to a poem until he has missed the auction',{game:'poem',opts:{difficulty:2,title:'The Nine Farms of Mr. Gage',lines:['There once was a man with a number to say','Who bid upon sorrow at five cents a day','He bought up the cradle, the plow and the bed','And could not find a soul to tell what he had said']},
   say:`gage: Are we nearly in Boise City? I have to be there at noon.
   bonnie: Very nearly. Turn left here. I'll tell you a poem I wrote, to pass the time.
     > any`}),
  jump('sale'),
  label('take'),
  st('steal','Drive Gage\'s Packard to Boise City',{vehicle:'gage_car',deliver:road('boise_hotel',8,4),say:`gage: Stop! That's my car! My money is in it!
   clyde: You'll get the car back after the auction, Mr. Gage!
     > dillinger: I'll take good care of it, Mr. Gage! You'll get it back after the auction!
     > any`}),
  label('sale'),
  go(front('boise_bank',-5,9),8,'Stand with the crowd outside the bank before noon',{onFoot:true,checkpoint:true,
   spawn:[ped('stroud','deputy','Sheriff Virgil Haskett',front('boise_bank',0,3),'idle',{faction:'police',essential:true,weapon:'revolver'}),ped('lindqvist','farmer','Anders Nygaard',front('boise_bank',-8,6),'idle',{essential:true}),who('hattie_yoder','Hattie Yoder','woman_town',front('boise_bank',-4,8)),
    {...ped('neighbors','farmer','Neighbor',front('boise_bank',4,11),'idle'),count:9,spread:7},cop('tough_a','Special deputy',front('boise_bank',6,3),'bat'),cop('tough_b','Special deputy',front('boise_bank',9,4),'shotgun'),
    prop('stove','crate',front('boise_bank',-11,5)),prop('trough','water_trough',front('boise_bank',-14,7)),{key:'tractor',type:'vehicle',model:'tractor',at:front('boise_bank',12,9),heading:0,locked:true}],
   say:`bonnie: They've carried all of Mr. Nygaard's furniture out into the street to sell it. Even his bed.
     > blanche: They've carried all of Mr. Nygaard's furniture out into the street to sell it. Look, somebody made his bed this morning, and now it's standing out here.
     > any
   clyde: Mrs. Yoder, why is there a rope on that lamp post?
     > nelson: Hey, lady, what's the rope on that lamp post for? I like it.
     > any
   hattie_yoder: I hung it there. I want the sheriff's bidders to think about what the people here might do to them.`}),
  ...recall('vogel','dust_vogel_saved','hattie_yoder',`hattie_yoder: Minna Vogel is here too. She nearly lost her own farm last fall, so she walked six miles to help Anders keep his.`),
  st('interact','Haskett has put two more bidders in the crowd. They are the men with clean boots. Find the first one before the sale starts',{key:'boots_a',prompt:'Tell him not to bid',hold:1.5,timeLimit:80,failGoto:'boots_bid',music:'tension',checkpoint:true,
   spawn:[ped('boots_a','man_town','Man with clean boots',front('boise_bank',14,14),'idle',{essential:true}),ped('boots_b','man_town','Another man with clean boots',front('boise_bank',-18,13),'idle',{essential:true})],
   say:`boots_a: Who are you? The sheriff is paying me to bid.
   clyde: Then I'm telling you not to. Keep your hands in your pockets until the sale is over.
     > nelson: And I'm telling you to shut up. Keep your hands in your pockets until the sale is over.
     > ma_barker: You ought to be ashamed, dear. Keep your hands in your pockets until the sale is over.
     > any`}),
  st('interact','Find the second man with clean boots before he bids',{key:'boots_b',prompt:'Hold his arm down',hold:1.5,timeLimit:50,failGoto:'boots_bid',
   say:`boots_b: Let go of my arm! I have a right to bid!
   hattie_yoder: Not today, mister. This sale is for neighbors only.`}),
  jump('hammer'),
  label('boots_bid'),
  talk('stroud',`Man with clean boots: Twenty dollars!
   stroud: Twenty dollars! I have twenty dollars, from the gentleman at the back!
   hattie_yoder: That man isn't from here. Look how clean his boots are. The sheriff brought him in to bid against us.
   Neighbor: Take back your bid, mister, or you'll leave town with that rope round your neck.
   Man with clean boots: All right! I take it back!`,{onDone:{flags:{law_stranger_bid:true}}}),
  label('hammer'),
  talk('stroud',`stroud: The first item is a plow, nearly new. Who will start at twenty dollars?
   clem_yoder: One cent.
   stroud: This plow is worth forty dollars! Does anybody bid ten?
   hattie_yoder: Nobody does, Virgil. You have one bid, and it's one cent.
   stroud: Sold, for one cent. Next, two milk cows.
   hattie_yoder: Two cents.
   lindqvist: Five dollars.
   hattie_yoder: Anders! We're buying them for you! Don't bid against us!`),
  talk('lindqvist',`lindqvist: I can't let you give me my farm for pennies, Hattie. That's charity, and I don't take charity.
   bonnie: Mr. Nygaard, do you have five dollars?
     > st_clair: I'm a businesswoman, Mr. Nygaard, so I have to ask. Do you have five dollars?
     > any
   lindqvist: No.
   stroud: I have a bid of five dollars! Does anybody bid six?`),
  pick('Anders Nygaard\'s pride will cost him the farm. What do you tell him?',[
   ['robbery','"It\'s not charity, Mr. Nygaard. The town is robbing the bank, and you\'re helping."','robbery',{sympathy:3}],
   ['stove','"Then it\'s a loan. You can pay your neighbors back, with interest."','robbery',{sympathy:3,flags:{law_lindqvist_owes:true}}]]),
  label('robbery'),
  talk('lindqvist',`lindqvist: You're right. I'd sooner owe my neighbors than the bank. I withdraw my bid.
   hattie_yoder: Thank you, Anders. Two cents for the cows. Three cents for the tractor, and one cent for the stove.
   clem_yoder: And four cents for the house and the land. That makes eleven cents for everything.
   stroud: This is a conspiracy! I'm stopping this sale! Deputies, clear the street!`,{checkpoint:true}),
  jump('gage_back','law_gage_walked'),jump('fists'),
  label('gage_back'),
  talk('gage2',`gage2: Wait! I'm the bidder from Amarillo! I bid one hundred dollars!
   stroud: Thank God! Have you got it in cash?
   gage2: Yes. It's in my car. But somebody stole my car on the Enid road, and I had to walk nine miles.
   hattie_yoder: Then you have no money here, Mr. Gage, and your bid doesn't count. Sit down, and somebody bring him some water.`,{spawn:[ped('gage2','banker','Prentiss Gage, on foot',front('boise_bank',2,8),'idle',{essential:true})]}),
  label('fists'),
  st('eliminate','Knock down Haskett\'s two special deputies with your fists. Do not kill anybody',{keys:['tough_a','tough_b'],heat:1,music:'chase',failIf:[{kills:1}],
   say:`tough_a: You heard the sheriff! The sale is off! Everybody go home!
   clyde: The sale is finished, and Mr. Nygaard has his farm. You go home.
     > ma_barker: The sale is finished, and Mr. Nygaard has his farm. Now you go home, before I take that bat away from you.
     > any`}),
  st('deliver','Take the bill of sale to the county clerk at the Crystal Hotel before he closes at one o\'clock, so that the sale is legal',{failMessage:'It is one o\'clock, and the clerk has closed.',item:'bill',at:inn('boise_hotel',0,1),timeLimit:180,spawn:[thing('bill',front('boise_bank',-5,8),'Bill of sale: one farm, eleven cents'),ped('clerk','banker','County clerk',inn('boise_hotel',0,-1),'work',{essential:true})]}),
  talk('clerk',`clerk: One hundred and sixty acres, with house, barn, tractor and livestock, for eleven. Eleven hundred dollars?
   bonnie: No, eleven cents.
     > st_clair: No, eleven cents. Please write it out in full, so that nobody can change it later.
     > any
   clerk: I've stamped the papers for thirty-one farm sales in two years. This is the first time the family is keeping the farm. There, it's legal now.`),
  cut('A dust storm',[shot('boise_hotel',[10,4,20],'boise_hotel',5,`clyde: Is that a rain cloud?
     > floyd: That ain't a rain cloud, is it? I've seen that color back home.
     > any
   clem_yoder: No, that's a dust storm. It'll be here in a few minutes.`,{to:[-3,1,0]}),
   shot('boise_hotel',[3,2,14],'boise_hotel',5,`clem_yoder: Sheriff Haskett has driven out to Anders's farm. He means to burn the house down, and now he's heading straight into that storm in an open car.`)],{weather:'duststorm'}),
  pick('A man can choke to death in a dust storm. Will you go after Sheriff Haskett?',[
   ['dig','Go after him with Anders and the tractor','dig',{flags:{law_stroud_dug_out:true},sympathy:6}],
   ['leave','Leave him out there. Stay in the hotel','leave',{flags:{law_stroud_walked:true}}]],{checkpoint:true}),
  label('dig'),
  st('enter','Get on Anders\'s tractor',{vehicle:'tractor',onDone:{flags:{law_tractor_used:true}}}),
  st('goto','Follow the fence posts north and find the sheriff\'s car',{at:road('dust_farm',-50,0),radius:16,inVehicle:true,spawn:[car('stroud_car','ford_model_a','dust_farm',-46,{locked:true}),ped('stroud_lost','deputy','Sheriff Virgil Haskett',road('dust_farm',-50,2),'cower',{essential:true,faction:'police'})],
   say:`lindqvist: Stay close to the fence posts! They go all the way to my farm. If we lose them, we'll be lost too!
   clyde: The sheriff wanted to burn your house, Mr. Nygaard. Why are you helping him?
     > nelson: That sheriff wanted to burn your house down! Why the hell are we saving him?
     > any
   lindqvist: Because he will die out here if I don't.`}),
  st('rescue','Bring the sheriff back to the hotel',{failMessage:'The sheriff came too late.',key:'stroud_lost',at:'boise_hotel',timeLimit:420}),
  talk('stroud_lost',`stroud_lost: I couldn't see my own hands in that dust. I thought I was going to die. Nygaard, I drove out there to burn your house.
   lindqvist: I know. I want you to stop selling farms, Sheriff.
   stroud_lost: I will. You have my word.`),
  ending('dig','Anders Nygaard kept his farm. Virgil Haskett never held another farm sale in Cimarron County.'),
  jump('done'),
  label('leave'),
  st('survive','Sit out the storm in the hotel with half the town',{seconds:50,say:`hattie_yoder: Wet the sheets and hang them over the windows, to keep the dust out!
   lindqvist: The sheriff is still out there.
   clem_yoder: I know, Anders. We can't find him in this. We have to wait until it's over.`}),
  ending('leave','Anders Nygaard kept his farm. Sheriff Haskett left his car in the dust, walked to Kansas and never came back.'),
  label('done')],
 rewards:{money:.11,sympathy:9,fame:4,items:{canned_beans:2,wedding_ring:1},unlock:{flags:{law_penny_done:true}}},
 medals:[medal('noon','Finish in under 15 minutes','time<900'),medal('rope','Kill nobody','noKills'),medal('hat','Take no damage','noDamage')],
 news:{headline:'FARM BRINGS ELEVEN CENTS AT SHERIFF\'S SALE',body:'A quarter section, with house, tractor and cows, was sold in Boise City for eleven cents. Nobody in the crowd would bid higher. A professional bidder expected from Amarillo did not arrive in time.'},
 epilogue:'The neighbors gave Anders Nygaard the bill of sale. The rope stayed on the lamp post outside the bank until summer.'};

// 5. The police have turned the Joplin hideout into a ten-cent museum. One of the visitors is a widow.
const dime={
 ...side('dime','Ten Cents a Look','Joplin, May 1933',432,giver('Ada Pruitt','woman_town','platte_doctor','ada_pruitt'),
  'The police shot it out with the Barrow gang at Ada Pruitt\'s garage apartment in April. Now a deputy is charging visitors ten cents to see it.'),
 setup:{hour:15,weather:'clear'},
 stages:[
  talk('ada_pruitt',`ada_pruitt: That garage apartment you rented from me is still my property. The police took my key after the shooting. They said they needed it for evidence.
   bonnie: Haven't they given it back?
     > any
   ada_pruitt: No. Deputy Crouch has turned it into a museum. He charges ten cents to see where you lived, and he sells copies of a poem he says Bonnie Parker wrote.
     > any
   bonnie: I left a poem in a drawer there. And a roll of film. Clyde, I want them back.
     > any: Bonnie left a poem in a drawer there. And a roll of film. We should get them back.
     > bonnie: I left a poem in a drawer there. And a roll of film. {other}, I want them back.
   clyde: The police could be watching the place. We'll buy a ticket and look around first.
     > any
     > if party 2
   ada_pruitt: Please make him close it. Two policemen died in my driveway, and he's selling tickets.`,
   {spawn:[who('ada_pruitt','Ada Pruitt','woman_town',inn('platte_doctor',2,1))],checkpoint:true}),
  ...recall('dog','gang_dog_ada','ada_pruitt',`ada_pruitt: And please talk quietly. My dog is asleep upstairs, and he's been afraid of noise ever since the shooting.`),
  {type:'switch',to:'bonnie'},
  go(front('joplin_hideout',3,5),6,'Join the line outside the garage apartment, and buy a ticket',{onFoot:true,
   spawn:[ped('stubbs','deputy','Deputy Wendell Crouch',front('joplin_hideout',0,3),'idle',{essential:true,faction:'police',weapon:'revolver'}),ped('edna','woman_town','Woman in a gray coat',front('joplin_hideout',5,5),'idle',{essential:true}),{...ped('tourists','man_town','Visitor',front('joplin_hideout',7,7),'idle'),count:5,spread:4},prop('booth','telephone_booth',front('joplin_hideout',-9,6))],
   say:`stubbs: Step right up, folks! Ten cents to see the hideout of Bonnie and Clyde! See the bed they slept in, and a hundred and twelve real bullet holes!`,onDone:{money:-.1}}),
  st('follow','Follow Deputy Crouch on the tour',{key:'stubbs',path:[front('joplin_hideout',-4,2),inn('joplin_hideout',-3,2),inn('joplin_hideout',3,1),inn('joplin_hideout',2,-3)],min:1,max:14,
   say:`stubbs: In this room Bonnie Parker smoked her cigars, two at a time.
   bonnie: Did you ever meet her?
   stubbs: Yes, ma'am. She was an ugly woman, and mean. Over here you can buy her own garters, for fifty cents.`}),
  st('interact','Read the poem in the glass case',{at:inn('joplin_hideout',2,-3),prompt:'Read "The Story of Suicide Sal, by B. Parker"',hold:0,say:`bonnie: "...And as she lay there full of lead, 'I wish I was a lady,' she said."
   clyde: Is that your poem?
     > ma_barker: Is that your poem, dear?
     > any
     > if party 2
   bonnie: It was. I never wrote those last two lines. Crouch made them up and put my name on them.`}),
  talk('edna',`edna: Excuse me, miss. Could you let me stand in front? He shows the driveway next, and I want to get through it this time.
   bonnie: Have you been here before?
   edna: Four times. I always leave before the driveway. My husband was Wiley Dunmore. He was one of the two policemen who were killed there.
   bonnie: Mrs. Dunmore, I'm sorry.
   edna: I know who you are. The deputy says you're big and ugly, but I saw your picture in the paper. I came here thinking that if I ever met you, I'd scream for the police.`,{checkpoint:true,music:'sorrow'}),
  talk('edna',`bonnie: Are you going to scream?
   edna: No. I want my husband's hat. The police told me they had to keep it as evidence, but it's in that glass case, with a price on it. Get it back for me.
   bonnie: I will. I'll bring it to you tonight. Where will you be?
   edna: On the bench outside the police station. And don't tell me again that you're sorry.`),
  {type:'switch',to:'clyde'},
  st('survive','Closing time. Hide among the wax figures and stand still until the night deputies have gone',{seconds:16,checkpoint:true,music:'tension',weather:'fog',failIf:[{distance:{key:'night_a',m:40}}],spawn:[cop('night_a','Night deputy',front('joplin_hideout',6,5),'shotgun'),cop('night_b','Night deputy',back('joplin_hideout',10,8),'revolver',{behavior:'wander'})],say:`night_a: Look, there are new wax figures. This must be Bonnie and Clyde.
   night_b: They don't look much like them. The real Bonnie is taller.
   night_a: I don't like it in here. Let's lock up and go outside.`}),
  st('photograph','Somebody is drilling in the front room. Photograph him through the kitchen door',{key:'stubbs_night',spawn:[ped('stubbs_night','deputy','Deputy Wendell Crouch',inn('joplin_hideout',-3,3),'work',{faction:'police',essential:true})],
   say:`clyde: That's Deputy Crouch. He's drilling new bullet holes in the wall, so he can say there are more of them.
     > dillinger: That's Deputy Crouch. He's drilling new bullet holes in the wall, so he can say there are more of them. That man is a worse crook than I am.
     > any
   stubbs_night: A hundred and thirteen. A hundred and fourteen.`}),
  st('minigame','Pick the lock on the glass case',{game:'lockpick',opts:{difficulty:2,label:'Exhibit case'}}),
  st('collect','Take Constable Dunmore\'s hat, the poem and the film',{keys:['hat','poem','negatives'],spawn:[thing('hat',inn('joplin_hideout',2,-3),'Constable\'s hat. The tag says ten dollars'),thing('poem',inn('joplin_hideout',3,-3),'Two pages in Bonnie\'s own hand'),thing('negatives',inn('joplin_hideout',1,-4),'Roll of negatives, one with a cigar','camera_film')],
   say:`clyde: This is the film with the picture of you and the cigar. All the papers printed it.
     > any: This is the film with the picture of Bonnie Parker and the cigar. All the papers printed it.
     > clyde: This is the film with the picture of you and the cigar. All the papers printed it.
     > if party 2
   bonnie: It was W.D.'s cigar. I only held it for the photograph, as a joke, and now everybody thinks I smoke them.`}),
  pick('Crouch is alone in the next room, and there is a telephone on the gift counter. How will you close the museum?',[
   ['maddox','Telephone Chief Maddox of the Joplin police, and hold Crouch until he comes','maddox',{flags:{law_stubbs_jailed:true},sympathy:4,opinions:{orrin_maddox:12}}],
   ['run','Take the ticket money and chase Crouch out of town','run',{flags:{law_stubbs_ran:true},money:62,opinions:{ada_pruitt:8}}]],{checkpoint:true}),
  label('maddox'),
  st('hold_up','Hold Crouch at gunpoint',{key:'stubbs_night',say:`stubbs_night: We're closed! Wait. You're really Bonnie Parker!
   bonnie: Yes. Sit down, Deputy. Chief Maddox is on his way, and you're going to show him what you've done here.`}),
  st('wait','Wait for Chief Maddox',{seconds:18,spawn:[who('orrin_maddox','Chief Orrin Maddox','deputy',front('joplin_hideout',2,4),{faction:'police'})],say:`stubbs_night: Please let me go. I'll give you half the ticket money.
   bonnie: No. Two men were killed here. One of them has a widow, and you sold her a ticket.`}),
  ...recall('maddox','gang_maddox_square','orrin_maddox',`orrin_maddox: Buck Barrow brought my stolen car back to me once, and I haven't forgotten it. But that isn't why I came. I came because of what you told me on the telephone.`,`orrin_maddox: I should arrest you. But you told me on the telephone what Crouch is doing here, and I want to see it first.`),
  talk('orrin_maddox',`orrin_maddox: Two of my men died in that driveway, Wendell. I helped carry Wiley Dunmore's coffin, and you're selling his hat.
   stubbs_night: People want to see it, Chief! It's history!
   orrin_maddox: Take off your badge and give it to me. You're fired, and I'm charging you with theft.
   orrin_maddox: You two, I'm not going to arrest you tonight. Help me pull down his signs, and then get out of Joplin.
     > any: You, I'm not going to arrest you tonight. Help me pull down his signs, and then get out of Joplin.`,{onDone:{places:{joplin_hideout:{guarded:false,boarded:true}}}}),
  st('destroy','Pull down the sign and the rope. The neighbors have come to help',{keys:['ds_sign','ds_rope'],music:'sorrow',spawn:[prop('ds_sign','crate',front('joplin_hideout',-4,6)),prop('ds_rope','fence',front('joplin_hideout',4,7)),ped('nb','woman_town','Neighbor from across the road',road('joplin_hideout',10,6),'idle',{count:5,spread:7})],say:`nb_0: We've wanted this museum gone ever since he opened it. Can we help?
   nb_1: Give me that crowbar. I'll take down the sign.`,heat:0}),
  jump('hat'),
  label('run'),
  st('hold_up','Hold Crouch at gunpoint and take the ticket money',{key:'stubbs_night',say:`clyde: Your museum is closed, Deputy. Give me the ticket money, and get out of Joplin.
     > any
   stubbs_night: Take it! Take all of it! I'm going!`}),
  st('chase','Chase Crouch out of the county',{key:'stubbs_car',distance:12,path:['joplin_hideout','joplin_station','commerce_mine','drive_diner'],music:'chase',spawn:[car('stubbs_car','ford_police','joplin_hideout',10,{driver:'stubbs_night'})],
   say:`bonnie: Stay close behind him. I want him too scared to come back.`,onDone:{places:{joplin_hideout:{boarded:true}}}}),
  label('hat'),
  {type:'switch',to:'bonnie'},
  st('deliver','Take Wiley Dunmore\'s hat to his wife, outside the police station',{item:'hat',at:front('joplin_police',-7,5),checkpoint:true,onDone:{flags:{law_edna_hat:true}},spawn:[ped('edna_bench','woman_town','Edna Dunmore',front('joplin_police',-7,3),'sit',{essential:true})]}),
  talk('edna_bench',`edna_bench: You brought it.
   bonnie: Yes, ma'am. The museum is closed, and Crouch is gone.
   edna_bench: Wiley was twenty-nine. He only joined the police to pay the taxes on our farm. You did one decent thing for me, and I still hate you. Now go.`,{music:'sorrow'}),
  ending('quiet','Ada Pruitt got her key back in June. She filled the bullet holes with plaster, and put a pot of geraniums in the driveway for the two policemen.')],
 rewards:{money:20,sympathy:5,fame:4,items:{camera_film:1,cigar:1},unlock:{flags:{law_dime_done:true}}},
 medals:[medal('ghost','Finish without being detected','stealth'),medal('garrity','Kill nobody','noKills'),medal('tour','Finish in under 14 minutes','time<840')],
 news:{headline:'DEATH HOUSE EXHIBIT CLOSES',body:'The garage apartment where two officers were killed in April is no longer open to visitors. Chief Maddox gave no reason. Wendell Crouch, the deputy who ran the exhibit, has left the force.'},
 epilogue:'Bonnie kept her poem in her suitcase from then on. Edna Dunmore kept her husband\'s hat.'};

// 6. The doctor cannot leave the hospital without being followed, so for one night there are nine Bonnie Parkers.
const everybody={
 ...side('everybody','Everybody Is Bonnie Parker','Late June 1933',479,giver('Dr. Irene Voss','doctor','dallas_hospital','irene_voss'),
  'Bonnie\'s burn has gone bad, in a cabin in the Ozarks. Dr. Voss will come from Dallas to treat her, but police cars follow the doctor everywhere. Clyde needs something to draw them away.',{missions:['st_20_burn_salve'],flags:{st_buck_wounded:false},beforeDay:503}),
 setup:{hour:18.5,weather:'clear',character:'clyde'},
 stages:[
  talk('irene_voss',`irene_voss: You say Bonnie Parker was burned in a car crash two weeks ago, and now the burn is infected. How have you treated it?
   clyde: With baking soda. A farmer's wife told us to.
     > blanche: With baking soda. A farmer's wife told us to. I've changed the bandage every two hours.
     > any
   irene_voss: That helped, but it isn't enough now. She could lose the leg, or die. I'll come to your cabin and operate tonight. The trouble is the police.
   clyde: Are they watching you?
     > any
   irene_voss: Yes. They know she's hurt, so they follow every doctor in Dallas. Three cars follow me, because they hope I'll lead them to her.
   clyde: Then they need to see Bonnie Parker somewhere else. I know some women who could dress up like her, in towns a long way from here.
     > any
   irene_voss: Do it. When the police cars leave to look for them, come and get me.`,
   {spawn:[who('irene_voss','Dr. Irene Voss','doctor',back('dallas_hospital',3,4))],checkpoint:true,music:'tension'}),
  st('interact','Telephone your friends from Union Terminal, and ask them to dress up as Bonnie',{at:front('dallas_station',8,4),prompt:'Telephone your friends',hold:0,spawn:[prop('booth','telephone_booth',front('dallas_station',8,4))]}),
  cut('Long distance',[
   shot('joplin_saloon',[7,3,14],'joplin_saloon',5,`Ruby Lamar: You want me to dress up as Bonnie Parker, here in Joplin? Sure, honey. I'll make certain the police see me.`,{to:[-2,0,-2]}),
   shot('boise_store',[7,2.5,13],'boise_store',6,`Hattie Yoder: Clyde, I'm fifty-three years old. Nobody will believe I'm Bonnie. But if it helps her, I'll do it. What does she wear?`,{fov:36}),
   shot('gibsland_cafe',[-6,2.5,12],'gibsland_cafe',5,`Rosa Pomeroy: I'll tell the police that Bonnie Parker ate at my cafe in Gibsland, and that she drove north.`,{fov:36}),
   shot('platte_store',[6,3,15],'platte_store',5,`Slim Dawkins: I can find you a Bonnie Parker too, for the usual price. My wife's cousin will do it.`)]),
  go(back('dallas_jazz',2,4),7,'Pick up Lila Fontaine at the stage door of the Jazz Hall. She will play Bonnie in Dallas',{checkpoint:true,spawn:[who('lila_fontaine','Lila Fontaine','woman_town',back('dallas_jazz',2,4),{outfit:'bonnie_coat'})]}),
  talk('lila_fontaine',`lila_fontaine: I've got the beret, the cigarette and a toy gun from the theater. Do I look like Bonnie Parker?
   clyde: From a distance, yes. But she's white, Miss Fontaine. The police could notice that.
     > any
   lila_fontaine: It's dark, and I'll have a scarf round my face. The police in this city never look closely at me anyway. Let's go.`),
  st('photograph','Photograph Lila as Bonnie in front of the courthouse, so that the police see her',{key:'lila_fontaine',heat:3,music:'chase',spawn:[cop('clock_a','Patrolman',front('dallas_court',9,6)),cop('clock_b','Patrolman',front('dallas_court',-9,7))],
   say:`lila_fontaine: Hey, officers! I'm Bonnie Parker! Come and catch me!
   clyde: They've seen you! Get in the car!
     > any`}),
  st('race','Drive Lila past the policemen of Dallas, so that they all follow you',{checkpoints:[road('dallas_police',10),road('dallas_theatre',0),road('dallas_station',10),road('dallas_boxing',0),road('dallas_guns',10)],laps:1,rivals:[],timeLimit:210,heat:3,music:'chase',checkpoint:true,failGoto:'parade_over',
   say:`lila_fontaine: Go slower! They have to see me, or they won't follow us!
   clyde: They can see you! They're shooting at us!
     > kelly: They're shooting at us! I didn't know they would shoot! Can't they shoot at somebody else?
     > any`}),
  label('parade_over'),
  st('escape','All the police are following you, and nobody is watching the hospital. Lose them',{heatBelow:1,checkpoint:true,failIf:[{dead:'lila_fontaine'}],
   say:`lila_fontaine: The radio says the police are looking for Bonnie Parker in Joplin, too!
   clyde: That's Ruby Lamar, in the same kind of hat. It's working. Now we have to lose these cars and get the doctor.
     > any`}),
  st('escort','Pick up Dr. Voss and drive her to the Ozark cabin',{key:'irene_voss',at:'ozark_cabin',music:'tension',failIf:[{dead:'irene_voss'},{heatAbove:3}],
   say:`irene_voss: It worked. All three police cars left to look for Bonnie Parker.
   clyde: One car is still behind us. It's been there since the river. It doesn't come closer, and it doesn't drop back.
     > nelson: One car is still behind us, a Chevrolet. It's been there since the river. It doesn't come closer, and it doesn't drop back. I don't like that guy.
     > any
   irene_voss: Can you lose it?
   clyde: I've tried twice. Whoever is driving is very good. We can't stop now, because Bonnie needs you.
     > any`}),
  talk('walt_dunning',`walt_dunning: Turn off the engine and keep your hands on the wheel. Good evening, Dr. Voss.
   clyde: How many policemen are with you, Sergeant Dunning?
     > any
   walt_dunning: None. They're all out arresting women dressed as Bonnie Parker. They have nine of them.
   irene_voss: How did you know it was a trick?
   walt_dunning: I'd heard she was badly hurt, and the nine women were running and laughing. So I followed the doctor. Is Bonnie Parker dying?
   irene_voss: She may be. I have to operate now. I need an hour, hot water, and somebody to hold the lamp without shaking.`,
   {spawn:[who('walt_dunning','Sgt. Walt Dunning','deputy',road('ozark_cabin',12,2),{faction:'police'}),car('dunning_car','ford_police','ozark_cabin',20)],checkpoint:true,music:'sorrow'}),
  ...recall('tull','law_tull_dunning','walt_dunning',`walt_dunning: You helped me catch the man who killed Emmett Bligh, and I haven't forgotten it. That's why I came alone.`),
  pick('Dunning has his hand on his gun, but he has not drawn it. What will you do?',[
   ['lamp','Trust him. Ask him to hold the lamp for the doctor','lamp',{flags:{law_dunning_lamp:true},sympathy:5,opinions:{walt_dunning:15}}],
   ['tie','Take his gun and tie him to the porch','tie',{flags:{law_dunning_tied:true},opinions:{walt_dunning:-10}}]]),
  label('tie'),
  st('hold_up','Disarm Sergeant Dunning',{key:'walt_dunning',say:`walt_dunning: Go ahead and tie me up. I won't fight you while she's in there. But this is a mistake.`}),
  jump('table'),
  label('lamp'),
  st('interact','Give him the lamp',{key:'walt_dunning',prompt:'Hand the lamp to Sergeant Dunning',hold:0,say:`walt_dunning: I'll hold the lamp until the doctor has finished. After that I'm a policeman again, and you're wanted men.
     > any: I'll hold the lamp until the doctor has finished. After that I'm a policeman again, and you're still wanted.`}),
  label('table'),
  st('interact','Bring hot water from the stove',{at:inn('ozark_cabin',2,-2),prompt:'Carry the kettle',hold:0,checkpoint:true,spawn:[ped('nurse','blanche','Blanche Barrow',inn('ozark_cabin',-1,1),'work',{essential:true}),ped('bonnie','bonnie','Bonnie Parker',inn('ozark_cabin',0,1),'scripted',{essential:true}),prop('lantern','lantern',inn('ozark_cabin',1,1))],
   say:`irene_voss: I can't give her much for the pain, because she's breathing badly. Talk to her, Mr. Barrow. She has to stay awake.
     > any: I can't give her much for the pain, because she's breathing badly. Talk to her, {name}. She has to stay awake.`}),
  st('interact','A police patrol has stopped at the foot of the road. Cover the lantern before they see the light',{at:inn('ozark_cabin',1,1),prompt:'Put your coat over the light',hold:2,timeLimit:35,failGoto:'patrol_up',music:null,
   spawn:[car('patrol','ford_police','ozark_cabin',60,{locked:true}),cop('patrol_a','County patrolman',road('ozark_cabin',56,2)),cop('patrol_b','County patrolman',road('ozark_cabin',58,-2),'shotgun')]}),
  st('wait','Keep still until the patrol has gone. If Dunning calls out, they will find you',{seconds:14,
   say:`patrol_a: Hello! Is anybody up there?
   irene_voss: (Whispering.) Don't move the table. I'm still cutting.
   patrol_b: It's only a hunting cabin. There's no light.
   patrol_a: Let's go, then. They've caught her in Joplin anyway.
   clyde: (Whispering.) They're leaving. Sergeant Dunning didn't call out to them.
     > any`}),
  jump('patrol_gone'),
  label('patrol_up'),
  talk('walt_dunning',`patrol_a: There's a light! Who's up there?
   walt_dunning: This is Sergeant Dunning, of the Dallas police. I've searched this cabin. There's only a sick woman here with her doctor. Go home.
   patrol_a: Yes, Sergeant. Do you need any help?
   walt_dunning: No. Go home.
   clyde: You lied to them for us. Why?
     > any
   walt_dunning: Because she would die if they took her now. Don't ask me to do it again.`,{checkpoint:true,spawn:[who('walt_dunning','Sgt. Walt Dunning','deputy',front('ozark_cabin',2,2),{faction:'police'}),cop('patrol_a','County patrolman',front('ozark_cabin',3,16))],onDone:{flags:{law_dunning_lied:true}}}),
  label('patrol_gone'),
  st('minigame','Keep Bonnie awake. Make her finish the poem',{remove:['patrol_a','patrol_b','patrol'],music:'sorrow',game:'poem',opts:{title:'Nine of Me',difficulty:2,lines:['They have seen me tonight in Missouri','They have seen me in dust and in rain','There were nine of me, dancing, in no kind of hurry','And not one of the nine was in pain']},
   say:`bonnie: Clyde, is it true that Hattie dressed up as me?
     > bonnie: {other}, is it true that Hattie dressed up as me?
   clyde: Yes. She kicked a deputy sheriff, and they arrested her.
     > any
   bonnie: Good for Hattie. Keep talking to me. It hurts less.`}),
  st('wait','Sit with her until the fever turns',{seconds:15,music:'romance',weather:'fog'}),
  jump('lit','law_dunning_lamp'),
  talk('walt_dunning',`irene_voss: She'll keep the leg. But she'll always walk with a limp.
   walt_dunning: Then you can untie me, and I'll go.
   clyde: You could have called out to that patrol, Sergeant. Why didn't you?
     > any: Why didn't you give us away to that patrol, Sergeant?
     > clyde: You could have called out to that patrol, Sergeant. Why didn't you?
   walt_dunning: The doctor hadn't finished. I wasn't going to let a woman die on a table.`),
  ending('tie','Dr. Voss saved Bonnie\'s leg. Sergeant Dunning told nobody where the cabin was. The nine false Bonnies were released, and Hattie Yoder was fined two dollars for kicking a deputy.'),
  jump('done'),
  label('lit'),
  talk('walt_dunning',`irene_voss: She'll keep the leg. But she'll always walk with a limp. You can put the lamp down now, Sergeant.
   clyde: Thank you, Sergeant. You could have arrested us all.
     > any: Thank you, Sergeant. You could have arrested us.
     > clyde: Thank you, Sergeant. You could have arrested us all.
   walt_dunning: I'm on duty again at noon, and then I'll have to look for you. Be in another state by then, Mr. Barrow.
     > any: I'm on duty again at noon, and then I'll have to look for you. Be in another state by then, {name}.`),
  ending('lamp','Dr. Voss saved Bonnie\'s leg. The nine false Bonnies have all been released. Sergeant Dunning wrote in his report that he had searched the hills and found nothing.'),
  label('done')],
 rewards:{money:40,sympathy:7,fame:6,items:{salve:3,bandage:2},unlock:{flags:{law_everybody_done:true}}},
 medals:[medal('house','Finish in under 19 minutes','time<1140'),medal('bang','Kill nobody','noKills'),medal('smooth','Keep the car above 70%','vehicleHealth>70')],
 news:{headline:'BONNIE PARKER ARRESTED NINE TIMES',body:'Bonnie Parker was seized last night in Dallas, Joplin, Gibsland, Boise City and other towns, in several cases at the same moment. All nine women were wearing berets. None of them was Bonnie Parker.'},
 epilogue:'Bonnie can walk only a few steps now. When she cannot walk, Clyde carries her.'};

// 7. A picture company is filming their capture. Bonnie auditions for Bonnie, and does not get the part.
const picture={
 ...side('picture','The Capture of Bonnie and Clyde','Old Calico, September 1933',556,giver('Tully Banks','worker','west_dallas_scrap','tully_banks'),
  'A film company is making a picture about how the police caught Bonnie and Clyde. They have not been caught, but Captain Teller of the Dallas police is playing himself in it.',{beforeDay:640}),
 setup:{hour:14,weather:'clear'},
 stages:[
  talk('tully_banks',`tully_banks: A film company rented this Ford from me to use as your car in a picture. It has to be in Old Calico by three o'clock today. Will you drive it there for me?
     > any: A film company rented this Ford from me to use as Clyde Barrow's car in a picture. It has to be in Old Calico by three o'clock today. Will you drive it there for me?
     > clyde: A film company rented this Ford from me to use as your car in a picture. It has to be in Old Calico by three o'clock today. Will you drive it there for me?
   clyde: Why don't you take it yourself?
     > ma_barker: Why don't you take it yourself, dear?
     > any
   tully_banks: Because Captain Teller of the Dallas police is out there with some of his men. He's acting in the picture, and I still owe him for a stolen radio.
   bonnie: What's the picture about?
     > kelly: A picture? Is it about anybody I know?
     > any
   tully_banks: It's called "The Capture of Bonnie and Clyde".
   bonnie: I want to see that. Nobody there will expect the real ones, so let's take them the car.
     > any: I want to see that. Let's take them the car.
     > bonnie: I want to see that. Nobody there will expect the real ones, so let's take them the car.`,
   {spawn:[who('tully_banks','Tully Banks','worker',open('west_dallas_scrap',4,14)),car('picture_car','ford_v8_b400','west_dallas_scrap',8,{color:0x6b6250})],checkpoint:true,music:'explore'}),
  st('deliver','Deliver the picture car to Old Calico',{vehicle:'picture_car',at:open('ghost_town',10,26),checkpoint:true,failIf:[{vehicleDestroyed:'picture_car'}],
   spawn:[ped('vane','man_town','Lazlo Farago, director',open('ghost_town',6,20),'work',{essential:true}),ped('dolores','woman_town','Miss Dolores Day',open('ghost_town',2,16),'idle',{essential:true}),ped('camera','worker','Cameraman',open('ghost_town',9,18),'work',{essential:true}),
    who('roy_teller','Captain Roy Teller','deputy',open('ghost_town',-8,14),{faction:'police'}),{...cop('extras','Policeman, on overtime',open('ghost_town',-14,12)),count:4,spread:6}],
   say:`clyde: These bullet holes are wrong. Tully shot them from inside the car.
     > nelson: These bullet holes are wrong. Tully shot them from inside the car. I know what a shot-up car looks like.
     > any
     > as: double
   bonnie: I hope the film people don't look too closely at them, or at us.
     > any
     > if party 2`}),
  ...recall('lion','dust_lion_calico','vane',`vane: Keep away from the lion! She was living in this town when we came. She doesn't bite, but she frightens the actors.`),
  talk('vane',`vane: Finally, the car! I'm Farago, the director. You, the driver, walk over there and back. Good! You walk just like Clyde Barrow, so you'll do his driving scenes.
   clyde: I'm only here to deliver the car.
     > any
     > as: double
   vane: I'll pay you. And you, miss, read this line for me. You're Bonnie Parker, you've just shot a man, and you laugh.
     > any: I'll pay you. And you, read this line for me. You're Bonnie Parker, you've just shot a man, and you laugh.
   bonnie: Ha. Would she really laugh at that?
     > nelson: Ha. That's what it says here. What else do you want?
     > kelly: Ha ha ha! Was that too loud? I've always wanted to be in a picture.
     > ma_barker: Ha. I don't think a girl would laugh at that, dear.
     > any
     > as: reader
   vane: No, no! You're much too kind to play Bonnie Parker! Miss Day, show her how to do it.
     > any: No, no! You're much too kind to play Bonnie Parker! Miss Day, show us how to do it.
   dolores: Ha ha ha ha!`,{checkpoint:true}),
  ...recall('hotsprings','law_prints_done','roy_teller',`roy_teller: I know Barrow better than anybody, Farago. In Hot Springs they mistook me for him and kept me in jail for three days.
   clyde: What does Barrow look like, Captain?
     > kelly: I'm a famous man too, Captain. What does Barrow look like?
     > any
   roy_teller: He's a short man. You'd never pick him out in a crowd.`),
  ...recall('press','ms_teller_press','vane',`vane: The captain is paying for half of this picture, and he borrowed the money from a banker to do it. The Dispatch wrote in May that he takes bribes, and he wants people to think well of him again.`),
  st('race','Drive the car for the chase scene, as Clyde Barrow\'s double',{checkpoints:[open('ghost_town',60,30),open('ghost_town',110,-30),open('ghost_town',30,-80),open('ghost_town',-60,-50),open('ghost_town',-70,30),open('ghost_town',10,26)],laps:1,rivals:[],timeLimit:110,failMessage:'The light has gone. The director wants to film it again.',music:'chase',
   say:`vane: Drive faster! The police are right behind you!`}),
  cut('Filming the capture',[
   shot('@roy_teller',[2,1.6,4],'@roy_teller',6,`roy_teller: "Clyde Barrow, you're under arrest!" Farago, do I look at him or at the camera?
   vane: At him, Captain!`,{near:'ghost_town',fov:34}),
   shot('ghost_town',[12,2,24],'ghost_town',6,`roy_teller: You there, the double. Put your hands up higher. Barrow would be scared of me.
   clyde: Yes, sir, Captain. Is this high enough?
     > any
     > as: double
   roy_teller: That's good. Now look at the ground.`,{to:[-4,0,-4]})]),
  st('collect','Lunch. Collect the three plates and find out who the third one is for',{keys:['pl_a','pl_b','pl_c'],checkpoint:true,music:'town',spawn:[thing('pl_a',open('ghost_town',4,18),'Plate for Mr. Farago','blue_plate'),thing('pl_b',open('ghost_town',2,14),'Plate for Miss Day, no onion','blue_plate'),thing('pl_c',open('ghost_town',-22,-14,{layer:'back'}),'Plate marked "Behind the stable. Do not tell the captain"','blue_plate')],say:`dolores: Hurry up with those plates, please! I have to be back on the set at two.`}),
  talk('vane',`vane: So you've found my second camera. I hid it behind the stable, so that the captain wouldn't see it.
   bonnie: It's pointing at the table where we ate. Have you been filming us?
     > any
   vane: Yes. I used to make newsreels, Miss Parker, and I knew you both as soon as you got out of the car. I have three minutes of you eating lunch.
     > any: Yes. I used to make newsreels, and I knew who you were as soon as you got out of the car. I have three minutes of you eating lunch.
   clyde: If the police see that film, they'll know exactly what we look like now. We have to destroy it.
     > dillinger: The police have my picture already. If they see that film, they'll know how we walk, too. We have to destroy it.
     > any
   vane: I'm sorry. It isn't here. All the film goes to Dallas in the captain's car, and they develop it at the Palace Theater.
   bonnie: When will anybody look at it?
     > nelson: Who's going to look at it, and when? Tell me!
     > any
   vane: Tonight at eight. The captain has invited people to a first showing at the Palace.`),
  go(road('dallas_theatre',-24,4),8,'Drive to the Palace Theater in Dallas, where the film will be shown at eight',{checkpoint:true}),
  st('wait','Wait at the peanut stand across the road until the showing starts at eight o\'clock',{seconds:12,hour:19.9,music:'town',say:`Peanut man: All those people going in are policemen and their wives. Captain Teller invited them.
   bonnie: Then they'll all be in their seats when the picture starts. We can get to the projection room from the fire escape.
     > any`}),
  st('interact','The picture has started. Go up the fire escape to the projection room of the Palace',{at:back('dallas_theatre',4,3,{layer:'roof'}),prompt:'Open the fire door',hold:0,checkpoint:true,
   spawn:[ped('dooley','worker','Dooley, projectionist',inn('dallas_theatre',0,5,{layer:'roof'}),'work',{essential:true}),cop('usher_a','Policeman in the foyer',front('dallas_theatre',-4,4)),cop('usher_b','Policeman in the foyer',front('dallas_theatre',5,4))],
   say:`clyde: The projection room is through this door. The film of us must be in there.
     > kelly: The captain bought the whole front row for his friends. I should do that. The projection room is through this door, and the film of us must be in there.
     > any`}),
  st('hold_up','Make the projectionist give you the film',{key:'dooley',say:`dooley: Don't shoot! You're the people in the lunch film! It's in this can. Nobody has seen it but me.
   bonnie: Good. Give it to us, and don't tell anybody you ever saw it.
     > kelly: So I'm in a picture? Did I look all right? Give it to us, and don't tell anybody you ever saw it.
     > any
   dooley: I won't. You should see the captain's film too. He forgets his words, and Farago kept every mistake. Shall I show those to the audience?`}),
  st('minigame','Put Captain Teller\'s mistakes into the film',{game:'photo',opts:{difficulty:2,label:'Splice the captain\'s rehearsals into the feature'},music:'speakeasy',
   say:`roy_teller: "Clyde Barrow, you're under..." What's my line? Is my hat straight? What's my line?
   dooley: Listen, the whole theater is laughing at him. Even the policemen.`}),
  pick('You have the film of the two of you at lunch. In it you are laughing. What will you do with it?',[
   ['burn','Burn all of it, so that the police can never use it','burn',{flags:{law_reel_burned:true},sympathy:1}],
   ['keep','Keep the twelve seconds where you laugh, and burn the rest','keep',{flags:{law_reel_kept:true},sympathy:2}]],{checkpoint:true}),
  label('burn'),
  st('interact','Burn the reel on the roof',{at:inn('dallas_theatre',5,-5,{layer:'roof'}),prompt:'Light it',hold:0,say:`bonnie: Did I look all right in it?
     > kelly: Tell me the truth. Did I look all right in it?
     > any
   clyde: You looked happy. I wish we could keep it.
     > any
     > if party 2`}),
  jump('out'),
  label('keep'),
  st('interact','Cut out twelve seconds of the film, and burn the rest on the roof',{at:inn('dallas_theatre',5,-5,{layer:'roof'}),prompt:'Cut, then light it',hold:0,say:`clyde: The projectionist will hide the twelve seconds for us. We can't carry them with us, because the police would find them.
     > any
   bonnie: That's all right. I only want to know that they exist.
     > any
     > if party 2`}),
  label('out'),
  st('interact','Captain Teller is coming to the projection room. Turn the projector on him, so that the crowd stops him',{at:inn('dallas_theatre',1,5,{layer:'roof'}),prompt:'Turn the projector on the captain',hold:2.5,timeLimit:30,music:'chase',onFail:{heat:2.5,flags:{law_booth_rushed:true}},say:`Woman in the circle: Look, there's Captain Teller! He's the man in the picture!
   roy_teller: Get out of my way, madam! Somebody is in the projection room!
   Woman in the circle: Captain, will you sign my program?`}),
  go(back('dallas_theatre',4,6),6,'Get away down the fire escape',{onFoot:true}),
  jump('kept','law_reel_kept'),
  ending('burn','The picture was shown for one night only. The audience took it for a comedy. The film of Bonnie and Clyde at lunch was burned.'),
  jump('done'),
  label('kept'),
  ending('keep','Dooley, the projectionist, kept the twelve seconds of film in a tobacco tin. Sometimes he watches them alone, after the last show. Bonnie turns round and laughs.'),
  label('done')],
 rewards:{money:110,sympathy:3,fame:8,items:{camera_film:2},unlock:{flags:{law_picture_done:true}}},
 medals:[medal('cut','Finish in under 15 minutes','time<900'),medal('stunt','Keep the car above 70%','vehicleHealth>70'),medal('extras','Kill nobody','noKills')],
 news:{headline:'"CAPTURE" A RIOT OF LAUGHTER AT THE PALACE',body:'A serious motion picture about the end of the Barrow gang had its first and last showing last night. Captain Roy Teller, who plays himself, forgets his lines several times, and the audience laughed until the end.'},
 epilogue:'Miss Dolores Day played nine more gun molls. The picture of the Barrow gang was never shown again.'};

// 8. Three friends, three different stories, and one of them reaches the police.
const stories={
 ...side('stories','Three Stories','West Dallas, late November 1933',634,giver('Emma Parker','woman_town','parker_house','emma_parker'),
  'Somebody told the sheriff where Bonnie would meet her mother, and he ambushed them. Only three friends of the family knew the place.',{missions:['st_24b_no_dogs']}),
 setup:{hour:17,weather:'cloudy'},
 stages:[
  talk('emma_parker',`emma_parker: The sheriff was waiting for us the other night, when we met on the Sowers road. There are bullet holes in the door of our car, right beside my seat. Somebody told him where we'd be.
   bonnie: Who knew about it, Mama?
     > any: Who knew about it, Mrs. Parker?
     > bonnie: Who knew about it, Mama?
   emma_parker: Only three people. Moses Tate drove the car, Knuckles Doyle lent it, and Nell Ortega looked after my house. They're all old friends. One of them must have told him.
   clyde: Then we'll tell each of them a different meeting place for tonight. We'll watch where the police go, and then we'll know who told them.
     > st_clair: I once had a thief in my own bank, and I caught him like this. We'll tell each of them a different meeting place for tonight. We'll watch where the police go, and then we'll know who told them.
     > any
   emma_parker: I don't want it to be any of them. But I have to know. Do it.`,
   {spawn:[who('emma_parker','Emma Parker','woman_town',front('parker_house',1,3))],checkpoint:true,music:'tension'}),
  go(front('dallas_barber',1,3),6,'Tell Moses Tate that you will meet at White Rock Lake at nine',{spawn:[who('moses_tate','Moses Tate','man_town',inn('dallas_barber',0,1)),ped('peck','banker','Man with a little book',inn('dallas_barber',-3,2),'sit',{essential:true})]}),
  talk('moses_tate',`Man with a little book: Go ahead and talk. I'm only waiting for Mr. Tate to pay me his dime.
   bonnie: Moses, we're meeting Mama tonight at nine, at White Rock Lake. Will you tell her?
     > any: Moses, Bonnie is meeting her mother tonight at nine, at White Rock Lake. Will you tell Mrs. Parker?
     > bonnie: Moses, we're meeting Mama tonight at nine, at White Rock Lake. Will you tell her?
   moses_tate: White Rock Lake, at nine. I will tell her. Now please excuse me. I have to close the shop.
   clyde: It's only five o'clock. You're always open until six.
     > nelson: It's only five o'clock. What's so special about tonight?
     > any
   moses_tate: Not on Thursdays. I have something to do on Thursdays, and I would rather not talk about it.`),
  go(front('dallas_boxing',1,3),6,'Tell Knuckles Doyle that you will meet at Love Field at nine',{spawn:[who('knuckles_doyle','Knuckles Doyle','man_town',inn('dallas_boxing',1,0)),ped('peck','banker','Man with a little book',inn('dallas_boxing',4,2),'sit',{essential:true})]}),
  talk('knuckles_doyle',`Man with a little book: Thank you for the dime, Mr. Doyle. Don't get up. You two go on talking.
     > any: Thank you for the dime, Mr. Doyle. Don't get up. Go on talking.
   clyde: Knuckles, we're meeting our mothers tonight at nine, at Love Field. Can they have your car again?
     > any: Knuckles, Clyde and Bonnie are meeting their mothers tonight at nine, at Love Field. Can they have your car again?
     > clyde: Knuckles, we're meeting our mothers tonight at nine, at Love Field. Can they have your car again?
   knuckles_doyle: Love Field at nine. Sure, they can have it.
   bonnie: That's a new suit. And you've got a new roof on the gym. Where did the money come from?
     > kelly: That's a good suit, Mr. Doyle, and I know about suits. And you've got a new roof on the gym. Where did the money come from?
     > any
   knuckles_doyle: That's my own business. I don't ask you where you get yours.`),
  go(front('west_dallas_store',1,3),6,'Tell Nell Ortega that you will meet at the cement works at nine',{spawn:[who('nell_ortega','Nell Ortega','woman_town',inn('west_dallas_store',1,1)),ped('peck','banker','Man with a little book',front('west_dallas_store',3,3),'idle',{essential:true})]}),
  talk('nell_ortega',`Man with a little book: Good evening. I've come for Mrs. Ortega's dime. I can wait.
   bonnie: Nell, we're meeting Mama tonight at nine, at the cement works. Can you mind her house again?
     > any: Nell, Bonnie is meeting her mother tonight at nine, at the cement works. Can you mind Mrs. Parker's house again?
     > bonnie: Nell, we're meeting Mama tonight at nine, at the cement works. Can you mind her house again?
   nell_ortega: At the cement works. Yes, I will do it. Now please go.
   clyde: Why are you cooking such a big pot of beans? You live alone.
     > floyd: That's a lot of beans, ma'am. There were nine of us at home, and we never had a pot that big. Who are they for?
     > any
   nell_ortega: I am a grocer. I sell them. Please go, I am busy.`),
  go(road('dallas_police',40,6),10,'Park across from Police Headquarters and see which place the police go to',{inVehicle:true,checkpoint:true,
   spawn:[car('raid_a','ford_police','dallas_police',6,{driver:'raider_a'}),cop('raider_a','Raiding party',road('dallas_police',6,3),'shotgun',{behavior:'drive'}),car('raid_b','hudson_police','dallas_police',-8,{driver:'raider_b'}),cop('raider_b','Raiding party',road('dallas_police',-8,3),'rifle',{behavior:'drive'})],
   say:`clyde: If they turn left, they're going to White Rock Lake, and it was Moses. If they turn right, it's Love Field, and it was Knuckles. Straight on is the cement works, and it was Nell.
     > nelson: If they turn left, they're going to White Rock Lake, and it was Moses. If they turn right, it's Love Field, and it was Knuckles. Straight on is the cement works, and it was Nell. Come on, move!
     > any
   bonnie: I've known all three of them for years. I hope the police don't move at all.
     > blanche: They're all old friends of the family. I've been praying that the police don't move at all.
     > any: They're all old friends of the family. I hope the police don't move at all.
     > bonnie: I've known all three of them for years. I hope the police don't move at all.
     > if party 2`}),
  st('follow','Follow the police car',{key:'raid_a',path:['dallas_police','dallas_court','dallas_paper','dallas_station'],min:15,max:120,
   say:`bonnie: The first car is going straight on, to the cement works. So it was Nell.
     > any
   clyde: No, wait. The second car has turned right, to Love Field. And a third one is going left, to White Rock Lake.
     > any
     > if party 2
   bonnie: Then the police heard all three stories. It can't be just one of our friends.
     > st_clair: Then the police heard all three stories. So look for one person who goes to all three places.
     > any`}),
  pick('The police know all three meeting places. Who told them?',[
   ['moses','Ask Moses Tate why he closes early on Thursdays','moses',{flags:{law_accused_moses:true},opinions:{moses_tate:-10}}],
   ['knuckles','Ask Knuckles Doyle where he got money for a suit and a roof','knuckles',{flags:{law_accused_knuckles:true},opinions:{knuckles_doyle:-10}}],
   ['nell','Ask Nell Ortega who all the beans are for','nell',{flags:{law_accused_nell:true},opinions:{nell_ortega:-10}}],
   ['fourth','None of them. The man with the little book was there all three times','fourth',{flags:{law_peck_spotted:true},sympathy:4,opinions:{moses_tate:8,knuckles_doyle:8,nell_ortega:8}}]],{checkpoint:true}),
  label('moses'),
  go(back('dallas_barber',1,3,{layer:'back'}),5,'Look through the back window of the barbershop',{onFoot:true,spawn:[{...ped('pupils','worker','Man with a slate',inn('dallas_barber',-1,-3,{layer:'back'}),'sit'),count:6,spread:3}]}),
  talk('moses_tate',`moses_tate: Come in and close the door. Gentlemen, these are friends of mine. Go on with your writing.
   bonnie: You're teaching them to read and write.
     > any
   moses_tate: Yes, every Thursday. They are grown men, and they are ashamed that they cannot do it, so I do not talk about it. Why did you come?
   clyde: Somebody told the police where we were meeting. We thought it could be you. I'm sorry, Moses.
     > blanche: Somebody told the police about the meeting. I thought it could be you, Mr. Tate, and I'm ashamed of it. I'm sorry.
     > any: Somebody told the police about the meeting. We thought it could be you. I'm sorry, Moses.
     > clyde: Somebody told the police where we were meeting. We thought it could be you. I'm sorry, Moses.
   moses_tate: It was not me. But somebody else heard you say it. Mr. Peck, the burial insurance man, was sitting right there, waiting for his dime.`),
  jump('clue'),
  label('knuckles'),
  go(inn('dallas_boxing',0,-2),6,'Ask Knuckles Doyle about the suit',{onFoot:true}),
  talk('knuckles_doyle',`knuckles_doyle: You think I sold you out for a suit? I bought it for a funeral. Benny, one of my boxers, died on Sunday.
     > any: You think I sold them out for a suit? I bought it for a funeral. Benny, one of my boxers, died on Sunday.
   bonnie: I'm sorry, Mr. Doyle. And the roof?
     > ma_barker: Oh, you poor man. I'm sorry. And the roof?
     > any
   knuckles_doyle: Benny had burial insurance, and it paid. I fixed the roof so that his mother can live upstairs.
   clyde: Then who else knew about Love Field?
     > nelson: Then who else knew about Love Field? Give me a name.
     > any
   knuckles_doyle: The insurance man, Mr. Peck. He comes for his dimes every Thursday. He was sitting right there when you told me.`),
  jump('clue'),
  label('nell'),
  go(back('west_dallas_store',0,3,{layer:'cellar'}),5,'Go down Nell Ortega\'s cellar steps',{onFoot:true,spawn:[{...ped('cousins','worker','Man eating beans',inn('west_dallas_store',-1,-3,{layer:'cellar'}),'sit'),count:4,spread:3}]}),
  talk('nell_ortega',`nell_ortega: Now you know who the beans are for. The county put these four men on a train to Mexico, and they walked back. This one was born here, on Eagle Ford Road! If the police find them, they will send them away again.
   bonnie: Why didn't you tell us you were hiding them?
     > any
   nell_ortega: Because I was afraid. And you thought I was the one who talked to the police?
   clyde: Yes. I'm sorry, Nell. But if it wasn't you, who else heard about the cement works?
     > floyd: Yes, ma'am, and I'm sorry. But if it wasn't you, who else heard about the cement works?
     > any
   nell_ortega: Mr. Peck, the burial insurance man! He comes every Thursday for his dime. He was standing beside you when you told me.`),
  jump('clue'),
  label('fourth'),
  talk(null,`bonnie: The man with the little book was at the barber's, at the gym and at Nell's store. Every time, he heard where we were going to meet.
     > any
   clyde: Who is he?
     > nelson: That guy? I walked right past him! Who is he?
     > any
     > if party 2
   bonnie: Mr. Peck, from the burial insurance. He walks round West Dallas every Thursday and collects a dime from each family.
     > st_clair: Mr. Peck, from the burial insurance. He walks round West Dallas every Thursday and collects a dime from each family. I had collectors like that in Harlem, and nobody notices them.
     > any`,{music:'tension'}),
  label('clue'),
  talk(null,`clyde: So Peck told the police all three stories. And he goes to your mother's house every week, so he could have heard about Sowers there.
     > buck: So Peck told the police all three stories. He's come to our house for dimes for years. He goes to Mrs. Parker's house too, so he could have heard about Sowers there.
     > any: So Peck told the police all three stories. And he goes to Mrs. Parker's house every week, so he could have heard about Sowers there.
     > clyde: So Peck told the police all three stories. And he goes to your mother's house every week, so he could have heard about Sowers there.
     > if party 2
   bonnie: He's still on his round. Let's follow him and see if he calls the police again.
     > any`),
  st('follow','Follow Mr. Peck on his round without being noticed',{key:'peck',path:[open('west_dallas_store',-34,28),front('barrow_station',10,8)],min:8,max:60,checkpoint:true,music:'tension',
   spawn:[ped('peck','banker','Mr. Orson Peck, burial insurance',front('west_dallas_store',4,6),'follow',{essential:true})],
   say:`clyde: He's going to that police call box. He's going to tell them we're here.
     > any`}),
  st('hold_up','Stop Mr. Peck at gunpoint',{key:'peck'}),
  talk('peck',`peck: Miss Parker! Please don't shoot me! I have a weak heart!
     > any: Please don't shoot me! I have a weak heart!
     > bonnie: Miss Parker! Please don't shoot me! I have a weak heart!
   bonnie: You told the sheriff where my mother and I were meeting. He shot at us, and he almost killed her.
     > any: You told the sheriff where Bonnie was meeting her mother. He shot at them, and he almost killed Mrs. Parker.
     > bonnie: You told the sheriff where my mother and I were meeting. He shot at us, and he almost killed her.
   peck: He promised me he would only arrest you! I told him that nobody must be hurt!
     > any: He promised me he would only arrest them! I told him that nobody must be hurt!
     > clyde: He promised me he would only arrest you! I told him that nobody must be hurt!
     > bonnie: He promised me he would only arrest you! I told him that nobody must be hurt!
   clyde: Why do you care if we get hurt?
     > nelson: You're a snitch. Why do you care if they get hurt?
     > any: Why do you care if they get hurt?
     > clyde: Why do you care if we get hurt?
   peck: Your mothers insured your lives with me, for five hundred dollars each. But I never sent their dimes to the company. I kept them. If you two die, I have to pay a thousand dollars, and I haven't got it.
     > any: Their mothers insured Clyde and Bonnie with me, for five hundred dollars each. But I never sent the dimes to the company. I kept them. If those two die, I have to pay a thousand dollars, and I haven't got it.
   bonnie: How many families have you cheated like this?
     > st_clair: I ran a numbers bank for ten years, Mr. Peck, and I always paid. How many families have you cheated like this?
     > any
   peck: Four hundred and nine. For thirteen years.`,{checkpoint:true}),
  st('follow','Peck had already called the police, and they are here. He knows a way out through the back yards. Keep up with him',{key:'peck',path:[back('barrow_station',4,6),open('barrow_station',34,-26),open('barrow_station',62,-44)],min:1,max:22,heat:2,music:'chase',failIf:[{dead:'peck'}],
   spawn:[cop('first_a','Raiding party',road('barrow_station',60,2),'shotgun',{behavior:'hostile'}),cop('first_b','Raiding party',road('barrow_station',64,-2),'revolver',{behavior:'hostile'}),car('first_car','ford_police','barrow_station',68),who('cumie_barrow','Cumie Barrow','woman_town',back('barrow_station',2,3))],
   say:`cumie_barrow: Mr. Peck, I've already paid you! Who's that shooting?
   peck: The police, Mrs. Barrow! We have to get out through your kitchen!
   peck: Get behind the wall, Mr. Barrow! They'll hit you!
     > any: Get behind the wall! They'll hit you!
     > clyde: Get behind the wall, Mr. Barrow! They'll hit you!
   peck: Now go left at the wash house! The police don't know that way!`}),
  pick('Peck has cheated four hundred families, but the sheriff trusts him. What will you do with him?',[
   ['works','Let him go on, but he has to tell the sheriff whatever you say','works',{flags:{law_peck_works:true},sympathy:-2}],
   ['refund','Make him give every family its money back tonight','refund',{flags:{law_peck_gone:true},sympathy:9,opinions:{emma_parker:15,nell_ortega:15,moses_tate:10}}]],{checkpoint:true}),
  label('refund'),
  st('collect','Dig up Mr. Peck\'s money behind the chapel',{keys:['dimes'],spawn:[thing('dimes',back('west_dallas_church',4,5),'Nineteen coffee cans of dimes','silver_coins')],say:`peck: It's all in these coffee cans. I never spent any of it.`}),
  st('race','Leave the money at the families\' doors, and keep away from the sheriff\'s car',{checkpoints:[road('west_dallas_church',0,3),road('west_dallas_scrap',0,3),road('barrow_station',0,3),road('west_dallas_store',0,3),road('parker_house',0,3)],laps:1,rivals:[],checkpoint:true,music:'tension',
   spawn:[car('prowl','ford_police','barrow_station',-60,{driver:'prowler'}),cop('prowler','Sheriff\'s man',road('barrow_station',-60,3),'revolver',{behavior:'drive'})],
   say:`peck: The first one is Mrs. Dorsey. I owe her thirteen dollars and ten cents.
   bonnie: Leave it on her doorstep, Mr. Peck, with a note that says it's from the insurance.
     > any
   peck: Should I tell her that I stole it?
   clyde: Yes. Write that in the note.
     > any`}),
  st('deliver','Bring Emma Parker the last can',{item:'dimes',at:'parker_house'}),
  talk('emma_parker',`bonnie: It was Mr. Peck, Mama. He told the sheriff, and he kept everybody's insurance money. This is yours, sixty-seven dollars and sixty cents.
     > any: It was Mr. Peck, Mrs. Parker. He told the sheriff, and he kept everybody's insurance money. This is yours, sixty-seven dollars and sixty cents.
     > bonnie: It was Mr. Peck, Mama. He told the sheriff, and he kept everybody's insurance money. This is yours, sixty-seven dollars and sixty cents.
   emma_parker: So it wasn't Moses or Knuckles or Nell. Thank God. I'll use this to buy a real policy, Bonnie. I'm afraid I'm going to need it.
     > any: So it wasn't Moses or Knuckles or Nell. Thank God. I'll use this to buy a real policy for Bonnie. I'm afraid I'm going to need it.`,{music:'sorrow'}),
  ending('refund','Yesterday four hundred and nine families found their money on the doorstep. Mr. Peck left Dallas by bus and did not come back.'),
  jump('done'),
  label('works'),
  talk('peck',`clyde: From now on you work for us, Mr. Peck. Next Thursday you'll tell the sheriff that we're hiding in Kansas.
     > nelson: From now on you work for me, Peck. Next Thursday you'll tell the sheriff that Clyde and Bonnie are hiding in Kansas. Say it. Kansas.
     > any: From now on you work for us, Mr. Peck. Next Thursday you'll tell the sheriff that Clyde and Bonnie are hiding in Kansas.
     > clyde: From now on you work for us, Mr. Peck. Next Thursday you'll tell the sheriff that we're hiding in Kansas.
   peck: And if he finds out that it isn't true?
   clyde: Then we'll tell four hundred families what you did with their dimes.
     > any
   peck: I'll tell him Kansas.`),
  talk('emma_parker',`bonnie: It was Mr. Peck who told the sheriff, Mama. Now he'll tell him lies for us. So you have to go on paying him, as if you didn't know.
     > any: It was Mr. Peck who told the sheriff, Mrs. Parker. Now he'll tell him lies for us. So you have to go on paying him, as if you didn't know.
     > bonnie: It was Mr. Peck who told the sheriff, Mama. Now he'll tell him lies for us. So you have to go on paying him, as if you didn't know.
   emma_parker: He almost got you killed, and I have to be polite to him every Thursday? All right. I'll do it for you.
     > any: He almost got my daughter killed, and I have to be polite to him every Thursday? All right. I'll do it for her.`),
  ending('works','Before Christmas the sheriff raided nine empty barns, because Mr. Peck had told him that Bonnie and Clyde were there.'),
  label('done')],
 rewards:{money:50,sympathy:4,fame:3,items:{pie:2},unlock:{flags:{law_stories_done:true}}},
 medals:[medal('thursday','Finish in under 17 minutes','time<1020'),medal('health','Take no damage','noDamage'),medal('aim','Kill nobody','noKills')],
 news:{headline:'SHERIFF RAIDS THREE PLACES, FINDS NOBODY',body:'Deputies looking for Bonnie Parker and Clyde Barrow surrounded White Rock Lake, Love Field and the cement works at nine last night. They found a courting couple, a pilot asleep and a dog.'},
 epilogue:'Emma Parker hung a blanket over the bullet holes in the car door.'};

// 9. The sheriff of Gibsland has a broken leg, a prisoner, and a spare badge.
const badge={
 ...side('badge','Acting Sheriff','Gibsland, January 1934',683,giver('Sheriff Amos Kern','deputy','gibsland_store','amos_kern'),
  'A mob wants to hang an innocent man tonight. The sheriff of Gibsland has a broken leg and cannot trust his deputy, so he asks Clyde Barrow to take his place.'),
 setup:{hour:19,weather:'fog'},
 stages:[
  talk('amos_kern',`amos_kern: Come in, Mr. Barrow. I'm the sheriff here, but I'm not going to arrest you. I broke my leg on Sunday, and I need your help.
     > any: Come in, {name}. I'm the sheriff here, but I'm not going to arrest you. I broke my leg on Sunday, and I need your help.
   clyde: What kind of help does a sheriff want from me?
     > dillinger: I thought this was an arrest, Sheriff. What kind of help do you want from me?
     > any
     > as: sheriff
   amos_kern: I have a prisoner called Calvin Reese. He sweeps the bank. Nine hundred dollars is missing, and the cashier says Calvin took it. Thirty men at the lumber mill are planning to come here tonight and hang him, before the judge can hear the case.
   bonnie: You have a deputy. Why can't he stop them?
     > st_clair: The county pays you for a deputy. Why can't he stop them?
     > any
   amos_kern: Because Deputy Landry is on their side. He's buying them whisky. I need somebody they're afraid of to guard Calvin until the judge comes at six in the morning. I want to make you acting sheriff for one night.
   clyde: You want to give me a badge?
     > dillinger: You want to give me a badge, Sheriff? I've robbed police stations.
     > kelly: You want to give me a badge? Will there be a photograph of it?
     > any
     > nelson: A badge? You want ME to wear a badge?
     > as: sheriff
   amos_kern: Yes. I don't like it either, but there's nobody else. Raise your right hand and swear.`,
   {spawn:[who('amos_kern','Sheriff Amos Kern','deputy',inn('gibsland_store',1,1),{behavior:'sit'}),ped('reese','worker','Calvin Reese',inn('gibsland_store',-2,-4,{layer:'back'}),'sit',{essential:true})],checkpoint:true,music:'tension'}),
  st('interact','Put on the sheriff\'s badge',{at:inn('gibsland_store',2,1),prompt:'Put on the sheriff\'s star',hold:0,onDone:{flags:{law_wore_badge:true}},say:`bonnie: I never thought I'd see you with a badge on. Take it off as soon as this is over.
     > ma_barker: Stand up straight. If you're going to wear a badge, wear it properly.
     > any
     > if party 2
   clyde: I will. Let's talk to the prisoner first.
     > nelson: I hate this thing already. Let's talk to the prisoner first.
     > kelly: I think it suits me. Let's talk to the prisoner first.
     > any
     > as: sheriff`}),
  talk('reese',`reese: Good evening. You're Clyde Barrow. I've seen your picture on the wall of the post office.
     > any: Good evening. You're {full}. I've seen your picture on the wall of the post office.
     > as: sheriff
   clyde: Tonight I'm the sheriff. I'm here to keep you alive until the judge comes.
     > any
     > as: sheriff
   bonnie: Did you take the money, Mr. Reese?
     > blanche: Did you take the money, Mr. Reese? If you say no, I'll believe you.
     > any
   reese: No, ma'am. I think the cashier took it, Mr. Wynn. On Friday I saw him leave with his lunch pail after lunch, and it was heavy. It should have been empty.
     > any: No. I think the cashier took it, Mr. Wynn. On Friday I saw him leave with his lunch pail after lunch, and it was heavy. It should have been empty.
   clyde: Did you tell anybody about that?
     > any
   reese: I told Deputy Landry. He said that if I repeated it, I'd be sorry. The next morning he arrested me.`),
  go(road('gibsland_cafe',20,2),9,'Walk through town as the sheriff. Somebody is calling for help at Rosa\'s Cafe',{onFoot:true,checkpoint:true,
   spawn:[who('rosa_canfield','Rosa Pomeroy','waitress',front('gibsland_cafe',1,3)),who('remy_thibodeaux','Remy Thibodeaux','moonshiner',front('gibsland_cafe',-3,4)),ped('pig','man_town','Remy\'s cousin, holding a pig',front('gibsland_cafe',-5,4),'idle',{essential:true})]}),
  talk('rosa_canfield',`rosa_canfield: Sheriff! Remy's pig got into my kitchen and ate fourteen biscuits, and he won't pay. Wait a minute. Clyde Barrow? Why are you wearing a badge?
     > any: Sheriff! Remy's pig got into my kitchen and ate fourteen biscuits, and he won't pay. Wait a minute. {full}? Why are you wearing a badge?
     > as: sheriff
   clyde: Sheriff Kern broke his leg, so I'm doing his job tonight. Remy, is that your pig?
     > ma_barker: Sheriff Kern broke his leg, so I'm doing his job tonight. Remy, is that your pig? Then pay the girl.
     > any
     > as: sheriff
   remy_thibodeaux: Maybe she is mine, maybe not. I don't pay a bank robber for biscuits!
   rosa_canfield: You pay me, Remy! It's seventy cents!`),
  pick('What do you decide?',[
   ['fine','"Remy, pay her the seventy cents, and keep your pig out of town."','round',{opinions:{rosa_canfield:6}}],
   ['pig','"If nobody owns the pig, it goes to Sister Odessa\'s church."','round',{opinions:{sister_odessa:6}}]]),
  label('round'),
  st('chase','A car is racing out of town with its lights off. It is Wynn, the cashier. Stop him',{key:'wynn_car',distance:12,path:['gibsland_bank','gibsland_store','shreveport_docks','kilgore_field'],music:'chase',checkpoint:true,
   spawn:[ped('wynn','banker','Ellis Wynn, cashier',road('gibsland_bank',10,3),'drive',{essential:true}),car('wynn_car','chevrolet_confederate','gibsland_bank',10,{driver:'wynn'}),car('sheriff_car','ford_model_a','gibsland_cafe',26,{color:0x2b2b2b})],failIf:[{dead:'wynn'}],
   say:`clyde: Stop the car, Wynn! I'm the sheriff!
     > dillinger: Stop the car, Wynn! I'm the sheriff! I've always wanted to say that!
     > nelson: Stop the car, you idiot! I'm the sheriff!
     > any
     > as: sheriff
   bonnie: He's leaving town in the middle of the night. He must have the bank's money with him.
     > any
     > if party 2`}),
  st('hold_up','Hold Wynn at gunpoint',{key:'wynn',say:`clyde: Where are you going in such a hurry, Mr. Wynn?
     > nelson: You were doing sixty-one, Wynn, I can hear it. Where are you going in such a hurry?
     > ma_barker: Where are you going in such a hurry, young man?
     > any
     > as: sheriff
   wynn: To see my aunt, Sheriff. She's very sick.
   bonnie: Then you won't mind if we look in your lunch pail.
     > any`}),
  st('collect','Look in the lunch pail',{keys:['pail'],spawn:[thing('pail',road('gibsland_bank',30,5),'Lunch pail with nine hundred dollars in it')],failIf:[{dead:'wynn'}]}),
  talk(null,`bonnie: Here's the nine hundred dollars. We could keep it, and nobody would ever know.
     > kelly: Here's the nine hundred dollars. That's a lot of money. We could keep it, and nobody would ever know.
     > any
   clyde: No. Those men won't let Calvin go unless they see it. We're taking the money and Wynn back to the sheriff.
     > blanche: No. I swore an oath, and those men won't let Calvin go unless they see it. We're taking the money and Wynn back to the sheriff.
     > floyd: No. The old sheriff trusted me, and those men won't let Calvin go unless they see it. We're taking the money and Wynn back to him.
     > nelson: No! I can't believe I'm saying this, but those men won't let Calvin go unless they see it. We're taking the money and Wynn back to the sheriff.
     > any
     > as: sheriff`),
  cut('The men from the mill',[
   shot('gibsland_store',[-12,4,24],'gibsland_store',5,`amos_kern: Here they come. There are about thirty of them, and Landry is in front.`,{to:[4,-1,-3]}),
   shot('gibsland_store',[4,1.8,10],'gibsland_store',5,`reese: Sheriff Kern, don't let them take me. I didn't do it.`,{fov:32})],
   {spawn:[ped('landry','deputy','Deputy Hoyt Landry',front('gibsland_store',0,12),'idle',{faction:'criminal',essential:true,weapon:'shotgun'}),{...ped('crowd','worker','Man from the mill',front('gibsland_store',2,16),'idle'),count:9,spread:7}],checkpoint:true,music:'tension'}),
  talk('landry',`landry: Send Calvin Reese out to us, Amos! You can't stop us with a broken leg!
   amos_kern: You'll have to talk to the acting sheriff, Hoyt. He's standing right there.
     > any: You'll have to talk to the acting sheriff, Hoyt. {He|She} is standing right there.
     > as: sheriff
   landry: I don't know any acting sheriff. Who are you?
     > any
     > as: sheriff`),
  pick('How will you stop the mob?',[
   ['star','As the sheriff: show them the money, and make Wynn confess','star',{flags:{law_badge_kept:true},sympathy:8,opinions:{amos_kern:20,rosa_canfield:10}}],
   ['name','Take the badge off and tell them your real name, so that they are afraid','name',{flags:{law_badge_name:true},fame:8,heat:1.5,opinions:{amos_kern:5}}]]),
  label('star'),
  talk('landry',`clyde: Calvin Reese is innocent. This is the bank's money, and I found it in the cashier's car. Mr. Wynn, tell them what you did.
     > ma_barker: You boys ought to be ashamed. Calvin Reese is innocent. This is the bank's money, and I found it in the cashier's car. Mr. Wynn, tell them what you did, and speak up.
     > any
     > as: sheriff
   wynn: I took it. Calvin had nothing to do with it.
   landry: He only says that because you've got a gun on him! We want Reese!
   bonnie: There are more people coming up the road, with lamps. They're from the church.
     > any`),
  st('survive','Hold the door until the people from the church get here',{seconds:40,spawn:[who('odessa','Sister Odessa','woman_town',front('gibsland_store',-10,14),{resident:'sister_odessa'}),{...ped('choir','woman_town','Mount Zion congregation',front('gibsland_store',-12,15),'idle'),count:8,spread:6}],
   say:`odessa: Good evening. We're from Mount Zion church. We're going to stand in front of this door all night, so nobody can take Calvin.
   odessa: Mr. Purdue, I see you there. I delivered your daughter. Go home to her.`}),
  jump('landry_end'),
  label('name'),
  talk('landry',`clyde: I'm not really the sheriff. I'm Clyde Barrow, and that's Bonnie Parker up there with a rifle. The first man who comes near this door gets shot.
     > dillinger: I'm not really the sheriff. I'm John Dillinger. I don't want to hurt anybody, but the first man who comes near this door gets shot.
     > floyd: I'm not really the sheriff. I'm Charley Floyd. I've picked cotton with men like you, and I'm ashamed of you. The first man who comes near this door gets shot.
     > nelson: I'm not really the sheriff. I'm George Nelson. If anybody here wants to call me Baby Face, step up. The first man who comes near this door gets shot.
     > kelly: I'm not really the sheriff. I'm Machine Gun Kelly. Yes, the famous one, and this is the machine gun. The first man who comes near this door gets shot.
     > ma_barker: I'm not really the sheriff. I'm Kate Barker, and I've raised four boys bigger than you. The first man who comes near this door gets shot.
     > any: I'm not really the sheriff. I'm {me}. You've read about me in the papers. The first man who comes near this door gets shot.
     > as: sheriff
   bonnie: He means it! And I can see all of you from up here!
     > any: That's true! And I can see all of you from up here!
     > if party 2
   clyde: Wynn stole the bank's money, and we've got it here. Calvin Reese is innocent. I'll count to five, and then I want you all gone.
     > st_clair: Wynn stole the bank's money, all nine hundred dollars, and I've counted it. Calvin Reese is innocent. I'll count to five, and then I want you all gone.
     > any
     > as: sheriff`),
  st('wait','Count to five',{seconds:6,say:`clyde: One. Two. Three.
     > any
     > as: sheriff`}),
  label('landry_end'),
  st('eliminate','Two of Landry\'s friends are breaking in at the back. Knock them down with your fists before they reach Calvin',{keys:['landry_a','landry_b'],music:'shootout',failIf:[{dead:'reese'}],checkpoint:true,
   spawn:[foe('landry_a','Landry\'s friend',back('gibsland_store',6,6),'bat'),foe('landry_b','Landry\'s friend',back('gibsland_store',-5,7),'bat')],say:`landry: Get in through the back door! Reese is in there!`}),
  st('hold_up','Arrest Deputy Landry',{key:'landry',say:`landry: You can't arrest me! You're Clyde Barrow! You're a wanted man!
     > any: You can't arrest me! You're {full}! You're wanted yourself!
     > as: sheriff
   clyde: Tonight I'm the sheriff. Get into the cell.
     > nelson: I know I'm wanted! Tonight I'm the sheriff, so get into the cell!
     > any
     > as: sheriff`}),
  talk('amos_kern',`amos_kern: The judge comes at six. Wynn and Landry are in the cell, and Calvin is safe. Thank you. I need the badge back now.
   clyde: Here it is.
     > kelly: Couldn't I keep it, as a souvenir? No? Here it is.
     > any
     > as: sheriff
   amos_kern: There's something you should know. If a Texas officer ever comes here and asks me about you, Mr. Barrow, I'll tell him everything I know.
     > any: There's something you should know. If another officer ever comes here and asks me about you, I'll tell him everything I know.
   bonnie: Even after what we did for you tonight?
     > blanche: But we saved a man's life tonight. You'd still do that?
     > any
   amos_kern: Yes, Miss Parker. You've killed people. Tonight doesn't change that, and I won't lie for you.
     > any: Yes. Tonight doesn't change what you've done before, and I won't lie for you.
   clyde: I'm glad you told me to my face, Sheriff.
     > floyd: Yes, sir. I'd do the same in your place. I'm glad you told me to my face.
     > nelson: Most cops talk behind my back. I'm glad you told me to my face.
     > any
     > as: sheriff`,{music:'sorrow'}),
  jump('named','law_badge_name'),
  ending('star','The judge set Calvin Reese free, and Wynn went to prison. Sheriff Kern wrote in his records that the acting sheriff that night was a Mr. C. Champion.'),
  jump('done'),
  label('named'),
  ending('name','The judge set Calvin Reese free, and Wynn went to prison. Thirty men had heard the acting sheriff\'s real name, so in the morning Sheriff Kern had to put out a warrant for him.'),
  label('done')],
 rewards:{money:40,sympathy:8,fame:4,items:{pie:2,apple:4},unlock:{flags:{law_badge_done:true}}},
 medals:[medal('peace','Kill nobody','noKills'),medal('limit','Finish in under 15 minutes','time<900'),medal('star','Take no damage','noDamage')],
 news:{headline:'GIBSLAND CASHIER HELD, PORTER CLEARED',body:'Nine hundred dollars missing from the Bienville Parish Bank was found in the lunch pail of the cashier, Ellis Wynn, when his car was stopped on the road at night. Deputy Hoyt Landry is also under arrest. Sheriff Kern did not name the officer who stopped the car.'},
 epilogue:'The bank offered Calvin Reese his job back. He did not take it.'};

// 10. Somebody on Nell Ortega's telephone line said thank you.
const line={
 ...side('line','The Man on the Line','West Dallas, April 1934',765,giver('Nell Ortega','woman_town','west_dallas_store','nell_ortega'),
  'Nell Ortega hears somebody breathing on her telephone line. The police are listening to every call that Clyde\'s and Bonnie\'s mothers make.',{missions:['sm_law_prints']}),
 setup:{hour:19,weather:'clear'},
 stages:[
  talk('nell_ortega',`nell_ortega: Somebody is listening on my telephone. I hear him breathing. On Friday he sneezed. I said "God bless you", and he said "Thank you" and hung up.
   clyde: Then the police have tapped the line. My mother and Mrs. Parker both use your telephone to arrange where we meet.
     > st_clair: Then the police have tapped the line. They did the same to me in New York. Mrs. Barrow and Mrs. Parker both use your telephone to arrange where they meet Clyde and Bonnie.
     > any: Then the police have tapped the line. Mrs. Barrow and Mrs. Parker both use your telephone to arrange where they meet Clyde and Bonnie.
     > clyde: Then the police have tapped the line. My mother and Mrs. Parker both use your telephone to arrange where we meet.
   nell_ortega: Yes, and they talked about it on Tuesday. Please find out who he is, and how much he knows.
   bonnie: A policeman who sneezes and says thank you. That sounds like Mr. Whipple, the fingerprint man from Washington.
     > ma_barker: A polite boy who sneezes. That sounds like Mr. Whipple, the fingerprint man from Washington.
     > any
     > if party 2`,
   {spawn:[who('nell_ortega','Nell Ortega','woman_town',inn('west_dallas_store',1,1)),prop('phone','telephone_booth',front('west_dallas_store',5,3))],checkpoint:true,music:'explore'}),
  ...recall('accused','law_accused_nell','nell_ortega',`nell_ortega: In November you thought I was the one who talked to the police. I am glad that this time you came to ask me first.`),
  go(back('west_dallas_store',4,4),5,'Find the telephone wire behind the grocery',{onFoot:true,say:`clyde: There should be two wires here, and there are three. The new one must go to whoever is listening.
     > nelson: There should be two wires here, and there are three. Whoever put that one in knows his job. It must go to whoever is listening.
     > any`}),
  st('race','Follow the third wire from pole to pole',{checkpoints:[back('west_dallas_church',3,5),road('west_dallas_scrap',-20,4),road('cement_works',-40,6)],laps:1,rivals:[],checkpoint:true,
   spawn:[cop('tap_a','Plain-clothes man',open('cement_works',-14,16),'shotgun'),cop('tap_b','Plain-clothes man',open('cement_works',18,8),'revolver',{behavior:'wander'}),cop('tap_c','Plain-clothes man',open('cement_works',6,-18))],
   say:`clyde: The wire goes down into the cement works, under the kiln house. There are policemen in plain clothes at the door.
     > blanche: The police fixed their wire to the church roof! That's a sin. It goes down into the cement works, under the kiln house. There are policemen in plain clothes at the door.
     > any`}),
  pick('Three plain-clothes policemen are guarding the cellar steps. What do you tell them?',[
   ['fault','"We\'re from the telephone company. Your wire has a fault."','tap_ok',{}],
   ['tea','"The captain sent us to look at the listening machine."','tap_tea',{}]],{checkpoint:true,timeLimit:20,music:'tension'}),
  label('tap_tea'),
  talk('tap_a',`tap_a: Nobody told me that anybody was coming.
   clyde: The captain says the sound is bad. Do you want to telephone him and wake him up?
     > any
   tap_a: No, I don't. Go down. The man with the headphones will show you the machine.`),jump('tap_in'),
  label('tap_ok'),
  talk('tap_b',`tap_b: How does the telephone company know about this wire? It's supposed to be secret.
   bonnie: The captain called us, because the sound is bad. We only need ten minutes.
     > any
   tap_b: All right. It's down the steps.`),
  label('tap_in'),
  st('goto','Go down the cellar steps under the kiln house',{at:open('cement_works',4,-8,{layer:'cellar'}),radius:5,onFoot:true}),
  jump('saved','law_whipple_saved'),
  talk('whipple',`whipple: Please don't shoot! Oh. I know you. You put Clyde Barrow's fingerprints on the captain's card, and I was blamed for it.
   bonnie: Mr. Whipple, what happened to you?
     > any
   whipple: I lost my office in Washington, and my pension. They sent me here, to sit in a cellar and listen to other people's telephone calls.
   clyde: We could have told them it was our doing, and we didn't. I'm sorry.
     > any
   whipple: You could have written to me, at least. I waited for a letter.`,
   {checkpoint:true,music:'sorrow',spawn:[ped('whipple','man_town','Mr. Clarence Whipple',open('cement_works',4,-10,{layer:'cellar'}),'sit',{essential:true,outfit:'cardigan'}),prop('machine','crate',open('cement_works',2,-11,{layer:'cellar'}))]}),
  jump('whip'),
  label('saved'),
  talk('whipple',`whipple: Please don't shoot! Oh, it's you, Miss Parker! I'm so glad it's you!
     > any: Please don't shoot! Oh, it's you! I'm so glad it's you!
   bonnie: Mr. Whipple! Why are you working in a cellar?
     > any
   whipple: They moved me to a new department, and it listens to telephones. But I kept my job, because Mr. Barrow signed that card and took the blame. I'll help you if I can.`,
   {checkpoint:true,music:'speakeasy',spawn:[ped('whipple','man_town','Mr. Clarence Whipple',open('cement_works',4,-10,{layer:'cellar'}),'sit',{essential:true,outfit:'cardigan'}),prop('machine','crate',open('cement_works',2,-11,{layer:'cellar'}))]}),
  label('whip'),
  ...recall('teller','rob_teller_exposed','whipple',`whipple: At least Captain Teller doesn't come here any more. Since he got into trouble over the rifles, he has left me alone.`),
  st('interact','Read Mr. Whipple\'s notes of the calls',{at:open('cement_works',2,-10,{layer:'cellar'}),prompt:'Read thirty-three days of telephone calls',hold:0,
   say:`clyde: "Mrs. Barrow called Mrs. Parker. Nothing of interest." It says that on every page.
     > any
   bonnie: Our mothers talk about us all the time. Why did you write that there was nothing, Mr. Whipple?
     > ma_barker: Those two talk about their children all the time. I would, too. Why did you write that there was nothing, Mr. Whipple?
     > any: Those two talk about their children all the time. Why did you write that there was nothing, Mr. Whipple?
     > bonnie: Our mothers talk about us all the time. Why did you write that there was nothing, Mr. Whipple?
   whipple: Because they are two worried mothers, and I didn't want to give them away. Mrs. Barrow told Mrs. Parker that she has high blood pressure. Did you know that?`}),
  talk('whipple',`whipple: But another man listens at night, Mr. Voight, and he writes down everything. On Tuesday your mothers agreed to meet you at the Riverbank camp tonight at eight. He told the police, and they're going to raid it.
     > any: But another man listens at night, Mr. Voight, and he writes down everything. On Tuesday the mothers agreed to meet at the Riverbank camp tonight at eight. He told the police, and they're going to raid it.
   bonnie: What time is it now?
     > nelson: When's the raid? What time is it now?
     > any
   whipple: Twenty minutes to eight.`),
  pick('The police will raid the camp in twenty minutes, and both mothers are there. Mr. Whipple also has a telegraph to police headquarters. What will you do?',[
   ['drive','Drive to the camp and get there before the police','drive',{}],
   ['wire','Send a false message in Mr. Voight\'s name, so that the police go somewhere else','wire',{}]],{timeLimit:30}),
  label('wire'),
  st('minigame','Write a message that sounds like Mr. Voight',{game:'poem',opts:{difficulty:2,title:'Amended, 7:41 p.m.',lines:['Correction. The women have altered the date','It is White Rock boathouse, a quarter past eight','They are bringing a cake, and the men will be late','Surround it, get down in the reeds, and then wait']},onFail:{flags:{law_tip_missed:true}},checkpoint:true,
   say:`whipple: Mr. Voight is never polite, so don't write "please" or "ladies". I've never done anything like this before.`}),
  jump('drive','law_tip_missed'),
  talk('whipple',`whipple: They've answered. "All cars to White Rock." They believed it!
   bonnie: Then our mothers are safe, and we can go and see them. Thank you, Mr. Whipple. Do you want to come to supper with us?
     > any: Then the two mothers are safe, and we can go and see them. Thank you, Mr. Whipple. Do you want to come to supper with us?
     > bonnie: Then our mothers are safe, and we can go and see them. Thank you, Mr. Whipple. Do you want to come to supper with us?
   whipple: I'd like that very much. But if I leave the machine, Mr. Voight will notice. Go without me.`,{onDone:{flags:{law_line_supper:true}}}),
  go(open('hoover_camp',8,10),7,'Have supper with Cumie and Emma at the Riverbank camp',{checkpoint:true,music:'romance',
   spawn:[who('cumie_barrow','Cumie Barrow','woman_town',open('hoover_camp',6,6),{behavior:'sit'}),who('emma_parker','Emma Parker','woman_town',open('hoover_camp',9,5),{behavior:'sit'}),prop('fire','campfire',open('hoover_camp',7,3))]}),
  st('wait','Sit down and eat with them',{seconds:16,say:`cumie_barrow: Sit down and eat. I've made beans. How long can you stay?
   clyde: As long as you like, Mama. The police have gone to White Rock Lake, so nobody is coming here tonight.
     > any: As long as you like. The police have gone to White Rock Lake, so nobody is coming here tonight.
     > clyde: As long as you like, Mama. The police have gone to White Rock Lake, so nobody is coming here tonight.
   emma_parker: Then we can finish a meal together for once.`}),
  jump('told'),
  label('drive'),
  st('goto','Get to the Riverbank camp before the police',{at:open('hoover_camp',8,10),radius:16,timeLimit:110,failGoto:'taken',checkpoint:true,music:'chase',
   spawn:[who('cumie_barrow','Cumie Barrow','woman_town',open('hoover_camp',6,6)),who('emma_parker','Emma Parker','woman_town',open('hoover_camp',9,5)),prop('fire','campfire',open('hoover_camp',7,3))]}),
  st('escort','Take both mothers out through the storm drain',{key:'cumie_barrow',at:open('hoover_camp',34,-20,{layer:'drain'}),checkpoint:true,failIf:[{dead:'cumie_barrow'},{dead:'emma_parker'}],
   spawn:[cop('raid_a','Raiding party',open('hoover_camp',-38,30),'rifle',{behavior:'hostile'}),cop('raid_b','Raiding party',open('hoover_camp',-44,22),'shotgun',{behavior:'hostile'}),cop('raid_c','Raiding party',open('hoover_camp',-34,38),'revolver',{behavior:'hostile'})],
   say:`clyde: The police are coming, Mama! Leave everything here and come with us!
     > ma_barker: The police are coming, Mrs. Barrow! Give me the pot, and run!
     > any: The police are coming, Mrs. Barrow! Leave everything here and come with us!
     > clyde: The police are coming, Mama! Leave everything here and come with us!
     > buck: The police are coming, Mama! Leave everything here and come with us!
   cumie_barrow: My pot is still on the fire!
   emma_parker: Leave the pot, Cumie! They have guns!
   bonnie: Can you run, Mrs. Barrow? We heard you have high blood pressure.
     > any
   cumie_barrow: Who told you that? Yes, I can run!`}),
  jump('told'),
  label('taken'),
  st('chase','You are too late. The police have arrested Cumie and Emma. Catch the police car',{key:'raid_car',distance:13,path:[road('barrow_station',40),'west_dallas','dallas_station'],music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'raid_car'}],
   spawn:[cop('raid_d','Raiding party',open('hoover_camp',-30,-20),'revolver',{behavior:'drive',essential:true}),car('raid_car','ford_police','barrow_station',30,{driver:'raid_d'})],
   say:`Radio car: This is car six. We have Barrow's mother and Parker's mother, and we're bringing them to headquarters.`}),
  st('hold_up','Make the policeman let Cumie and Emma go',{key:'raid_d',onDone:{flags:{law_mothers_ride:true}},say:`raid_d: Don't shoot! You can have them! They're in the back, and nobody has hurt them!`}),
  st('goto','Take Cumie and Emma home by the back roads',{at:front('parker_house',2,6),radius:12,spawn:[who('cumie_barrow','Cumie Barrow','woman_town',front('parker_house',3,3)),who('emma_parker','Emma Parker','woman_town',front('parker_house',1,3))],
   say:`cumie_barrow: How did the police know where we were?`}),
  label('told'),
  talk('emma_parker',`emma_parker: So the police have been listening to our calls. For how long?
   bonnie: For thirty-three days, Mama. Everything you said on Nell's telephone.
     > any: For thirty-three days, Mrs. Parker. Everything you said on Nell's telephone.
     > bonnie: For thirty-three days, Mama. Everything you said on Nell's telephone.
   cumie_barrow: Then cut that wire tonight.
   clyde: We can do that. Or we leave it, and tell them lies.
     > any`,{music:'sorrow'}),
  pick('What will you do with the police wire?',[
   ['cut','Blow up the listening machine, and take Mr. Whipple out of there','cut',{flags:{law_line_cut:true},sympathy:4}],
   ['open','Leave the wire in, and give the police false information','open',{flags:{law_line_open:true},fame:3}]],{checkpoint:true}),
  label('cut'),
  st('plant','Set a charge under the kiln house',{item:'dynamite',at:open('cement_works',2,-11,{layer:'cellar'}),fuse:20,say:`whipple: I've unplugged the machine, and the guards have gone home. How long do we have?
   clyde: Twenty seconds. Get to the road, Mr. Whipple.
     > any`}),
  st('rescue','Get Mr. Whipple away from the cement works',{key:'whipple',failMessage:'The police have reached the cement works.',at:road('cement_works',-40,6),timeLimit:60,heat:2,onDone:{places:{cement_works:{boarded:true}}}}),
  ending('cut','The police could no longer listen to the telephones of West Dallas. Mr. Whipple left his job and rented the room over Nell\'s grocery.'),
  jump('done'),
  label('open'),
  go(front('west_dallas_store',5,3),5,'Go back to Nell\'s telephone',{onFoot:true,spawn:[who('cumie_barrow','Cumie Barrow','woman_town',front('west_dallas_store',7,4)),who('emma_parker','Emma Parker','woman_town',front('west_dallas_store',3,4))]}),
  st('minigame','Make a false telephone call for the police to hear',{game:'poem',opts:{difficulty:3,title:'A Private Conversation',lines:['Hello, is that you? It is me on the line','We are up in Nebraska, the weather is fine','We are renting a farm, and we mean to stay here','So do not expect us in Dallas this year']},
   say:`cumie_barrow: Hello, dear. Did you say you're in Nebraska?
   bonnie: Good, Mrs. Barrow, but speak slower. They have to write it down.
     > kelly: Louder, Mrs. Barrow! They have to hear every word! No, wait, not that loud.
     > any
   emma_parker: Give me the telephone, Cumie. Is it cold in Nebraska, dear?`}),
  ending('open','The police believed the call. In the morning four cars full of policemen left for Nebraska. Mr. Whipple told nobody that it was false.'),
  label('done')],
 rewards:{money:60,sympathy:6,fame:4,items:{red_beans:2,wire_cutters:1},unlock:{flags:{law_line_done:true}}},
 medals:[medal('pencil','Finish without being detected','stealth'),medal('twenty','Finish in under 15 minutes','time<900'),medal('pot','Take no damage','noDamage')],
 news:{headline:'POLICE WAIT FOR BARROW AND PARKER IN VAIN',body:'Police raided a place near Dallas at eight in the evening, because they had been told that Clyde Barrow and Bonnie Parker would be there. Neither was caught. A spokesman would not say where the information came from.'},
 epilogue:'The police kept eight hundred pages of calls between Cumie Barrow and Emma Parker. Most of them are about whether their children have enough to eat.'};

// 11. Hamer has a map. He has left the door on the latch.
const pins={
 ...side('pins','Room Nine','Red Crown Tourist Court, late April 1934',783,giver('Slim Dawkins','man_town','platte_store','slim_dawkins'),
  'A quiet man has taken the cabin at the Red Crown where Buck was shot. It is Frank Hamer, the former Ranger who is hunting Bonnie and Clyde. On his wall is a map of their hiding places.',{missions:['sm_law_line','st_22_red_crown','st_28_the_quiet_man'],beforeDay:795}),
 setup:{hour:19.2,weather:'fog'},
 stages:[
  talk('slim_dawkins',`slim_dawkins: Frank Hamer is in town. The state of Texas has hired him to catch you, and he's been here for three days.
     > any: Frank Hamer is in town. The state of Texas has hired him to catch Bonnie and Clyde, and he's been here for three days.
   clyde: What is he doing here?
     > nelson: Hamer? What's he want here?
     > any
   slim_dawkins: He has a cabin at the Red Crown. My cousin cleans there, and she says he has a map on the wall with pins in it, for every place you've slept.
     > any: He has a cabin at the Red Crown. My cousin cleans there, and she says he has a map on the wall with pins in it, for every place Bonnie and Clyde have slept.
   bonnie: Is he ever out of the cabin?
     > any
   slim_dawkins: Every night at eight he comes here and eats a slice of pie. That takes him about half an hour.
   clyde: Then one of us sits here and watches him, while the other one looks at that map. Which cabin is it?
     > any
   slim_dawkins: Number nine. I'm sorry. It's the one where the police shot Buck.`,
   {spawn:[who('slim_dawkins','Slim Dawkins','man_town',inn('platte_store',1,1))],checkpoint:true,music:'tension'}),
  cut('The Red Crown, nine months after the shooting',[
   shot('red_crown',[22,6,34],'red_crown',5,null,{to:[-6,-1,-6],fov:36}),
   shot('red_crown',[5,1.7,11],'red_crown',6,`bonnie: They've painted over the bullet holes.
     > any`,{fov:30}),
   shot('red_crown',[-3,1.7,9],'red_crown',6,`clyde: This is where the police shot Buck last July. We carried him to the car from that step.
     > any: This is where the police shot Buck Barrow last July. They carried him to the car from that step.
     > clyde: This is where the police shot Buck last July. We carried him to the car from that step.
   bonnie: You don't have to go in there. I could do it.
     > any: You don't have to go in there. I could do it.
     > if party 2
   clyde: No, I'll go. You sit behind Hamer, and keep him there until I'm finished.
     > any: No, I'll go. You sit behind Hamer, and keep him there until I'm finished.
     > if party 2`,{fov:30})],{music:'sorrow'}),
  {type:'switch',to:'bonnie'},
  go(inn('platte_store',-3,1),4,'Eight o\'clock. Sit on the stool behind Frank Hamer',{onFoot:true,checkpoint:true,
   spawn:[ped('frank_hamer','hamer','Frank Hamer',inn('platte_store',-4,0),'sit',{resident:'frank_hamer',essential:true,faction:'ranger',weapon:'colt45'}),{...ped('supper','man_town','Supper customer',inn('platte_store',2,-2),'sit'),count:6,spread:4},car('hamer_car','ford_v8_sedan','red_crown',14,{locked:true,color:0x1a1a1a})]}),
  talk('frank_hamer',`frank_hamer: The apple pie is good here.
   bonnie: Thank you. I'll have the pecan. Are you here on business, sir?
     > dillinger: Thanks, but I like the pecan. Are you here on business, sir?
     > ma_barker: I'll have the pecan, though I bake a better one myself. Are you here on business, sir?
     > any
     > as: pie
   frank_hamer: Yes, ma'am. I'm looking for a young man who has killed several policemen.
     > any: Yes. I'm looking for a young man who has killed several policemen.
   bonnie: Do you know where he is?
     > floyd: Maybe he can't go home, and he'd like to. Do you know where he is?
     > any
     > as: pie
   frank_hamer: I know where he goes. He drives from Dallas to Joplin to Louisiana and back again, because he wants to see his family. So I don't have to chase him. I can wait for him.`),
  {type:'switch',to:'clyde'},
  st('sneak','While Hamer eats, get to the window of cabin nine without being seen',{failIf:[{detected:true}],failMessage:'Hamer has looked up from his plate.',at:back('red_crown',4,2),detectors:['watch_a','watch_b'],music:'tension',checkpoint:true,
   spawn:[cop('watch_a','Hamer\'s partner',front('red_crown',8,6),'rifle',{faction:'ranger',preset:'ranger'}),cop('watch_b','County deputy',back('red_crown',-12,9),'shotgun',{behavior:'wander'})]}),
  st('minigame','Open the window of cabin nine',{game:'lockpick',opts:{difficulty:3,label:'Window catch, stiff'}}),
  st('photograph','Photograph Hamer\'s map',{at:inn('red_crown',4,-2),spawn:[prop('lamp','lantern',inn('red_crown',3,-2))],
   say:`clyde: He knows every place we ever slept. The white pins are for our families.
     > dillinger: He knows every place Clyde and Bonnie ever slept. The white pins are for their families. No policeman ever did that much work on me.
     > any: He knows every place Clyde and Bonnie ever slept. The white pins are for their families.
     > clyde: He knows every place we ever slept. The white pins are for our families.
     > bonnie: He knows every place we ever slept. The white pins are for our families.
     > as: window
   clyde: There's only one red pin. It's on a dirt road south of Gibsland, in Louisiana.
     > any
     > as: window`}),
  ...recall('open','law_line_open',null,`clyde: There's a pin in Nebraska, with a question mark. That's from the false telephone call we made. He doesn't believe it.
     > any
     > as: window`),
  ...recall('peck','law_peck_works',null,`clyde: There are six pins in Kansas, and he's crossed them all out. Those are the lies we made Mr. Peck tell. Hamer didn't believe them.
     > any
     > as: window`),
  pick('There are sixty-two pins in the map. Will you move one, to mislead Hamer?',[
   ['red','Move the red pin away from the road near Gibsland','red',{flags:{law_pin_true:true}}],
   ['false','Leave the red pin, and move an unimportant one where he will notice it','false',{flags:{law_pin_false:true}}],
   ['none','Do not touch any of them','none',{flags:{law_pin_none:true}}]],{checkpoint:true}),
  label('red'),
  st('interact','Move the red pin',{at:inn('red_crown',4,-2),prompt:'Put it in Arkansas',hold:0,say:`clyde: I'm putting it in Arkansas. He can wait for us there.
     > nelson: I'm putting it in Arkansas. He can go sit there, and see how he likes it.
     > any: I'm putting it in Arkansas. He can go and wait there.
     > clyde: I'm putting it in Arkansas. He can wait for us there.
     > as: window`}),
  jump('note'),
  label('false'),
  st('interact','Move the pin at the County Fairground',{at:inn('red_crown',4,-2),prompt:'Put it on the Ozark cave',hold:0,say:`clyde: He'll think we're hiding in the Ozark cave. We haven't been there in months.
     > any: He'll think they're hiding in the Ozark cave. They haven't been there in months.
     > clyde: He'll think we're hiding in the Ozark cave. We haven't been there in months.
     > as: window`}),
  jump('note'),
  label('none'),
  st('interact','A corner of the map has come loose. Look behind it',{at:inn('red_crown',4,-2),prompt:'Lift the corner',hold:0}),
  label('note'),
  talk(null,`clyde: There's a note behind the map, and it has my name on it.
     > any: There's a note behind the map, and it has Clyde Barrow's name on it.
     > clyde: There's a note behind the map, and it has my name on it.
     > as: window
   clyde: "Mr. Barrow. I left the map here so that you would come. If you moved a pin, I will know which place matters to you. F. Hamer."
     > any
     > as: window`,{music:null}),
  {type:'switch',to:'bonnie'},
  talk('frank_hamer',`frank_hamer: Clyde Barrow is in my cabin now, reading a note I left for him.
     > any: Your friend is in my cabin now, reading a note I left for Clyde Barrow.
   bonnie: What are you talking about?
     > any
     > as: pie
   frank_hamer: Don't turn round, Miss Parker. I know who you are. There are nine people eating supper in this room, and if we start shooting, some of them will die.
     > any: Don't turn round. I know who you are. There are nine people eating supper in this room, and if we start shooting, some of them will die.
   bonnie: So you're going to let us go?
     > any
     > as: pie
   frank_hamer: For tonight. I'll finish my pie, and that will take me two minutes. Then I'll go out to my car and come after you.
   bonnie: Why did you want us to come here at all?
     > ma_barker: Then why did you want us to come here at all, if you won't shoot?
     > any
     > as: pie
   frank_hamer: I wanted to hear you speak, Miss Parker. I'm going to have to shoot you, unless you give up. Will you give up?
     > any: I wanted to hear you speak. I'm going to have to shoot the people I'm after, unless they give up. Will they give up?
   bonnie: No, sir.
     > any
     > as: pie`,{checkpoint:true,music:'tension'}),
  {type:'switch',to:'clyde'},
  st('interact','Hamer will come out in two minutes. Let the air out of his tires, so that he cannot follow you',{failMessage:'Hamer has come out to his car.',at:{spawn:'hamer_car'},prompt:'Let the air out of all four tires',hold:3,timeLimit:120,say:`clyde: This is Hamer's car. If all four tires are flat, he can't come after us.
     > dillinger: This is Hamer's car, and he's left a tire pump on the back seat. He expected this. I don't like that. But if all four tires are flat, he can't come after us right away.
     > any
     > as: window`}),
  st('lose','Collect Bonnie and get away from Hamer\'s partner',{key:'partner_car',distance:320,heat:2,music:'chase',
   spawn:[car('partner_car','ford_v8_b400','red_crown',-20,{driver:'partner'}),cop('partner','Hamer\'s partner',road('red_crown',-20,3),'rifle',{behavior:'drive',faction:'ranger',preset:'ranger'})],
   say:`bonnie: Hamer knew who I was, Clyde. He knew you were in his cabin, too.
     > ma_barker: Hamer knew who I was, and I never told him my name. He knew somebody was in his cabin, too.
     > any: Hamer knew who I was. He knew somebody was in his cabin, too.
     > bonnie: Hamer knew who I was, {other}. He knew you were in his cabin, too.
     > as: pie
   clyde: He left me a note. He wanted us to come. There's his partner behind us, so hold on!
     > any: He left a note there. He wanted us to come. There's his partner behind us, so hold on!
     > clyde: He left me a note. He wanted us to come. There's his partner behind us, so hold on!
     > if party 2`}),
  st('goto','Stop at the Dexfield crossroads',{at:road('dexfield_park',-30,0),radius:16,checkpoint:true,say:`bonnie: Hamer is waiting for you to go home. We could turn left here, drive west, and never go back.
     > dillinger: Hamer is waiting for Clyde and Bonnie to go home. If I were them, I'd turn left here, drive to California, and never go back.
     > any: Hamer is waiting for Clyde and Bonnie to go home. They could drive west from here, and never go back.
     > bonnie: Hamer is waiting for you to go home. We could turn left here, drive west, and never go back.
   clyde: It's Mother's Day in three weeks. I promised Mama I'd come.
     > if cast clyde`}),
  jump('t','law_pin_true'),jump('f','law_pin_false'),
  ending('none','Hamer saw in the morning that nobody had moved a pin. He took them all out of the map, except the red one.'),
  jump('done'),
  label('t'),
  ending('red','In the morning Hamer found the red pin in Arkansas. Now he was sure that the road near Gibsland mattered, and he put the pin back there.'),
  jump('done'),
  label('f'),
  ending('false','Hamer lost four days watching the Ozark cave. Then he noticed that nobody had touched the red pin, and he went back to Louisiana.'),
  label('done')],
 rewards:{money:80,sympathy:2,fame:7,items:{road_map:1,pie:1},unlock:{flags:{law_pins_done:true}}},
 medals:[medal('pie','Finish in under 14 minutes','time<840'),medal('ribbon','Kill nobody','noKills'),medal('window','Finish without being detected','stealth')],
 news:{headline:'FRANK HAMER SEEN IN MISSOURI',body:'Frank Hamer, lately of the Texas Rangers, was seen in Missouri this week with four flat tires. Asked if he was looking for the Barrow gang, he said that he was, and would say no more.'},
 epilogue:'The red pin on Hamer\'s map was on the Sailes Road, south of Gibsland.'};

// Which crews may play, Bonnie's limp after the burn, and what other crews read. See "Any crew" in docs/ARCHITECTURE.md.
export default withCrew([alibi,costs,prints,penny,dime,everybody,picture,stories,badge,line,pins],{
 sm_law_alibi:{cast:['clyde']},
 sm_law_costs:{cast:['clyde','bonnie'],text:{
  'Leave the car and your gun with Bonnie':'Leave the car and your gun with somebody you trust. Stand at the crossroads until the deputy arrests you'}},
 sm_law_prints:{cast:['clyde','bonnie'],text:{
  'Put your own ten':'Send a confession that has Clyde\'s real fingerprints on it',
  'Do nothing, so':'Do nothing, so that Washington does not get Clyde\'s fingerprints'}},
 sm_law_dime:{cast:['bonnie']},
 sm_law_everybody:{cast:['clyde'],limp:true},
 sm_law_picture:{cast:['clyde','bonnie'],limp:true},
 sm_law_stories:{cast:['clyde','bonnie'],limp:true},
 sm_law_badge:{limp:true,text:{
  'A mob wants':'A mob wants to hang an innocent man tonight. The sheriff of Gibsland has a broken leg and cannot trust his deputy, so he asks you to take his place.',
  'The judge set Calvin Reese free, and Wynn went to prison. Sheriff':'The judge set Calvin Reese free, and Wynn went to prison. Sheriff Kern wrote in his records that the acting sheriff that night was a Mr. C. Smith.'}},
 sm_law_line:{cast:['clyde','bonnie'],limp:true},
 sm_law_pins:{cast:['clyde','bonnie'],limp:true,text:{
  'Collect Bonnie and get away':'Get everybody out, and away from Hamer\'s partner'}},
 sm_law_penny:{text:{
  'Bonnie asks for a lift':'Ask for a lift, and give directions'}},
});
