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
  'Clyde Barrow is wanted for a killing he did not do. He can prove it. He was across the county at the time, committing a robbery.'),
 setup:{hour:20.5,weather:'clear'},
 stages:[
  talk('opal_reeves',`opal_reeves: Good evening, murderer. Sit where I can see your hands. The desk is new.
   clyde: Who am I supposed to have killed?
   opal_reeves: Emmett Bligh, night watchman at the Farmers Market. Tuesday, ten past ten. One witness, who saw your ears. The front page locks at midnight, and my editor is fond of ears.
   bonnie: Tuesday at ten past ten he was in Kilgore, robbing a card game.
     > any: On Tuesday at ten past ten Clyde Barrow was in Kilgore, robbing a card game.
     > clyde: Tuesday at ten past ten I was in Kilgore, robbing a card game.
     > dillinger: Tuesday at ten past ten? He was in Kilgore, sticking up a card game. I told him it was beneath him.
     > st_clair: On Tuesday at ten past ten he was in Kilgore, robbing a card game. I've seen the takings. It's not a thing one would invent.
   opal_reeves: I believe you. It's the worst alibi I have ever heard, and it still needs a witness.
   clyde: The only witness is the fella I robbed.
   opal_reeves: Then I'd be nice to him. Bring him here by midnight, sworn and sober. I'll settle for one of the two.`,
   {spawn:[who('opal_reeves','Opal Reeves','woman_town',inn('dallas_paper',1,1))],checkpoint:true,music:'explore'}),
  go(open('dallas_market',10,8),8,'Look at the Farmers Market, where the watchman died',{onFoot:true,
   spawn:[ped('sprague','worker','Gil Sprague, night foreman',open('dallas_market',13,5),'work',{essential:true}),prop('crates','crate',open('dallas_market',-14,-9)),{...ped('porters','worker','Market porter',open('dallas_market',-8,10),'work'),count:3,spread:5}],
   say:`clyde: Two days, and they've already hosed it down.
    bonnie: They have cabbages to sell.
      > any
      > if party 2`}),
  talk('sprague',`sprague: Market is shut. You newspaper?
   bonnie: The Dispatch. You're the man who saw him?
     > any
     > kelly: The Dispatch! Crime desk. You're the man who saw him?
     > ma_barker: I'm from the Dispatch, dear. I do the recipes. You're the man who saw him?
   sprague: Plain as I see you. Clyde Barrow. Great big fella. Ears like a taxi with both doors open.
   bonnie: Bigger than my photographer here?
     > any: Bigger than me?
     > dillinger: Bigger than my photographer here?
     > ma_barker: Would you say bigger than this boy here?
   sprague: Oh, a lot bigger. No offence, son.
     > any: Oh, a lot bigger. No offence, {son|ma'am}.
   clyde: None taken.
   sprague: Ten past ten, I hear the shot, I run straight to the telephone. Poor old Bligh. He'd insist on walking round.`),
  st('interact','Find the watchman\'s clock on the north dock',{at:open('dallas_market',-18,-14,{layer:'back'}),prompt:'Open the watchman\'s clock and take the paper disc',hold:2.5,checkpoint:true,
   say:`clyde: Watchman carries this round his neck. There's a key chained up at every station. He turns it, and it pricks the time in a paper disc.
    bonnie: So the boss knows he's not asleep.
      > any
      > if party 2
    clyde: So the boss knows exactly where he is. Come on. Nine stations. Let's go where he went.
      > any`}),
  st('race','Walk Emmett Bligh\'s last round. His keys are still hanging at the stations, and Sprague\'s loaders are not pleased to see you',{checkpoints:[open('dallas_market',-24,6),open('dallas_market',-12,24),open('dallas_market',10,30),open('dallas_market',28,14),open('dallas_market',30,-12)],laps:1,rivals:[],onFoot:true,timeLimit:100,failGoto:'late_round',music:'tension',checkpoint:true,
   spawn:[foe('loader_a','Night loader',open('dallas_market',20,-24),'bat',{preset:'worker',behavior:'wander'}),foe('loader_b','Night loader',open('dallas_market',36,-20),'fists',{preset:'worker',behavior:'wander'})],
   say:`bonnie: Four. Nine forty, nine fifty. Five, ten o'clock. Six, seven... Clyde, slow down. He turned the last key at ten forty-one.
     > any: Four. Nine forty, nine fifty. Five, ten o'clock. Six, seven... Slow down. He turned the last key at ten forty-one.
     > bonnie: Four. Nine forty, nine fifty. Five, ten o'clock. Six, seven... {other}, slow down. He turned the last key at ten forty-one.
    clyde: That's wrong. He was dead at ten past.
      > any
    bonnie: So who was turning the keys?
      > any
      > if party 2`}),
  st('sneak','The ninth key hangs behind a wall of cabbages. Get in behind them without the loaders seeing',{at:open('dallas_market',31,-26),radius:4,detectors:['loader_a','loader_b'],failIf:[{detected:true}],failGoto:'seen_market',spawn:[prop('guard_crate','crate',open('dallas_market',33,-28))]}),
  st('photograph','Photograph what Emmett Bligh saw at his last station',{at:open('dallas_market',33,-28),onDone:{flags:{law_market_photo:true}},
   say:`bonnie: Clyde. Since when do cabbages come in crates marked STATE GUARD?
     > any: Well, now. Since when do cabbages come in crates marked STATE GUARD?
     > bonnie: {other}. Since when do cabbages come in crates marked STATE GUARD?
    clyde: Since ten forty-one on Tuesday.
      > any`}),
  jump('to_kilgore'),
  label('late_round'),
  label('seen_market'),
  talk(null,`clyde: That's torn it. He's on the telephone, and they're nailing a tarpaulin over whatever's behind those cabbages.
     > any
    bonnie: Then somebody will have to believe a piece of paper, with nothing to look at.
     > any`,{onDone:{heat:1}}),
  label('to_kilgore'),
  go('kilgore_saloon',12,'Find the man you robbed at the Boomtown Dance Hall',{checkpoint:true,
   spawn:[who('jack_rusk','Jack Rusk','man_town',inn('kilgore_saloon',-3,-2,{layer:'back'}),{behavior:'sit'}),ped('pusher','worker','Tool-pusher',inn('kilgore_saloon',-5,-3,{layer:'back'}),'sit'),ped('lease','man_town','Lease man',inn('kilgore_saloon',-1,-4,{layer:'back'}),'sit')],
   say:`bonnie: How were you, when you robbed him?
     > any
     > if party 2
    clyde: Polite.
    bonnie: Polite helps.
      > any
      > nelson: Polite. That's your problem right there.
      > if party 2`}),
  talk('jack_rusk',`jack_rusk: Friends! Pull up a chair, Jack Rusk, Rusk Petrol... no. No! You!
   clyde: Evening, Mr. Rusk.
   jack_rusk: This man and five others robbed me on Tuesday of four thousand dollars!
   bonnie: It was one man. It was thirty-eight dollars and a ham sandwich.
     > any
     > blanche: It was one man, and it was thirty-eight dollars and a ham sandwich. He told me when he said grace.
   jack_rusk: Ma'am, I beg you, lower your voice. There's an insurance company.
     > any: I beg you, lower your voice. There's an insurance company.
   clyde: I need you to swear to a newspaper that I robbed you.
   jack_rusk: For thirty-eight dollars? With my name on it? Son, a man in oil can be crooked and he can be ruined, but he can't be small.
     > any: For thirty-eight dollars? With my name on it? {Son|Ma'am}, a man in oil can be crooked and he can be ruined, but he can't be small.`),
  pick('Four men at the next table have stopped talking.',[
   ['cards','"Deal me in. If I bust you, you ride to Dallas."','cards',{opinions:{jack_rusk:10}}],
   ['shout','Say it louder. "THIRTY-EIGHT DOLLARS, Mr. Rusk!"','shout',{opinions:{jack_rusk:-15}}]]),
  label('cards'),
  st('minigame','Clean Jack Rusk out at poker',{game:'poker',opts:{stake:10,opponents:['Jack Rusk','Tool-pusher','Lease man'],target:'bust'},music:'speakeasy',say:`jack_rusk: That's the thirty-eight dollars back, and my watch. Well, I've been to Dallas in worse company. I've been there alone.`}),
  jump('ride'),
  label('shout'),
  st('rescue','Rusk\'s creditors want to hear about the four thousand. Get him out the back',{key:'jack_rusk',at:back('kilgore_saloon',4,5),music:'chase',
   spawn:[foe('debt_a','Creditor',inn('kilgore_saloon',4,3),'bat'),foe('debt_b','Creditor',inn('kilgore_saloon',5,1),'fists'),foe('debt_c','Creditor',front('kilgore_saloon',-3,3),'bat')],failIf:[{dead:'jack_rusk'}],
   say:`debt_a: Four thousand? You told my brother you were broke!
    jack_rusk: I AM broke! It's a different four thousand!`}),
  label('ride'),
  st('escort','Drive Jack Rusk to the Dallas Dispatch before midnight',{key:'jack_rusk',at:'dallas_paper',timeLimit:540,checkpoint:true,music:'chase',
   spawn:[car('tail','ford_model_a','kilgore_field',30,{driver:'tail_a'}),foe('tail_a','Sprague\'s cousin',road('kilgore_field',30,3),'shotgun')],failIf:[{dead:'jack_rusk'}],
   say:`bonnie: Sprague telephoned the police at ten past ten. And the old man turned three more keys.
      > any
    jack_rusk: Hold on. The fella reported it half an hour before it happened?
    bonnie: And the old man just kept walking round.
      > any
      > blanche: And that poor man just kept walking round.
    clyde: There's a car behind us with no lights. Mr. Rusk, get your head down.`}),
  talk('opal_reeves',`opal_reeves: Mr. Rusk. Do you solemnly swear that this man robbed you?
   jack_rusk: I do. Thirty-eight dollars. He took the sandwich, but he left me the pickle.
   opal_reeves: And this disc. Lord. What was Emmett Bligh going to say, that was worth an appointment?
   bonnie: There's something behind those cabbages, under a tarpaulin. His last key hangs right over it.
     > any
     > st_clair: There is something behind those cabbages that is not a vegetable. His last key hangs right over it, and Mr. Bligh was a man who looked at things.`,{checkpoint:true}),
  ...recall('crates','law_market_photo','opal_reeves',`opal_reeves: And you took its picture. STATE GUARD. Those are army rifles, going out with the cabbages. Oh, Emmett. You turned the key anyway.`,`opal_reeves: And nothing to show for it but a paper saucer. I have hung a front page on less. Not much less.`),
  talk('opal_reeves',`opal_reeves: Eleven fifty-one. I can print it, or somebody can go and arrest him. If I print it first he'll read it.`),
  pick('The presses are warming up underneath your feet.',[
   ['dunning','Take the disc to Sergeant Dunning. He will have to write down why he believes you.','dunning',{flags:{law_tull_dunning:true},sympathy:4,opinions:{walt_dunning:12}}],
   ['print','Print it. Then go and stand where Sprague will run.','print',{flags:{law_tull_print:true},fame:3,opinions:{opal_reeves:15}}]]),
  label('dunning'),
  st('sneak','Reach the back step of Police Headquarters without being seen',{at:back('dallas_police',3,5),detectors:['yard_a','yard_b'],
   spawn:[cop('yard_a','Yard patrolman',back('dallas_police',-10,9),'revolver',{behavior:'wander'}),cop('yard_b','Desk officer',front('dallas_police',5,3)),who('walt_dunning','Sgt. Walt Dunning','deputy',back('dallas_police',3,3))]}),
  talk('walt_dunning',`walt_dunning: Put your hands up. No, higher, there is a window.
   clyde: I didn't kill Emmett Bligh. I was robbing somebody.
   walt_dunning: "The suspect was elsewhere, committing a different felony." I am going to have to type that. With my own name under it.
   bonnie: It has the virtue of being true.
     > any
     > blanche: It has the virtue of being true. It's about the only one it's got.
   walt_dunning: Bligh and I walked the same beat for six years. He would go back and turn a key twice if he thought he had done it carelessly. ...Ten forty-one. All right. Stay out of my way until I have finished with him.`),
  jump('four_men','law_market_photo'),
  st('eliminate','He has a paper disc, no picture, and nobody would come with him. Stand by Dunning while the loaders make up their minds. Fists',{keys:['load_a','load_b','load_c'],checkpoint:true,music:'shootout',failIf:[{dead:'walt_dunning'}],spawn:[who('walt_dunning','Sgt. Walt Dunning','deputy',open('dallas_market',11,3),{faction:'police'}),foe('load_a','Night loader',open('dallas_market',20,-6),'bat',{preset:'worker'}),foe('load_b','Night loader',open('dallas_market',22,2),'fists',{preset:'worker'}),foe('load_c','Night loader',open('dallas_market',24,-10),'bat',{preset:'worker'})],
   say:`walt_dunning: Gentlemen, this is a paper disc. I would like you to put down that hook, and look at the paper disc.`}),
  label('four_men'),
  st('photograph','Photograph the arrest for Opal',{key:'sprague',say:`sprague: It was Barrow, I tell you! I'd know him anywhere!
    walt_dunning: He is standing behind you, Mr. Sprague. He has a camera.`,
   spawn:[cop('officer','Officer',open('dallas_market',9,2)),who('walt_dunning','Sgt. Walt Dunning','deputy',open('dallas_market',11,3),{faction:'police'})],onDone:{places:{dallas_market:{guarded:true}}}}),
  ending('dunning','Gil Sprague got ninety-nine years on the evidence of a piece of paper the size of a saucer. The police report clears Clyde Barrow in one sentence, and accuses him of something else in the next.'),
  jump('done'),
  label('print'),
  st('chase','Run Sprague down before he reaches the river',{key:'sprague_car',distance:14,path:['dallas_market','dallas_station','dallas_speakeasy','hoover_camp'],music:'chase',
   spawn:[car('sprague_car','truck_flatbed','dallas_market',12,{driver:'sprague'})],failIf:[{dead:'sprague'}],say:`clyde: He's read it.
    bonnie: He moves his lips. I saw him.
      > any
      > if party 2`}),
  st('hold_up','Persuade Sprague to wait for the police',{key:'sprague',say:`sprague: You are... you're not even big!
    clyde: No, sir. I hear that a lot.`,onDone:{heat:1}}),
  ending('print','The Dispatch sold thirty thousand copies. Sprague was found tied to a street lamp with one rolled up in his mouth. The insurance company also takes the Dispatch. Jack Rusk has asked for his sandwich back.'),
  label('done')],
 rewards:{money:75,sympathy:6,fame:6,items:{camera_film:1},unlock:{flags:{law_alibi_done:true}}},
 medals:[medal('deadline','Hold the front page: under 14 minutes','time<840'),medal('sandwich','A different felony: nobody killed','noKills'),medal('paint','Mr. Rusk arrives in one piece: car above 70%','vehicleHealth>70')],
 news:{headline:'BARROW INNOCENT, WAS ROBBING SOMEBODY ELSE',body:'Clyde Barrow, sought for the murder of watchman Emmett Bligh, was eight miles away at the time, holding up an oil man, who has sworn to it. The night foreman reported the crime thirty-one minutes before it took place.'},
 epilogue:'Emmett Bligh walked nine stations a night for nineteen years. On the last night he had half an hour to live, and he used it to turn three more keys.'};

// 2. Clyde has himself arrested, Bonnie buys him, and the real judge is on the chain gang.
const costs={
 ...side('costs','Fourteen Dollars and Costs','Caldwell, September 1932',192,giver('Cumie Barrow','woman_town','barrow_station','cumie_barrow'),
  'Henry Barrow went down to Caldwell for scrap iron on Tuesday with the mule. On Thursday the mule came back.'),
 setup:{hour:11,weather:'heat'},
 stages:[
  talk('cumie_barrow',`cumie_barrow: He went Tuesday for scrap iron. This morning the mule walked in and stood at the pump like it wanted to tell me something.
   clyde: Mules don't leave Daddy. Daddy barely leaves mules.
     > any: Mules don't leave Henry Barrow. Henry Barrow barely leaves mules.
     > clyde: Mules don't leave Daddy. Daddy barely leaves mules.
     > buck: That mule wouldn't leave Daddy for a field of oats. I ought to know. I tried to sell it once.
   cumie_barrow: There was a paper in the collar. Read it to me. I read it already. I want to hear if it's as foolish out loud.
   bonnie: "Vagrancy. Fourteen dollars and costs, or forty days' labour. H. Tibbs, Justice of the Peace."
     > any
     > st_clair: "Vagrancy. Fourteen dollars and costs, or forty days' labour. H. Tibbs, Justice of the Peace." He's spelled "vagrancy" two ways.
   cumie_barrow: Vagrancy. He's fifty-eight years old and he owns a filling station. You fetch him, Clyde. And don't shoot anybody at a cotton gin, they're poor people.
     > any: Vagrancy. He's fifty-eight years old and he owns a filling station. You fetch him home. And don't shoot anybody at a cotton gin, they're poor people.`,
   {spawn:[who('cumie_barrow','Cumie Barrow','woman_town',front('barrow_station',2,3)),prop('trough','water_trough',back('barrow_station',5,4))],checkpoint:true}),
  go(open('cotton_gin',34,30),14,'Drive to the crossroads by the Caldwell gin',{inVehicle:true,
   say:`bonnie: In August he was a man with a mule. In September he's a vagrant.
     > any
     > floyd: In August he was a man with a mule. In September he's a vagrant. That's just cotton coming in.
    clyde: Cotton is open. They need hands. So the law goes out and finds some.
      > any
      > floyd: Cotton's open, and they're short of hands. I been found that way, back home.
      > if party 2
    bonnie: And how do we get in?
      > any
      > if party 2
    clyde: I'm going to be arrested.
      > any: Somebody's going to be arrested.
      > clyde: I'm going to be arrested.
      > dillinger: I'll get arrested. I've got the knack.
    bonnie: By an idiot, I hope.
      > any: By an idiot, let's hope.
      > ma_barker: Then stand up straight, or they'll think you're good for something.
      > if party 2
    clyde: I'll hold out for one.
      > any: Hold out for one.
      > if party 2`}),
  {type:'switch',to:'clyde'},
  st('goto','Leave the car and your gun with Bonnie. Loiter',{at:open('cotton_gin',22,24),radius:5,onFoot:true,checkpoint:true,spawn:[cop('renfro','Deputy Cass Renfro',open('cotton_gin',18,20),'shotgun',{essential:true})]}),
  talk('renfro',`renfro: You there. You got any money?
   clyde: No, sir.
     > any
     > as: smith
   renfro: You got any work?
   clyde: No, sir.
     > any
     > as: smith
   renfro: You're about to be cured of one of those. What's your name?
   clyde: Smith.
     > any
     > dillinger: Smith. It's an old family.
     > nelson: Smith. You want to make something of it?
     > kelly: M... Smith. Just Smith.
     > as: smith
   renfro: That's nine Smiths this week. Your mama must be a tired woman.`),
  cut('The Honorable Homer Tibbs',[
   shot('cotton_gin',[14,3,20],'cotton_gin',4,`tibbs: Court is in session. Somebody get that chicken off the scale.`,{to:[-4,0,-3]}),
   shot('@tibbs',[1.4,1.6,3],'@tibbs',6,`tibbs: Smith. Vagrancy. Fourteen dollars and costs. The costs is the food, and the fourteen dollars is the principle of the thing.
    clyde: What if I had fourteen dollars?
      > any
      > dillinger: And if a fellow had fourteen dollars?
      > as: smith
    tibbs: Then you would not be a vagrant, and it would be nineteen, for lying.`,{near:'cotton_gin',fov:32})],
   {spawn:[ped('tibbs','banker','Homer Tibbs, J.P.',open('cotton_gin',4,16),'sit',{essential:true}),prop('scale','cotton_scale',open('cotton_gin',2,18)),cop('gin_a','Gin guard',open('cotton_gin',-14,12),'shotgun'),cop('gin_b','Gin guard',open('cotton_gin',12,-14),'rifle'),
     who('henry_barrow','Henry Barrow','worker',open('cotton_gin',-20,-14),{behavior:'work'}),ped('strait','drifter','Ezekiel Strait',open('cotton_gin',-23,-12),'work',{essential:true}),{...ped('hands','drifter','Forty-day man',open('cotton_gin',-26,-16),'work'),count:5,spread:6}]}),
  st('race','Drag cotton sacks from the scale to the seed house and back, slowly enough to be a poor worker, until you are beside Henry Barrow',{checkpoints:[open('cotton_gin',2,16),open('cotton_gin',-16,-8),open('cotton_gin',2,16),open('cotton_gin',-18,-12)],laps:1,rivals:[],onFoot:true,say:`renfro: Bend your back, Smith!
    clyde: Which one of us?
      > any
      > nelson: WHICH one?
      > as: smith`}),
  talk('henry_barrow',`henry_barrow: Son, you're supposed to be hiding from these people.
    > any: You're Clyde's friend. He's supposed to be hiding from these people, and so are you.
    > clyde: Son, you're supposed to be hiding from these people.
    > bonnie: Bonnie, you're supposed to be hiding from these people.
    > buck: Son, you're supposed to be hiding from these people.
   clyde: I came to get you out.
     > any: Mrs. Barrow sent us to get you out.
     > clyde: I came to get you out.
     > buck: Mama sent me. She's got a list. You're on it.
     > as: smith
   henry_barrow: That's kind. Did the mule get home?
   clyde: The mule is fine, Daddy.
     > any: The mule is fine.
     > clyde: The mule is fine, Daddy.
     > buck: The mule's fine, Daddy. She's fatter than Mama lets me say.
     > as: smith
   henry_barrow: I can't just walk off. There's a dozen of us chained in that shed at night. And that fella there says he's the judge.
   strait: I am the judge. Ezekiel Strait. I beat Homer Tibbs in the election of 1930 by thirty-one votes. I was arrested for vagrancy walking to my own swearing-in.
   clyde: That was two years ago.
     > any
     > floyd: That's two years ago, Judge.
   strait: I have appealed to the Justice of the Peace.`,{checkpoint:true}),
  {type:'switch',to:'bonnie'},
  go(open('cotton_gin',6,20),6,'Noon. Widow Hargrove has come to hire some labour',{onFoot:true,say:`bonnie: Black hat. Good gloves. Bored to death. All right.
    > any
    > kelly: Black hat. Cigar. A man of property. I was BORN for this.
    > ma_barker: Black hat. My good gloves. I've buried better farmers than this one. All right.
    > st_clair: Black hat. Good gloves. I don't have to act bored, I've seen the place.
    > as: widow`}),
  talk('tibbs',`bonnie: I understand one can take a man off your hands, if one pays the fine.
    > any: I understand one can take a hand off you, if one pays the fine.
    > as: widow
   tibbs: Yes, ma'am! Finest vagrants in the county. What is he for?
     > any: Yes, indeed! Finest vagrants in the county. What is {he|she} for?
     > as: smith
   bonnie: Fences. What about the short one, with the ears?
     > any
     > st_clair: Fences. I'll have the short one, with the ears. I'm told they hear better.
     > as: widow
   tibbs: Smith? I will be honest with you, he walks funny. He is two toes shy of a pair.
     > any: Smith? I will be honest with you, {he|she} walks funny, and {he|she} looks at you.
     > clyde: Smith? I will be honest with you, he walks funny. He is two toes shy of a pair.
     > as: smith
   clyde: I'm standing right here.
     > any
     > as: smith
   tibbs: And he talks.
     > any: And {he|she} talks.
     > as: smith`),
  pick('Tibbs has opened the cash box. There is an official-looking paper under the change.',[
   ['one','"Nine dollars. I wouldn\'t go higher for a limp."','one',{money:-9}],
   ['pair','"Fourteen, and I\'ll take the old man as well. He looks as if he knows mules."','pair',{money:-14,flags:{law_henry_bought:true}}]]),
  label('one'),
  talk('tibbs',`tibbs: Sold! Nine dollars. He is yours for forty days, and if he dies, that is considered a completed sentence.
    > any: Sold! Nine dollars. {He|She} is yours for forty days, and if {he|she} dies, that is considered a completed sentence.
    > as: smith
   bonnie: Come along, Smith. Don't slouch.
     > any
     > ma_barker: Come along, Smith. Pick your feet up. What did I say about slouching?
     > as: widow
   clyde: I'm going to hear about this until I'm ninety.
     > any
     > as: smith
     > if party 2`),
  jump('night'),
  label('pair'),
  talk('henry_barrow',`tibbs: Sold! The pair! And I will throw in his hat.
    > any: Sold! The pair! And I will throw in the old man's hat.
   henry_barrow: Fourteen dollars. Clyde, that's more than I gave for the truck.
     > any: Fourteen dollars. That's more than I gave for the truck.
   bonnie: Hush, Mr. Barrow. You're livestock.
     > any
     > as: widow`),
  label('night'),
  {type:'switch',to:'clyde'},
  st('wait','Haul sacks with the other Smiths until the lamps go out in the gin office',{seconds:12,hour:20.8,music:'sorrow',say:`Mr. Smith, picker: Don't fill it so full. They only bring a bigger one.
    clyde: Which Smith are you?
      > any
      > as: smith
    Mr. Smith, picker: I'm the one from March.`}),
  st('collect','The last sacks of the day go on the scale outside Tibbs\'s office, by lantern, and the guards count them in. Nobody counts what is under a sack. Three more, Smith, and stay on the dark side of the scale',{keys:['ls_a','ls_b','ls_c'],checkpoint:true,music:'tension',spawn:[thing('ls_a',open('cotton_gin',20,14),'Full sack','cotton_bale'),thing('ls_b',open('cotton_gin',16,-2),'Full sack','cotton_bale'),thing('ls_c',open('cotton_gin',8,-8,{layer:'back'}),'Full sack. Somebody has written "Smith" on it','cotton_bale')],say:`bonnie: You owe me money, Smith.
     > any
     > st_clair: That's nine dollars, Smith. I'll want it back at six per cent.
     > as: widow
     > if party 2
    clyde: Hush.
      > any
      > as: smith
      > if party 2
    bonnie: Fences don't mend themselves, Smith.
      > any
      > as: widow
      > if party 2`}),
  st('minigame','Open the cash box',{game:'lockpick',opts:{difficulty:2,label:'Tibbs\'s cash box'}}),
  st('collect','Take the certificate',{keys:['certificate'],spawn:[thing('certificate',open('cotton_gin',7,-7,{layer:'back'}),'Certificate of Election, 1930: Ezekiel Strait, Justice of the Peace')],
   say:`clyde: He kept it. Two years he's had it under the small change.
     > any
     > dillinger: He kept it. Two years he's had it under the small change. I'd have eaten it.
    bonnie: Folks always keep the thing that'll hang them. It's flattering.
      > any
      > st_clair: They always keep the paper that will hang them. I've never understood it. I've lived on it.
      > if party 2`}),
  pick('There are twelve men in the shed, and court sits again at eight.',[
   ['swear','Wait for court. Swear the judge in, in front of everybody.','swear',{flags:{law_strait_judge:true},sympathy:7}],
   ['burn','No more court. Burn the docket and drive them all out tonight.','burn',{flags:{law_tibbs_burned:true},heat:2,sympathy:4}]],{checkpoint:true}),
  label('swear'),
  st('hold_up','Interrupt the session',{key:'tibbs',say:`tibbs: Smith! You are not due for thirty-nine days!
    clyde: I brought you a judge.
      > any: There's a judge here for you.
      > clyde: I brought you a judge.
      > as: smith`}),
  st('escort','An oath counts when the whole of it has been said, in front of the people. The people are at the cotton scale, forty yards off, and gin riders are coming in with guns. Walk the judge there while he reads, and keep yourselves round him',{key:'strait',at:open('cotton_gin',26,18),timeLimit:95,checkpoint:true,music:'tension',failIf:[{dead:'strait'}],onFail:{heat:1.5},
   spawn:[ped('pickers','farmer','Mr. Smith, picker',open('cotton_gin',28,20),'idle',{count:7,spread:6}),cop('rider_a','Gin rider',open('cotton_gin',40,34),'rifle'),cop('rider_b','Gin rider',open('cotton_gin',46,28),'revolver')],
   say:`strait: "I, Ezekiel Strait, do solemnly swear..."
    henry_barrow: Read faster, Judge!
    strait: Sir, I have waited two years. I intend to enjoy it! "...the duties of the office..."
    rider_a: Do we shoot him, or let him finish?
    pickers_0: Take your hat off, son. That's an oath.`}),
  talk('strait',`strait: Homer Tibbs. Have you any money?
   tibbs: Not on me!
   strait: Have you any work?
   tibbs: I... not as of just now.
   strait: Vagrancy. Fourteen dollars and costs. Mr. Barrow, kindly find him a sack.`),
  ending('strait','Judge Strait released twelve men before breakfast and fined himself a dollar for wearing prison trousers on the bench. Homer Tibbs picked four hundred pounds in forty days, which the other hands consider poor.'),
  jump('done'),
  label('burn'),
  st('interact','Burn the docket',{at:open('cotton_gin',7,-7,{layer:'back'}),prompt:'Put a match to Tibbs\'s docket',hold:2,onDone:{places:{cotton_gin:{guarded:true}}},say:`clyde: Every Smith in Texas just went free.
    > any
    > floyd: That's every Smith in Texas gone free. I'd like to have done that with a bank.`}),
  st('steal','Take the cotton truck, with twelve men under the tarpaulin',{vehicle:'gin_truck',deliver:'sharecropper_row',music:'chase',spawn:[car('gin_truck','truck_flatbed','cotton_gin',8,{locked:false})],failIf:[{vehicleDestroyed:'gin_truck'}],
   say:`henry_barrow: Mind the ruts. There's a judge back here.
    strait: There is not. There is a vagrant. But he has a certificate now.`}),
  talk(null,`Gin deputy: Pull over! In the name of Judge Tibbs!
   strait: On what docket?
   Gin deputy: ...It got burned.
   strait: Then who is paying you for the night?
   Gin deputy: ...Well, now. Nobody, I guess.
   strait: Sharecropper Row is a mile on. They are hiring. Good night.`),
  ending('burn','With no docket there were no debts, and with no debts there were no hands. The cotton stood in the field until the pickers named a price. Tibbs still calls himself judge, mostly to the chicken.'),
  label('done')],
 rewards:{money:60,sympathy:7,fame:3,items:{red_beans:1},unlock:{flags:{law_costs_done:true}}},
 medals:[medal('smith','Nobody\'s vagrant: under 14 minutes','time<840'),medal('poor','"They are poor people": nobody killed','noKills'),medal('hide','A completed sentence: take no damage','noDamage')],
 news:{headline:'CALDWELL HAS TWO JUDGES, ONE OF THEM PICKING COTTON',body:'A dispute over the 1930 election of a Justice of the Peace was reopened this week. The missing certificate was found in the possession of the losing candidate, beneath seventy cents in change.'},
 epilogue:'Henry Barrow never did get the scrap iron. The mule would not go past the Caldwell turning again as long as it lived.'};

// 3. Clyde's fingerprints are about to be filed in Washington. So are the captain's, if somebody is careless with envelopes.
const prints={
 ...side('prints','Whorls and Loops','Dallas, December 1932',285,giver('Marco Bellini','man_town','dallas_cafe','marco_bellini'),
  'A man has come from Washington with an ink pad. After tonight\'s mail, no name Clyde gives will ever be any good again. Marco Bellini has an idea, and a dirty glass.'),
 setup:{hour:18,weather:'rain'},
 stages:[
  talk('marco_bellini',`marco_bellini: Three years Captain Teller eats my veal, and pays with a wink. Today he brings a guest. A little man from Washington, with an ink pad and a card with your name on it!
    > any: Three years Captain Teller eats my veal, and pays with a wink. Today he brings a guest. A little man from Washington, with an ink pad and a card with Clyde Barrow's name on it!
    > clyde: Three years Captain Teller eats my veal, and pays with a wink. Today he brings a guest. A little man from Washington, with an ink pad and a card with your name on it!
   clyde: They took my prints at Waco in 1930. What of it?
     > any: They took his prints at Waco in 1930. What of it?
     > clyde: They took my prints at Waco in 1930. What of it?
     > dillinger: They took mine in Indiana. I asked if I could keep a copy.
   marco_bellini: Waco keeps them in a shoe box. This Mr. Hoover keeps them in a cabinet! You say Smith in Kansas, you say Jones in Ohio, the finger says Barrow.
     > any: Waco keeps them in a shoe box. This Mr. Hoover keeps them in a cabinet! A man can say Smith in Kansas, he can say Jones in Ohio, the finger says Barrow.
   bonnie: When does it go?
     > any
     > dillinger: When does the card go east?
   marco_bellini: The mail train, nine-forty tonight. So I think: I wash many glasses. This one I did not wash. The Captain's. Look what a beautiful thumb.
   bonnie: Marco. That's the wickedest thing you have ever thought.
     > any
     > st_clair: Marco, that is wicked. If I'd had you in Harlem, I'd have retired by now.
   marco_bellini: Three years of veal, signorina.
     > any: Three years of veal, my friend.`,
   {spawn:[who('marco_bellini','Marco Bellini','man_town',inn('dallas_cafe',1,1))],checkpoint:true,music:'explore'}),
  ...recall('book','bounty_book_judge','marco_bellini',`marco_bellini: Since that business with the receipt book he has been nervous. A nervous man, he orders the veal twice.`),
  st('follow','Follow the man from Washington at a respectful distance',{key:'whipple',path:[road('dallas_guns',-20,6),front('dallas_speakeasy',2,4)],min:6,max:45,
   spawn:[ped('whipple','man_town','Mr. Clarence Whipple',front('dallas_guns',0,4),'follow',{essential:true,outfit:'raincoat'})],
   say:`clyde: He looked both ways. On a sidewalk.
     > any
     > dillinger: He looked both ways. On a sidewalk. That's a federal man.
    bonnie: He's got the satchel on a string round his neck, like a mitten.
      > any
      > blanche: He's got the satchel on a string round his neck, like a mitten. Somebody loves that man.
      > if party 2`}),
  talk('whipple',`bonnie: Is this seat taken? You look like a man whose soup has been unkind to him.
    > any
    > floyd: This seat took, mister? You look about as low as that soup.
    > ma_barker: You're not eating that soup. What's the matter with you? Move over.
    > as: friend
   whipple: I do not drink. I came in because I was nervous, and now I am nervous in here. Clarence Whipple, Identification Division. I should not have said that.
   bonnie: You have said it beautifully.
     > any
     > ma_barker: You said it very nicely, dear.
     > as: friend
   whipple: Miss, may I ask a hypothetical? Suppose there were six bail envelopes in the police property room, all of them empty. And suppose one dusted them, and every thumb was the captain's.
     > any: May I ask a hypothetical? Suppose there were six bail envelopes in the police property room, all of them empty. And suppose one dusted them, and every thumb was the captain's.
   bonnie: Who have you told?
     > any
     > ma_barker: And who did you go and tell?
     > as: friend
   whipple: The captain. That was my error. He patted my cheek.
   bonnie: Mr. Whipple, what if his card went into the wrong envelope?
     > any
     > st_clair: Mr. Whipple, suppose a card were to go into the wrong envelope. Hypothetically. I like that word of yours.
     > as: friend
   whipple: I could not possibly falsify a federal record! ...I do, however, sneeze.`,{checkpoint:true,music:'speakeasy'}),
  st('collect','Mr. Whipple needs all ten. The captain is in Moses Tate\'s chair this minute, with a hot towel over his face. The gold mug is on the shelf beside his ear, his cigar case is in the coat on the hook, and he has brought his own champagne. Take the captain, one finger at a time',{keys:['mug','case','bottle'],timeLimit:80,failGoto:'towel',checkpoint:true,music:'tension',
   spawn:[thing('mug',inn('dallas_barber',2,-2),'Shaving mug, "R. TELLER" in gold'),thing('case',inn('dallas_barber',-3,2),'The captain\'s cigar case, both thumbs'),thing('bottle',inn('dallas_barber',3,1),'Champagne bottle. He held it by the neck'),who('moses_tate','Moses Tate','man_town',inn('dallas_barber',0,1)),who('roy_teller','Captain Roy Teller','deputy',inn('dallas_barber',1,-1),{behavior:'sit'})],
   say:`roy_teller: (Under the towel.) Who's that come in?
    moses_tate: Nobody, Captain. That is a draft. Chin up. I would not move, I am at the throat.
    roy_teller: It's a heavy damn draft.
    moses_tate: The gold mug is on the shelf, if anybody were looking for it. By the handle. I was speaking to the draft, Captain.
    clyde: (Whispers.) I've stolen a lot of things. I never stole a man's fingers before.
      > any: (Whispers.) There's a lot of things to steal in this world. Nobody ever stole a man's fingers before.
      > dillinger: (Whispers.) I've lifted wallets, bank drawers, and a sheriff's car. I never lifted a fellow's fingers.`}),
  jump('mugged'),
  label('towel'),
  st('collect','The towel is coming off. Take what you came for, and go',{keys:['mug','case','bottle'],heat:1.5,music:'chase',say:`roy_teller: I know that back! Moses! Get this thing off my face!
    moses_tate: One moment, Captain. It has gone cold. Allow me to fetch you another. (He claps a second towel over the first.)`}),
  label('mugged'),
  st('escort','Walk Mr. Whipple and the glassware to the back of Union Terminal',{key:'whipple',at:back('dallas_station',6,5),failIf:[{dead:'whipple'}],
   spawn:[cop('mail_a','Railway guard',inn('dallas_station',-6,-2)),cop('mail_b','Railway guard',back('dallas_station',-9,6),'shotgun',{behavior:'wander'})]}),
  talk('whipple',`whipple: Powder, tape, press. There. A lovely tented arch. In the name of Clyde Champion Barrow, height five foot six. One for Washington, and a copy for every station down the line. The nine-forty throws them off in a bag as it goes by.
   clyde: That man is six foot one.
     > any
     > nelson: That guy's six foot ONE. I notice things like that.
   whipple: The file is very clear that he is five foot six. I am going to stand here now and have something in my eye.`),
  st('collect','The nine-forty is loading, and the railway men are throwing sacks as fast as they can catch them. Take off your coat, and catch. In at the mail room door with the third one, and stay in',{keys:['rm_a','rm_b','rm_c'],timeLimit:120,checkpoint:true,music:'tension',onFail:{heat:1},spawn:[thing('rm_a',back('dallas_station',4,6),'Mail sack, ST. LOUIS'),thing('rm_b',back('dallas_station',-2,7),'Mail sack, CHICAGO'),thing('rm_c',inn('dallas_station',-8,-5,{layer:'back'}),'Mail sack, WASHINGTON')],say:`mail_a: You're not Eddie.
    clyde: Eddie's sick.
      > any
    mail_a: He OUGHT to be. Catch!`}),
  st('interact','Swap the envelopes before the nine-forty leaves',{at:inn('dallas_station',-8,-5,{layer:'back'}),prompt:'Change one card for another',hold:3,say:`clyde: So long, Clyde Barrow. You've put on weight.
    > any`}),
  cut('The nine-forty, going by',[
   shot('hot_springs',[18,5,26],'hot_springs',4,`bonnie: There goes the bag. That's Hot Springs has its card. And the captain drove up here straight from the barber's chair, to take the waters. For his nerves.
     > any
     > st_clair: There goes the mailbag. Hot Springs has its card. And the captain drove up here straight from the barber's chair, to take the waters, for his nerves. I had it from the maid.
    clyde: Who with?
      > any
      > if party 2
    bonnie: Somebody else's nerves.
      > any
      > ma_barker: With somebody who isn't Mrs. Teller.
      > if party 2`,{to:[-5,0,-3]}),
   shot('hot_springs',[5,2,12],'hot_springs',5,`bonnie: He signed the register as John Smith. Honestly, Clyde. It's an epidemic.
     > any: He signed the register as John Smith. Honestly. It's an epidemic.
     > bonnie: He signed the register as John Smith. Honestly, {other}. It's an epidemic.`,{fov:34})],{weather:'clear',checkpoint:true}),
  talk('attendant',`attendant: You're late. You're the new people? Towels to the steam room, uniforms to pressing. That one there, the big fella. Three hours he's been in. He says he's a Smith.
   bonnie: Which uniform is Mr. Smith's?
     > any
   attendant: Number nine. With the gold on. Get the crease in it. He was very particular about the crease.`,{objective:'The bathhouse is short of staff. There is a pile of white jackets by the door',checkpoint:true,music:'town',spawn:[cop('attendant','Bath attendant',inn('hot_springs',1,2),undefined,{preset:'man_town',faction:'guard',behavior:'wander'}),who('roy_teller','Captain Roy Teller','deputy',inn('hot_springs',-3,-3),{outfit:'towel',behavior:'sit'}),thing('trousers',inn('hot_springs',5,-4),'A captain\'s uniform, folded','uniform'),thing('shield',inn('hot_springs',6,-3),'Badge and papers of Captain R. Teller')]}),
  st('collect','Leave him nothing that says who he is',{keys:['trousers','shield'],say:`clyde: He's got his name sewn in his drawers.
     > any
     > kelly: He's got his name sewn in his drawers. That's... is that expensive?
    bonnie: Leave him those. We're not animals.
      > any
      > ma_barker: Then leave him those. It's December.`}),
  go(front('hot_springs',9,4),7,'Reach the telephone outside the bathhouse',{checkpoint:true,
   spawn:[prop('booth','telephone_booth',front('hot_springs',9,4)),cop('farris','Constable Dub Farris',front('hot_springs',-9,4),'revolver',{essential:true})]}),
  talk(null,`bonnie: Constable? I'm just a frightened woman. There's a man in your steam room who says his name is Smith, and I believe he's Clyde Barrow. He's very big. He may tell you he's a policeman.
    > any: Constable? I'm only a frightened guest. There's a man in your steam room who says his name is Smith, and I believe he's Clyde Barrow. He's very big. He may tell you he's a policeman.
    > kelly: Constable? I'm nobody. I'm a frightened nobody. There's a man in your steam room who says his name is Smith, and I believe he's Clyde Barrow. He's very big. He may tell you he's a policeman.
    > ma_barker: Constable? I'm an old woman, and I'm all of a shake. There's a man in your steam room who says his name is Smith, and I believe he's Clyde Barrow. He's very big. He may tell you he's a policeman.
   clyde: Tell him I'm dangerous.
     > any: Tell him he's dangerous.
     > clyde: Tell him I'm dangerous.
     > if party 2
   bonnie: He's not as dangerous as he thinks.
     > any
     > if party 2`),
  st('chase','The captain has come out of the steam at a run, in one towel, and he has seen you. Head him off toward the constable',{key:'roy_teller',distance:7,path:[front('hot_springs',14,16),road('hot_springs',40,2),road('hot_springs',-20,2),front('hot_springs',-10,8)],music:'chase',checkpoint:true,
   spawn:[who('roy_teller','Captain Roy Teller','deputy',front('hot_springs',2,3),{outfit:'towel'})],
   say:`roy_teller: STOP THAT PERSON! That's my BADGE! I am a CAPTAIN of POLICE!
    clyde: Cover yourself up, mister! There's ladies!
      > any
      > nelson: Nice legs, Captain! Pick 'em UP!
    farris: (Blowing a whistle.) There he goes! Lord, he IS big!`}),
  st('photograph','Photograph the arrest of the notorious Clyde Barrow',{key:'roy_teller',
   say:`roy_teller: Get your hands off me! I'm a captain of police!
    farris: That's what she said you'd say. Where's your badge? No? Then give me the thumb. ...Whorl, whorl, tented arch. It's him, boys.
      > any: That's what the telephone said you'd say. Where's your badge? No? Then give me the thumb. ...Whorl, whorl, tented arch. It's him, boys.
    roy_teller: Barrow is five foot six! He has two toes missing!
    farris: Take off his slipper. Well, I'll be. He's had them sewn back on.`}),
  talk('marco_bellini',`marco_bellini: They will keep him three days, in a cell with a man who sings! Sergeant Dunning, he will run the whole police station! Nobody will be hit! People will come in to look!
   bonnie: Then why the face?
     > any
     > ma_barker: Then what's that face for?
   marco_bellini: Washington has telephoned. Who has mixed the cards? They have the little man in a room already. He says he sneezed. He will lose his position, maybe more. He has a mother.
   clyde: How would they know it wasn't him?
     > any
     > nelson: So who's to say it WASN'T him?
   marco_bellini: If somebody else said so. Somebody who could sign it.`,{checkpoint:true,music:'sorrow'}),
  pick('There is an ink pad on the counter. Nobody has said what it is for.',[
   ['ink','Ink all ten fingers and sign it. "He never touched it. I did. Clyde Barrow."','ink',{flags:{law_whipple_saved:true},sympathy:8,opinions:{marco_bellini:15}}],
   ['clean','Leave the pad shut. You spent the whole day getting clear of that card.','clean',{flags:{law_whipple_ruined:true},sympathy:-5,opinions:{marco_bellini:-10}}]]),
  label('ink'),
  st('deliver','Post the card at Union Terminal',{item:'ink_card',at:'dallas_station',spawn:[thing('ink_card',inn('dallas_cafe',1,2),'Ten fingers and a signature')],
   say:`bonnie: You know what you've just done.
     > any
     > if party 2
    clyde: I know. It was a nice morning.
      > any
      > clyde: I know. It was a nice morning.
      > if party 2`}),
  ending('ink','Washington now has the only fingerprint card in its files that was volunteered. Mr. Whipple was found blameless, and moved to a different department, where there would be less to sneeze at.'),
  jump('done'),
  label('clean'),
  talk(null,`bonnie: He bought me a ginger ale, Clyde.
    > any: He bought somebody a ginger ale tonight. That's all he ever did to anybody.
    > bonnie: He bought me a ginger ale, {other}.
    > ma_barker: He bought me a ginger ale. He'd saved up for it.
    > as: friend
   clyde: I know he did.
     > any
     > if party 2`),
  ending('clean','For a few more months there was no such person as Clyde Barrow, as far as Washington could prove. Mr. Whipple lost his desk and his pension, and was moved to a department nobody would tell him the name of.'),
  label('done')],
 rewards:{money:90,sympathy:3,fame:5,items:{gold_watch:1},unlock:{flags:{law_prints_done:true}}},
 medals:[medal('sneeze','Bless you: finish without being detected','stealth'),medal('train','The nine-forty: under 17 minutes','time<1020'),medal('clean','No blood on the glassware: nobody killed','noKills')],
 news:{headline:'POLICE CAPTAIN ARRESTED AS CLYDE BARROW',body:'Captain Roy Teller of Dallas is in the Hot Springs jail, and is likely to be there until Friday. Constable Farris defends the arrest. "The fingers matched. If he is not Barrow, then I would like to know what he was doing on Barrow\'s card."'},
 epilogue:'The captain pays for his veal now. He wipes the glass before he goes.'};

// 4. A penny auction, a hired bidder, and a proud man who bids against his own friends.
const penny={
 ...side('penny','Eleven Cents','Boise City, February 1933',350,giver('Clem Yoder','man_town','boise_store','clem_yoder'),
  'The sheriff is selling Anders Nygaard\'s farm in the street at noon. Every neighbor in the county means to bid a penny. Somebody has hired a man who means to bid a dollar.'),
 setup:{hour:9.5,weather:'cloudy'},
 stages:[
  talk('clem_yoder',`clem_yoder: Bank wants nine hundred dollars. Sheriff Haskett sells Anders up at noon, plow, cows, stove, all of it. So we talked. When he says what am I bid, somebody is going to say one cent.
   clyde: And nobody says two.
     > any
     > floyd: And nobody says two. I wish we'd thought of that, back home.
   clem_yoder: Nobody from here. Hattie hung a rope on the lamp post outside the bank. She says it's for decoration.
   bonnie: Then what do you need with us?
     > any
     > nelson: So what do you need ME for?
   clem_yoder: Haskett gets a tenth of what it brings, so he's sent off to Amarillo for a bidder. Fella called Prentiss Gage. Comes up the Enid road in a Packard about eleven. We're farmers. We don't know how to make a man late.
   bonnie: Oh, Clem. We make everybody late.
     > any
     > dillinger: Mr. Yoder, I've made trains late.
     > nelson: Late? How late? Like Thursday?`,
   {spawn:[who('clem_yoder','Clem Yoder','man_town',front('boise_store',2,3))],checkpoint:true,music:'explore'}),
  st('interact','Turn the signpost on the Enid road',{at:road('enid_armory',-60,7),prompt:'Swing the sign round until Boise City is somewhere else',hold:3,spawn:[prop('sign','fence_post',road('enid_armory',-60,7))],
   say:`clyde: Boise City, nine miles. That way.
     > any
     > floyd: There. Boise City, nine miles. That way. I hate to lie to a road.
    bonnie: What's really that way?
      > any
      > nelson: What's out there?
      > if party 2
    clyde: A radio mast and a great deal of Oklahoma.
      > any
      > floyd: A radio mast and a great deal of Oklahoma. He'll like it. It's quiet.
      > if party 2`}),
  st('wait','Wait beside the road and look local',{seconds:12,spawn:[ped('gage','banker','Prentiss Gage',road('enid_armory',-90,3),'drive',{essential:true}),car('gage_car','packard','enid_armory',-90,{driver:'gage',color:0x1b1f2a})],
   say:`bonnie: Chew something.
     > any
     > floyd: You want to look local? Chew something. And don't look at the car.
     > if party 2
    clyde: I haven't got anything.
      > any
      > kelly: Is this right? I went to agricultural college. I ought to be able to lean.
      > if party 2
    bonnie: That's what local looks like.
      > any
      > if party 2`}),
  talk('gage',`gage: You, sir. This sign says Boise City is due north, and the sun says it is a liar.
    > any: You there. This sign says Boise City is due north, and the sun says it is a liar.
   clyde: Sign has been wrong since the wind.
     > any
     > floyd: Sign's been wrong since the wind, mister. Sun, too, some days.
   gage: I am expected at noon. I am a professional. Do you know what that means?
   bonnie: That they couldn't find anybody who would do it for nothing.
     > any
     > ma_barker: It means that nobody you know would do it for nothing.
     > st_clair: It means somebody else keeps the property. I've used professionals.
   gage: ...It means I do not get lost, madam. I bid on nine farms last month. One develops a shell.
     > any: ...It means I do not get lost. I bid on nine farms last month. One develops a shell.`),
  pick('Mr. Gage has a full tank, a roll of banknotes, and fifty minutes.',[
   ['ride','Bonnie asks for a lift, and gives directions','ride',{}],
   ['take','Take the Packard. He can walk, it is a nice shell','take',{heat:.5,flags:{law_gage_walked:true}}]]),
  label('ride'),
  {type:'switch',to:'bonnie'},
  st('minigame','Keep Mr. Gage interested until his radiator boils',{game:'poem',opts:{difficulty:2,title:'The Nine Farms of Mr. Gage',lines:['There once was a man with a number to say','Who bid upon sorrow at five cents a day','He bought up the cradle, the plow and the bed','And could not find a soul to tell what he had said']},
   say:`gage: Is that... is that about somebody?
    bonnie: It's about a shell. Left here. No, the other left.
      > any`}),
  jump('sale'),
  label('take'),
  st('steal','Take the bidder\'s Packard into Boise City',{vehicle:'gage_car',deliver:road('boise_hotel',8,4),say:`gage: That is my car! I am a professional!
    clyde: So am I!
      > any: So are we!
      > dillinger: So am I, sport!`}),
  label('sale'),
  go(front('boise_bank',-5,9),8,'Stand with the crowd outside the bank before noon',{onFoot:true,checkpoint:true,
   spawn:[ped('stroud','deputy','Sheriff Virgil Haskett',front('boise_bank',0,3),'idle',{faction:'police',essential:true,weapon:'revolver'}),ped('lindqvist','farmer','Anders Nygaard',front('boise_bank',-8,6),'idle',{essential:true}),who('hattie_yoder','Hattie Yoder','woman_town',front('boise_bank',-4,8)),
    {...ped('neighbors','farmer','Neighbor',front('boise_bank',4,11),'idle'),count:9,spread:7},cop('tough_a','Special deputy',front('boise_bank',6,3),'bat'),cop('tough_b','Special deputy',front('boise_bank',9,4),'shotgun'),
    prop('stove','crate',front('boise_bank',-11,5)),prop('trough','water_trough',front('boise_bank',-14,7)),{key:'tractor',type:'vehicle',model:'tractor',at:front('boise_bank',12,9),heading:0,locked:true}],
   say:`bonnie: They've put his bed in the street, Clyde. It has still got the quilt on.
     > any: They've put his bed in the street. It has still got the quilt on.
     > bonnie: They've put his bed in the street, {other}. It has still got the quilt on.
     > blanche: They've put his bed out in the street. It's still made. Somebody made it this morning.
    clyde: Is that rope going to stay up there?
      > any
      > nelson: You leaving that rope up there? No, I like it. I'm just asking.
    hattie_yoder: It's a perfectly ordinary rope.`}),
  ...recall('vogel','dust_vogel_saved','hattie_yoder',`hattie_yoder: Minna Vogel is here, front row. They tried it on her with a willow stick last fall. She walked in six miles to bid a penny on that man's stove.`),
  st('interact','Haskett did not trust to one bidder. There are two men in this crowd with clean boots. Find the first, before the hammer',{key:'boots_a',prompt:'Stand very close behind him',hold:1.5,timeLimit:80,failGoto:'boots_bid',music:'tension',checkpoint:true,
   spawn:[ped('boots_a','man_town','Man with clean boots',front('boise_bank',14,14),'idle',{essential:true}),ped('boots_b','man_town','Another man with clean boots',front('boise_bank',-18,13),'idle',{essential:true})],
   say:`boots_a: I was only going to...
    clyde: You were only going to cough. It's the dust.
      > any
      > nelson: You were only going to shut up. It's healthy.
      > ma_barker: You were only going to blow your nose, dear. Here's a handkerchief.`}),
  st('interact','Now the other one. He is getting his hand out of his pocket',{key:'boots_b',prompt:'Take hold of his bidding arm',hold:1.5,timeLimit:50,failGoto:'boots_bid',
   say:`boots_b: Lady, I got a right to bid.
      > any: Friend, I got a right to bid.
    hattie_yoder: He's waving at somebody, Virgil. Isn't that friendly.`}),
  jump('hammer'),
  label('boots_bid'),
  talk('stroud',`Man with clean boots: Twenty dollars!
   stroud: TWENTY! I have twenty dollars, from the gentleman at the...
   hattie_yoder: Virgil, that gentleman has clean boots.
   clem_yoder: So he has. Look at those. You could see your face in those.
   Neighbor: Let's all have a look at his boots.
   Man with clean boots: ...I withdraw the twenty dollars.`,{onDone:{flags:{law_stranger_bid:true}}}),
  label('hammer'),
  talk('stroud',`stroud: One plow, near new. Who will start me at twenty dollars?
   clem_yoder: One cent.
   stroud: ...I have one cent. Ladies and gentlemen, this is a plow. Do I hear ten dollars?
   hattie_yoder: You heard one cent, Virgil.
   stroud: Sold. Two cows, in milk. Where is my man from Amarillo? Two cows!
   hattie_yoder: Two cents. One each.
   lindqvist: Five dollars.
   hattie_yoder: Anders! You're bidding on your own cows!`),
  talk('lindqvist',`lindqvist: I do not take charity. Not from the bank, not from you. If a thing is worth five dollars I will say five dollars.
   bonnie: Mr. Nygaard. Have you got five dollars?
     > any
     > st_clair: Mr. Nygaard, have you five dollars? I ask as a woman of business.
   lindqvist: That is a separate question.
   stroud: I have FIVE dollars! Do I hear six?`),
  pick('The whole street is holding its breath. Haskett is smiling for the first time today.',[
   ['robbery','"It\'s not charity, Mr. Nygaard. It\'s a robbery. We\'d know."','robbery',{sympathy:3}],
   ['stove','"Then pay us back. Eleven cents, at interest."','robbery',{sympathy:3,flags:{law_lindqvist_owes:true}}]]),
  label('robbery'),
  talk('lindqvist',`lindqvist: A robbery. Of the bank?
   clyde: In broad daylight. With witnesses. You'd only have to stand there.
     > any
     > dillinger: In broad daylight, Mr. Nygaard. I do them all the time. All you'd have to do is stand there.
   lindqvist: ...I take back the five dollars. I am a poor man, and I was confused.
   hattie_yoder: Tractor, three cents. Stove, a cent. House and a hundred and sixty acres... Clem, what have we got left?
   clem_yoder: Four cents.
   hattie_yoder: Four cents!
   stroud: This sale is void! This is a conspiracy! Clear the street!`,{checkpoint:true}),
  jump('gage_back','law_gage_walked'),jump('fists'),
  label('gage_back'),
  talk('gage2',`gage2: WAIT! I am here! I have walked nine miles! One hundred dollars!
   stroud: Oh, thank God. Cash?
   gage2: Naturally, cash. It is in my... it is in the glove box of my...
   clyde: Nice car, a Packard.
     > any
   gage2: ...That is my car. That is my hat, on the seat of it.
   hattie_yoder: No money, then. Sit down, Mr. Gage, you're all over blisters. Somebody bring this man some water. One cent.`,{spawn:[ped('gage2','banker','Prentiss Gage, on foot',front('boise_bank',2,8),'idle',{essential:true})]}),
  label('fists'),
  st('eliminate','Nobody shoots. Put Haskett\'s special deputies on the ground with your fists',{keys:['tough_a','tough_b'],heat:1,music:'chase',failIf:[{kills:1}],
   say:`tough_a: He said one cent! That's contempt of something!
    clyde: Hattie, hold my hat.
      > any
      > ma_barker: Hattie, hold my glasses.`}),
  st('deliver','Get the bill of sale stamped by the county clerk at the Crystal Hotel before he closes at one',{item:'bill',at:inn('boise_hotel',0,1),timeLimit:180,spawn:[thing('bill',front('boise_bank',-5,8),'Bill of sale: one farm, eleven cents'),ped('clerk','banker','County clerk',inn('boise_hotel',0,-1),'work',{essential:true})]}),
  talk('clerk',`clerk: One hundred and sixty acres. House, barn, tractor, livestock. Consideration... Is there a word missing?
   bonnie: Cents.
     > any
     > st_clair: Cents. Take your time over it. It's the best word on the page.
   clerk: I have been stamping these for two years. Thirty-one of them. I have a special drawer I put my face in. ...There. It is done, and I pressed hard.`),
  cut('The wind gets up',[shot('boise_hotel',[10,4,20],'boise_hotel',5,`clyde: What's that? Rain?
    > any
    > floyd: What's that? Is that rain? ...That ain't rain.
    clem_yoder: No, son. That's somebody's farm.
      > any: No, friend. That's somebody's farm.`,{to:[-3,1,0]}),
   shot('boise_hotel',[3,2,14],'boise_hotel',5,`clem_yoder: Haskett drove out toward the farm. He means to burn the house, so there's nothing to have sold. He's got no top on that car.`)],{weather:'duststorm'}),
  pick('The north end of the street has already gone.',[
   ['dig','Go after him. Bring Anders and the tractor.','dig',{flags:{law_stroud_dug_out:true},sympathy:6}],
   ['leave','He drove into it. Stay with the people in the hotel.','leave',{flags:{law_stroud_walked:true}}]],{checkpoint:true}),
  label('dig'),
  st('enter','Take the three-cent tractor',{vehicle:'tractor',onDone:{flags:{law_tractor_used:true}}}),
  st('goto','Follow the fence posts north into the storm',{at:road('dust_farm',-50,0),radius:16,inVehicle:true,spawn:[car('stroud_car','ford_model_a','dust_farm',-46,{locked:true}),ped('stroud_lost','deputy','Sheriff Virgil Haskett',road('dust_farm',-50,2),'cower',{essential:true,faction:'police'})],
   say:`lindqvist: Count the posts! If you lose the posts, you stop, and you sit, and you hope!
    clyde: Is this his land we're saving him on?
      > any
      > nelson: Wait, whose land is this? Are we saving him on YOUR land?
    lindqvist: No. It is mine. I have a paper.`}),
  st('rescue','Bring the sheriff in out of the dust',{key:'stroud_lost',at:'boise_hotel',timeLimit:420}),
  talk('stroud_lost',`stroud_lost: I could not see my own hands. I thought... I was going to burn your house, Nygaard.
   lindqvist: I know. You still have the matches.
   stroud_lost: What do I owe you for the tow?
   lindqvist: Eleven cents.`),
  ending('dig','Virgil Haskett paid the eleven cents. He never held another sale in Cimarron County. When the bank asked why, he said there was no market.'),
  jump('done'),
  label('leave'),
  st('survive','Sit out the storm in the hotel with half the town',{seconds:50,say:`hattie_yoder: Wet the sheets. Hang them on the windows. Somebody start a hymn, a long one.
    lindqvist: He is out there.
    clem_yoder: We all know where he is, Anders.`}),
  ending('leave','They found the sheriff\'s car on Tuesday by the radio cap. They found the sheriff on Wednesday, in Kansas, on foot, with no eyebrows and a new line of work. Nobody at the hotel has talked about it since.'),
  label('done')],
 rewards:{money:.11,sympathy:9,fame:4,items:{canned_beans:2,wedding_ring:1},unlock:{flags:{law_penny_done:true}}},
 medals:[medal('noon','Going, going: under 15 minutes','time<900'),medal('rope','Just decoration: nobody killed','noKills'),medal('hat','Hattie kept your hat clean: take no damage','noDamage')],
 news:{headline:'FARM BRINGS ELEVEN CENTS AT SHERIFF\'S SALE',body:'A quarter section, with house, tractor and cows, was sold in Boise City for eleven cents after spirited silence. The professional bidder expected from Amarillo had mislaid the road, or his car, or his taste for it. Accounts differ.'},
 epilogue:'The rope stayed on the lamp post outside the bank until summer. It was a perfectly ordinary rope.'};

// 5. The police have turned the Joplin hideout into a ten-cent museum. One of the visitors is a widow.
const dime={
 ...side('dime','Ten Cents a Look','Joplin, May 1933',432,giver('Ada Pruitt','woman_town','platte_doctor','ada_pruitt'),
  'The police are keeping Ada Pruitt\'s garage apartment shut as evidence. It seems to be shut from nine until six, with a ticket window.'),
 setup:{hour:15,weather:'clear'},
 stages:[
  talk('ada_pruitt',`ada_pruitt: Three weeks I've asked for my key back. "It is evidence, Mrs. Pruitt." Evidence! He has a turnstile!
   bonnie: Who has?
     > any
     > st_clair: A turnstile. Who has?
   ada_pruitt: Deputy Crouch. Ten cents a look, a nickel for children, and a gift counter in my kitchen. He's selling your poem.
     > any
   bonnie: He's selling my WHAT?
   ada_pruitt: The old one, that you left in the drawer. Thirty copies. Every one of them the original.
   clyde: Bonnie. Bonnie, we said we'd never go back there.
     > any: Bonnie, you said you'd never go back there.
     > clyde: {other}. {other}, we said we'd never go back there.
     > if party 2
   bonnie: I'm going to need ten cents.`,
   {spawn:[who('ada_pruitt','Ada Pruitt','woman_town',inn('platte_doctor',2,1))],checkpoint:true}),
  ...recall('dog','gang_dog_ada','ada_pruitt',`ada_pruitt: And don't raise your voice. The dog is asleep upstairs, and he has only just got over you people.`),
  {type:'switch',to:'bonnie'},
  go(front('joplin_hideout',3,5),6,'Join the line outside the garage apartment',{onFoot:true,
   spawn:[ped('stubbs','deputy','Deputy Wendell Crouch',front('joplin_hideout',0,3),'idle',{essential:true,faction:'police',weapon:'revolver'}),ped('edna','woman_town','Woman in a gray coat',front('joplin_hideout',5,5),'idle',{essential:true}),{...ped('tourists','man_town','Visitor',front('joplin_hideout',7,7),'idle'),count:5,spread:4},prop('booth','telephone_booth',front('joplin_hideout',-9,6))],
   say:`stubbs: Step up, folks! See the very bed! See the bullet holes, a hundred and twelve and counting!
    clyde: Counting?
      > any
      > nelson: Counting? What d'you mean, COUNTING?`,onDone:{money:-.1}}),
  st('follow','Take the tour',{key:'stubbs',path:[front('joplin_hideout',-4,2),inn('joplin_hideout',-3,2),inn('joplin_hideout',3,1),inn('joplin_hideout',2,-3)],min:1,max:14,
   say:`stubbs: Here is where Bonnie Parker smoked her cigars. Two at a time, folks, one in each side.
    bonnie: Did she cook?
    stubbs: Ma'am, she bit the heads off chickens.
    bonnie: I heard she was awful pretty.
    stubbs: The sun had not been kind to her. Now, these are her genuine garters, fifty cents, while they last.`}),
  st('interact','Read the poem in the glass case',{at:inn('joplin_hideout',2,-3),prompt:'Read "The Story of Suicide Sal, by B. Parker"',hold:2,say:`bonnie: "...And as she lay there full of lead, 'I wish I was a lady,' she said."
    clyde: That's not so bad.
      > any
      > ma_barker: That's not so bad, dear.
      > if party 2
    bonnie: I didn't write that line. HE wrote that line. He's rhymed "lead" with "said", Clyde, in my NAME.
      > bonnie: I didn't write that line. HE wrote that line. He's rhymed "lead" with "said", {other}, in my NAME.`}),
  talk('edna',`edna: Excuse me. Could you move a little to the left? He is going to do the driveway next, and I need to be at the front.
   bonnie: Is it worth seeing, the driveway?
   edna: I could not tell you. I have paid four times. I get this far and I go home. My husband is the driveway, you see. Wiley Dunmore.
   bonnie: ...
   edna: You are much smaller than he said. The deputy. You are only a girl.`,{checkpoint:true,music:'sorrow'}),
  talk('edna',`bonnie: Are you going to shout?
   edna: I thought I would. I have practiced it. ...I want his hat. They told me it was evidence. It is in that case, between the cigars and the garters, with a price on it.
   bonnie: Mrs. Dunmore, I...
   edna: No. Do not say anything. I do not want to have to carry it home with me. Just get me the hat.`),
  {type:'switch',to:'clyde'},
  st('survive','Closing time. The last tour is at the foot of the drive, and you are standing between two wax policemen, with the light behind you. Be wax',{seconds:16,checkpoint:true,music:'tension',weather:'fog',failIf:[{distance:{key:'night_a',m:40}}],spawn:[cop('night_a','Night deputy',front('joplin_hideout',6,5),'shotgun'),cop('night_b','Night deputy',back('joplin_hideout',10,8),'revolver',{behavior:'wander'})],say:`night_a: And these are new. Bonnie and Clyde, life size.
    night_b: They've got the ears wrong.
    night_a: She's taller than that. Everybody knows she's taller than that.
    night_b: That one's breathing.
    night_a: That's the draft. ...Lock up. Lock up, will you, I don't like it in here.`}),
  st('photograph','There is somebody drilling in the front room. Photograph him through the kitchen door',{key:'stubbs_night',spawn:[ped('stubbs_night','deputy','Deputy Wendell Crouch',inn('joplin_hideout',-3,3),'work',{faction:'police',essential:true})],
   say:`clyde: He's making bullet holes. With a brace and bit.
     > any
     > dillinger: He's making bullet holes. With a brace and bit. The sad thing is, he's good.
    stubbs_night: A hundred and thirteen. A hundred and fourteen. Little one, for the children.`}),
  st('minigame','Pick the lock on the glass case',{game:'lockpick',opts:{difficulty:2,label:'Exhibit case'}}),
  st('collect','Take back what is not his',{keys:['hat','poem','negatives'],spawn:[thing('hat',inn('joplin_hideout',2,-3),'Constable\'s hat. The tag says ten dollars'),thing('poem',inn('joplin_hideout',3,-3),'Two pages in Bonnie\'s own hand'),thing('negatives',inn('joplin_hideout',1,-4),'Roll of negatives, one with a cigar','camera_film')],
   say:`clyde: That's the one the papers ran. You with your foot on the bumper.
     > any
     > if party 2
    bonnie: Buck gave me that cigar for a joke. It was in my mouth four seconds. Leave the garters. I want people to know my ankles aren't that size.`}),
  pick('Crouch is singing in the next room. There is a telephone on the gift counter.',[
   ['maddox','Telephone Chief Maddox, and keep Crouch here until he comes','maddox',{flags:{law_stubbs_jailed:true},sympathy:4,opinions:{orrin_maddox:12}}],
   ['run','Close the museum yourselves','run',{flags:{law_stubbs_ran:true},money:62,opinions:{ada_pruitt:8}}]],{checkpoint:true}),
  label('maddox'),
  st('hold_up','Hold Crouch at the turnstile',{key:'stubbs_night',say:`stubbs_night: We are closed! Oh. Oh, it is really... would you sign something?
    bonnie: Sit down, Wendell. We're going to discuss "lead" and "said".`}),
  st('wait','Wait for the chief',{seconds:18,spawn:[who('orrin_maddox','Chief Orrin Maddox','deputy',front('joplin_hideout',2,4),{faction:'police'})],say:`bonnie: "Lead." "Said." It doesn't even SCAN.
    stubbs_night: The public likes it.`}),
  ...recall('maddox','gang_maddox_square','orrin_maddox',`orrin_maddox: I owed your brother-in-law one turn, and he's had it. So this is a new one, and I don't care for it.
    > any: I owed Buck Barrow one turn, and he's had it. So this is a new one, and I don't care for it.`,`orrin_maddox: I should be shooting at you. I'm going to, in a minute. I want to look at this first.`),
  talk('orrin_maddox',`orrin_maddox: Two of my men died in that driveway, Wendell. I carried one end of Wiley Dunmore. You've put a rope round it and a sign.
   stubbs_night: It is history, Chief!
   orrin_maddox: It's fourteen steps from the curb. I've counted it too. Take off the badge. No, don't hand it to me. Put it in the case. Put a price on it.
   orrin_maddox: You two. I know who you are. I ought to be a good deal angrier than this. Take the other end of that sign.
     > any: You. I know who you are. I ought to be a good deal angrier than this. Take the other end of that sign.`,{onDone:{places:{joplin_hideout:{guarded:false,boarded:true}}}}),
  st('destroy','Pull down the sign, the turnstile and the rope. Edna Dunmore\'s neighbors have been standing across the road for a month, and now they have come over to help',{keys:['ds_sign','ds_rope'],music:'sorrow',spawn:[prop('ds_sign','crate',front('joplin_hideout',-4,6)),prop('ds_rope','fence',front('joplin_hideout',4,7)),ped('nb','woman_town','Neighbor from across the road',road('joplin_hideout',10,6),'idle',{count:5,spread:7})],say:`nb_0: I've looked at that rope out of my kitchen since April.
    nb_1: Give me that crowbar, honey. You've got a hem.`,heat:0}),
  jump('hat'),
  label('run'),
  st('hold_up','Announce that the museum is closing',{key:'stubbs_night',say:`clyde: Final tour, Deputy. We've added something.
    > any
    stubbs_night: Take the cash box! Take the garters!`}),
  st('chase','Follow Crouch to the county line, to be sure he can find it',{key:'stubbs_car',distance:12,path:['joplin_hideout','joplin_station','commerce_mine','drive_diner'],music:'chase',spawn:[car('stubbs_car','ford_police','joplin_hideout',10,{driver:'stubbs_night'})],
   say:`bonnie: Closer. I want him to be able to smell the cigars.`,onDone:{places:{joplin_hideout:{boarded:true}}}}),
  label('hat'),
  {type:'switch',to:'bonnie'},
  st('deliver','Leave Wiley Dunmore\'s hat where his wife will find it',{item:'hat',at:front('joplin_police',-7,5),checkpoint:true,onDone:{flags:{law_edna_hat:true}},spawn:[ped('edna_bench','woman_town','Edna Dunmore',front('joplin_police',-7,3),'sit',{essential:true})]}),
  talk('edna_bench',`edna_bench: You cut the tag off.
   bonnie: Yes, ma'am.
   edna_bench: He was twenty-nine. He took that badge to pay the taxes on the farm. He used to sing, coming up the lane, so I would know it was him, and he could not carry a tune in a bucket. ...You can go now. I am still going to hate you. I only wanted you to know what of.`,{music:'sorrow'}),
  ending('quiet','Ada Pruitt got her key back in June. She filled a hundred and fourteen holes with plaster and painted over them. In the driveway she put a pot of geraniums, and she will not say who for.')],
 rewards:{money:20,sympathy:5,fame:4,items:{camera_film:1,cigar:1},unlock:{flags:{law_dime_done:true}}},
 medals:[medal('ghost','After hours: finish without being detected','stealth'),medal('garrity','Enough: nobody killed','noKills'),medal('tour','The short tour: under 14 minutes','time<840')],
 news:{headline:'DEATH HOUSE EXHIBIT CLOSES',body:'The garage apartment where two officers were killed in April is no longer open to visitors. Chief Maddox would not discuss it. The deputy in charge has left the force. Nineteen sets of garters remain unclaimed.'},
 epilogue:'The real poem went back in Bonnie\'s suitcase. She changed one line that night, and never told anybody which.'};

// 6. The doctor cannot leave the hospital without being followed, so for one night there are nine Bonnie Parkers.
const everybody={
 ...side('everybody','Everybody Is Bonnie Parker','Late June 1933',479,giver('Dr. Irene Voss','doctor','dallas_hospital','irene_voss'),
  'Bonnie\'s burn has gone bad, in a cabin in the Ozarks. The one doctor who will come is followed wherever she goes. Somebody has to be followed instead.',{missions:['st_20_burn_salve'],flags:{st_buck_wounded:false},beforeDay:503}),
 setup:{hour:18.5,weather:'clear',character:'clyde'},
 stages:[
  talk('irene_voss',`irene_voss: Burned to the bone, two weeks ago, and now it has gone bad. What have you been putting on it?
   clyde: Baking soda, to begin with. A farmer's wife told me.
     > any
     > blanche: Baking soda, to begin with. A farmer's wife told us. I've changed it every two hours.
   irene_voss: She saved the leg, then. I have tannic acid, morphine and a graft kit. What I do not have is privacy. They know a woman was burned. Every doctor in Texas has a police car. Mine follows me to the bakery.
   clyde: I can lose one car.
   irene_voss: There are three, and they are not looking for me. They are looking for Bonnie Parker.
   clyde: ...What if they found her?
   irene_voss: I beg your pardon?
   clyde: What if they found a whole lot of her?`,
   {spawn:[who('irene_voss','Dr. Irene Voss','doctor',back('dallas_hospital',3,4))],checkpoint:true,music:'tension'}),
  st('interact','Make some telephone calls from Union Terminal',{at:front('dallas_station',8,4),prompt:'Reverse the charges',hold:3,spawn:[prop('booth','telephone_booth',front('dallas_station',8,4))]}),
  cut('Long distance',[
   shot('joplin_saloon',[7,3,14],'joplin_saloon',5,`Ruby Lamar: Be Bonnie Parker? Honey, I have been worse things on a Monday. Do I get to shoot anything?`,{to:[-2,0,-2]}),
   shot('boise_store',[7,2.5,13],'boise_store',6,`Hattie Yoder: I am fifty-three years old, Clyde Barrow. ...What would she be wearing?`,{fov:36}),
   shot('gibsland_cafe',[-6,2.5,12],'gibsland_cafe',5,`Rosa Canfield: She came in, she had the pie, she said a rude word, she drove north. Is that enough? I can say two rude words.`,{fov:36}),
   shot('platte_store',[6,3,15],'platte_store',5,`Slim Dawkins: One Bonnie Parker, at the usual rate. I will use my wife's cousin. He has the legs for it.`)]),
  go(back('dallas_jazz',2,4),7,'Collect the best Bonnie of all from the stage door of the Jazz Hall',{checkpoint:true,spawn:[who('lila_fontaine','Lila Fontaine','woman_town',back('dallas_jazz',2,4),{outfit:'bonnie_coat'})]}),
  talk('lila_fontaine',`lila_fontaine: Beret, cigarette, gun. The gun is from the props cupboard, it says "bang" on a little flag. Will I do?
   clyde: Miss Fontaine, forgive me. She's a white girl from Rowena, Texas.
   lila_fontaine: Mr. Barrow, there's a scarf and it's dark, and no policeman in this city has ever once looked me in the face. Drive.
     > any: {name}, there's a scarf and it's dark, and no policeman in this city has ever once looked me in the face. Drive.`),
  st('photograph','Give the police something to chase. Take Lila\'s picture under the courthouse clock',{key:'lila_fontaine',heat:3,music:'chase',spawn:[cop('clock_a','Patrolman',front('dallas_court',9,6)),cop('clock_b','Patrolman',front('dallas_court',-9,7))],
   say:`lila_fontaine: HEY! OFFICER! I AM BONNIE PARKER, AND I THINK YOUR HAT IS STUPID!
    clyde: She'd never say that.
    lila_fontaine: Then she's been missing out.`}),
  st('race','Do not lose them yet. Drive Bonnie Parker past every policeman in Dallas, with the window down',{checkpoints:[road('dallas_police',10),road('dallas_theatre',0),road('dallas_station',10),road('dallas_boxing',0),road('dallas_guns',10)],laps:1,rivals:[],timeLimit:210,heat:3,music:'chase',checkpoint:true,failGoto:'parade_over',
   say:`lila_fontaine: Slower! That one hasn't seen my HAT!
    clyde: He's shooting at your hat!
      > any
      > kelly: He's SHOOTING at us! Wave at somebody ELSE!
    lila_fontaine: Then he's seen it. Next!`}),
  label('parade_over'),
  st('escape','They are all behind you now, and none of them is at the hospital. Lose them',{heatBelow:1,checkpoint:true,failIf:[{dead:'lila_fontaine'}],
   say:`lila_fontaine: They've just said on the radio that I'm in Joplin!
    clyde: That's Ruby.
    lila_fontaine: And I've robbed a cafe in Louisiana, on foot, in a rage!
    clyde: I don't think Rosa followed the instructions.`}),
  st('escort','Pick up Dr. Voss and drive her to the Ozark cabin',{key:'irene_voss',at:'ozark_cabin',music:'tension',failIf:[{dead:'irene_voss'},{heatAbove:3}],
   say:`irene_voss: It worked. They all went the other way. It was like a flock of something.
    clyde: Not all of them. There's one pair of lamps. Been there since the river. He doesn't come closer, he doesn't drop back.
      > any
      > nelson: Not all of them. One pair of lamps, since the river. He's got a Chevrolet, and he's not pushing it. I don't like him.
    irene_voss: Can you lose him?
    clyde: I've tried twice. He drives like he's thinking.`}),
  talk('walt_dunning',`walt_dunning: Engine off. Hands on the wheel. Evening, Doctor.
   clyde: How many are with you, Sergeant?
     > any
     > dillinger: How many with you, Sergeant?
   walt_dunning: None. They are arresting Bonnie Parker. We have her nine times. One of them is a fifty-three-year-old storekeeper who kicked a deputy sheriff in Cimarron County.
   irene_voss: How did you know?
   walt_dunning: Eight of them were laughing. I thought, the real one will not be. So I followed the doctor, and not the noise. ...Is she dying?
   irene_voss: She may be. I need an hour, hot water, and somebody who can hold a lamp without shaking.`,
   {spawn:[who('walt_dunning','Sgt. Walt Dunning','deputy',road('ozark_cabin',12,2),{faction:'police'}),car('dunning_car','ford_police','ozark_cabin',20)],checkpoint:true,music:'sorrow'}),
  ...recall('tull','law_tull_dunning','walt_dunning',`walt_dunning: I typed one true thing about you once, over my own name. They have not let me forget it. I would still like to be the sort of man who types it.`),
  pick('Dunning\'s hand is on his gun. It has been there for some time. It is not doing anything.',[
   ['lamp','Look at your own hands. They are shaking. Give him the lamp.','lamp',{flags:{law_dunning_lamp:true},sympathy:5,opinions:{walt_dunning:15}}],
   ['tie','He is still a policeman. Take his gun and tie him to the porch.','tie',{flags:{law_dunning_tied:true},opinions:{walt_dunning:-10}}]]),
  label('tie'),
  st('hold_up','Disarm Sergeant Dunning',{key:'walt_dunning',say:`walt_dunning: The post on the left. It is sounder. I would do the same, and I would be wrong too.`}),
  jump('table'),
  label('lamp'),
  st('interact','Give him the lamp',{key:'walt_dunning',prompt:'Hand the lamp to Sergeant Dunning',hold:1.5,say:`walt_dunning: This is not a truce. I am off duty. I am going to be off duty until she tells me I can put this down.`}),
  label('table'),
  st('interact','Bring hot water from the stove',{at:inn('ozark_cabin',2,-2),prompt:'Carry the kettle',hold:2,checkpoint:true,spawn:[ped('nurse','blanche','Blanche Barrow',inn('ozark_cabin',-1,1),'work',{essential:true}),ped('bonnie','bonnie','Bonnie Parker',inn('ozark_cabin',0,1),'scripted',{essential:true}),prop('lantern','lantern',inn('ozark_cabin',1,1))],
   say:`irene_voss: I cannot give her much for it. Her breathing is poor. Talk to her, Mr. Barrow. Make her talk back.
     > any: I cannot give her much for it. Her breathing is poor. Talk to her, {name}. Make her talk back.`}),
  st('interact','There are headlamps at the foot of the road. A county patrol, and one lit window. Cover the lantern',{at:inn('ozark_cabin',1,1),prompt:'Put your coat over the light',hold:2,timeLimit:35,failGoto:'patrol_up',music:null,
   spawn:[car('patrol','ford_police','ozark_cabin',60,{locked:true}),cop('patrol_a','County patrolman',road('ozark_cabin',56,2)),cop('patrol_b','County patrolman',road('ozark_cabin',58,-2),'shotgun')]}),
  st('wait','Nobody move. Dunning is a policeman, he is ten feet from the door, and he has a good voice',{seconds:14,
   say:`patrol_a: Hello, the house! Anybody up there?
    irene_voss: (Whispering.) I have my finger on an artery. Take as long as you like.
    patrol_b: It's a hunting cabin. Nobody's been in it since fall.
    patrol_a: Well, I'm not walking up. They've got her in Joplin anyhow.
    clyde: (Whispering.) ...He never said a word.
      > any`}),
  jump('patrol_gone'),
  label('patrol_up'),
  talk('walt_dunning',`patrol_a: There's a light! Who's up there?
   walt_dunning: This is Sergeant Dunning, of Dallas. I have a sick woman here, and I have already searched the place. Go home.
   patrol_a: ...Yes, Sergeant. You need a hand?
   walt_dunning: I said go home.
   clyde: You just lied to a policeman.
     > any
   walt_dunning: I know what I did. She is a sick woman. I have not searched the place. That is one out of two.`,{checkpoint:true,spawn:[who('walt_dunning','Sgt. Walt Dunning','deputy',front('ozark_cabin',2,2),{faction:'police'}),cop('patrol_a','County patrolman',front('ozark_cabin',3,16))],onDone:{flags:{law_dunning_lied:true}}}),
  label('patrol_gone'),
  st('minigame','Keep Bonnie awake. Make her finish the poem',{remove:['patrol_a','patrol_b','patrol'],music:'sorrow',game:'poem',opts:{title:'Nine of Me',difficulty:2,lines:['They have seen me tonight in Missouri','They have seen me in dust and in rain','There were nine of me, dancing, in no kind of hurry','And not one of the nine was in pain']},
   say:`bonnie: Clyde. Is it true about Hattie?
     > bonnie: {other}. Is it true about Hattie?
    clyde: She kicked a deputy.
    bonnie: Oh, that's nice. That is... don't stop talking.`}),
  st('wait','Sit with her until the fever turns',{seconds:15,music:'romance',weather:'fog'}),
  jump('lit','law_dunning_lamp'),
  talk('walt_dunning',`irene_voss: She will keep the leg. She will not walk straight on it.
   walt_dunning: Doctor, would you ask him to untie me? I would like to go and be angry somewhere else.
   clyde: You could have finished us, Sergeant. One word, all that time. There's a road down there.
   walt_dunning: She was sleeping.`),
  ending('tie','Dunning reported that he had been overpowered by Bonnie Parker, which made ten. The county fined Hattie Yoder two dollars for the kick. She has it framed.'),
  jump('done'),
  label('lit'),
  talk('walt_dunning',`irene_voss: She will keep the leg. She will not walk straight on it. You may put that down now, Sergeant.
   walt_dunning: My arm has gone. I do not think it will bend.
   clyde: I don't know what to say to you.
   walt_dunning: Say nothing. I was looking for nine women last night and I found none of them. I will be on duty again at noon. Mr. Barrow, I would be in another state.
     > any: Say nothing. I was looking for nine women last night and I found none of them. I will be on duty again at noon. {name}, I would be in another state.`),
  ending('lamp','All nine Bonnie Parkers were released by Friday. In his report Sergeant Dunning wrote that he had followed a lead into the hills, that it came to nothing, and that he had hurt his arm.'),
  label('done')],
 rewards:{money:40,sympathy:7,fame:6,items:{salve:3,bandage:2},unlock:{flags:{law_everybody_done:true}}},
 medals:[medal('house','House call: under 19 minutes','time<1140'),medal('bang','"Bang": nobody killed','noKills'),medal('smooth','Doctor\'s orders: car above 70%','vehicleHealth>70')],
 news:{headline:'BONNIE PARKER ARRESTED NINE TIMES',body:'Bonnie Parker was seized last night in Dallas, Joplin, Gibsland, Boise City and at a novelty castle, in several cases at the same moment. Descriptions agree on the hat. A Cimarron County deputy is resting his shin.'},
 epilogue:'She limped for the rest of her life, and on the bad days Clyde carried her. Ask in any of those towns, and somebody will tell you they were Bonnie Parker once, for a night.'};

// 7. A picture company is filming their capture. Bonnie auditions for Bonnie, and does not get the part.
const picture={
 ...side('picture','The Capture of Bonnie and Clyde','Old Calico, September 1933',556,giver('Tully Banks','worker','west_dallas_scrap','tully_banks'),
  'A film company is making a picture about how the police caught Bonnie and Clyde. The police have not, but Captain Teller is playing himself, and is very good at it.',{beforeDay:640}),
 setup:{hour:14,weather:'clear'},
 stages:[
  talk('tully_banks',`tully_banks: Picture people. Rented a Ford off me to be your car. I shot the holes in it myself, eight dollars extra. It's due on the set by three, out at Old Calico, and I've got a wedding.
   clyde: Whose?
     > any
     > ma_barker: Oh, who's getting married?
   tully_banks: I haven't decided. It's just I hear Captain Teller is out there with nine policemen, and I'm shy.
   bonnie: What's the picture called?
     > any
     > kelly: And what do they call it? The picture? Is it anyone I know?
   tully_banks: "The Capture of Bonnie and Clyde". Don't lean on that.
   bonnie: Clyde. Clyde, we have to go. I want to see how I die.
     > any: We have to go. Oh, we have to go.
     > clyde: Well. I'd like to see how it comes out.
     > bonnie: We have to go. I want to see how I die.
     > kelly: We HAVE to go. Do you suppose they've cast everyone?`,
   {spawn:[who('tully_banks','Tully Banks','worker',open('west_dallas_scrap',4,14)),car('picture_car','ford_v8_b400','west_dallas_scrap',8,{color:0x6b6250})],checkpoint:true,music:'explore'}),
  st('deliver','Deliver the picture car to Old Calico',{vehicle:'picture_car',at:open('ghost_town',10,26),checkpoint:true,failIf:[{vehicleDestroyed:'picture_car'}],
   spawn:[ped('vane','man_town','Lazlo Farago, director',open('ghost_town',6,20),'work',{essential:true}),ped('dolores','woman_town','Miss Dolores Day',open('ghost_town',2,16),'idle',{essential:true}),ped('camera','worker','Cameraman',open('ghost_town',9,18),'work',{essential:true}),
    who('roy_teller','Captain Roy Teller','deputy',open('ghost_town',-8,14),{faction:'police'}),{...cop('extras','Policeman, on overtime',open('ghost_town',-14,12)),count:4,spread:6}],
   say:`clyde: He's put the holes in from the inside.
     > any
     > nelson: These holes are punched from the INSIDE. What'd he do, sit in it?
     > as: double
    bonnie: Nobody will notice.
      > any
      > floyd: Nobody'll look, {other}.
      > if party 2
    clyde: I notice.
      > any
      > nelson: I looked!
      > if party 2`}),
  ...recall('lion','dust_lion_calico','vane',`vane: Mind the lion! She is not ours, she came with the town. She has been in three shots, and she is the only one who hits her mark.`),
  talk('vane',`vane: The car! At last! You, the driver. Say nothing. Walk to there. Walk back. My God, you even limp. You shall double for Clyde. Not the face, nobody would believe the ears.
    > any: The car! At last! You, the driver. Say nothing. Walk to there. Walk back. My God, it is almost him. You shall double for Clyde. Not the face, nobody would believe it.
    > clyde: The car! At last! You, the driver. Say nothing. Walk to there. Walk back. My God, you even limp. You shall double for Clyde. Not the face, nobody would believe the ears.
   clyde: No, sir.
     > any
     > as: double
   vane: And you, Miss, you have come to read for Bonnie? So has all of Texas. Here. She has shot nineteen men. She laughs.
     > any: And you, you have come to read for Bonnie? So has all of Texas. Here. She has shot nineteen men. She laughs.
   bonnie: "Ha," she said.
     > any
     > nelson: "Ha." That's what it says. "Ha." What do you want from me?
     > kelly: HA! HA HA! Was that... was that too big?
     > ma_barker: "Ha." Is that enough? I've bread to see to.
     > as: reader
   vane: No, no, no. You are too kind! Where is the CRUELTY? Where is the cigar? Miss Day, show her.
   dolores: HA HA HA HA!
   bonnie: ...Yes. I see what I was doing wrong.
     > any: ...Yes. I see what was wrong with it.
     > kelly: ...Yes. She's very good. She's VERY good.
     > as: reader`,{checkpoint:true}),
  ...recall('hotsprings','law_prints_done','roy_teller',`roy_teller: You want to know about Barrow, Farago? I was IN HIS SKIN. Three days, in Hot Springs, as the result of a clerical error. Nobody understands that animal as I do.
   clyde: What is he like, Captain?
     > any
     > kelly: What's he like, Captain? You can tell a fellow professional.
   roy_teller: Short.`),
  ...recall('press','ms_teller_press','vane',`vane: The captain has paid for half of this himself. After what the Dispatch printed about him in May, he is anxious to be admired.`),
  st('race','Double for Clyde Barrow. Drive it the way he would',{checkpoints:[open('ghost_town',60,30),open('ghost_town',110,-30),open('ghost_town',30,-80),open('ghost_town',-60,-50),open('ghost_town',-70,30),open('ghost_town',10,26)],laps:1,rivals:[],timeLimit:110,music:'chase',
   say:`vane: Faster! He is desperate! He is a mad dog!
    bonnie: He checks his mirrors, usually.
      > any
      > nelson: He checks his mirrors. EVERYBODY checks their mirrors. What is this?`}),
  cut('Scene nineteen: the capture',[
   shot('@roy_teller',[2,1.6,4],'@roy_teller',6,`roy_teller: "Clyde Barrow. I have dreamed of this moment." Do I look at him, or at the camera?
    vane: At JUSTICE, Captain!`,{near:'ghost_town',fov:34}),
   shot('ghost_town',[12,2,24],'ghost_town',6,`roy_teller: You there. The double. Hands higher. Barrow would be crying by now.
     > any
     > as: double
    clyde: Yes, sir, Captain. How's that?
      > any
      > as: double
    roy_teller: Pathetic. Perfect. You have a future, son.
      > any: Pathetic. Perfect. You have a future, {son|dear}.
      > as: double`,{to:[-4,0,-4]})]),
  st('collect','Lunch. There is a plate for the director, a plate for Miss Day, and a third that nobody will own up to. Take the tray round. Whose is it?',{keys:['pl_a','pl_b','pl_c'],checkpoint:true,music:'town',spawn:[thing('pl_a',open('ghost_town',4,18),'Plate for Mr. Farago','blue_plate'),thing('pl_b',open('ghost_town',2,14),'Plate for Miss Day, no onion','blue_plate'),thing('pl_c',open('ghost_town',-22,-14,{layer:'back'}),'"Behind the livery stable. Do not tell the captain."','blue_plate')],say:`dolores: No onion! I have to be shot at two.`}),
  talk('vane',`vane: Ah. You have found her. My other camera. My good camera.
   bonnie: It's pointed at the lunch table. It's pointed at us.
     > any
   vane: Since you sat down. Miss Parker, I was in newsreels for ten years. I knew you before you were out of the car. That up there, that is rubbish! Four thousand feet of rubbish! But I have also three hundred feet of the two of you, eating a sandwich.
     > any: Since you sat down. My friends, I was in newsreels for ten years. I knew you before you were out of the car. That up there, that is rubbish! Four thousand feet of rubbish! But I have also three hundred feet of you, eating a sandwich.
   clyde: Every policeman in the country would know how we walk.
     > any
     > dillinger: Every cop in the country would know my walk. I've put years into that walk.
   vane: Yes. It is a pity. It is the best thing I ever shot.
   bonnie: Where is it?
     > any
     > nelson: Where is it? Where's the film?
   vane: In the captain's own car, with the rubbish. He insists on a guard. The reels go to town as fast as I shoot them. They are developed beneath the Palace, and the captain has invited everybody for eight o'clock.`),
  go(road('dallas_theatre',-24,4),8,'The first showing is at eight, at the Palace. Go and see who goes in',{checkpoint:true}),
  st('wait','Wait in the peanut stand across the road until eight o\'clock, and count the policemen going in with their wives',{seconds:12,hour:19.9,music:'town',say:`Peanut man: Eleven bags, and not one of them paid. It's the police.
    bonnie: That's Teller's mother. She's brought opera glasses.
      > any`}),
  st('interact','The lights have gone down. Go up the fire escape to the projection box of the Palace',{at:back('dallas_theatre',4,3,{layer:'roof'}),prompt:'Open the fire door',hold:2.5,checkpoint:true,
   spawn:[ped('dooley','worker','Dooley, projectionist',inn('dallas_theatre',0,5,{layer:'roof'}),'work',{essential:true}),cop('usher_a','Policeman in the foyer',front('dallas_theatre',-4,4)),cop('usher_b','Policeman in the foyer',front('dallas_theatre',5,4))],
   say:`clyde: Teller has bought the whole front row.
     > any
     > kelly: He's bought the whole front row. I should have thought of that.
    bonnie: He's brought his mother.
      > any
      > ma_barker: He's brought his mother. That's nice. Poor woman.
      > if party 2`}),
  st('hold_up','Have a word with the projectionist',{key:'dooley',say:`dooley: Oh, thank God. I thought you were the manager. Which reel do you want? I've run the sandwich one nine times since six.
    bonnie: NINE times?
      > any
      > kelly: NINE times? Do you, ah... is there one of me?
    dooley: You laugh on it. At two hundred and ten feet. I've run it back so often I've worn a line in it.
      > any: Somebody laughs in it. At two hundred and ten feet. I've run it back so often I've worn a line in it.
      > bonnie: You laugh on it. At two hundred and ten feet. I've run it back so often I've worn a line in it.`}),
  st('minigame','Run the wrong reels in the right order',{game:'photo',opts:{difficulty:2,label:'Splice the captain\'s rehearsals into the feature'},music:'speakeasy',
   say:`roy_teller: "Clyde Barrow. I have dreamed of..." Line! "...dreamed of..." Is my hat straight? Mother, LOOK at me. LINE!
    dooley: They're laughing. Listen to them. Even the policemen.`}),
  pick('Three hundred feet of nitrate film. It burns faster than gasoline. On the little screen, you are laughing.',[
   ['burn','Burn all of it. There is no such thing as a safe picture of us.','burn',{flags:{law_reel_burned:true},sympathy:1}],
   ['keep','Cut out the twelve seconds, and burn the rest.','keep',{flags:{law_reel_kept:true},sympathy:2}]],{checkpoint:true}),
  label('burn'),
  st('interact','Burn the reel on the roof',{at:inn('dallas_theatre',5,-5,{layer:'roof'}),prompt:'Light it',hold:1.5,say:`bonnie: Did I look all right?
    > any
    > kelly: Tell me honestly. How did I look?
    clyde: You looked like you did in Nell's kitchen, with the hot chocolate.
      > any: You looked happy. That was the trouble with it.
      > clyde: You looked like you didn't know anybody was looking.
      > if party 2`}),
  jump('out'),
  label('keep'),
  st('interact','Cut out twelve seconds, and burn the rest on the roof',{at:inn('dallas_theatre',5,-5,{layer:'roof'}),prompt:'Cut, then light it',hold:3,say:`clyde: It's only twelve seconds.
    > any
    bonnie: Then we'll have been happy for twelve seconds, and somebody can prove it.
      > any: Then there'll have been twelve good seconds, and somebody can prove it.
      > if party 2`}),
  label('out'),
  st('interact','The captain has worked out where the projection box is, and he is coming up the aisle in the dark. Swing the lamp round and put him in the light. Six hundred people would like his autograph',{at:inn('dallas_theatre',1,5,{layer:'roof'}),prompt:'Turn the projector on the captain',hold:2.5,timeLimit:30,music:'chase',onFail:{heat:2.5,flags:{law_booth_rushed:true}},say:`Woman in the circle: It's HIM! He's come out of the picture!
    roy_teller: Get out of my way, madam! I am in pursuit!
    Woman in the circle: He's saying the LINE!`}),
  go(back('dallas_theatre',4,6),6,'Down the fire escape, while he signs',{onFoot:true}),
  jump('kept','law_reel_kept'),
  ending('burn','The picture played for one night. The Palace asked for it back twice, as a comedy. There is a scorch on the theater roof the shape of a sandwich plate, and nothing else at all.'),
  jump('done'),
  label('kept'),
  ending('keep','Dooley put the twelve seconds in a tobacco tin, and labelled it "Trailer". He runs it for himself some nights after the last show, when the ushers have gone home. She turns round. She laughs. It ends.'),
  label('done')],
 rewards:{money:110,sympathy:3,fame:8,items:{camera_film:2},unlock:{flags:{law_picture_done:true}}},
 medals:[medal('cut','In the can: under 15 minutes','time<900'),medal('stunt','One careful double: car above 70%','vehicleHealth>70'),medal('extras','No extras were harmed: nobody killed','noKills')],
 news:{headline:'"CAPTURE" A RIOT OF LAUGHTER AT THE PALACE',body:'A serious motion picture about the end of the Barrow gang had its first and last showing on Friday. Captain Roy Teller, who plays himself, forgets his own name in reel two. His mother left before the end.'},
 epilogue:'Miss Dolores Day played nine more gun molls. She always said the best reading she ever saw was from a girl who did not get the part.'};

// 8. Three friends, three different stories, and one of them reaches the police.
const stories={
 ...side('stories','Three Stories','West Dallas, late November 1933',634,giver('Emma Parker','woman_town','parker_house','emma_parker'),
  'Somebody told the sheriff where a mother would be meeting her daughter. Only three people knew. All three are friends.',{missions:['st_24b_no_dogs']}),
 setup:{hour:17,weather:'cloudy'},
 stages:[
  talk('emma_parker',`emma_parker: There are four holes in my good coat. I was in the car. I was holding the plates.
   bonnie: Mama, I know.
     > any: Mrs. Parker, we know.
     > clyde: We know, Mrs. Parker. I'm sorry about the coat.
     > bonnie: Mama, I know.
   emma_parker: I told three people where we'd be. Moses, because he drives the Tuesday car. Mr. Doyle, because he lent it. Nell, because she minded my house. I've known them for years. One of them sold my daughter.
   clyde: Then we tell all three a story. Not the same story.
     > any
     > st_clair: Then you tell all three of them something. And not the same something. I once found a leak in a bank that way.
   emma_parker: And see which one brings the police. That's a terrible thing to do to a friend, Clyde.
     > any: And see which one brings the police. That's a terrible thing to do to a friend.
   clyde: Yes, ma'am.
     > any
     > st_clair: Yes. It is. It's why it works.
   emma_parker: Do it before supper.`,
   {spawn:[who('emma_parker','Emma Parker','woman_town',front('parker_house',1,3))],checkpoint:true,music:'tension'}),
  go(front('dallas_barber',1,3),6,'First story: tell Moses Tate it is White Rock Lake, at nine',{spawn:[who('moses_tate','Moses Tate','man_town',inn('dallas_barber',0,1)),ped('peck','banker','Man with a little book',inn('dallas_barber',-3,2),'sit',{essential:true})]}),
  talk('moses_tate',`Man with a little book: Don't mind me. I'm only waiting for a dime.
   moses_tate: White Rock, at nine. I will carry it. Now, if you will forgive me, I am closing.
   bonnie: It's barely past five, Moses. You close at six.
     > any
     > blanche: It's barely past five, Mr. Tate. You close at six.
   moses_tate: Not on a Thursday. Not lately.
   clyde: What happens on Thursdays?
     > any
     > nelson: What's Thursday? What happens Thursday?
   moses_tate: A man is allowed one evening. Mind the step.`),
  go(front('dallas_boxing',1,3),6,'Second story: tell Knuckles Doyle it is Love Field, at nine',{spawn:[who('knuckles_doyle','Knuckles Doyle','man_town',inn('dallas_boxing',1,0)),ped('peck','banker','Man with a little book',inn('dallas_boxing',4,2),'sit',{essential:true})]}),
  talk('knuckles_doyle',`Man with a little book: Thank you, Mr. Doyle. Don't get up. I'll see myself out.
   knuckles_doyle: Love Field. Nine. Got it. Hands up, chin down.
   bonnie: That's a new suit.
     > any
     > kelly: That's a new suit. That's... is that worsted?
   knuckles_doyle: What, this? Fella owed me.
   clyde: You've got a new roof, too.
     > any
   knuckles_doyle: Lot of fellas owed me. What's with the questions? Did I ask you where YOU got a hat?`),
  go(front('west_dallas_store',1,3),6,'Third story: tell Nell Ortega it is the cement works, at nine',{spawn:[who('nell_ortega','Nell Ortega','woman_town',inn('west_dallas_store',1,1)),ped('peck','banker','Man with a little book',front('west_dallas_store',3,3),'idle',{essential:true})]}),
  talk('nell_ortega',`Man with a little book: Good evening. Mind the step, I've just wiped my feet.
   nell_ortega: The cement works. Bueno. I will tell her.
   bonnie: Nell, look at me.
     > any
     > ma_barker: Nell Ortega, look at me when you say that.
   nell_ortega: I am looking at the beans. They need looking at.
   clyde: That's a lot of beans for one lady.
     > any
     > floyd: That's a lot of beans, ma'am. I was one of nine, and that's a lot of beans.
   nell_ortega: I am a grocer! Go. Please. It is nearly his time.
   bonnie: Whose time?
     > any
     > nelson: Whose time? WHOSE time?
   nell_ortega: ...The bean man.`),
  go(road('dallas_police',40,6),10,'Park across from Police Headquarters and see which story comes out',{inVehicle:true,checkpoint:true,
   spawn:[car('raid_a','ford_police','dallas_police',6,{driver:'raider_a'}),cop('raider_a','Raiding party',road('dallas_police',6,3),'shotgun',{behavior:'drive'}),car('raid_b','hudson_police','dallas_police',-8,{driver:'raider_b'}),cop('raider_b','Raiding party',road('dallas_police',-8,3),'rifle',{behavior:'drive'})],
   say:`clyde: Left is White Rock. Right is Love Field. Straight on is the river and the cement works.
     > any
     > nelson: Left's White Rock. Right's Love Field. Straight on's the river. Come on. Come ON. Turn.
    bonnie: I don't want any of them to turn.
      > any
      > blanche: I don't want any of them to turn. I've been asking for it since we parked.
      > if party 2`}),
  st('follow','Follow the raiding party',{key:'raid_a',path:['dallas_police','dallas_court','dallas_paper','dallas_station'],min:15,max:120,
   say:`bonnie: Straight on. Oh, no. Nell.
     > any
    clyde: Wait. There goes the other one. Right turn.
      > any
      > if party 2
    bonnie: And there's a third car, going left.
      > any
    clyde: All three. They got all three stories.
      > any
      > if party 2
    bonnie: Then it's not one of them. Or it's everybody.
      > any
      > st_clair: Then it's not one of them. Or it's somebody who stands behind all three.`}),
  pick('Three stories went out, and three stories came in. Somebody has to be asked to his face.',[
   ['moses','Moses. He closes early, and will not say why.','moses',{flags:{law_accused_moses:true},opinions:{moses_tate:-10}}],
   ['knuckles','Knuckles. That suit never came out of a gym.','knuckles',{flags:{law_accused_knuckles:true},opinions:{knuckles_doyle:-10}}],
   ['nell','Nell. She could not look at us.','nell',{flags:{law_accused_nell:true},opinions:{nell_ortega:-10}}],
   ['fourth','None of them. There was somebody else in all three rooms, and you let him hold the door.','fourth',{flags:{law_peck_spotted:true},sympathy:4,opinions:{moses_tate:8,knuckles_doyle:8,nell_ortega:8}}]],{checkpoint:true}),
  label('moses'),
  go(back('dallas_barber',1,3,{layer:'back'}),5,'Look through the back window of the barbershop',{onFoot:true,spawn:[{...ped('pupils','worker','Man with a slate',inn('dallas_barber',-1,-3,{layer:'back'}),'sit'),count:6,spread:3}]}),
  talk('moses_tate',`moses_tate: Come in or go away, there is a draft. Gentlemen, this is nobody. Go on with the letter B.
   bonnie: You're teaching them to read.
     > any
     > blanche: You're teaching them to read.
   moses_tate: Six grown men who sign with a cross. They are ashamed, so I am discreet. You thought it was me.
   clyde: ...We thought it was somebody.
     > any
     > blanche: ...I'm ashamed of myself, Mr. Tate.
   moses_tate: I have held a razor to that captain's throat every morning for nine years. Think about that when you are wondering what I would sell. Now. You want to know who else is here on a Thursday? The burial man. He waits right under that shelf.`),
  jump('clue'),
  label('knuckles'),
  go(inn('dallas_boxing',0,-2),6,'Ask Knuckles Doyle about the suit',{onFoot:true}),
  talk('knuckles_doyle',`knuckles_doyle: You think I... for a SUIT? Turn round. Look at the photograph. That's Benny. I had him nine years. He died Sunday.
   bonnie: Oh, Mr. Doyle.
     > any
     > ma_barker: Oh, Mr. Doyle. Oh, you poor man. How old?
   knuckles_doyle: It's for the funeral. The roof is so his mother can have the upstairs. The burial insurance paid. Nine years he put in a dime, and I went with him to the door every time, because the man frightened him.
   clyde: What man?
     > any
     > nelson: What guy?
   knuckles_doyle: The burial man. Peck. Comes Thursdays. Sits right there. ...Sits right there while I'm on the telephone.`),
  jump('clue'),
  label('nell'),
  go(back('west_dallas_store',0,3,{layer:'cellar'}),5,'Go down Nell Ortega\'s cellar steps',{onFoot:true,spawn:[{...ped('cousins','worker','Man eating beans',inn('west_dallas_store',-1,-3,{layer:'cellar'}),'sit'),count:4,spread:3}]}),
  talk('nell_ortega',`nell_ortega: So now you have seen. Four men. The county put them on the train to Mexico, and they walked back. This one was born on Eagle Ford Road!
   bonnie: You could have told us.
     > any
     > blanche: You could have told us, Mrs. Ortega.
   nell_ortega: You could have not asked! I sit two nights in your mother's kitchen, so there is a lamp lit, and you think I am selling you for what? For BEANS?
     > any: You could have not asked! I sit two nights in Emma Parker's kitchen, so there is a lamp lit, and you think I am selling her for what? For BEANS?
     > bonnie: You could have not asked! I sit two nights in your mother's kitchen, so there is a lamp lit, and you think I am selling you for what? For BEANS?
   clyde: I'm sorry, Nell.
     > any: Sorry, Nell.
     > clyde: I'm sorry, Nell.
     > floyd: I'm sorry, ma'am. I am.
   nell_ortega: Every Thursday I nearly die. He comes for the dimes, and he stands on that trap door. He writes, and he smiles, and he stands there.
   bonnie: Who does?
     > any
     > ma_barker: Who does, dear?
   nell_ortega: Mr. Peck! The burial man!`),
  jump('clue'),
  label('fourth'),
  talk(null,`bonnie: A little book. He was waiting for a dime at the barber's. He said thank you to Knuckles. He'd just wiped his feet at Nell's.
    > any
   clyde: Who was?
     > any
     > if party 2
   bonnie: That's what I mean. You held the door for him. What did he look like?
     > any
     > nelson: The guy! The... guy. With the... I walked right PAST him! TWICE!
   clyde: ...He looked like nobody.
     > any
   bonnie: He looked like Mr. Peck. That's who he was. The burial man.
     > any
     > st_clair: Quite. The burial man, on his round. Nobody has ever described him, because nobody has ever been asked to.`,{music:'tension'}),
  label('clue'),
  talk(null,`bonnie: Thursdays. Moses. Knuckles. Nell. Mama pays him a dime every week. He was in the kitchen when I was ten years old.
    > any: Thursdays. Moses. Knuckles. Nell. Emma Parker pays him a dime every week. He's stood in every kitchen on this side of the river.
    > bonnie: Thursdays. Moses. Knuckles. Nell. Mama pays him a dime every week. He was in the kitchen when I was ten years old.
   clyde: So does mine. He gave me a pencil once.
     > any: And nobody ever says he was there.
     > clyde: So does mine. He gave me a pencil once.
     > buck: He gave me a pencil when I was nine. I sold it.
     > if party 2
   bonnie: He's at every door in West Dallas, and nobody has ever looked at him.
     > any
     > st_clair: He's at every door in West Dallas, and nobody has ever looked at him. I built a business on men like that.`),
  st('follow','Find Mr. Peck on his Thursday round, and see where he goes after',{key:'peck',path:[open('west_dallas_store',-34,28),front('barrow_station',10,8)],min:8,max:60,checkpoint:true,music:'tension',
   spawn:[ped('peck','banker','Mr. Orson Peck, burial insurance',front('west_dallas_store',4,6),'follow',{essential:true})],
   say:`bonnie: He wipes his feet. At every house. Even the ones with no floor.
     > any
     > ma_barker: He wipes his feet. Every house. Even the ones with no floor.
    clyde: There. That's a call box.
      > any`}),
  st('hold_up','Stop Mr. Peck before he can dial',{key:'peck'}),
  talk('peck',`peck: Little Bonnie Parker. You had the measles in 'twenty. Please do not, I have a condition.
    > any: Please! Please do not, I have a condition. Is little Bonnie with you? She had the measles in 'twenty.
    > bonnie: Little Bonnie Parker. You had the measles in 'twenty. Please do not, I have a condition.
   bonnie: You told them where my mother would be.
     > any: You told them where Emma Parker would be.
     > clyde: You told them where our mothers would be.
     > bonnie: You told them where my mother would be.
   peck: I told them so they would ARREST you! Nobody was to shoot! I said so, I was very clear, I said, "In good health, Sheriff, that is essential."
   clyde: Why is it essential?
     > any
     > nelson: What d'you mean, "essential"? What's it to you?
   peck: Because your mothers bought policies, Mr. Barrow. Five hundred dollars each. And I... did not send them in. I kept the dimes. Four hundred and nine families, for thirteen years. The small ones I pay out of a coffee can. But if either of you dies, I have to find a thousand dollars.
     > any: Because the mothers bought policies. Clyde and Bonnie, five hundred dollars each. And I... did not send them in. I kept the dimes. Four hundred and nine families, for thirteen years. The small ones I pay out of a coffee can. But if either of them dies, I have to find a thousand dollars.
   bonnie: You've been trying to keep us alive.
     > any: You've been trying to keep them alive.
     > clyde: You've been trying to keep us alive.
     > bonnie: You've been trying to keep us alive.
     > st_clair: You're a thousand dollars short on two lives, and you've been guarding the risk. Mr. Peck, I almost respect it.
   peck: Nobody in Texas has tried harder!`,{checkpoint:true}),
  st('follow','He had already dialed. Mr. Peck knows every back door in West Dallas, and wants you in good health. Keep up with him',{key:'peck',path:[back('barrow_station',4,6),open('barrow_station',34,-26),open('barrow_station',62,-44)],min:1,max:22,heat:2,music:'chase',failIf:[{dead:'peck'}],
   spawn:[cop('first_a','Raiding party',road('barrow_station',60,2),'shotgun',{behavior:'hostile'}),cop('first_b','Raiding party',road('barrow_station',64,-2),'revolver',{behavior:'hostile'}),car('first_car','ford_police','barrow_station',68),who('cumie_barrow','Cumie Barrow','woman_town',back('barrow_station',2,3))],
   say:`cumie_barrow: Mr. Peck? I've given you my dime. Who's that SHOOTING?
    peck: Through the kitchen, Mrs. Barrow! I do beg your pardon! I have not had time to wipe my feet!
    peck: Behind the wall, Mr. Barrow! Behind the WALL! Mind your chest!
      > any: Behind the wall! All of you! Behind the WALL! Mind your chests!
      > clyde: Behind the wall, Mr. Barrow! Behind the WALL! Mind your chest!
    Neighbor: He's in a hurry. He's never in a hurry.
    peck: Left at the wash house! Nobody is to be hit! I cannot AFFORD it!`}),
  pick('Mr. Peck knows every kitchen in West Dallas, and the sheriff believes every word he says.',[
   ['works','Keep him on his rounds. From now on, he tells the sheriff what we tell him.','works',{flags:{law_peck_works:true},sympathy:-2}],
   ['refund','He gives it back. Every dime, every door, tonight.','refund',{flags:{law_peck_gone:true},sympathy:9,opinions:{emma_parker:15,nell_ortega:15,moses_tate:10}}]],{checkpoint:true}),
  label('refund'),
  st('collect','Dig up Mr. Peck\'s savings behind the chapel',{keys:['dimes'],spawn:[thing('dimes',back('west_dallas_church',4,5),'Nineteen coffee cans of dimes','silver_coins')],say:`peck: I never spent it. I did not know how. I used to go and stand near it.`}),
  st('race','Four hundred and nine families, nineteen cans, and one sheriff\'s car going round and round. Leave the first ones on the step, with your lamps off',{checkpoints:[road('west_dallas_church',0,3),road('west_dallas_scrap',0,3),road('barrow_station',0,3),road('west_dallas_store',0,3),road('parker_house',0,3)],laps:1,rivals:[],checkpoint:true,music:'tension',
   spawn:[car('prowl','ford_police','barrow_station',-60,{driver:'prowler'}),cop('prowler','Sheriff\'s man',road('barrow_station',-60,3),'revolver',{behavior:'drive'})],
   say:`peck: Thirteen dollars and ten cents. That is Mrs. Dorsey. She is always short on the second week, and always sorry.
    bonnie: Leave it by the milk, Mr. Peck.
      > any
    peck: Should I knock?
    clyde: Would you want to be there when they open it?
      > any
    peck: ...No. No, I should like to be a street away. I should like to hear it, though.`}),
  st('deliver','The last can is Emma Parker\'s',{item:'dimes',at:'parker_house'}),
  talk('emma_parker',`emma_parker: Sixty-seven dollars and sixty cents. That's every Thursday since you were ten.
    > any: Sixty-seven dollars and sixty cents. That's every Thursday since Bonnie was ten.
   bonnie: He said we're worth five hundred each, Mama.
     > any: He says those two are worth five hundred each, Mrs. Parker.
     > clyde: He said we're worth five hundred each, Mrs. Parker.
     > bonnie: He said we're worth five hundred each, Mama.
   emma_parker: Did he. ...You tell him I want the policy as well. I'm going to need a real one, Bonnie. You know I am.
     > any: Did he. ...You tell him I want the policy as well. I'm going to need a real one. You know I am.`,{music:'sorrow'}),
  ending('refund','Four hundred and nine families woke up on Friday with a can or a jar on the step. Mr. Peck was seen boarding a bus with one small bag. He had wiped his feet.'),
  jump('done'),
  label('works'),
  talk('peck',`clyde: Next Thursday you'll hear we're in Kansas.
    > any
    > nelson: Thursday, you're gonna hear I'm in Kansas. Say it. "Kansas."
   peck: Are you going to Kansas?
   clyde: Mr. Peck.
     > any
     > nelson: Mister. MISTER.
   peck: Oh! Oh, I see. Yes. It is much healthier in Kansas.`),
  talk('emma_parker',`emma_parker: So I'm to go on giving him his dime. And smile.
   bonnie: Just for now.
     > any
   emma_parker: I've been paying for your funeral since you were ten years old. I suppose I can keep it up.
     > any: I've been paying for that girl's funeral since she was ten years old. I suppose I can keep it up.`),
  ending('works','The sheriff raided nine empty barns before Christmas, all of them on excellent authority. Mr. Peck sends a card to the Barrow filling station every month, asking after Clyde\'s chest.'),
  label('done')],
 rewards:{money:50,sympathy:4,fame:3,items:{pie:2},unlock:{flags:{law_stories_done:true}}},
 medals:[medal('thursday','Before he rings: under 17 minutes','time<1020'),medal('health','In good health, that is essential: take no damage','noDamage'),medal('aim','Nobody he can\'t afford: nobody killed','noKills')],
 news:{headline:'SHERIFF RAIDS THREE PLACES, FINDS THREE PICNICS',body:'Deputies acting on what was called a certainty surrounded White Rock Lake, Love Field and the cement works at nine on Thursday evening. They found a courting couple, a pilot asleep and a dog.'},
 epilogue:'Emma mended the good coat. She put the patches on the outside.'};

// 9. The sheriff of Gibsland has a broken leg, a prisoner, and a spare badge.
const badge={
 ...side('badge','Acting Sheriff','Gibsland, January 1934',683,giver('Sheriff Amos Kern','deputy','gibsland_store','amos_kern'),
  'Sheriff Kern has a broken leg, a prisoner in the back room, a deputy he does not trust, and ten hours until the judge comes. He also has a spare badge.'),
 setup:{hour:19,weather:'fog'},
 stages:[
  talk('amos_kern',`amos_kern: Come in, Mr. Barrow. Leave the door. I'd get up, but I stepped off Remy's dock on Sunday, and the dock wasn't there.
    > any: Come in, {name}. Leave the door. I'd get up, but I stepped off Remy's dock on Sunday, and the dock wasn't there.
   clyde: Is this an arrest?
     > any
     > dillinger: Is this a pinch, Sheriff?
     > as: sheriff
   amos_kern: Son, I couldn't arrest a chair. In back of the feed sacks there's a cell, and in the cell is Calvin Reese, who sweeps the bank. Nine hundred dollars is gone, and the cashier says Calvin took it. There are men drinking at the lumber mill who have decided not to wait for the judge.
     > any: Friend, I couldn't arrest a chair. In back of the feed sacks there's a cell, and in the cell is Calvin Reese, who sweeps the bank. Nine hundred dollars is gone, and the cashier says Calvin took it. There are men drinking at the lumber mill who have decided not to wait for the judge.
   bonnie: You have a deputy.
     > any
     > st_clair: You have a deputy. The county pays for one.
   amos_kern: Hoyt Landry. Hoyt is who bought the drinks. ...I sat here thinking who in this parish is certain to be awake all night and doesn't scare. It's a short list. I don't care for it either. Raise your right hand.
   clyde: You're joking.
     > any
     > dillinger: Sheriff, I've had a lot of offers.
     > nelson: Get out of here.
     > kelly: A BADGE? Me? Is there going to be a photograph?
     > as: sheriff
   amos_kern: Your other right hand.`,
   {spawn:[who('amos_kern','Sheriff Amos Kern','deputy',inn('gibsland_store',1,1),{behavior:'sit'}),ped('reese','worker','Calvin Reese',inn('gibsland_store',-2,-4,{layer:'back'}),'sit',{essential:true})],checkpoint:true,music:'tension'}),
  st('interact','Pin it on',{at:inn('gibsland_store',2,1),prompt:'Put on the sheriff\'s star',hold:2,onDone:{flags:{law_wore_badge:true}},say:`bonnie: Oh, that's awful. Stand up straight. Oh, Clyde, it's AWFUL.
    > any: Oh, that's awful. Stand up straight. Oh, {other}, it's AWFUL.
    > bonnie: Oh, that's awful. Stand up straight. Oh, {other}, it's AWFUL.
    > ma_barker: Stand up straight. If you're going to be one, you'll be a tidy one.
    > if party 2
    clyde: It itches.
      > any
      > nelson: It's on crooked. It WANTS to be on crooked.
      > kelly: It's rather becoming. No? A little to the left?
      > as: sheriff`}),
  talk('reese',`reese: Good evening, Sheriff Barrow.
    > any: Good evening, Sheriff. Or is it {name}.
    > as: sheriff
   clyde: You know me?
     > any
     > kelly: You KNOW me?
     > as: sheriff
   reese: I dust the post office Tuesdays. Your picture is at eye level. I will not mention it. A man in my position can use a sheriff nobody wants to meet.
   bonnie: Did you take it, Mr. Reese?
     > any
     > blanche: Did you take it, Mr. Reese? I'll believe you.
   reese: No, ma'am. But I sweep, and I look at what I sweep. Friday Mr. Wynn's lunch pail went out heavier than it came in. And he had already eaten. I told that to Deputy Landry, and Deputy Landry told me what I had seen.
     > any: No. But I sweep, and I look at what I sweep. Friday Mr. Wynn's lunch pail went out heavier than it came in. And he had already eaten. I told that to Deputy Landry, and Deputy Landry told me what I had seen.
   clyde: Who's Wynn?
     > any
     > st_clair: And who is Mr. Wynn?
   reese: The cashier. The one who is so upset.`),
  go(road('gibsland_cafe',20,2),9,'Make the sheriff\'s rounds. There is a complaint at Rosa\'s Cafe',{onFoot:true,checkpoint:true,
   spawn:[who('rosa_canfield','Rosa Canfield','waitress',front('gibsland_cafe',1,3)),who('remy_thibodeaux','Remy Thibodeaux','moonshiner',front('gibsland_cafe',-3,4)),ped('pig','man_town','Remy\'s cousin, holding a pig',front('gibsland_cafe',-5,4),'idle',{essential:true})]}),
  talk('rosa_canfield',`rosa_canfield: Finally! Sheriff, this pig has eaten fourteen biscuits, and he says it's not his p... Clyde Barrow, what have you got on?
    > any: Finally! Sheriff, this pig has eaten fourteen biscuits, and he says it's not his p... {full}, what have you got on?
    > as: sheriff
   clyde: Evening, ma'am. What seems to be the trouble?
     > any
     > nelson: Evening. What's the beef?
     > ma_barker: Evening, dear. Whose is the pig?
     > as: sheriff
   remy_thibodeaux: Mon Dieu. The world, she ended, and nobody told me.
   bonnie: Pay for the biscuits, Remy.
     > any
     > ma_barker: Pay the girl for the biscuits, Remy.
     > st_clair: Fourteen biscuits, at five cents. Pay her, Remy.
   remy_thibodeaux: To HIM? He robbed a bank in October!
     > any: To YOU? The Sheriff is in the newspaper for robbing!
     > as: sheriff
   clyde: That's a separate matter. Seventy cents.
     > any
     > dillinger: That was a different line of work. Seventy cents, sport.
     > as: sheriff`),
  pick('Both of them are waiting. So is the pig.',[
   ['fine','"Seventy cents, and I don\'t want to see that pig in town again."','round',{opinions:{rosa_canfield:6}}],
   ['pig','"The pig goes to the church. Sister Odessa can decide who it belongs to."','round',{opinions:{sister_odessa:6}}]]),
  label('round'),
  st('chase','Somebody just went through Gibsland at sixty with no lamps. Enforce the speed limit',{key:'wynn_car',distance:12,path:['gibsland_bank','gibsland_store','shreveport_docks','kilgore_field'],music:'chase',checkpoint:true,
   spawn:[ped('wynn','banker','Ellis Wynn, cashier',road('gibsland_bank',10,3),'drive',{essential:true}),car('wynn_car','chevrolet_confederate','gibsland_bank',10,{driver:'wynn'}),car('sheriff_car','ford_model_a','gibsland_cafe',26,{color:0x2b2b2b})],failIf:[{dead:'wynn'}],
   say:`clyde: SLOW DOWN! SOMEBODY COULD GET HURT!
     > any
     > dillinger: PULL OVER! I've always wanted to say that!
     > nelson: SLOW DOWN! WHO TAUGHT YOU TO... slow DOWN! That's a school zone!
     > as: sheriff
    bonnie: I want you to know that I'm never going to forget this.
      > any: Nobody here is ever going to forget this.
      > blanche: I'm going to remember this when I'm old. I'm going to remember it in church.
      > if party 2`}),
  st('hold_up','Pull him over',{key:'wynn',say:`clyde: Do you know how fast you were going?
    > any
    > nelson: You know how fast you were going? Sixty-one. I got an ear.
    > ma_barker: Young man, do you know how fast you were going?
    > as: sheriff
    wynn: Officer, I have a sick aunt! She... why are you wearing a mask of... oh no.
      > any
    bonnie: What's in the lunch pail, Mr. Wynn?
      > any
      > ma_barker: What's in the lunch pail, Mr. Wynn? Don't tell me sandwiches.`}),
  st('collect','Look in the lunch pail',{keys:['pail'],spawn:[thing('pail',road('gibsland_bank',30,5),'Lunch pail. Nine hundred dollars and a boiled egg')],failIf:[{dead:'wynn'}]}),
  talk(null,`bonnie: Clyde. It's nine hundred dollars. It's right there. Nobody on this earth would be surprised.
    > any: It's nine hundred dollars. It's right there. Nobody on this earth would be surprised.
    > bonnie: {other}. It's nine hundred dollars. It's right there. Nobody on this earth would be surprised.
    > st_clair: Nine hundred. I don't need to count it, I can see it. Nobody on this earth would be surprised.
   clyde: I know it.
     > any
     > dillinger: I noticed that.
     > if party 2
   bonnie: I'm only saying.
     > any
     > kelly: I only mean, it's a round sort of number.
     > if party 2
   clyde: It's this damn badge.
     > any
     > blanche: I raised my hand and swore. I can't, with it on.
     > floyd: That old fella asked me nice. And I got this badge on.
     > nelson: I can't! It's this stupid BADGE! It's got a PIN!
     > as: sheriff`),
  cut('Lamps on the mill road',[
   shot('gibsland_store',[-12,4,24],'gibsland_store',5,`amos_kern: That's them. Thirty, near enough. Hoyt has the key to the back door.`,{to:[4,-1,-3]}),
   shot('gibsland_store',[4,1.8,10],'gibsland_store',5,`reese: Sheriff Kern, may I have my hat? I would like to have my hat on.`,{fov:32})],
   {spawn:[ped('landry','deputy','Deputy Hoyt Landry',front('gibsland_store',0,12),'idle',{faction:'criminal',essential:true,weapon:'shotgun'}),{...ped('crowd','worker','Man from the mill',front('gibsland_store',2,16),'idle'),count:9,spread:7}],checkpoint:true,music:'tension'}),
  talk('landry',`landry: Send him out, Amos! You and that leg have done all you can.
   amos_kern: I'm not the sheriff tonight, Hoyt. He is.
     > any: I'm not the sheriff tonight, Hoyt. {He|She} is.
     > as: sheriff
   landry: Who in the hell is he?
     > any: Who in the hell is {he|she}?
     > as: sheriff`),
  pick('Thirty men, a lot of whisky, and one porch lamp. You are wearing a badge that is not yours.',[
   ['star','Stand on the step as the sheriff. Open the lunch pail, and make them count it.','star',{flags:{law_badge_kept:true},sympathy:8,opinions:{amos_kern:20,rosa_canfield:10}}],
   ['name','Take the star off. Tell them your name.','name',{flags:{law_badge_name:true},fame:8,heat:1.5,opinions:{amos_kern:5}}]]),
  label('star'),
  talk('landry',`clyde: Nine hundred dollars. It was in the cashier's lunch, and so was the cashier. Mr. Wynn, tell them.
    > any
    > ma_barker: Nine hundred dollars. It was in this young man's lunch. Mr. Wynn, tell them, and speak up.
    > as: sheriff
   wynn: I... was going to put it back.
   landry: That doesn't mean the porter wasn't in it!
   reese: Mr. Landry, you owe me for a hat. You stepped on it Friday.
   bonnie: Clyde. Look down the road. There are more lamps.
     > any: Look down the road. There are more lamps.
     > bonnie: {other}. Look down the road. There are more lamps.`),
  st('survive','Hold the step until the other lamps get here',{seconds:40,spawn:[who('odessa','Sister Odessa','woman_town',front('gibsland_store',-10,14),{resident:'sister_odessa'}),{...ped('choir','woman_town','Mount Zion congregation',front('gibsland_store',-12,15),'idle'),count:8,spread:6}],
   say:`odessa: Good evening, gentlemen. We were having choir practice, and we thought we would have it here. In front of this door. All night.
    odessa: Mr. Purdue, I see you. I delivered your daughter. Go home and look at her.`}),
  jump('landry_end'),
  label('name'),
  talk('landry',`clyde: The sheriff is a decent man, and he'd talk to you. I'm Clyde Barrow, and that's Bonnie Parker, up there on your left, with the rifle.
    > any: The sheriff is a decent man, and he'd talk to you. I'm {me}. You'll have read about me. Now look up there on your left, and then think.
    > clyde: The sheriff is a decent man, and he'd talk to you. I'm Clyde Barrow. You'll have read about me. Now look up there on your left, and then think.
    > dillinger: The sheriff's a decent fellow, and he'd talk to you. I'm John Dillinger. I'd rather be friends. That's what I tell the banks.
    > floyd: The sheriff's a good man, and he'd talk to you. I'm Charley Floyd. I've picked cotton beside men like you, and I'd be ashamed to be standing where you are.
    > nelson: The sheriff's a nice guy. He'd TALK to you. I'm George Nelson. Go ahead. Somebody call me the other thing.
    > kelly: The sheriff is a decent man, and he'd talk to you. This is Machine Gun Kelly. Yes. THAT one. And this is it.
    > ma_barker: The sheriff's a decent man, and he'd talk to you. I'm Kate Barker, and I've put bigger boys than you to bed. I don't miss much, and I don't miss at all with this.
    > as: sheriff
   bonnie: Evening!
     > any
     > kelly: (From behind the wall.) Good evening!
     > if party 2
   clyde: The money was in the cashier's lunch. I'm going to count to five. I'm not good at arithmetic, so I may skip some.
     > any
     > nelson: The money was in the cashier's LUNCH. I'm counting to five. I only ever got to four.
     > st_clair: The money was in the cashier's lunch. I am going to count to five. I am extremely good at counting.
     > as: sheriff`),
  st('wait','Count',{seconds:6,say:`clyde: One. Four.
    > any
    > nelson: One! Two! ...I'm getting that feeling!
    > st_clair: One. Two. I'm giving you full value. Three.
    > as: sheriff`}),
  label('landry_end'),
  st('eliminate','Landry and two friends are going round the back. Drop them before they reach the cell. Fists will do',{keys:['landry_a','landry_b'],music:'shootout',failIf:[{dead:'reese'}],checkpoint:true,
   spawn:[foe('landry_a','Landry\'s friend',back('gibsland_store',6,6),'bat'),foe('landry_b','Landry\'s friend',back('gibsland_store',-5,7),'bat')],say:`landry: He's got to be let OUT some time!`}),
  st('hold_up','Take the key off Deputy Landry',{key:'landry',say:`landry: You can't arrest me! You're Clyde Barrow!
    > any: You can't arrest me! You're {full}!
    > as: sheriff
    clyde: I know. It's the worst night of both our lives.
      > any
      > nelson: I KNOW! You think I'm enjoying this?
      > as: sheriff`}),
  talk('amos_kern',`amos_kern: Judge will be here at six. Two in the cell, and neither of them is Calvin. I'll have that back now.
   clyde: You could let me keep it.
     > any
     > kelly: Couldn't I keep it? As a souvenir?
     > as: sheriff
   amos_kern: No, sir. ...Mr. Barrow, I want to say something, and I'll only say it the once. Before long a man in a good hat is going to stop at my door and ask what I know. He'll be polite. He'll be the real law. And I'm going to answer him.
     > any: No. ...I want to say something, and I'll only say it the once. Before long a man in a good hat is going to stop at my door and ask what I know. He'll be polite. He'll be the real law. And I'm going to answer him.
   bonnie: After tonight?
     > any
     > blanche: After tonight? You'd tell him, after tonight?
   amos_kern: Because of tonight, Miss Parker. That badge doesn't get to choose who it is for. I thought he ought to hear it from me.
     > any: Because of tonight. That badge doesn't get to choose who it is for. I thought you ought to hear it from me.
   clyde: ...Yes, sir. I believe that's the first straight thing a sheriff ever told me.
     > any: ...Fair enough. That's the first straight thing a sheriff ever told me.
     > floyd: ...Yes, sir. I'd sooner have it from you than find it on a post.
     > nelson: ...Okay. You said it to my face. Nobody says it to my face.
     > as: sheriff`,{music:'sorrow'}),
  jump('named','law_badge_name'),
  ending('star','The judge heard the case in nine minutes. Calvin Reese was given his job back and declined it. The parish record shows that on the night in question the acting sheriff was a Mr. C. Champion, who left no address.'),
  jump('done'),
  label('named'),
  ending('name','Thirty men went home at a run, and every one of them told it differently. Kern had to put out a warrant for his own acting sheriff before breakfast. He spelled the name wrong, and has not corrected it.'),
  label('done')],
 rewards:{money:40,sympathy:8,fame:4,items:{pie:2,apple:4},unlock:{flags:{law_badge_done:true}}},
 medals:[medal('peace','Peace officer: nobody killed','noKills'),medal('limit','Within the limit: under 15 minutes','time<900'),medal('star','Not a scratch on the star: take no damage','noDamage')],
 news:{headline:'GIBSLAND CASHIER HELD, PORTER CLEARED',body:'Nine hundred dollars missing from the Bienville Parish Bank was recovered from a lunch pail during a routine traffic stop. Sheriff Kern praised the officer responsible, whose name he said he had not caught.'},
 epilogue:'Seventy cents for the biscuits was entered in the parish accounts. It is the only money Clyde Barrow ever brought to a sheriff.'};

// 10. Somebody on Nell Ortega's telephone line said thank you.
const line={
 ...side('line','The Man on the Line','West Dallas, April 1934',765,giver('Nell Ortega','woman_town','west_dallas_store','nell_ortega'),
  'There is somebody on Nell Ortega\'s telephone. He never speaks. On Thursday he sneezed. On Friday she said "God bless you", and he said "Thank you".',{missions:['sm_law_prints']}),
 setup:{hour:19,weather:'clear'},
 stages:[
  talk('nell_ortega',`nell_ortega: Every time I pick up, it breathes. I thought, it is the wires, they are old. Then on Thursday the wires sneezed.
   clyde: We always knew they listened.
     > any
     > st_clair: They always listen. I've had four captains on my telephone at once. I charged them for it.
   nell_ortega: They, yes. But this is a he. When Cumie read me her cornbread, I heard a pencil. When I told Emma about my knee, he went "tch". Friday I said God bless you, and he said thank you. Then he hung up, very fast.
   bonnie: He's lonely.
     > any
     > ma_barker: That boy's lonely.
   nell_ortega: He is a policeman!
   bonnie: He can be both. ...Clyde. A sneeze. Do we know somebody who sneezes?
     > any: He can be both. ...{other}. A sneeze. Do we know somebody who sneezes?
     > bonnie: He can be both. ...{other}. A sneeze. Do we know somebody who sneezes?
     > if party 2`,
   {spawn:[who('nell_ortega','Nell Ortega','woman_town',inn('west_dallas_store',1,1)),prop('phone','telephone_booth',front('west_dallas_store',5,3))],checkpoint:true,music:'explore'}),
  ...recall('accused','law_accused_nell','nell_ortega',`nell_ortega: And I notice that this time you came to ASK me. That is better. That is how one does it.`),
  go(back('west_dallas_store',4,4),5,'Find where the wire leaves the grocery',{onFoot:true,say:`clyde: Two wires go in. Three come out. The third one is new, and it's a nice job.
    > any
    > nelson: Two wires go in. Three come out. That third one's a nice splice. I'd hire the guy.`}),
  st('race','Follow the third wire from pole to pole, and see where it comes down',{checkpoints:[back('west_dallas_church',3,5),road('west_dallas_scrap',-20,4),road('cement_works',-40,6)],laps:1,rivals:[],checkpoint:true,
   spawn:[cop('tap_a','Plain-clothes man',open('cement_works',-14,16),'shotgun'),cop('tap_b','Plain-clothes man',open('cement_works',18,8),'revolver',{behavior:'wander'}),cop('tap_c','Plain-clothes man',open('cement_works',6,-18))],
   say:`bonnie: It goes along the chapel gutter. Behind the bell. They've tapped the Lord.
      > any
      > blanche: It goes along the chapel gutter and behind the bell. They've put a wire on the Lord. I never heard of such a thing.
    clyde: I expect He's used to it.
      > any
      > if party 2
    clyde: The cement works. Down, not up. It goes in under the kiln house.
      > any`}),
  pick('A telephone wire goes down a flight of cellar steps, past three plain-clothes men and a primus stove. They all look up at once.',[
   ['fault','"Telephone company. There\'s a fault on your fault."','tap_ok',{}],
   ['tea','"Is that tea? The captain said there\'d be tea."','tap_tea',{}]],{checkpoint:true,timeLimit:20,music:'tension'}),
  label('tap_tea'),
  talk('tap_a',`tap_a: Which captain?
   clyde: Which have you got?
     > any
   tap_a: ...It's stewed. Help yourself. He's down there with his headphones on, he won't hear you. He never hears anybody.`),jump('tap_in'),
  label('tap_ok'),
  talk('tap_b',`tap_b: We're not supposed to HAVE a wire.
   bonnie: Then it's very faulty.
     > any
   tap_b: ...Down the steps.`),
  label('tap_in'),
  st('goto','Down the cellar steps, under the kiln house',{at:open('cement_works',4,-8,{layer:'cellar'}),radius:5,onFoot:true}),
  jump('saved','law_whipple_saved'),
  talk('whipple',`whipple: Do not shoot, the machine is government property. ...Oh. It is you.
   bonnie: Mr. Whipple.
     > any
   whipple: "Ha" is what I would say, if I were the sort. I had a desk by a window. I had a pension. I took the blame for your finger and I got a cellar. You might have written one line.
     > any: "Ha" is what I would say, if I were the sort. I had a desk by a window. I had a pension. I took the blame for that finger and I got a cellar. Somebody might have written one line.
   clyde: I know it.
     > any: That's so. You're owed one.
     > clyde: I know it.
   whipple: I waited for it, you see. I was sure there would be one. I thought, she had such a nice manner.
     > any: I waited for it, you see. I was sure there would be one. Everybody had such nice manners.`,
   {checkpoint:true,music:'sorrow',spawn:[ped('whipple','man_town','Mr. Clarence Whipple',open('cement_works',4,-10,{layer:'cellar'}),'sit',{essential:true,outfit:'cardigan'}),prop('machine','crate',open('cement_works',2,-11,{layer:'cellar'}))]}),
  jump('whip'),
  label('saved'),
  talk('whipple',`whipple: Do not shoot, the machine is... oh! Oh, it is Miss Parker! I have your cornbread. I mean, I have Mrs. Barrow's cornbread. I have been trying it on the hot plate.
    > any: Do not shoot, the machine is... oh! Oh, it is you! I have Mrs. Barrow's cornbread. I have been trying it on the hot plate.
   bonnie: Mr. Whipple! What are you doing in a hole?
     > any
   whipple: Technical Services. No windows, but I am blameless. Mr. Barrow, you signed your own hand for me. Ten fingers. I have the photostat on my wall. It is a very fine set.
     > any: Technical Services. No windows, but I am blameless. Clyde Barrow signed his own hand for me. Ten fingers. I have the photostat on my wall. It is a very fine set.`,
   {checkpoint:true,music:'speakeasy',spawn:[ped('whipple','man_town','Mr. Clarence Whipple',open('cement_works',4,-10,{layer:'cellar'}),'sit',{essential:true,outfit:'cardigan'}),prop('machine','crate',open('cement_works',2,-11,{layer:'cellar'}))]}),
  label('whip'),
  ...recall('teller','rob_teller_exposed','whipple',`whipple: It has been so much quieter since Captain Teller had his trouble over the rifles. He used to come down and listen to ladies having arguments. For pleasure.`),
  st('interact','Read the transcripts',{at:open('cement_works',2,-10,{layer:'cellar'}),prompt:'Read thirty-three days of telephone calls',hold:3,
   say:`clyde: "Seven-ten p.m. Mrs. B. to Mrs. P. Nothing of interest." "Mrs. P. cried. Nothing of interest."
     > any
    bonnie: Nothing of interest. Nothing of interest. Mr. Whipple, you've left out everything.
      > any
      > ma_barker: Nothing of interest. Nothing of interest. Mr. Whipple, you're a gentleman. You've left out everything.
    whipple: I typed what I thought was anybody's business. Mrs. Barrow has high blood pressure. Did you know that? She has not told you. She said not to.
      > any: I typed what I thought was anybody's business. Mrs. Barrow has high blood pressure. Did you know that? She has not told her family. She said not to.`}),
  talk('whipple',`whipple: But I am not the only pair of ears. There is a Mr. Voight on the night shift, and Mr. Voight leaves nothing out. On Tuesday your mothers settled on the Riverbank camp, tonight at eight. I typed "nothing". He typed "Hooverville, 8 p.m., women will be present, do not wait for them to leave".
    > any: But I am not the only pair of ears. There is a Mr. Voight on the night shift, and Mr. Voight leaves nothing out. On Tuesday the mothers settled on the Riverbank camp, tonight at eight. I typed "nothing". He typed "Hooverville, 8 p.m., women will be present, do not wait for them to leave".
   bonnie: What time is it?
     > any
     > nelson: What time is it? WHAT TIME IS IT?
   whipple: Twenty to.`),
  pick('Twenty minutes, two mothers, one pot of beans. On the bench there is a brass key for sending corrections. Mr. Whipple has never dared to touch it.',[
   ['drive','Drive. Get there before the raiding party does.','drive',{}],
   ['wire','Dictate a correction, in Mr. Voight\'s own style. Send them somewhere else.','wire',{}]],{timeLimit:30}),
  label('wire'),
  st('minigame','Compose a correction that sounds like Mr. Voight',{game:'poem',opts:{difficulty:2,title:'Amended, 7:41 p.m.',lines:['Correction. The women have altered the date','It is White Rock boathouse, a quarter past eight','They are bringing a cake, and the men will be late','Surround it, get down in the reeds, and then wait']},onFail:{flags:{law_tip_missed:true}},checkpoint:true,
   say:`whipple: Mr. Voight never says "please". And he puts "women" where I should have put "ladies". ...Oh, this is dreadful. Oh, I am enjoying it.`}),
  jump('drive','law_tip_missed'),
  talk('whipple',`whipple: "Received. All cars to White Rock." They said RECEIVED! I have never been received before!
   bonnie: Then we've got time for supper, Mr. Whipple.
     > any
   whipple: I have not been asked to supper since the bureau picnic. I had better mind the machine. Would somebody bring me back a little of the... no. No, it would be evidence.`,{onDone:{flags:{law_line_supper:true}}}),
  go(open('hoover_camp',8,10),7,'Go and have supper with your mothers at the Riverbank Hooverville',{checkpoint:true,music:'romance',
   spawn:[who('cumie_barrow','Cumie Barrow','woman_town',open('hoover_camp',6,6),{behavior:'sit'}),who('emma_parker','Emma Parker','woman_town',open('hoover_camp',9,5),{behavior:'sit'}),prop('fire','campfire',open('hoover_camp',7,3))]}),
  st('wait','For once, sit down',{seconds:16,say:`cumie_barrow: You're late. It's beans.
    emma_parker: It is always beans, Cumie.
    clyde: Nobody's coming, Mama. Not tonight. You can take your time.
      > any: Nobody's coming. Not tonight. You can take your time.
      > clyde: Nobody's coming, Mama. Not tonight. You can take your time.
    cumie_barrow: ...I don't know how. Do you know, I've got so I put the plates down and pick them straight up again.
    emma_parker: Then put them down, and leave them there. There. Look at that.`}),
  jump('told'),
  label('drive'),
  st('goto','Get to the Riverbank Hooverville before the raiding party does',{at:open('hoover_camp',8,10),radius:16,timeLimit:110,failGoto:'taken',checkpoint:true,music:'chase',
   spawn:[who('cumie_barrow','Cumie Barrow','woman_town',open('hoover_camp',6,6)),who('emma_parker','Emma Parker','woman_town',open('hoover_camp',9,5)),prop('fire','campfire',open('hoover_camp',7,3))]}),
  st('escort','Take both mothers out through the storm drain',{key:'cumie_barrow',at:open('hoover_camp',34,-20,{layer:'drain'}),checkpoint:true,failIf:[{dead:'cumie_barrow'},{dead:'emma_parker'}],
   spawn:[cop('raid_a','Raiding party',open('hoover_camp',-38,30),'rifle',{behavior:'hostile'}),cop('raid_b','Raiding party',open('hoover_camp',-44,22),'shotgun',{behavior:'hostile'}),cop('raid_c','Raiding party',open('hoover_camp',-34,38),'revolver',{behavior:'hostile'})],
   say:`cumie_barrow: I have a pot on that fire!
    clyde: Leave the pot, Mama!
      > any: Leave the pot, Mrs. Barrow!
      > clyde: Leave the pot, Mama!
      > buck: Leave the pot, Mama!
      > ma_barker: Bring the pot, Mrs. Barrow, it's a good pot! Now run!
    emma_parker: Cumie, for heaven's sake, it's only beans.
    cumie_barrow: Bring my pot, Clyde!
      > any: Bring my pot!
    bonnie: Mrs. Barrow, how's your blood pressure?
      > any
    cumie_barrow: WHO TOLD YOU ABOUT THAT?`}),
  jump('told'),
  label('taken'),
  st('chase','Too late. There is a fire, a pot, and nobody. A police car is climbing the levee with two hats in the back window. Get in front of it',{key:'raid_car',distance:13,path:[road('barrow_station',40),'west_dallas','dallas_station'],music:'chase',checkpoint:true,failIf:[{vehicleDestroyed:'raid_car'}],
   spawn:[cop('raid_d','Raiding party',open('hoover_camp',-30,-20),'revolver',{behavior:'drive',essential:true}),car('raid_car','ford_police','barrow_station',30,{driver:'raid_d'})],
   say:`Radio car: Two women in custody. One of them has hit Officer Dill with a ladle.`}),
  st('hold_up','Open the back door, politely',{key:'raid_d',onDone:{flags:{law_mothers_ride:true}},say:`raid_d: Take them! Take them, mister! She's told me about her knee, her sister's knee, and my HAIR!
      > any: Take them! Take them, please! She's told me about her knee, her sister's knee, and my HAIR!`}),
  st('goto','Take both mothers home by the back roads',{at:front('parker_house',2,6),radius:12,spawn:[who('cumie_barrow','Cumie Barrow','woman_town',front('parker_house',3,3)),who('emma_parker','Emma Parker','woman_town',front('parker_house',1,3))],
   say:`cumie_barrow: He let me keep the ladle.`}),
  label('told'),
  talk('emma_parker',`emma_parker: How long has he been listening?
   bonnie: Thirty-three days.
     > any
   emma_parker: Then he's heard me say good night to you. Every night, after I put the receiver down. I thought I was talking to the wall.
     > any: Then he's heard me say good night to Bonnie. Every night, after I put the receiver down. I thought I was talking to the wall.
   cumie_barrow: Well? Is somebody going to cut that wire, or do I have to climb up there myself?`,{music:'sorrow'}),
  pick('One pair of cutters. One lonely man at the other end.',[
   ['cut','Blow the tap and take Whipple out of that cellar.','cut',{flags:{law_line_cut:true},sympathy:4}],
   ['open','Leave it in. Ring him up, and give the law something to listen to.','open',{flags:{law_line_open:true},fame:3}]],{checkpoint:true}),
  label('cut'),
  st('plant','Set a charge under the kiln house',{item:'dynamite',at:open('cement_works',2,-11,{layer:'cellar'}),fuse:20,say:`whipple: May I take the photostat? And the hot plate?`}),
  st('rescue','Get Mr. Whipple clear',{key:'whipple',at:road('cement_works',-40,6),timeLimit:60,heat:2,onDone:{places:{cement_works:{boarded:true}}}}),
  ending('cut','The telephones of West Dallas went quiet, which nobody liked as much as they had expected. Mr. Whipple took a room over the grocery. On Thursdays he eats at Nell\'s counter, and she tells him about her knee.'),
  jump('done'),
  label('open'),
  go(front('west_dallas_store',5,3),5,'Go back to Nell\'s telephone',{onFoot:true,spawn:[who('cumie_barrow','Cumie Barrow','woman_town',front('west_dallas_store',7,4)),who('emma_parker','Emma Parker','woman_town',front('west_dallas_store',3,4))]}),
  st('minigame','Perform a telephone call for the benefit of the police',{game:'poem',opts:{difficulty:3,title:'A Private Conversation',lines:['Hello, is that you? It is me on the line','We are up in Nebraska, the weather is fine','Clyde has a beard now, and Mama is deaf','And do not tell a soul that there is only one of us left']},
   say:`cumie_barrow: OH, BONNIE, HE HAS NOT GOT A BEARD!
    bonnie: Less, Mrs. Barrow. Do it with less.
      > any
      > kelly: MORE, Mrs. Barrow! From the DIAPHRAGM! ...No? Less? Less.
    emma_parker: Give me that. ...Bonnie, dear? Is it cold in Nebraska?`}),
  ending('open','The transcript for that evening runs to nine pages and is marked "Of the greatest interest". Four carloads of men left for Nebraska in the morning. Somebody on the line was heard trying not to laugh, and then he sneezed.'),
  label('done')],
 rewards:{money:60,sympathy:6,fame:4,items:{red_beans:2,wire_cutters:1},unlock:{flags:{law_line_done:true}}},
 medals:[medal('pencil','Nothing of interest: finish without being detected','stealth'),medal('twenty','Twenty to eight: under 15 minutes','time<900'),medal('pot','Mind the pot: take no damage','noDamage')],
 news:{headline:'BARROW GANG IN NEBRASKA, POLICE LEARN',body:'Authorities say they have information of the highest quality that the fugitives have left Texas. Asked for the source, a spokesman said only that it was a private matter, and that he hoped the lady\'s knee was better.'},
 epilogue:'In a drawer in Washington there are eight hundred pages of two mothers talking. They mostly talk about whether the children are eating.'};

// 11. Hamer has a map. He has left the door on the latch.
const pins={
 ...side('pins','Room Nine','Red Crown Tourist Court, late April 1934',783,giver('Slim Dawkins','man_town','platte_store','slim_dawkins'),
  'A quiet man has taken the cabin at the Red Crown where Buck was shot. He has a map on the wall, he sleeps in his car, and every night at eight he goes for pie.',{missions:['sm_law_line','st_22_red_crown','st_28_the_quiet_man']}),
 setup:{hour:19.2,weather:'fog'},
 stages:[
  talk('slim_dawkins',`slim_dawkins: I forget faces at fifty cents a face. This one I'd pay fifty cents to forget.
   clyde: What does he want?
     > any
     > nelson: So what's he want?
   slim_dawkins: Pie. Eight o'clock, my counter, last stool, back to the wall. Never asks a thing. He took a cabin at the Red Crown and he doesn't sleep in it, he sleeps in his car. My cousin does the sheets. She says there's a map on the wall full of pins.
   bonnie: Which cabin?
     > any
     > st_clair: Which cabin did he take?
   slim_dawkins: ...I'd sooner not say, Miss Parker.
     > any: ...I'd sooner not say.
   clyde: Which cabin, Slim?
     > any
   slim_dawkins: Nine. The one with the new door.`,
   {spawn:[who('slim_dawkins','Slim Dawkins','man_town',inn('platte_store',1,1))],checkpoint:true,music:'tension'}),
  cut('The Red Crown, nine months after',[
   shot('red_crown',[22,6,34],'red_crown',5,null,{to:[-6,-1,-6],fov:36}),
   shot('red_crown',[5,1.7,11],'red_crown',6,`bonnie: They painted it.
     > any
    clyde: They missed some.
      > any
      > if party 2`,{fov:30}),
   shot('red_crown',[-3,1.7,9],'red_crown',6,`clyde: Buck was on that step. He was trying to get up. He kept saying sorry to me, for being heavy.
    bonnie: You don't have to go in there.
      > any: Nobody has to go in there.
      > bonnie: You don't have to go in there.
      > if party 2
    clyde: Yes, I do. That's why he picked it.
      > any: Yes, we do. That's why he picked it.
      > clyde: Yes, I do. That's why he picked it.
      > if party 2`,{fov:30})],{music:'sorrow'}),
  {type:'switch',to:'bonnie'},
  go(inn('platte_store',-3,1),4,'Eight o\'clock. Take the stool behind Frank Hamer, back to back',{onFoot:true,checkpoint:true,
   spawn:[ped('frank_hamer','hamer','Frank Hamer',inn('platte_store',-4,0),'sit',{resident:'frank_hamer',essential:true,faction:'ranger',weapon:'colt45'}),{...ped('supper','man_town','Supper customer',inn('platte_store',2,-2),'sit'),count:6,spread:4},car('hamer_car','ford_v8_sedan','red_crown',14,{locked:true,color:0x1a1a1a})]}),
  talk('frank_hamer',`frank_hamer: The apple is better than the pecan.
   bonnie: I always have the pecan.
     > any: The pecan's what I always have.
     > bonnie: I always have the pecan.
     > dillinger: I'm a pecan man, myself.
     > ma_barker: It wants more salt, the pecan. I always have it anyhow.
     > as: pie
   frank_hamer: I know it.
   bonnie: ...You're travelling on business?
     > any
     > st_clair: ...You are travelling on business?
     > as: pie
   frank_hamer: I am looking for a boy who drives all night and never gets anywhere. He goes round. Dallas, Joplin, Louisiana. Like a mule at a mill. I thought at first he was running. He is only going to see his folks.
     > any
   bonnie: That doesn't sound so wicked.
     > any
     > floyd: That don't sound so wicked.
     > as: pie
   frank_hamer: No, ma'am. That is just what makes it easy.
     > any: No. That is just what makes it easy.`),
  {type:'switch',to:'clyde'},
  st('sneak','While he eats, get to the window of cabin nine',{at:back('red_crown',4,2),detectors:['watch_a','watch_b'],music:'tension',checkpoint:true,
   spawn:[cop('watch_a','Hamer\'s partner',front('red_crown',8,6),'rifle',{faction:'ranger',preset:'ranger'}),cop('watch_b','County deputy',back('red_crown',-12,9),'shotgun',{behavior:'wander'})]}),
  st('minigame','Open the window',{game:'lockpick',opts:{difficulty:3,label:'Window catch, stiff'}}),
  st('photograph','Photograph the map',{at:inn('red_crown',4,-2),spawn:[prop('lamp','lantern',inn('red_crown',3,-2))],
   say:`clyde: Lord. It's all of it. Every place we ever slept. There's one for the mules.
     > any
     > dillinger: Well, I'll be. It's all here. Every place they ever slept. That's not a policeman's map, that's a biography.
     > as: window
    clyde: Green for food. White for family. And one red one, all on its own, on a dirt road below Gibsland.
      > any
      > as: window`}),
  ...recall('open','law_line_open',null,`clyde: Nebraska. He's got one pin in Nebraska, off the edge, in the wallpaper. He's hung his hat on it.
    > any
    > as: window`),
  ...recall('peck','law_peck_works',null,`clyde: And six in Kansas, in a row, all labeled "O. Peck". He has used them to hold up his laundry list.
    > any
    > as: window`),
  pick('Sixty-two pins. You could move any one of them. Pie does not take long.',[
   ['red','Move the red one. Anywhere but that road.','red',{flags:{law_pin_true:true}}],
   ['false','Leave the red one alone. Move a harmless one, where he will notice it.','false',{flags:{law_pin_false:true}}],
   ['none','Do not touch any of them.','none',{flags:{law_pin_none:true}}]],{checkpoint:true}),
  label('red'),
  st('interact','Move the red pin',{at:inn('red_crown',4,-2),prompt:'Put it in Arkansas',hold:2,say:`clyde: There. Go and sit in Arkansas.
    > any
    > nelson: There. Go sit in Arkansas. See how YOU like it.
    > as: window`}),
  jump('note'),
  label('false'),
  st('interact','Move the pin at the County Fairground',{at:inn('red_crown',4,-2),prompt:'Put it on the Ozark cave',hold:2,say:`clyde: Bonnie would like this. I'm lying in pins.
    > any: Now somebody's lying in pins.
    > clyde: Bonnie would like this. I'm lying in pins.
    > ma_barker: There. I'd have used a better class of pin.
    > as: window`}),
  jump('note'),
  label('none'),
  st('interact','Straighten the corner of the map where it has come loose',{at:inn('red_crown',4,-2),prompt:'Lift the corner',hold:2}),
  label('note'),
  talk(null,`clyde: There's a piece of paper under here. It has my name on it.
    > any: There's a piece of paper under here. It's addressed.
    > clyde: There's a piece of paper under here. It has my name on it.
    > bonnie: There's a piece of paper under here. It has Clyde's name on it.
    > as: window
   clyde: "Mr. Barrow. Move whichever you like. The ones you move are the ones that are right. The window sticks, lift as you push. F. Hamer."
     > any
     > as: window`,{music:null}),
  {type:'switch',to:'bonnie'},
  talk('frank_hamer',`frank_hamer: He will have found it by now.
    > any: Your friend will have found it by now.
   bonnie: Found what?
     > any
     > as: pie
   frank_hamer: Do not turn round, Miss Parker. I have not, and I have wanted to. There are nine people eating supper in this room, and I counted them before I sat down. I expect you did too.
     > any: Do not turn round. I have not, and I have wanted to. There are nine people eating supper in this room, and I counted them before I sat down. I expect you did too.
   bonnie: You could have had us both tonight.
     > any: You could have finished it tonight.
     > as: pie
   frank_hamer: Not without the waitress. ...I will finish this pie. It will take me two minutes. After that I am going to go out and start my car.
     > any
   bonnie: What did you come here for, if it wasn't that?
     > any
     > ma_barker: Then what did you come in here for, if it wasn't that?
     > as: pie
   frank_hamer: I had never heard your voice. A man ought to know what it is he is doing.
     > any: I had never heard any of you speak. A man ought to know what it is he is doing.`,{checkpoint:true,music:'tension'}),
  {type:'switch',to:'clyde'},
  st('interact','You have two minutes. See to his car',{at:{spawn:'hamer_car'},prompt:'Let the air out of all four tyres',hold:3,timeLimit:120,say:`clyde: There's a pump on the back seat. He's left a pump on the back seat, with a ribbon on it.
    > any
    > dillinger: He's left a tyre pump on the back seat. With a ribbon on it. I don't like this one. I like him, I mean. I don't like it.
    > as: window`}),
  st('lose','Collect Bonnie and get away from Hamer\'s partner',{key:'partner_car',distance:320,heat:2,music:'chase',
   spawn:[car('partner_car','ford_v8_b400','red_crown',-20,{driver:'partner'}),cop('partner','Hamer\'s partner',road('red_crown',-20,3),'rifle',{behavior:'drive',faction:'ranger',preset:'ranger'})],
   say:`bonnie: Drive. Just drive. He knew the pie, Clyde. He knew which pie.
     > any: Drive. Just drive. He knew the pie. He knew which pie.
     > bonnie: Drive. Just drive. He knew the pie, {other}. He knew which pie.
     > ma_barker: Drive. He knew about the pie. I've never told a soul about the pie.
     > as: pie
    clyde: Which way?
      > any
      > if party 2
    bonnie: Any way we've never been!
      > any
      > nelson: ANY way! A NEW way!
    clyde: ...There's not one.
      > any
      > if party 2`}),
  st('goto','Stop at the Dexfield crossroads. One road goes home, and one does not',{at:road('dexfield_park',-30,0),radius:16,checkpoint:true,say:`bonnie: We could go left. Tonight. We could go left and just never go back.
    > any
    > dillinger: Left's California. I'm only mentioning it. A fellow could go left.
    clyde: It's Mother's Day in three weeks.
      > any
    bonnie: I know it is.
      > if cast clyde`}),
  jump('t','law_pin_true'),jump('f','law_pin_false'),
  ending('none','You touched nothing. In the morning Hamer dusted the pins for fingers, and found none, and sat looking at the map for a good while. Then he took them all out, except the red one.'),
  jump('done'),
  label('t'),
  ending('red','In the morning Hamer found the red pin in Arkansas. He took the rest down, one at a time, and put them back in their box. Then he moved the red one home, and asked Slim for a slice of the pecan.'),
  jump('done'),
  label('f'),
  ending('false','Hamer lost four days to the Ozark cave. He was not angry. He wrote in his notebook that the boy had moved one, and which one he had not, and he underlined the second part.'),
  label('done')],
 rewards:{money:80,sympathy:2,fame:7,items:{road_map:1,pie:1},unlock:{flags:{law_pins_done:true}}},
 medals:[medal('pie','Two minutes of pie: under 14 minutes','time<840'),medal('ribbon','He counted them too: nobody killed','noKills'),medal('window','It sticks: finish without being detected','stealth')],
 news:{headline:'FORMER RANGER "ENJOYING THE COUNTRY"',body:'Frank Hamer, lately of the Texas Rangers, was seen in Missouri this week with four flat tyres and a hand pump. Asked if he was any nearer to the Barrow gang, he said that he had been about four feet from it.'},
 epilogue:'There were sixty-two pins on the map. One of them was on the Sailes Road.'};

// Which crews may play, Bonnie's limp after the burn, and what other crews read. See "Any crew" in docs/ARCHITECTURE.md.
export default withCrew([alibi,costs,prints,penny,dime,everybody,picture,stories,badge,line,pins],{
 sm_law_alibi:{cast:['clyde']},
 sm_law_costs:{cast:['clyde','bonnie'],text:{
  'Leave the car and your gun with Bonnie':'Leave the car and your gun with somebody you trust. Loiter'}},
 sm_law_prints:{cast:['clyde','bonnie'],text:{
  'Ink all ten fingers':'Ink all ten fingers and sign it. "He never touched it. I did."'}},
 sm_law_dime:{cast:['bonnie']},
 sm_law_everybody:{cast:['clyde'],limp:true},
 sm_law_picture:{cast:['clyde','bonnie'],limp:true,text:{
  'Bonnie has seen a second':'There is a second camera behind the livery stable. Go and see what it is pointed at'}},
 sm_law_stories:{cast:['clyde','bonnie'],limp:true},
 sm_law_badge:{limp:true,text:{
  'Seventy cents for the biscuits':'Seventy cents for the biscuits was entered in the parish accounts. It is not known how the bandit responsible enjoyed the experience.',
  'The judge heard the case':'The judge heard the case in nine minutes. Calvin Reese was given his job back and declined it. The parish record shows that on the night in question the acting sheriff was a Mr. C. Smith, who left no address.'}},
 sm_law_line:{cast:['clyde','bonnie'],limp:true},
 sm_law_pins:{cast:['clyde','bonnie'],limp:true,text:{
  'Collect Bonnie and get away':'Get everybody out, and away from Hamer\'s partner'}},
 sm_law_penny:{text:{
  'Bonnie asks for a lift':'Ask for a lift, and give directions'}},
});
