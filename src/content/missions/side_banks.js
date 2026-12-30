// The bank robberies (docs/HEISTS.md). One to six players, any of the ten characters; the dialogue is written for Clyde and Bonnie, who are always in the story.
// Every job: case it, prepare one thing, choose a way in (door, con or dark), take the money, get away, split it.
// Flags. bk_<town>_done, and how: bk_<town>_door | _con | _dark.  Grapevine also: gv_wire | gv_car | gv_hay (what was prepared) gv_doubt gv_roof_left | gv_roof_taken gv_goodbye gv_signed.
import {F,I,B,R,go,talk,pick,use,st,label,jump,branch,ped,who,parked,car,thing,prop,on,RH,giver,withCrew} from './_story_kit.js';
const BANK='grapevine_bank',STORE='grapevine_store';
// The one road out: from the store towards West Dallas.
const ROAD=on(STORE,'west_dallas',.3);
// a question against the clock: options [id, text, good?]. A poor answer, or none in time, goes to <name>_bad; both roads meet again at <name>_on
const quiz=(name,seconds,prompt,options,good,bad,badDone,goodDone={})=>[pick(prompt,options.map(([id,text,ok])=>[id,text,name+(ok?'_good':'_bad')]),{timeLimit:seconds,failGoto:name+'_bad'}),
 label(name+'_good'),talk(good,{objective:'Keep it going',onDone:goodDone}),jump(name+'_on'),label(name+'_bad'),talk(bad,{objective:'That went badly',onDone:badDone}),label(name+'_on')];
const folk=(key,preset,name,at,x={})=>ped(key,preset,at,{name,faction:'civilian',...x});
// A use point of the building instead of a distance from its middle: safe, work:teller, seat:customer, guard... docs/unreal/missions.md
const on_=(at,mark)=>({...at,mark});

const grapevine={ id:'bk_grapevine', title:'Lunch', kind:'side', theme:'bank', giver:giver('Knuckles Doyle','gangster','dallas_boxing','knuckles_doyle'),
 requires:{missions:[],flags:{},heatMax:1,afterDay:122}, date:'July 1932',
 blurb:'Grapevine has a bank that opens two hours a week. It has one guard, one clerk, one old safe and one road out. On Mondays the money comes to work in a lunch pail.',
 setup:{hour:8.5,weather:'clear',weapons:{revolver:24},holds:[BANK]},
 stages:[
  talk(`knuckles: You two ever do a bank? I mean on purpose.
   clyde: Filling stations. A grocery.
      > any
      > dillinger: I got nine years for a grocery. I've gone off them.
      > nelson: Cars, mostly. Why, who's asking?
      > kelly: Oh, all sorts. Ask anybody.
      > ma_barker: I have raised four boys, mister. I have seen worse than you.
      > st_clair: I ran a bank of my own, in Harlem. The customers were happier.
      > floyd: A payroll in St. Louis. It wasn't much, and I got caught.
   knuckles: Then start small. Home Bank of Grapevine. It's a branch. It's a branch of a branch. Ten to twelve on a Monday, and the rest of the week it's a room with a door on it.
   bonnie: Who minds it?
      > any
   knuckles: Clerk by the name of Frye. Been stuck up four times and says "excuse me" to the guns. One guard, sits down for a living. Safe's older than the town.
   clyde: So what's wrong with it?
      > any
      > st_clair: And yet you are selling it. What is wrong with it?
      > ma_barker: There's always a worm. Where's the worm?
   knuckles: One road. In on it, out on it. Everybody who ever hit that bank did the bank fine.
   knuckles: Look it over first. Ten percent for the tip, and you never met me.`,{with:'knuckles',objective:'Hear about the bank from Knuckles Doyle',spawn:[who('knuckles','Knuckles Doyle','gangster',I('dallas_boxing',0,-2),'knuckles_doyle')]}),

  // ---- 1. case it
  go(R(BANK,-45),'Drive to Grapevine and stop short of the bank',{inVehicle:true,checkpoint:true,music:'town',doors:{'grapevine_bank/vault':'open'},
   spawn:[who('frye','Leland Frye','banker',on_(I(BANK,0,-3),'work:teller'),'leland_frye',{behavior:'work'}),folk('askew','guard','Dewey Askew',on_(I(BANK,3,1),'seat:customer'),{behavior:'sit',weapon:'shotgun',faction:'guard',essential:true}),
    who('abner','Abner Hobbs','man_town',F(STORE,1,2),'abner_hobbs'),folk('loomis','woman_town','Mrs. Loomis',on_(I(BANK,-1,1),'stand:customer'),{behavior:'idle',essential:true}),parked('broom_car','chevrolet_confederate',STORE,14,{color:'#5a2a22'}),car('hay_wagon','wagon',R(STORE,-30,5),RH(STORE,-30))],
   say:`bonnie: That's the bank? I've had bigger closets.
      > any
      > st_clair: That is a bank? I have had larger handbags.
      > kelly: That's it? I got a bathtub bigger than that.
      > blanche: That's the bank? Our Sunday school was bigger.
      > dillinger: That's the bank? You could vault the counter and land in the street.
    clyde: Leave your gun under the seat. We're only looking.
      > any
      > ma_barker: Guns under the seat, and wipe your feet. We're only looking.`}),
  use('@frye','Open an account with one dollar','Go in as a customer and open an account',{onFoot:true,hold:2,failIf:[{kills:1}],say:`frye: Good morning, is it a deposit? It is? (It's a deposit.) Oh, this is very nice.
    frye: Name, address, occupation. You may leave occupation. People do.
    bonnie: Is it safe here, Mr. Frye? My dollar and I have been through a lot.
      > any
      > ma_barker: Is it safe here, young man? I've had this dollar since the war.
      > st_clair: Is it safe here, Mr. Frye? I have been disappointed by banks before.
      > nelson: It safe in here? It don't look safe.
      > floyd: Is it safe here, Mr. Frye? My daddy's bank said it was.
    frye: Perfectly. I bring the week's money over from Kilgore myself. No one ever suspects the, um. The arrangement.
    clyde: That your lunch?
      > any
      > ma_barker: Is that all you're having for lunch?
    frye: Yes. It says so.`}),
  st('photograph',{at:on_(I(BANK,0,-5),'safe'),objective:'Get a good look at the safe behind the counter',say:`bonnie: Handle's worn on one side. Low down. Like something's been kicking it.
      > any
    loomis: He does kick it. Third one from the bottom, and he begs its pardon.`}),
  use('@askew','Pass the time of day','Find out about the guard',{hold:1.5,say:`askew: I'm not asleep.
    clyde: Never said you were.
      > any
    askew: I sleep between one and two. It's in my terms. Nights I walk round it with a lantern, and that's worse, because then it's just me and the building.`}),
  go(B(BANK,2,3),'Go round the back and see what is there',{onFoot:true,checkpoint:true,spawn:[prop('wire_pole','telephone_pole',B(BANK,4,8))],say:`clyde: Back door. Two-dollar lock.
      > any
      > dillinger: Back door. Two-dollar lock, and they were robbed.
    bonnie: And one telephone wire, all by itself, going over to the store and off to Dallas. Looks lonesome.
      > any
    clyde: That wire's how come nobody gets past Dove Road.
      > any`}),

  // ---- 2. prepare one thing
  pick('Frye goes home at noon and takes the pail with him. There is time to do one thing first.',[
   ['wire','Cut the telephone wire. Nobody calls ahead of us','p_wire',{gv_wire:true}],
   ['car','Leave a second car at Dove Road. They will be looking for ours','p_car',{gv_car:true}],
   ['hay','Move that hay wagon to where the road is narrow','p_hay',{gv_hay:true}]]),
  label('p_wire'),
  use(B(BANK,4,8),'Cut the wire','Cut the telephone wire behind the bank',{hold:4,cuts:BANK,say:`bonnie: What if somebody needs a doctor?
      > any
      > blanche: What if somebody needs a doctor? I'm asking. Somebody always does.
      > nelson: What if somebody calls the law while you're up there admiring it?
    clyde: Then we'll be quick.
      > any
    abner: (from across the road) Hello? Hello, Cora? ...Well, she's hung up on me. She's never hung up on me.`,onDone:{opinions:{abner_hobbs:-4}}}),
  jump('plan'),
  label('p_car'),
  st('steal',{vehicle:'broom_car',deliver:'grapevine_road',objective:'Take the broom salesman\'s Chevrolet and leave it at Dove Road',say:`clyde: Follow me in ours.
      > any
    bonnie: There's four dozen brooms in the back of that.
      > any
    clyde: Then nobody'll wonder why it's sitting there. Who'd steal it?
      > any`}),
  go(R(BANK,-45),'Ride back to the bank',{inVehicle:true}),
  jump('plan'),
  label('p_hay'),
  st('steal',{vehicle:'hay_wagon',deliver:ROAD,objective:'Drive the hay wagon to the narrow part of the road and leave a gap to get by',say:`bonnie: You ever driven a mule?
      > any
      > floyd: Get over, sweetheart. ...I grew up behind one of these.
      > st_clair: I will not be driving the mule.
    clyde: I've been driven by one.
      > any
      > floyd: Since I was six. You talk to the left ear.
      > ma_barker: I was married to one.
    bonnie: Leave room for us. Then we pull it across behind.
      > any`}),
  go(R(BANK,-45),'Go back to the bank',{}),
  label('plan'),

  // ---- 3. the way in
  pick('Ten minutes to twelve.',[
   ['door','Go in the front with guns. Quick, loud, and the guard is awake','door',{bk_grapevine_door:true}],
   ['con','Go in as the state bank examiner. Slow, polite, and he will show us everything','con',{bk_grapevine_con:true}],
   ['dark','Come back tonight. Nobody to scare, but the pail will be gone','dark',{bk_grapevine_dark:true}]],{checkpoint:true,hour:11.8}),

  // ---- 3a. the front door
  label('door'),
  go(F(BANK,0,1),'Walk up to the front door',{onFoot:true,music:'tension',say:`clyde: Two minutes. You watch the lady and the street.
      > any
      > dillinger: Two minutes. I'm going over the counter. You watch the lady and the street.
      > nelson: Two minutes. Anybody moves, that's their lookout.
      > ma_barker: Two minutes, and nobody swears in front of that lady.
    bonnie: And you watch your manners.
      > any
      > nelson: I got manners. Ask anybody I left standing.
      > floyd: Yes, ma'am. My mother raised me.`}),
  st('hold_up',{key:'askew',objective:'Get the drop on the guard before he stands up',failIf:[{dead:'askew'},{dead:'loomis'}],music:'shootout',say:`clyde: Morning. Leave it on the floor.
      > any
      > ma_barker: Put that down before you hurt yourself, dear.
      > kelly: You know what this is? Then leave yours on the floor.
      > st_clair: Good morning. You will put that on the floor, please.
    askew: It is on the floor. I can't reach it from here. That's what I told them when they bought the chair.
    loomis: Is this a robbery? Leland, is this one?
    frye: Yes, Mrs. Loomis. (It's all right. I know this part.)`}),
  st('rob',{at:BANK,min:340,till:'Take the lunch pail',objective:'Take the money out of the lunch pail',failIf:[{dead:'frye'},{dead:'askew'},{dead:'loomis'}],say:`clyde: Mr. Frye. I'd like your lunch.
      > any
      > ma_barker: Mr. Frye, dear. Give me the pail.
      > st_clair: Mr. Frye. I have come for your lunch.
      > nelson: The pail. Not the sandwich. The pail.
    frye: How did you... (Everyone always knows. I can't understand it.)
    bonnie: Clyde, there's a sandwich.
      > bonnie: {other}, there's a sandwich.
      > any: {other}, there's a sandwich.
      > ma_barker: {other}, there's a sandwich. Don't you dare. That's his.
    frye: Egg.`,onDone:{heat:1.5}}),
  pick('The drawer and the pail are empty. The old safe is still shut, and a bell has started ringing across the road.',[
   ['safe','Stay for the safe','door_safe'],
   ['leave','Leave it. We have what we came for','box']]),
  label('door_safe'),
  use(on_(I(BANK,0,-5),'safe'),'Kick the safe where he shows you','Open the safe. It sticks',{hold:7,failIf:[{dead:'frye'},{dead:'loomis'}],say:`frye: Third rivet from the bottom. Not so hard. No, harder than that.
    loomis: Say you're sorry to it.
    clyde: I'm not saying sorry to a safe.
      > any
      > nelson: I ain't saying sorry to no safe.
      > dillinger: I've been polite to worse. ...Sorry.
      > floyd: Beg your pardon, old girl.
    frye: It does help.`,onDone:{money:180,heat:1}}),
  jump('box'),

  // ---- 3b. the con
  label('con'),
  use('@frye','Introduce yourselves','Tell Mr. Frye the examiners are here',{onFoot:true,hold:2,music:'tension',say:`bonnie: Mr. Leland Frye? This is Mr. Penhallow, of the State Banking Department. I am his secretary. He does not shake hands.
      > as: secretary
      > any
    frye: Oh, good heavens. On a Monday?
    clyde: Hm.
      > as: examiner
      > any
    frye: You were in this morning. You opened an account. (You were testing me. That is so thorough.)`}),
  pick('He has a pencil ready. "Will you want it by the short form, Mr. Penhallow, or the long?"',[
   ['quiet','Say nothing. Look at him, and write something down','con_ok'],
   ['long','"The long form, Mr. Frye. I have all day."','con_ok'],
   ['smart','"The new form. From Austin."','con_doubt',{gv_doubt:true}]]),
  label('con_doubt'),
  talk(`frye: There is a new form?
   bonnie: Since Thursday.
      > as: secretary
      > any
   frye: Prudence would have written. She writes to me about forms. (We're quite open with each other about forms.)
   clyde: Hm.
      > as: examiner
      > any
   frye: No. No, of course. I'll just look into it afterwards.`,{with:'frye',objective:'Do not let him think about it'}),
  label('con_ok'),
  talk(`frye: It sticks. One has to... would you turn round, please? I beg its pardon, and I would rather not be watched.
    clyde: (turning round) Hm.
      > as: examiner
      > any
    loomis: (getting up, with a jar of pennies) Leland? You've put the sign to Closed. You're never closed. Who are these people?`,{with:'frye',objective:'Turn your back, and do not look round',move:{frye:on_(I(BANK,0,-5),'safe'),loomis:I(BANK,0,2)}}),
  ...quiz('con_jar',14,'Behind you the safe is clicking. In front of you Mrs. Loomis is unscrewing the jar.',[
   ['count','Hold out both hands for the pennies. "We are counting everything today, ma\'am"',true],['shush','Put a finger to your lips and point at the safe',true],['out','"Bank\'s closed. Come back tomorrow"',false]],
   `loomis: Well, it's about time somebody did. There's four hundred and eleven. I'll wait.
    frye: (to the safe, very low) I know. I know. I'm sorry. Three to the left.
    bonnie: ...Four hundred and nine, four hundred and ten. You're quite right, Mrs. Loomis.
      > as: secretary
      > any`,
   `loomis: Tomorrow's Tuesday. He does the birds on Tuesday. I'm going across to ask Abner what's going on.
    bonnie: (without moving her lips) Mr. Penhallow, I believe that we have about two minutes.
      > as: secretary
      > any`,{heat:1}),
  use(on_(I(BANK,0,-5),'safe'),'Turn round now','Mr. Frye has got it open',{hold:2,failIf:[{kills:1},{heatAbove:3}],say:`frye: There. That is the float, that is the drawer, that is the pail, and that is everything. Six hundred and ten dollars. And a sandwich.
    bonnie: Mr. Penhallow will take it to Dallas to be counted.
      > as: secretary
      > any
    frye: All of it? They usually leave me the pennies.`}),
  use('@frye','Sign for it','Sign Mr. Frye\'s receipt',{hold:1.5,say:`frye: Would you mind signing for it? (I always ask. Nobody ever has.)`}),
  pick('He turns the book round and holds out the pen with both hands.',[
   ['name','Sign it "H. Penhallow, Examiner"','con_out'],
   ['true','Sign it "Clyde Barrow"','con_true',{gv_signed:true},{fame:3,heat:1}]]),
  label('con_true'),
  talk(`frye: Thank you. That's a very clear hand. "Clyde Barr..."
      > any: Thank you. That's a very clear hand. "{full}."
   frye: Oh.
   frye: You signed. You actually signed for it. Do you know how much easier this makes my Tuesday?
   bonnie: Have a good afternoon, Mr. Frye.
      > any`,{with:'frye',objective:'Let him read it'}),
  label('con_out'),
  st('wait',{seconds:2,onDone:{money:610,heat:1}}),
  jump('box'),

  // ---- 3c. after dark
  label('dark'),
  go(R(BANK,-60),'Wait for night, down the road with the lamps off',{inVehicle:true,hour:23,music:'tension',checkpoint:true,spawn:[folk('askew','guard','Dewey Askew',F(BANK,2,2),{behavior:'wander',weapon:'shotgun',faction:'guard',essential:true})],remove:['loomis','frye'],
   say:`bonnie: There goes his lantern. Round the side. Now he's stopped.
      > any
    clyde: What's he doing?
      > any
    bonnie: Talking to the building.
      > any`}),
  st('sneak',{at:{...B(BANK,0,1),door:'back'},detectors:['askew'],objective:'Reach the back door while the guard walks round the front',failIf:[{detected:true}],failMessage:'Askew raised the lantern, and then the street',say:`askew: (to the wall) It's nothing to do with you. You're a good bank. It's them.`}),
  st('minigame',{game:'lockpick',at:{...B(BANK,0,1),door:'back'},opts:{difficulty:1,label:'Back door'},objective:'Open the back door'}),
  st('minigame',{game:'safecrack',at:on_(I(BANK,0,-5),'safe'),doors:{'grapevine_bank/back':'open','grapevine_bank/vault':'open'},opts:{difficulty:2,label:'The old safe'},objective:'Open the safe quietly',checkpoint:true,say:`clyde: Don't kick it. He'll hear.
      > any
    bonnie: What does it want, then?
      > any
    clyde: Same as anybody. Patience.
      > any
      > dillinger: Three to the left, and somebody to believe in it.`}),
  st('wait',{seconds:2,objective:'Empty the safe',say:`bonnie: A hundred and twelve dollars. And a page of footprints, numbered.
      > any
    clyde: Footprints?
      > any
    bonnie: It's a waltz. Put that back.
      > any`,onDone:{money:112}}),

  // ---- 4. what else was in it
  label('box'),
  pick('At the back there is a cigar box tied with ribbon. The lid says METHODIST ROOF, $61.40, PLEASE.',[
   ['leave','Leave it where it is',null,{gv_roof_left:true},{sympathy:3,opinions:{leland_frye:5,abner_hobbs:5}}],
   ['take','Take it. It is money','roof_taken',{gv_roof_taken:true},{money:61.4,sympathy:-5,opinions:{leland_frye:-8,abner_hobbs:-12}}],
   ['add','Leave it, and put five dollars in',null,{gv_roof_left:true},{money:-5,sympathy:6,opinions:{leland_frye:8,abner_hobbs:9}}]]),
  talk(`bonnie: Whoever tied that ribbon did it more than once.
      > any
   clyde: Come on. It's a roof. They can pray under it.
      > any`,{objective:'Close the lid'}),
  jump('part'),
  label('roof_taken'),
  talk(`bonnie: That's the church's.
      > any
   clyde: It's a cigar box.
      > any
      > nelson: It's a cigar box. It's got money in it. That's what we came for.
      > st_clair: It is a cigar box with forty subscribers. I know precisely what that is.
   bonnie: It says please, Clyde.
      > bonnie: It says please, {other}.
      > any: It says please, {other}.
      > blanche: It says please. My father kept a box like that.`,{objective:'Pick up the box'}),
  label('part'),
  jump('out','bk_grapevine_dark'),jump('out','bk_grapevine_con'), // at night nobody is there, and the examiner has already said his goodbyes
  pick('Mr. Frye is standing very straight behind the counter, waiting for you to go.',[
   ['bye','Say goodbye','said',{gv_goodbye:true},{sympathy:2,opinions:{leland_frye:12}}],
   ['go','Just go','out']]),
  label('said'),
  talk(`bonnie: Goodbye, Mr. Frye. Thank you for your trouble.
      > any
   frye: Goodbye! (That's two. That's two out of five.)`,{with:'frye',objective:'Say goodbye'}),

  // ---- 5. one road out
  label('out'),
  st('enter',{vehicle:'any',objective:'Get to a car',checkpoint:true,music:'chase'}),
  ...branch([
   ['gv_wire',[go(ROAD,'Take the road out of Grapevine. It is the only one',{inVehicle:true,say:`clyde: Dove Road's coming up. This is where they stand.
      > any
     bonnie: Nobody's standing.
      > any
     clyde: Nobody told them.
      > any`,onDone:{heat:-1}})]],
   ['gv_car',[go('grapevine_road','Get to the car you left at Dove Road',{inVehicle:true,say:`bonnie: They'll have our plate by now.
      > any
      clyde: Good. They can keep it.
      > any
      > kelly: Good. I hope they spelled it right.`}),
     st('enter',{vehicle:'broom_car',objective:'Change cars',say:`bonnie: Move the brooms.
      > any
      > ma_barker: Move those brooms. And don't sit on that hat.
      > st_clair: I am not sitting on the brooms.
      clyde: There's no place to move them to.
      > any
      bonnie: Then hold some.
      > any`,onDone:{heat:-1.5}})]]],
   [go(ROAD,'Get past the hay wagon',{inVehicle:true,say:`clyde: Through the gap. Mind the paint.
      > any`}),
    use(ROAD,'Pull the wagon across','Close the road behind you',{hold:4,onFoot:true,across:'hay_wagon',say:`bonnie: Pull, you ugly thing. Not you, honey.
      > any
     clyde: That'll hold them till somebody finds the man who owns the mule.
      > any`,onDone:{heat:-1.5}}),
    st('enter',{vehicle:'any',objective:'Back in the car'})]),
  // the examiner's trick lasts until Frye checks the form
  jump('doubt_on','gv_doubt'),jump('lose'),
  label('doubt_on'),
  st('survive',{seconds:40,objective:'Frye has looked up the form. Hold off the first police car',spawn:[parked('law_car','ford_police',STORE,-40,{driver:'constable'}),ped('constable','deputy',R(STORE,-40,2),{name:'County constable',faction:'police',behavior:'hostile',weapon:'revolver'})],heat:2,say:`bonnie: He wrote to Prudence, didn't he.
      > any
    clyde: He didn't have to write. Look behind you.
      > any`}),
  label('lose'),
  st('escape',{heatBelow:1,objective:'Lose the law before you go back to Dallas',checkpoint:true}),

  // ---- 6. the split
  go(F('dallas_boxing',0,3),'Take Knuckles Doyle his ten percent',{music:'explore',spawn:[who('knuckles','Knuckles Doyle','gangster',I('dallas_boxing',0,-2),'knuckles_doyle')]}),
  ...branch([
   ['bk_grapevine_con',[talk(`knuckles: He showed you the safe. He opened it for you.
     clyde: Hm.
      > any
     bonnie: He's still doing it. He's been Mr. Penhallow since noon.
      > any
     knuckles: Nobody fired a shot, nobody's looking for nobody. I been in this business thirty years and I never once thought of asking.`,{with:'knuckles',objective:'Split the money',onDone:{money:-61}})]],
   ['bk_grapevine_dark',[talk(`knuckles: A hundred and twelve dollars.
     bonnie: And nobody woke up.
      > any
     knuckles: The money goes home at noon, sweetheart. I told you it was a lunch pail. You went for supper.
     clyde: Nobody got scared, neither.
      > any
     knuckles: Sure. Eleven bucks. I'll buy a hat.`,{with:'knuckles',objective:'Split the money',onDone:{money:-11}})]]],
   [talk(`knuckles: I heard it on the police radio. They got you down as five men with a machine gun.
     bonnie: It was the two of us and a lady with a pass book.
      > any: It was just us and a lady with a pass book.
     knuckles: It'll be ten men by Friday. That's how you get a name. Enjoy it, it's the only thing you don't have to split.`,{with:'knuckles',objective:'Split the money',onDone:{money:-35}})])],
 rewards:{money:0,sympathy:0,fame:4,items:{},unlock:{flags:{bk_grapevine_done:true}},opinions:{knuckles_doyle:6},places:{grapevine_bank:{guarded:true}}},
 medals:[{id:'gv_quiet',text:'Nobody sees a thing',test:'stealth'},{id:'gv_gentle',text:'Nobody is hurt',test:'noKills'},{id:'gv_clean',text:'Not a scratch on you',test:'noDamage'},{id:'gv_quick',text:'Done inside fifteen minutes',test:'time<900'}],
 news:{headline:'GRAPEVINE BANK LOSES ITS LUNCH',body:'The Home Bank of Grapevine reported a loss on Monday. Mr. L. Frye, clerk, was unhurt. He has asked whether anybody signed for it. The Methodist ladies state that their roof fund is being counted.'},
 epilogue:'The next Monday Mr. Frye carried the money to Grapevine in a hat box. On the lid he had painted HAT.' };


// ---------------------------------------------------------------- 2. GIBSLAND: a banker who is afraid of thunder, and a town that shoots back
const GIB='gibsland_bank';
const gibsland={ id:'bk_gibsland', title:'Thunder', kind:'side', theme:'bank', giver:giver('Lucille Broussard','woman_town','gibsland_store','lucille_broussard'),
 requires:{missions:['bk_grapevine'],flags:{},heatMax:1,afterDay:153}, date:'August 1932',
 blurb:'When it thunders, the president of the Bienville Parish Bank shuts himself in the vault and leaves the drawers standing open. The sheriff sleeps on the other side of the wall. Everybody else in Gibsland owns a shotgun.',
 setup:{hour:12.5,weather:'heat',weapons:{revolver:24}},
 stages:[
  talk(`lucille: I know who you are, so you needn't buy anything. Mr. Frye in Grapevine plays chess with our banker, by mail. In July he put in a page about your hats. I am the one who sorts the mail.
   bonnie: We came in for thread.
      > any
      > kelly: We came in for... thread.
      > dillinger: I'm only here for the thread.
      > nelson: Who says we are anybody?
      > floyd: Just passing, ma'am. Thread, if you have it.
   lucille: Auguste Lemoine has a letter in his desk with my name on it. He wrote it in May. He has not posted it. I would know.
   clyde: You want us to rob a bank for a letter.
      > any
      > dillinger: I've been asked to rob banks for a lot of reasons. A letter's new.
      > st_clair: You would like us to rob a bank for a letter. How very sensible.
   lucille: I want you to rob a bank for money, like anybody else. I'd simply be obliged if a letter fell out.
   lucille: He is afraid of three things. Horses, me, and thunder. When it thunders he gets into the vault and pulls the door to. The drawers just stand there.`,{with:'lucille',objective:'Hear what the postmistress wants',spawn:[who('lucille','Lucille Broussard','woman_town',I('gibsland_store',0,-2),'lucille_broussard')]}),
  go(I(GIB,0,2),'Call at the Bienville Parish Bank',{onFoot:true,checkpoint:true,music:'town',spawn:[who('lemoine','Auguste Lemoine','banker',I(GIB,0,-3),'auguste_lemoine',{behavior:'work'})],
   say:`lemoine: Good afternoon. You will forgive me if I do not rise. I have risen once today.
    bonnie: What's that noise?
      > any
    lemoine: That is Sheriff Kern. We share a wall. One grows used to it. One sets one's watch by it.`}),
  use('@lemoine','Ask him for a loan of forty dollars','Ask Mr. Lemoine for something',{hold:2,say:`lemoine: Forty. On what security?
    clyde: My word.
      > any
      > floyd: My name. Folks where I come from say it's worth something.
      > st_clair: My word, monsieur. It has never bounced.
      > kelly: Don't you know who I am? ...No. Well, my word, then.
    lemoine: I am sure that it is excellent. I refused a man forty dollars once, on his word. I have thought about it more than about any loan I made.
    lemoine: No. I regret. It is a kind of illness.`}),
  st('photograph',{at:I(GIB,1,-5),objective:'Look at the vault and the desk',say:`bonnie: Vault shuts from the inside. Who builds a vault that shuts from the inside?
      > any
      > dillinger: Vault shuts from the inside. I've been locked in better places than this. Who builds that?
    clyde: Somebody who's scared of something bigger than us.
      > any`}),
  go(F('gibsland_cafe',0,3),'Walk as far as the cafe and count the shotguns',{onFoot:true,say:`clyde: Behind the counter. Over that door. In that baby carriage.
      > any
    bonnie: That's a parasol.
      > any
    clyde: That one's a parasol.
      > any`}),
  pick('No police here but one, and he is asleep. It is the town that will come after us. There is time for one thing.',[
   ['bell','Tie up the church bell. It is how they call each other out','g_bell',{gb_bell:true}],
   ['boat','Leave a car across the river at the docks and go home by water','g_boat',{gb_boat:true}],
   ['tin','Borrow a sheet of roofing tin from the Mercantile. It sounds just like thunder','g_tin',{gb_tin:true}]]),
  label('g_bell'),
  use(F('gibsland_church',1,1),'Tie the bell rope','Tie up the bell rope at Mount Zion',{hold:4,spawn:[who('odessa','Sister Odessa','woman_town',F('gibsland_church',4,3),'sister_odessa')],say:`odessa: That bell has a bad shoulder. You go gentle.
    bonnie: Yes, ma'am.
      > any
    odessa: I am going to look at my beans. When I have finished looking at my beans I will untie it. I look at them slowly.`}),
  jump('g_way'),
  label('g_boat'),
  go('shreveport_docks','Leave a car at the Red River docks',{inVehicle:true,say:`clyde: Skiff's tied up under the bank. I'll put a dollar in it so it isn't stealing.
      > any
      > ma_barker: Skiff's tied up under the bank. Leave the man a dollar. We're not thieves. ...You know what I mean.`}),
  go(R(GIB,-40),'Come back to Gibsland',{}),
  jump('g_way'),
  label('g_tin'),
  use(B('gibsland_store',2,3),'Take the roofing tin','Fetch the tin from behind the Mercantile',{hold:2,say:`lucille: (through the window) I didn't see that. It's the third sheet that rattles best.`}),
  label('g_way'),
  pick('There is a bank of cloud in the west, about the color of a bruise.',[
   ['storm','Go in with the thunder. The drawers will be open','storm',{bk_gibsland_door:true}],
   ['ask','Go back and ask him again, properly','ask',{bk_gibsland_con:true}],
   ['night','Wait for night, and move only when the sheriff snores','night',{bk_gibsland_dark:true}]],{checkpoint:true}),

  label('storm'),
  jump('storm_tin','gb_tin'),
  st('wait',{seconds:14,weather:'storm',hour:15,objective:'Wait for the storm to reach the town',say:`bonnie: One Mississippi. Two Mississippi.
      > any`}),jump('storm_in'),
  label('storm_tin'),
  use(B(GIB,0,2),'Shake the tin','Make it thunder',{hold:5,say:`clyde: Louder.
      > any
    bonnie: It's raining in Arcadia. It'll be here when it's here. (She shakes it.)
      > any
    lemoine: (inside) Oh! Oh, mother of God!`}),
  label('storm_in'),
  st('rob',{at:GIB,min:420,objective:'Empty the drawers while he is in the vault',music:'tension',failIf:[{dead:'lemoine'}],say:`lemoine: (behind the vault door) Is somebody there? Is it over?
    bonnie: Not yet, Mr. Lemoine. You stay where you are.
      > any
      > blanche: Not yet, Mr. Lemoine. Say the Lord's Prayer. It's about the right length.
    lemoine: You are very kind. Would you see to the shutters?`,onDone:{heat:.5}}),
  pick('The rest of the money is in the vault, with him.',[
   ['talk','Tell him it has stopped','storm_out'],
   ['leave','Leave him in peace','g_desk']]),
  label('storm_out'),
  use(I(GIB,1,-5),'Hold the vault door for him','Coax Mr. Lemoine out of the vault',{hold:5,failIf:[{dead:'lemoine'}],say:`bonnie: Sun's out. There's a rainbow.
      > any
    lemoine: (opening the door a hand's breadth) I do not see a... Ah.
    clyde: Sit down, Mr. Lemoine. Nobody's going to hurt you. Look at the rainbow.
      > any
      > nelson: Sit down, pop. Look at the rainbow. LOOK at it.`,onDone:{money:380,heat:1}}),
  jump('g_desk'),

  label('ask'),
  use('@lemoine','Ask again','Sit down across from Mr. Lemoine',{onFoot:true,hold:2,music:'town',spawn:[who('kern','Sheriff Amos Kern','deputy',B(GIB,-6,-2),'amos_kern',{behavior:'scripted',faction:'police'})],say:`lemoine: You have come back. People do not, as a rule.
    clyde: I'll ask you straight. What would it take for you to make one brave loan?
      > any
      > floyd: I'll ask you straight. My folks lost a farm to a man at a desk like that. What would it take for you to make one brave loan?
      > st_clair: I have made ten thousand loans, monsieur, on nothing but a face. What would it take for you to make one?`}),
  pick('He takes off his pince-nez. Without them he looks about ten years old.',[
   ['truth','Tell him the truth. "We\'d be robbing you otherwise."','ask_yes'],
   ['farm','Tell him it is for a farm','ask_yes'],
   ['man','Ask him about the man with the forty dollars','ask_man',null,{sympathy:2,opinions:{auguste_lemoine:10}}]]),
  label('ask_man'),
  talk(`lemoine: He wished to go to Shreveport for work. He had a brother there. I said, on what security.
   lemoine: They found him in the river in the spring. He had walked. I keep his application in the drawer with the good loans.
   lemoine: How much did you say you wanted?`,{with:'lemoine',objective:'Listen'}),
  label('ask_yes'),
  use('@lemoine','Sign the note','Sign for the loan',{hold:2,say:`lemoine: Five hundred dollars, unsecured, at six percent, to two persons who will certainly not repay it. I feel quite dizzy.
    lemoine: (stopping, with the pen in the air) Listen.
    bonnie: I don't hear anything.
      > any
    lemoine: Precisely.`}),
  ...quiz('g_snore',12,'On the other side of the wall Sheriff Kern has stopped snoring. A chair creaks.',[
   ['hum','Bonnie hums "Abide with Me", slowly, against the wall',true],['still','Nobody breathes',true],['go','Snatch the money and run for the door',false]],
   `kern: (through the wall) ...'S that you, Odessa? ...Mm. That's nice.
    lemoine: Four. He holds it. ...There. He has let it go.
    lemoine: You have a lovely voice. It is not security, but I shall make a note of it.`,
   `lemoine: Please! It is a LOAN! You need not run, you have signed for it!
    kern: (through the wall) Auguste? You being robbed?
    lemoine: No, Amos! I am being brave!
    kern: ...Well, keep it down.`,{heat:.5}),
  use('@lemoine','Take the envelope','Take the five hundred dollars he has counted out',{hold:1.5,say:`lemoine: You will write? They always say that they will write.`,onDone:{money:500,opinions:{auguste_lemoine:15}}}),
  talk(`bonnie: Speaking of writing. We're going by the post office.
      > any
   lemoine: (opening the drawer, and shutting it, and opening it) There are eleven. I have dated every one. I could not say which is the right one.`,{with:'lemoine',objective:'Offer to post something for him'}),
  jump('g_stamp'),

  label('night'),
  go(R(GIB,-45),'Wait up the road until the lamps go out',{inVehicle:true,hour:23.5,music:'tension',remove:['lemoine'],spawn:[who('kern','Sheriff Amos Kern','deputy',B(GIB,-6,-2),'amos_kern',{behavior:'scripted',faction:'police'})],say:`bonnie: He breathes in, that's four. He holds it. Then he lets it go.
      > any
    clyde: So we walk on the letting go.
      > any`}),
  st('sneak',{at:I(GIB,1,-4),detectors:['kern'],objective:'Cross the bank to the vault. Move only while the sheriff is snoring',failIf:[{detected:true}],failMessage:'The snoring stopped, and did not start again',say:`clyde: (whispering) ...Now. ...Stop. ...Now.
      > any`}),
  st('minigame',{game:'safecrack',opts:{difficulty:3,label:'Vault, Bienville Parish Bank'},objective:'Open the vault. Quietly'}),
  st('wait',{seconds:2,objective:'Fill the bag',onDone:{money:760}}),

  label('g_desk'),
  use(I(GIB,0,-3),'Open the desk drawer','Find the letter in his desk',{hold:2,say:`bonnie: "My dear Miss Broussard." There's eleven of them, Clyde. He's dated every one.
      > bonnie: "My dear Miss Broussard." There's eleven of them. He's dated every one.
      > any: "My dear Miss Broussard." There's eleven of them. He's dated every one.`}),
  label('g_stamp'),
  pick('The newest is stamped already.',[
   ['post','Take that one to her',null,{gb_letter:true},{sympathy:2,opinions:{lucille_broussard:12,auguste_lemoine:4}}],
   ['leave','Put them back. It is his to send',null,{gb_letter_left:true},{opinions:{auguste_lemoine:6}}]]),
  st('enter',{vehicle:'any',objective:'Get to a car',checkpoint:true,music:'chase'}),
  jump('g_quiet','bk_gibsland_con'),
  jump('g_belled','gb_bell'),jump('g_boated','gb_boat'),
  st('lose',{key:'town_0',distance:160,objective:'The whole town is out with shotguns. Lose them, and do not shoot back',failIf:[{kills:1}],spawn:[ped('town','farmer',F(GIB,-8,14),{name:'Gibsland man',count:5,spread:9,behavior:'hostile',weapon:'shotgun',faction:'civilian'})],heat:1,say:`town_0: They've got the bank! They've got OUR bank!
    town_1: Where's Kern?
    town_2: Where he always is!`}),
  jump('g_kern'),
  label('g_belled'),
  go(R(GIB,90),'Drive out before anybody thinks to ring the bell',{inVehicle:true,say:`clyde: Listen.
      > any
    bonnie: I don't hear anything.
      > any
    clyde: No. She's still looking at her beans.
      > any`,onDone:{heat:-.5}}),
  jump('g_kern'),
  label('g_boated'),
  go(R(GIB,90),'Leave the road and cut down to the river',{say:`bonnie: You ever rowed a boat?
      > any
    clyde: I've been in one that sank.
      > any
      > nelson: I'm from Chicago. I've put people in 'em.`,onDone:{heat:-.5}}),
  label('g_kern'),
  talk(`kern: Afternoon. Or whatever it is.
   clyde: You were asleep.
      > any
      > ma_barker: You ought to be in bed, a man your age.
   kern: It's too hot to chase a man. I generally sit down where he'll be when he's tired.
   kern: I'm not going to draw on two people with a bag. But I'll tell you what's in it. There's nineteen families in the front drawer. I could name them.`,{with:'kern',teleport:'shreveport_docks',objective:'Sheriff Kern is sitting on the landing, facing the water',music:'sorrow',spawn:[who('kern','Sheriff Amos Kern','deputy',F('shreveport_docks',3,8),'amos_kern',{behavior:'sit',faction:'police',weapon:'revolver'})]}),
  pick('He moves over, to make room on the bench.',[
   ['give','Leave him the front drawer','g_gave',{gb_gave:true},{money:-300,sympathy:8,heat:-2,opinions:{amos_kern:15,auguste_lemoine:8}}],
   ['run','Keep walking','g_ran',null,{sympathy:-4,heat:1.5,opinions:{amos_kern:-10}}]]),
  label('g_gave'),
  talk(`kern: I'll say I found it on the bench. It'll be nearly true.
   bonnie: And the rest of it?
      > any
   kern: The rest is the bank's. The bank never brought me a pie.`,{with:'kern',objective:'Put it on the bench'}),
  jump('g_end'),
  label('g_ran'),
  st('escape',{heatBelow:1,objective:'Get clear of Bienville Parish',checkpoint:true,say:`kern: (getting up, slowly) All right, then.`}),
  jump('g_end'),
  label('g_quiet'),
  go(R(GIB,90),'Drive away, at a reasonable speed',{inVehicle:true,say:`clyde: Did we just borrow money?
      > any
      > nelson: Wait. We BORROWED it?
      > dillinger: Did I just take out a loan? In a bank? On purpose?
    bonnie: Six percent, Clyde.
      > bonnie: Six percent, {other}.
      > any: Six percent, {other}.
      > st_clair: At six percent. I would have asked eight.`}),
  label('g_end'),
  ...branch([['gb_letter',[go(F('gibsland_store',0,2),'Take the postmistress her letter',{checkpoint:true,spawn:[who('lucille','Lucille Broussard','woman_town',F('gibsland_store',0,1),'lucille_broussard')]}),
    talk(`lucille: It isn't sealed. He hasn't even sealed it, the old...
     lucille: (reading) Oh.
     bonnie: What's it say?
      > any
     lucille: You will notice, Miss Parker, that for once in my life I am not telling anybody.
      > any: You will notice, {name}, that for once in my life I am not telling anybody.`,{with:'lucille',objective:'Give her the letter',onDone:{flags:{bk_gibsland_done:true}}})]]],
   [talk(`bonnie: She'll ask about the letter.
      > any
     clyde: Tell her we didn't find one.
      > any
     bonnie: She'd know. She'd just look at me.
      > any`,{objective:'Head for home',onDone:{flags:{bk_gibsland_done:true}}})])],
 rewards:{money:0,sympathy:0,fame:5,items:{},unlock:{flags:{bk_gibsland_done:true}},places:{gibsland_bank:{guarded:true}}},
 medals:[{id:'gb_kind',text:'Not one shot fired in Gibsland',test:'noKills'},{id:'gb_soft',text:'The sheriff never woke',test:'stealth'},{id:'gb_whole',text:'Not a scratch on you',test:'noDamage'}],
 news:{headline:'PARISH BANK STRUCK DURING BAD WEATHER',body:'Mr. A. Lemoine, president, was not harmed, and declined to say where he had been. Sheriff Kern asks residents to unload their parasols.'},
 epilogue:'It thundered again that Friday. Mr. Lemoine was seen to walk, with his umbrella, as far as the middle of the street.' };

// ---------------------------------------------------------------- 3. BOISE CITY: the banker who wants to be robbed
// Agrees with sm_dustbowl_crane (March 1933): the vault has been empty since June 1932, only Crane and Whitlock know it, and Crane has never seen Bonnie's face:
// in dust weather the whole town goes about with a wet cloth tied over nose and mouth, and so do the players from the first scene to the last.
const BOI='boise_bank';
const boise={ id:'bk_boise', title:'Forty Thousand Dollars', kind:'side', theme:'bank', giver:giver('Hattie Yoder','woman_town','boise_store','hattie_yoder'),
 requires:{missions:['bk_grapevine'],flags:{},heatMax:1,afterDay:214}, date:'October 1932',
 blurb:'The bank that everyone in Boise City hates keeps their seed notes in the same safe as the money. One match would plant half the county. The banker is oddly glad to see you.',
 setup:{hour:9,weather:'cloudy',weapons:{revolver:24}},
 stages:[
  talk(`hattie: Prudence Tuttle at the bank gets letters from a Mr. Frye, in Texas. She reads them out to me while I do the beans. He says that you were very polite.
   hattie: Forty-one families put up their mule, or their plow, or next year's wheat, for a sack of seed. It didn't rain. He's calling the notes on Saturday.
   clyde: And you want them to go missing.
      > any
      > floyd: Ma'am, I've been wanting to burn a drawer of those since I was twenty.
   hattie: I taught Silas Crane to read. I'm not asking you to hurt him. I'm asking you to be careless with a match.
   hattie: Tie these over your faces before you go out. Everybody does, this month. You'll look like the rest of us, which I imagine is a help.
   bonnie: What about the cash?
      > any
      > nelson: And the cash. There IS cash.
   hattie: I expect you'll do as you like about the cash. But it's ours, what there is. You might remember that while you're counting.`,{with:'hattie',objective:'Hear Hattie Yoder out',spawn:[who('hattie','Hattie Yoder','woman_town',I('boise_store',0,-2),'hattie_yoder')]}),
  go(I(BOI,0,2),'Look over the Cimarron State Bank',{onFoot:true,checkpoint:true,music:'town',spawn:[who('crane','Mr. Silas Crane','banker',I(BOI,2,-4),'silas_crane',{behavior:'work'}),who('tuttle','Prudence Tuttle','woman_town',I(BOI,-1,-2),'prudence_tuttle',{behavior:'work'})],
   say:`bonnie: Keep the cloth up. Everybody in here's got one on.
      > any
    tuttle: We're open until two. (She drops a pencil.) We're open until now, really. Nobody comes.
    crane: Miss Tuttle. Do not tell people that nobody comes.`}),
  use('@tuttle','Ask to change a dollar','See what is in the drawer',{hold:2,say:`tuttle: I'd have to ask Mr. Crane to open the vault for that much. He doesn't open the vault. He says the dust gets in.
    bonnie: When did he last open it?
      > any
    tuttle: I've got it written down somewhere. June.`}),
  use('@crane','Wish him good morning','Meet the banker',{hold:1.5,say:`crane: You are strangers. You have a fast car and you have not wiped your feet.
    crane: The back door sticks. The deputy sleeps until noon. I tell you only so that you should be careful, in a town like this, of thieves.
    clyde: ...Much obliged.
      > any
    bonnie: (outside) Clyde. Did that man just invite us?
      > bonnie: (outside) Did that man just invite us?
      > any: (outside) Did that man just invite us?
      > dillinger: (outside) I've been asked to leave a bank. I've never been asked in.`}),
  pick('The western sky has gone the wrong color, and the birds are walking.',[
   ['rope','String a rope from the bank door to the car. In a duster you cannot see your hand','b_rope',{bb_rope:true}],
   ['masks','Get wet cloths and goggles from the Mercantile','b_masks',{bb_masks:true}],
   ['deputy','Let the air out of Deputy Beecham\'s tires','b_deputy',{bb_deputy:true}]]),
  label('b_rope'),
  use(F(BOI,1,1),'Tie the rope','Run a rope from the bank to the road',{hold:3,say:`bonnie: Farmers do it to find the barn.
      > any
    clyde: We'll do it to find the Ford.
      > any: We'll do it to find the car.`}),
  jump('b_way'),
  label('b_masks'),
  use(I('boise_store',1,-2),'Take the goggles','Fetch goggles and wet cloths from Clem\'s shelf',{hold:2,say:`hattie: Those are for the threshing. Bring them back with the dust knocked off.`}),
  jump('b_way'),
  label('b_deputy'),
  use(R(BOI,40,4),'Let the air out','See to the deputy\'s car',{hold:4,spawn:[parked('beecham_car','ford_police',BOI,40)],say:`clyde: Two will do. He'll only have the one spare.
      > any`}),
  label('b_way'),
  pick('It will be black as a boot in ten minutes.',[
   ['storm','Go in with the duster','b_storm',{bk_boise_door:true}],
   ['bond','Go in as the man from the insurance company','b_bond',{bk_boise_con:true}],
   ['dark','Wait for tonight, when the wind drops','b_dark',{bk_boise_dark:true}]],{checkpoint:true}),

  label('b_storm'),
  go(F(BOI,0,1),'Cross the street. Keep hold of each other',{onFoot:true,weather:'duststorm',music:'tension',say:`bonnie: I can't see you!
      > any
    clyde: I'm the one you're standing on!
      > any
      > kelly: That's my foot! That's a forty-dollar shoe!`}),
  st('hold_up',{key:'crane',objective:'Hold up Mr. Crane',failIf:[{dead:'crane'},{dead:'tuttle'}],say:`crane: At last. That is... Help. Help, thieves.
    tuttle: Mr. Crane, you've got your hands up before they've got their guns out.`}),
  jump('b_safe'),
  label('b_bond'),
  use('@crane','Present your card','Introduce yourselves as Lone Star Surety',{onFoot:true,hold:2,music:'tension',say:`bonnie: Miss Harrow, and this is Mr. Coe. Lone Star Surety. You'll excuse the masks. We write the bank's robbery bond.
      > as: surety
      > any: Harrow, and this is Coe. Lone Star Surety. You'll excuse the masks. We write the bank's robbery bond.
    crane: The bond. Yes. Remind me, what would it pay? In the sad event.
    bonnie: Forty thousand dollars.
      > any
    crane: (very quietly) Forty thousand dollars.`}),
  talk(`crane: Suppose, Miss Harrow, that a bank were robbed this afternoon. By persons in a fast car. How soon would the company pay?
   clyde: Depends if there was anything in it.
      > any
      > st_clair: It would depend, monsieur, on whether there had been anything in it.
   crane: Oh, there was. I should swear to that.`,{with:'crane',objective:'Let him talk'}),
  jump('b_safe'),
  label('b_dark'),
  go(B(BOI,0,2),'Try the back door after dark',{onFoot:true,hour:22,music:'tension',remove:['tuttle'],spawn:[who('crane','Mr. Silas Crane','banker',I(BOI,2,-4),'silas_crane',{behavior:'sit'})],say:`clyde: It's open.
      > any
    bonnie: He said it sticks.
      > any
    clyde: It's been oiled.
      > any`}),
  talk(`crane: Do not shoot. I am unarmed. I have been sitting here three nights.
   bonnie: What for?
      > any
   crane: For you, or somebody like you. I had begun to think that nobody was going to come.`,{with:'crane',objective:'Somebody is sitting in the dark'}),
  label('b_safe'),
  use(I(BOI,2,-5),'Open the small safe','Take the drawer money and the seed notes',{hold:4,failIf:[{dead:'crane'}],say:`crane: The notes, the drawer, there. Two hundred and twelve dollars. Take it all.
    clyde: And the vault.
      > any
    crane: The vault is jammed. The dust. You could not possibly open it. Nobody must open it.
    crane: You will find that you got forty thousand dollars. It will be in the newspaper.`,onDone:{money:212,heat:1}}),
  jump('b_duster','bk_boise_door'),jump('b_count'),
  label('b_duster'),
  go(F(BOI,0,2),'Get the notes and the money out of the door. The wind wants them too',{onFoot:true,timeLimit:40,onFail:{money:-60},weather:'duststorm',music:'tension',spawn:[who('beecham','Deputy Lon Beecham','deputy',F(BOI,2,16),'lon_beecham',{behavior:'scripted',faction:'police',weapon:'revolver'})],say:`bonnie: Hold the bag shut! That's somebody's cow going down the street!
      > any
    clyde: I've got it! I've got most of it!
      > any`}),
  jump('b_ropeend','bb_rope'),
  st('sneak',{at:F(BOI,-3,11),detectors:['beecham'],objective:'Somebody is out here with a lantern. Go round the light',failIf:[{detected:true}],failGoto:'b_met',say:`beecham: (somewhere) Silas? Is that you? I can't find the bank!
    clyde: (low) Neither can we, friend.
      > any`}),
  jump('b_count'),
  label('b_ropeend'),
  talk(`clyde: The rope's gone tight.
      > any
   bonnie: That's you.
      > any
   clyde: I'm not pulling it.
      > any
   beecham: (from the other end, coughing) God bless whoever put this here! I'm coming along it! Who's that?`,{with:'beecham',objective:'There is somebody on your rope'}),
  label('b_met'),
  ...quiz('b_dep',12,'A lantern, a badge, and a wet cloth with two eyes over it. He is close enough to touch.',[
   ['hattie','"It\'s Hattie Yoder! Get indoors, Lon, you\'ll catch your death!"',true],['hand','Put the rope back in his hand, and turn him round',true],['gun','Take his gun',false]],
   `beecham: Yes, ma'am. (He goes back the way he came, hand over hand.) Mind how you go, ma'am. There's people about.
    bonnie: He's going to walk that rope clear to our car.
      > any
    clyde: Then we'll say good evening again.
      > any`,
   `beecham: That's a gun. Hattie don't have a gun. ...Hattie's got a shotgun.
    clyde: Give it here, and hold on to the rope. You'll be home for supper.
      > any
    beecham: I'm going to have to say something about this. When I can see who to say it to.`,{heat:1}),
  label('b_count'),
  talk(`bonnie: He means to say we took it. All of it. Whatever's gone out of that vault, it's us that did it.
      > any
   clyde: Forty thousand dollars. I'd have bought a hat.
      > any
      > st_clair: Forty thousand dollars. I would have remembered.
      > nelson: Forty grand! I'd be in Reno!
      > dillinger: Forty thousand. And all I got was a sore throat.
   bonnie: It isn't funny. Every soul in this county will think we've got their savings.
      > any
      > floyd: It ain't funny. These are my kind of people. They'll think I took their savings.
      > blanche: It isn't funny. Every soul in this county will think we've got their savings. I'd think so.`,{objective:'Work out what he is doing'}),
  use(F(BOI,-3,6),'Strike a match','Burn the seed notes where people can see',{hold:3,onFoot:true,checkpoint:true,spawn:[prop('barrel','barrel',F(BOI,-3,6)),ped('neighbor','farmer',F(BOI,-7,10),{name:'Neighbor',count:4,spread:5,faction:'civilian'})],say:`neighbor_0: What's that they're burning?
    neighbor_1: That's my mule.
    neighbor_0: That's your MULE?
    neighbor_1: That's the paper on him.`,onDone:{sympathy:8,opinions:{hattie_yoder:12,clem_yoder:8,silas_crane:-4}}}),
  st('enter',{vehicle:'any',objective:'Get to the car',music:'chase'}),
  ...branch([
   ['bb_rope',[go(R(BOI,60),'Follow the rope, then the fence posts, out of town',{inVehicle:true,say:`clyde: Count the posts. There's one to every breath.
      > any`,onDone:{heat:-1}})]],
   ['bb_masks',[go(R(BOI,60),'Drive with your heads out. You can breathe, and he cannot',{inVehicle:true,say:`bonnie: You look like a frog.
      > any
      clyde: You look like his wife.
      > any`,onDone:{heat:-1}})]]],
   [st('wait',{seconds:4,objective:'Listen for the deputy',say:`clyde: Hear that? That's a man kicking a tire.
      > any
     bonnie: That's a man kicking the second tire.
      > any`,onDone:{heat:-1}})]),
  st('escape',{heatBelow:1,objective:'Lose whoever is still behind you',checkpoint:true}),
  pick('There is one person who writes everything down. And there is a man with a radio tower who will read out anything.',[
   ['air','Get Prudence Tuttle\'s count of the drawer, and take it to Sparks Delgado','b_air',{bb_told:true}],
   ['let','Let Crane say what he likes. People will think what they think','b_let',{bb_blamed:true},{fame:6,sympathy:-10}]]),
  label('b_air'),
  go(F('boise_hotel',2,3),'Meet Miss Tuttle behind the Crystal Hotel',{onFoot:true,spawn:[who('tuttle','Prudence Tuttle','woman_town',F('boise_hotel',2,2),'prudence_tuttle')],say:`tuttle: I counted it at nine and I counted it at ten. Two hundred and twelve dollars. I signed it. I've never signed anything before.
    tuttle: I couldn't write down about the vault. I don't know about the vault. (She looks at you.) I'm only saying that I don't.`}),
  go(F('radio_mast',0,4),'Take the slip to the Border Radio Station',{checkpoint:true,spawn:[who('sparks','Sparks Delgado','worker',F('radio_mast',0,3),'sparks_delgado')]}),
  talk(`sparks: "One drawer. Two hundred and twelve dollars and no cents. Counted twice. P. Tuttle." That's lovely handwriting.
   bonnie: Can you read it on the air?
      > any
   sparks: Lady, I can read it so it rhymes. Forty thousand, says the man. Two-twelve, says the lady with the pencils.
   clyde: Is she somebody?
      > any
   sparks: She will be by nine o'clock.`,{with:'sparks',objective:'Have it read out',onDone:{sympathy:12,opinions:{prudence_tuttle:10,sparks_delgado:6},flags:{bk_boise_done:true}}}),
  jump('b_end'),
  label('b_let'),
  talk(`clyde: Forty thousand dollars. We'd be the biggest there is.
      > any
      > kelly: Forty thousand dollars. My wife'd have that framed.
      > nelson: Forty thousand dollars. Bigger than Dillinger. Let him say it.
   bonnie: We'd be the ones who took it from people who eat thistles.
      > any
   clyde: ...Yeah.
      > any`,{objective:'Drive',onDone:{flags:{bk_boise_done:true}}}),
  label('b_end')],
 rewards:{money:0,sympathy:0,fame:4,items:{},unlock:{flags:{bk_boise_done:true}}},
 medals:[{id:'bb_gentle',text:'Nobody is hurt',test:'noKills'},{id:'bb_clean',text:'Not a scratch on you',test:'noDamage'},{id:'bb_quick',text:'Out before the dust settles',test:'time<900'}],
 news:{headline:'BOISE CITY BANK CLAIMS LOSS OF $40,000',body:'Mr. S. Crane, president, puts the sum at forty thousand dollars and says that it is fully bonded. Asked to show the vault, he said that it was full of dust. The surety company is sending a man.'},
 epilogue:'The surety company did send a man. He asked for the vault to be opened, and Mr. Crane was taken ill. Wheat went in on forty-one farms that month, and nobody could say who owned it.' };

// ---------------------------------------------------------------- 4. KILGORE: payday, Mr. Frye again, and two hundred men in the street
const KIL='kilgore_bank';
const kilgore={ id:'bk_kilgore', title:'Payday', kind:'side', theme:'bank', giver:giver('Dixie Rowe','woman_town','kilgore_saloon','dixie_rowe'),
 requires:{missions:['bk_grapevine'],flags:{},heatMax:1,afterDay:245}, date:'November 1932',
 blurb:'On Thursday the back wages of four oil rigs will be in a building that used to be a hen house. Two hundred men will be standing outside it, waiting for their wages. The clerk has met you before.',
 setup:{hour:9,weather:'clear',weapons:{revolver:24}},
 stages:[
  talk(`dixie: I get a nickel a dance. Thursday I'll do two hundred. That's if they're paid.
   bonnie: Why wouldn't they be?
      > any
   dixie: Because three men in good overcoats have been in the Drillers Bank since Tuesday, and they hold Rusk's paper. The payroll comes in the front at eleven. I heard them at my table. It goes out the back at noon. To them.
   clyde: And the men outside?
      > any
      > floyd: And those boys outside? I've stood in that line.
   dixie: It's only four and a half dollars a man. They've been told Monday since September.
   dixie: Somebody's going to rob those boys this Thursday, honey. I'd just as soon it was somebody who can dance.`,{with:'dixie',objective:'Hear what Dixie Rowe overheard',spawn:[who('dixie','Dixie Rowe','woman_town',I('kilgore_saloon',0,-2),'dixie_rowe')]}),
  go(I(KIL,0,2),'Drop in at the Kilgore Drillers Bank',{onFoot:true,checkpoint:true,music:'town',spawn:[who('frye','Leland Frye','banker',I(KIL,0,-3),'leland_frye',{behavior:'work'}),ped('overcoat','gangster',I(KIL,3,0),{name:'Man in an overcoat',count:2,spread:2,behavior:'guard',faction:'criminal',weapon:'revolver'})]}),
  ...branch([
   ['gv_goodbye',[talk(`frye: Good morning, is it a... Oh. It's you.
     frye: You said goodbye. I told Miss Rowe about it. (I told everyone about it.) Is it today? You might have written.`,{with:'frye',objective:'Mr. Frye knows you'})]],
   ['gv_signed',[talk(`frye: Mr. Barrow! I have your signature. I've had it framed. Well, I have a frame. I'm getting to it.
      > any: {name}! I have your signature. I've had it framed. Well, I have a frame. I'm getting to it.
     frye: Is it today? You might have written.`,{with:'frye',objective:'Mr. Frye knows you'})]]],
   [talk(`frye: Good morning, is it a deposit? It's never a...
     frye: Oh, dear. I know your hat. Is it today? You might have written.`,{with:'frye',objective:'Mr. Frye knows you'})]),
  use('@frye','Ask about the men in overcoats','Find out who they are',{hold:2,say:`frye: They're creditors. (They say it like a different word.) I am to hand it all over at noon, and then I'm to go out on the step and tell two hundred men.
    frye: I've written what I'm going to say. It begins "Gentlemen". I haven't got any further.
    clyde: This place really a hen house?
      > any
      > floyd: I'd know that smell anywhere. This was a hen house.
    frye: The hatch is still there. Behind the ledgers. I've never had the heart to nail it.`}),
  pick('Thursday. Ten o\'clock. The line already goes past the saloon.',[
   ['beer','Pay the saloon to roll out free beer at noon','k_beer',{kb_beer:true},{money:-25}],
   ['truck','Hide a pipe truck among the derricks','k_truck',{kb_truck:true}],
   ['calvin','Tell Calvin Tate and the crews what is really going to happen','k_calvin',{kb_calvin:true},{sympathy:3}]]),
  label('k_beer'),
  use('@dixie','Pay for the beer','Give Dixie twenty-five dollars for beer',{hold:1.5,say:`dixie: Free beer at noon. You'll be able to hear that in Shreveport.`}),
  jump('k_way'),
  label('k_truck'),
  st('steal',{vehicle:'pipe_truck',deliver:'kilgore_field',objective:'Take the pipe truck and leave it among the derricks',spawn:[parked('pipe_truck','truck_flatbed',KIL,-40)],say:`clyde: Two hundred trucks the same color. They can look all day.
      > any`}),
  go(R(KIL,-30),'Get back to the bank',{}),
  jump('k_way'),
  label('k_calvin'),
  use('@calvin','Tell him','Find Calvin Tate in the line',{hold:2,spawn:[who('calvin','Calvin Tate','worker',R(KIL,-20,3),'calvin_tate')],say:`calvin: Out the back. At noon. With us standing at the front.
    calvin: What do you want us to do?
    clyde: Nothing. Just be slow getting out of the road when we've gone by.
      > any`}),
  label('k_way'),
  pick('Somebody inside is already taking off the padlock.',[
   ['front','Go in past two hundred witnesses','k_front',{bk_kilgore_door:true}],
   ['pay','Bonnie takes the window and pays the men, out loud, before noon','k_pay',{bk_kilgore_con:true}],
   ['hatch','Go in by the hen hatch, behind the ledgers','k_hatch',{bk_kilgore_dark:true}]],{checkpoint:true,hour:11.4}),

  label('k_front'),
  st('hold_up',{key:'overcoat_0',objective:'Take the guns off the men in overcoats',music:'shootout',failIf:[{dead:'frye'}],say:`overcoat_0: You know whose money this is?
    clyde: I know whose it isn't.
      > any
      > floyd: Theirs. Out there. With the dirty hands.
      > nelson: Yeah. Mine.
      > st_clair: I know whose names are on the tickets.
    frye: (getting under the counter) I'm down here. I'm just saying so that you know.`}),
  st('rob',{at:KIL,min:900,objective:'Take the payroll. Two minutes, by the clock over the door',timeLimit:150,failIf:[{dead:'frye'}],onDone:{heat:2,flags:{kb_have:true}}}),
  jump('k_choice'),
  label('k_pay'),
  use(I(KIL,0,-3),'Put on the eyeshade','Take Mr. Frye\'s place at the window',{onFoot:true,hold:2,music:'tension',spawn:[ped('calvin_line','worker',I(KIL,0,3),{name:'Man in the line',faction:'civilian',essential:true,behavior:'idle'})],say:`bonnie: Mr. Frye, you've a headache. Go and lie down.
      > as: cashier
      > any
      > ma_barker: Mr. Frye, you look peaked. Go and lie down.
      > st_clair: Mr. Frye, you are unwell. I have paid out more than this before breakfast. Lie down.
    frye: Have I? (I have.) Oh, thank you.
    bonnie: Next!
      > as: cashier
      > any`}),
  ...quiz('k_one',16,'The sheet says two and a quarter a day. "Amberson. Two days, night tour."',[['a','"Two dollars and a quarter"',false],['b','"Four dollars and a half"',true],['c','"Six seventy-five"',false]],
   `bonnie: Amberson. Four dollars and a half. Count it, and sign there. Next!
    overcoat_0: Hey. What's she doing?
      > any: Hey. What's {he|she} doing?
    clyde: Paying them.
      > any`,
   `calvin_line: Lady, I can't read but I can count.
      > any: {Mister|Lady}, I can't read but I can count.
    bonnie: So you can. Four and a half. I beg your pardon, Mr. Amberson.
      > as: cashier
      > any
    overcoat_0: Hey. Who IS that at the window?`,{flags:{kb_slow:true}},{sympathy:2}),
  ...quiz('k_two',13,'"Dugan. One day and a half, and he owes fifty cents for a lamp." The line is pushing. One of the overcoats has put down his newspaper.',[['a','"Three thirty-seven, and forget the lamp"',true],['b','"Two eighty-seven, and mind the lamp"',true],['c','"Come back Monday"',false]],
   `bonnie: Dugan. Next! Ellery! Next! Keep your elbows in, gentlemen, there's enough for everybody. That'll be a change.
    overcoat_0: That's our money.
    clyde: You go out there and tell them that.
      > any
      > ma_barker: Then go out on that step and tell them so. Go on. I'll wait.`,
   `calvin_line: Monday? MONDAY?
    bonnie: I heard it as I said it. Today. All of it. Dugan!
      > as: cashier
      > any
    overcoat_0: That's our money she's handing out!
      > any: That's our money {he's|she's} handing out!`,{flags:{kb_slow:true}},{sympathy:3}),
  ...quiz('k_three',11,'"Pruitt, W." A boy of about nineteen, with his hat in his hands. "That\'s my pa. He was on Number Six." The sheet says seven dollars. Next to it Mr. Rusk has written: hold.',[['a','"Seven dollars, Mr. Pruitt. Sign for him"',true],['b','"I can only pay the man himself"',false],['c','Give him fourteen, and turn the page',true]],
   `bonnie: Sign for him. There. That's his line, and now it's yours.
    frye: (from under the desk) I have been holding that one for a month. I didn't know how it was done.
    bonnie: Like that, Mr. Frye.
      > as: cashier
      > any`,
   `frye: (from under the desk) Miss... he can't. It was the Tuesday. Number Six.
    bonnie: ...Seven dollars, Mr. Pruitt. I'm sorry. I'm so sorry. Sign there.
      > as: cashier
      > any`,{flags:{kb_slow:true}},{sympathy:4}),
  jump('k_rush','kb_slow'),
  st('survive',{seconds:30,objective:'The overcoats have finished counting too. Stay between them and the window until the line is through',failIf:[{dead:'frye'}],say:`overcoat_1: There's two of us and one of him.
    clyde: There's two hundred and four of us. Look out of the window.
      > any
      > nelson: Go on, then. Try it. ...No? Look out of the window.
      > kelly: You know who I am? ...Well, look out of the window. You know who THEY are.`,onDone:{heat:.5,sympathy:5,flags:{kb_paid:true}}}),
  jump('k_window'),
  label('k_rush'),
  st('hold_up',{key:'overcoat_0',objective:'They have worked it out. Get the drop on them before they clear the window',music:'shootout',timeLimit:25,onFail:{heat:1.5},failIf:[{dead:'frye'}],say:`overcoat_0: Get away from that drawer!
    calvin_line: He says get away from the drawer, boys.
    calvin_line: (louder) He says it's HIS.`,onDone:{heat:1}}),
  st('wait',{seconds:1,objective:'Pay the rest of the line',onDone:{sympathy:5,flags:{kb_paid:true}}}),
  label('k_window'),
  talk(`bonnie: That's the last of them. There's four hundred and ten dollars nobody's come for.
      > any
   frye: Those are the dead men. (Rusk never took them off the sheet.) I suppose that they might like you to have it.`,{with:'frye',objective:'Close the window',onDone:{money:410}}),
  jump('k_out'),
  label('k_hatch'),
  st('sneak',{at:I(KIL,-2,-5),detectors:['overcoat_0','overcoat_1'],objective:'Crawl in by the hen hatch and reach the sacks behind the counter',music:'tension',failIf:[{detected:true}],failMessage:'There was a feather, and then there was a sneeze',say:`clyde: There's an egg in here.
      > any
      > floyd: There's an egg in here. Still warm. Good girl.
    bonnie: Leave it. He'll want it.
      > any
      > ma_barker: You put that back where you found it.`}),
  use(I(KIL,-1,-4),'Swap the sacks','Swap the payroll for sacks of chicken feed',{hold:5,failIf:[{detected:true}],say:`frye: (to nobody, loudly) I am looking out of the window. I am enjoying the view.`,onDone:{money:900,flags:{kb_have:true}}}),

  label('k_choice'),
  pick('Three sacks. The tickets are still tied on. Every one of them has a name.',[
   ['pay','Throw the wages to the men they belong to',null,{kb_paid:true},{money:-780,sympathy:16,heat:-1,opinions:{leland_frye:12,dixie_rowe:12,calvin_tate:15}}],
   ['half','Keep a third. We did the work',null,{kb_third:true},{money:-600,sympathy:2,opinions:{dixie_rowe:-4,calvin_tate:-4}}],
   ['keep','Keep it all',null,{kb_kept:true},{sympathy:-14,heat:1,opinions:{leland_frye:-10,dixie_rowe:-20,calvin_tate:-25}}]]),
  label('k_out'),
  st('enter',{vehicle:'any',objective:'Get to a car',checkpoint:true,music:'chase'}),
  jump('k_helped','kb_paid'),
  ...branch([
   ['kb_truck',[go('kilgore_field','Get to the pipe truck among the derricks',{inVehicle:true}),st('enter',{vehicle:'pipe_truck',objective:'Change to the truck, and drive like a man on wages',onDone:{heat:-1.5}})]],
   ['kb_beer',[go(R(KIL,60),'Drive through while they are all looking at the beer',{inVehicle:true,say:`dixie: (from the step) FREE BEER! FREE BEER AT THE SALOON!`,onDone:{heat:-1}})]]],
   [st('lose',{key:'overcoat_car',distance:180,objective:'The overcoats have a car. Lose it in the derricks',spawn:[parked('overcoat_car','buick_roadster',KIL,-30,{driver:'driver_c'}),ped('driver_c','gangster',R(KIL,-30,2),{name:'Man in an overcoat',behavior:'drive',faction:'criminal',weapon:'revolver'})]})]),
  jump('k_run'),
  label('k_helped'),
  go(R(KIL,60),'Drive out through the crowd. They will make room',{inVehicle:true,spawn:[who('calvin','Calvin Tate','worker',R(KIL,20,3),'calvin_tate')],say:`calvin: Let them by, boys! Let the lady by! ...Right. Now close it up. Slow. I've got something in my shoe.`,onDone:{heat:-2}}),
  label('k_run'),
  st('escape',{heatBelow:1,objective:'Get clear of the oil field',checkpoint:true}),
  go(B('kilgore_saloon',0,3),'Meet Dixie behind the saloon after dark',{hour:20,music:'explore',spawn:[who('dixie','Dixie Rowe','woman_town',B('kilgore_saloon',0,2),'dixie_rowe')]}),
  ...branch([
   ['kb_paid',[talk(`dixie: Two hundred and six. My feet are the size of hams. Hear that? That's a man who's paid his rent, singing.
     dixie: Mr. Frye came. He asked me to waltz. He'd written it on his cuff.
     bonnie: Did he step on you?
      > any
     dixie: Eleven times. He said "excuse me" for every one.`,{with:'dixie',objective:'Hear how it went'})]],
   ['kb_third',[talk(`dixie: They got two thirds. That's two thirds more than Monday.
     dixie: I'm not going to say thank you, and I'm not going to say the other thing.`,{with:'dixie',objective:'Hear how it went'})]]],
   [talk(`dixie: I did nine dances. The rest of them went and sat on the pipe rack. Nobody said anything.
     dixie: I told you because I thought you'd be different from the overcoats. You drive better. I'll give you that.`,{with:'dixie',objective:'Hear how it went'})]),
  st('wait',{seconds:1,objective:'Go home',onDone:{flags:{bk_kilgore_done:true}}})],
 rewards:{money:0,sympathy:0,fame:7,items:{},unlock:{flags:{bk_kilgore_done:true}}},
 medals:[{id:'kb_none',text:'Nobody is killed on payday',test:'noKills'},{id:'kb_egg',text:'In and out by the hatch',test:'stealth'},{id:'kb_clean',text:'Not a scratch on you',test:'noDamage'}],
 news:{headline:'DRILLERS BANK ROBBED ON PAYDAY',body:'Accounts differ as to who was robbed. Mr. J. Rusk says that it was him. Mr. L. Frye, manager, has asked the directors for a door that is not a hatch.'},
 epilogue:'The hatch was nailed shut on Friday. On Saturday Mr. Frye took the nails out again, because of the hen.' };

// ---------------------------------------------------------------- 5. JOPLIN: company money, a brave teller, and the police chief at lunch
const JOP='joplin_bank',LINE={x:335,z:-1010,snap:'road'};
const joplin={ id:'bk_joplin', title:'Sundries', kind:'side', theme:'bank', giver:giver('Big Stan Kowalski','worker','commerce_mine','stan_kowalski'),
 requires:{missions:['bk_grapevine'],flags:{},heatMax:1,afterDay:337}, date:'February 1933',
 blurb:'Every Friday the mine company sends dollars down the hill and the miners get paid in paper. The difference is entered under "Sundries". The head teller would like to meet Sundries. The police chief is her brother.',
 setup:{hour:8,weather:'snow',weapons:{revolver:24,dynamite:1}},
 stages:[
  talk(`stan: You are the ones from the letter. Miss Maddox at the bank has a friend, a Mr. Frye, he writes to all the banks. He says, these people come, and nobody is shot. So I ask for you.
   stan: Company brings thirteen hundred dollars to the Miners State Bank each Friday. For us. We get seven hundred, and that is scrip, for company store.
   clyde: Where's the rest go?
      > any
   stan: There is line in the book. "Sundries". I ask who is Sundries. They say Stan, go home.
   stan: I do not want the money. You take the money of Sundries, I do not care, buy a boat. I want the BOOK. With book I can stand up in a room.
   bonnie: What's the trouble with the place?
      > any
   stan: Trouble is Chief of Police eats his lunch in it.`,{with:'stan',objective:'Hear Big Stan out',spawn:[who('stan','Big Stan Kowalski','worker',F('commerce_mine',2,4),'stan_kowalski')]}),
  go(I(JOP,0,2),'Look over the Miners State Bank',{onFoot:true,checkpoint:true,hour:10,music:'town',spawn:[who('effie','Effie Maddox','woman_town',I(JOP,0,-3),'effie_maddox',{behavior:'work'}),ped('jguard','guard',I(JOP,4,1),{name:'Bank guard',behavior:'guard',weapon:'revolver',faction:'guard'}),ped('sneezer','deputy',{...F(JOP,-16,18),layer:'roof'},{name:'Man on the feed store roof',behavior:'guard',weapon:'rifle',faction:'police'})],
   say:`effie: Window two. Window one is for people who shout.
    bonnie: I'd like to ask about a savings account.
      > any
    effie: No, you wouldn't, dear. But I'll tell you about it anyway, and you can look round while I do.`}),
  use('@effie','Listen to her','Let Miss Maddox talk',{hold:2.5,say:`effie: Payroll arrives at half past eleven. It leaves at one, in two bags. A large one and a small one. The large one goes up the hill. I have never been told about the small one.
    effie: My brother takes his lunch at that table from twelve until one. Ham. It is the safest bank in Missouri for one hour a day, and he believes that it is him.
    effie: I am not brave, you understand. I'm fifty. It comes to much the same.`}),
  go(F(JOP,-8,14),'Stand across the street a minute',{onFoot:true,say:`sneezer: (from the roof) Hah... HAH... TCHOO!
    clyde: There's a man on that roof.
      > any
    bonnie: Everybody in Joplin knows there's a man on that roof.
      > any`}),
  pick('The state line is six minutes west, past the mine. After that it is somebody else\'s county.',[
   ['roof','Put a bale of last year\'s ragweed upwind of the feed store','j_roof',{jb_roof:true}],
   ['coil','Take the coil wire out of the Chief\'s Plymouth','j_coil',{jb_coil:true}],
   ['tow','Leave the wrecker across Main Street, in gear','j_tow',{jb_tow:true}]]),
  label('j_roof'),
  use(B('platte_doctor',3,4),'Take the ragweed','Fetch the dried ragweed from behind the drugstore',{hold:3,say:`bonnie: "For hay fever. Not to be given to persons with hay fever."
      > any
    clyde: Perfect.
      > any`}),
  jump('j_way'),
  label('j_coil'),
  st('sneak',{at:F('joplin_police',5,6),detectors:['jdesk'],objective:'Reach the Chief\'s car outside the police station',spawn:[parked('chief_car','plymouth','joplin_police',4),ped('jdesk','deputy',F('joplin_police',0,1),{name:'Desk sergeant',behavior:'idle',faction:'police'})],say:`clyde: He polishes the motor. Who polishes a motor?
      > any`}),
  jump('j_way'),
  label('j_tow'),
  st('steal',{vehicle:'wrecker',deliver:R(JOP,45),objective:'Borrow the wrecker from Commerce Motor and leave it on Main Street',spawn:[parked('wrecker','truck_flatbed','commerce_garage',6)],say:`clyde: It'll take them ten minutes to find the man who's got the key.
      > any
    bonnie: Who's got the key?
      > any
    clyde: I have.
      > any`}),
  label('j_way'),
  pick('Friday. The sleet has stopped. The armored car is just pulling away.',[
   ['quick','Go in now. Three minutes, before the Chief sits down','j_quick',{bk_joplin_door:true}],
   ['lunch','Wait till noon, and have lunch with the Chief','j_lunch',{bk_joplin_con:true}],
   ['drain','Come up through the storm drain from the House of Lords','j_drain',{bk_joplin_dark:true}]],{checkpoint:true,hour:11.6}),

  label('j_quick'),
  st('hold_up',{key:'jguard',objective:'Disarm the guard',music:'shootout',failIf:[{dead:'effie'}],say:`effie: I see. It's window one, then.`}),
  st('rob',{at:JOP,min:610,objective:'Three minutes. Get the bags from behind window two',timeLimit:180,failIf:[{dead:'effie'}],say:`effie: The small one is under my left foot. I couldn't possibly tell you that.`,onDone:{heat:2}}),
  jump('j_bags'),

  label('j_lunch'),
  go(I(JOP,3,2),'Sit down at the next table',{onFoot:true,hour:12.1,music:'tension',spawn:[who('maddox','Chief Orrin Maddox','deputy',I(JOP,4,2),'orrin_maddox',{behavior:'sit',faction:'police',weapon:'revolver'})],say:`maddox: That chair's for customers.
    bonnie: Then I'll be one. Is that ham? It smells like Christmas.
      > any
      > floyd: Then I'll be one. Is that ham? We used to have one of those every Christmas.
      > ma_barker: Then I'll be one. Is that all they give you? You're a growing man.
    maddox: ...It is from Christmas.`}),
  ...quiz('j_one',14,'Clyde is at window two, with his back to the Chief. "You are not from Joplin," says the Chief, and starts to turn his chair.',[['ham','"No. We don\'t get ham like that where I come from"',true],['wall','"Is that your father? In the photograph?"',true],['bank','"We\'re just in to see the bank"',false]],
   `maddox: That's my daddy there. Number Four drift. He had the cough. We said it was his pipe.
    bonnie: Who's we?
      > any
    maddox: Me and Effie. She doesn't say it any more. (He cuts the ham in two, and gives her the larger half.)`,
   `maddox: Nothing to see. It's a bank. (He looks at it anyway.) Who's that at Effie's window?
    effie: A gentleman with a great many pennies, Orrin. Eat your lunch.`,{money:90,heat:.5},{money:205}),
  ...quiz('j_two',12,'"That fellow. He with you?" The Chief has a very good memory for the backs of heads.',[['brother','"My brother. He can\'t count. It takes him a while"',true],['which','"Which fellow?"',false],['deaf','"Yes. He\'s deaf. You could shout Fire"',true]],
   `maddox: I had a sergeant like that. Counted on his fingers and lost his place at eight.
    bonnie: What happened to him?
      > any
    maddox: He's in the state legislature.`,
   `maddox: That one. (He points, with the fork. Everybody in the bank looks where he is pointing.)
    clyde: (not turning round) ...Afternoon.
      > any
    maddox: Has he got a cold?`,{money:90,heat:.5},{money:205}),
  ...quiz('j_three',12,'He wipes his mustache and looks at the clock. Four minutes to one. "Well now. Duty."',[['catch','"Chief, how would you catch a bank robber?"',true],['pie','"Isn\'t there any pie?"',true],['bye','"It was nice to meet you"',false]],
   `maddox: (sitting down again) Well now. Roadblocks at both ends, and me in the middle. I read about it.
    bonnie: And what if he was already in the middle?
      > any
    maddox: (laughing) Then I'd be having lunch with him!
    bonnie: Wouldn't that be something.
      > any`,
   `maddox: Likewise. (He stands up. He takes his hat. He walks across the bank to say goodbye to his sister, and stops at window two.) Cold day.
    clyde: It's warm in here.
      > any
    maddox: You want to see somebody about that cough.`,{money:90,heat:1},{money:200}),
  jump('j_bags'),

  label('j_drain'),
  go({...B('joplin_saloon',2,3),layer:'drain'},'Get down into the storm drain behind the House of Lords',{onFoot:true,music:'tension',say:`bonnie: Is this water?
      > any
    clyde: Some of it.
      > any`}),
  st('plant',{item:'dynamite',at:{...I(JOP,0,-6),layer:'drain'},fuse:8,objective:'Set half a stick under the bank floor, and wait for the noon whistle',say:`clyde: Mine whistle blows at twelve. Half the town jumps. We go on the whistle.
      > any`}),
  use({...I(JOP,-1,-5),layer:'cellar'},'Hand down the bags','Climb up behind window two and take the bags',{hold:4,failIf:[{dead:'effie'}],say:`effie: (looking at the hole) I had wondered about the draft.
    effie: He's just sat down. You'll want to be quick. He eats like a man with an appointment.`,onDone:{money:610,heat:1}}),

  label('j_bags'),
  talk(`effie: Wait. You've got the bags, and I'm not going to stop you. But you'll take this too.
   bonnie: That's the ledger.
      > any
   effie: Twenty years of it. It's an account in a dead man's name. The dead man is my father, and so is my brother's. I'd have carried it to Mr. Kowalski myself, but I'd have had to walk past that table.
   effie: Go on. I'll count to sixty and then I'll scream. I've been looking forward to it.`,{with:'effie',objective:'Miss Maddox has one more thing'}),
  pick('The small bag is Sundries. The large one is what the miners will be paid this week, such as it is.',[
   ['small','Take Sundries and the book. Leave the wages',null,{jb_left:true},{sympathy:9,opinions:{effie_maddox:12,stan_kowalski:10}}],
   ['both','Take both bags',null,{jb_both:true},{money:700,sympathy:-15,heat:1,opinions:{effie_maddox:-25,stan_kowalski:-25}}]]),
  st('enter',{vehicle:'any',objective:'Miss Maddox is counting to sixty. Be in a car, and round the corner in your mind, when she gets there',checkpoint:true,music:'chase',timeLimit:60,onFail:{heat:2},say:`effie: (inside, quite calmly) Twenty-one. Twenty-two. Twenty-three.
    bonnie: She's counting out loud.
      > any
    clyde: She's enjoying it.
      > any`,onDone:{heat:.5}}),
  talk(`effie: (inside, with real feeling) AAAAAAAAH!
   bonnie: My. She'd been saving that.
      > any`,{objective:'Sixty'}),
  ...branch([
   ['jb_roof',[go(R(JOP,60),'Get out from under the feed store roof',{inVehicle:true,say:`sneezer: Halt or I'll... I'll... hah...
      clyde: Bless you!
      > any`})]],
   ['jb_coil',[go(R(JOP,60),'Drive right past the Chief\'s car',{inVehicle:true,say:`bonnie: He's in it. He's pushing the button.
      > any
      clyde: He'll be pushing it a while.
      > any`,onDone:{heat:-1}})]]],
   [go(R(JOP,60),'Get by on the sidewalk and leave the wrecker in the road',{inVehicle:true,say:`clyde: Mind the barber pole.
      > any`,onDone:{heat:-1}})]),
  go(LINE,'Run for the Oklahoma line, past the mine',{inVehicle:true,timeLimit:150,checkpoint:true,say:`bonnie: What happens at the line?
      > any
    clyde: They stop, and they shake their fists. It's the law.
      > any`}),
  st('escape',{heatBelow:1,objective:'Keep going until they give up'}),
  go(F('commerce_mine',2,4),'Take Big Stan his book',{hour:19,music:'explore',spawn:[who('stan','Big Stan Kowalski','worker',F('commerce_mine',2,4),'stan_kowalski')]}),
  ...branch([['jb_left',[talk(`stan: (turning pages) Here. And here. Here is week my brother's hand was crushed. That week Sundries had very good week.
     stan: Twenty years. She wrote it all down. In such small letters.
     clyde: What'll you do?
      > any
     stan: I am going to put on my other shirt.`,{with:'stan',objective:'Give him the ledger',onDone:{flags:{bk_joplin_done:true}}})]]],
   [talk(`stan: This is the book. Good.
     stan: Friday, they did not pay. They said, ask Clyde Barrow.
      > any: Friday, they did not pay. They said, ask {full}.
     stan: So. I am asking.`,{with:'stan',objective:'Give him the ledger',onDone:{flags:{bk_joplin_done:true}}})])],
 rewards:{money:0,sympathy:0,fame:7,items:{},unlock:{flags:{bk_joplin_done:true}},places:{joplin_bank:{guarded:true}}},
 medals:[{id:'jb_none',text:'Nobody is hurt',test:'noKills'},{id:'jb_clean',text:'Not a scratch on you',test:'noDamage'},{id:'jb_line',text:'Over the line inside fifteen minutes',test:'time<900'}],
 news:{headline:'MINERS BANK ROBBED ON A FRIDAY',body:'Chief O. Maddox takes his lunch on the premises every day. He has asked that this not be printed. Miss E. Maddox, head teller, is said to have screamed for a minute and a half and is resting comfortably.'},
 epilogue:'Big Stan stood up in a room on the Tuesday. He read aloud for two hours. At the back, a gray-haired woman moved her lips along with the figures.' };

// ---------------------------------------------------------------- 6. DALLAS: the morning the banks opened
// Follows sm_robbery_express and sm_dustbowl_crane in time, needs neither. Monday 13 March 1933: the holiday ends and people queue to put their money BACK.
const DAL='dallas_bank';
const dallas={ id:'bk_dallas', title:'The Morning the Banks Opened', kind:'side', theme:'bank', giver:giver('Moses Tate','man_town','dallas_barber','moses_tate'),
 requires:{missions:['bk_gibsland','bk_boise','bk_kilgore','bk_joplin'],flags:{},heatMax:1,afterDay:372}, date:'March 1933',
 blurb:'For a week every bank in America has been shut. On Monday they open, and for one hour the vault of the Merchants Bank will stand wide while the new money is counted in. Two floors, six guards, a time lock, and three hundred people on the sidewalk.',
 setup:{hour:16,weather:'cloudy',weapons:{revolver:36,shotgun:12}},
 stages:[
  talk(`moses: I've had a man from the Merchants Bank asleep in this chair every Saturday for nine years. This week he talked with his eyes shut.
   moses: The holiday's over Monday. The armored car brings new bills from the Federal Reserve at eight. The time lock lets go at eight. From eight to nine the vault stands open while they count.
   bonnie: That's the front of it. What's the back of it?
      > any
   moses: Mr. Whitlock has a box of his own, upstairs, that isn't on any list. My man carries it up and down. He says it weighs like a sin.
   clyde: What do you get, Mr. Tate?
      > any
   moses: I had forty dollars in that bank the last time it closed. So did my church. I'd like to be at the window Monday, and see which way the money goes.`,{with:'moses',objective:'Sit down in Moses Tate\'s chair',spawn:[who('moses','Moses Tate','man_town',I('dallas_barber',0,-2),'moses_tate')]}),
  go(F(DAL,0,16),'Look at the Merchants Bank from across the street',{onFoot:true,checkpoint:true,music:'town',say:`bonnie: Two on the door. Two inside. One on the stairs. One on the roof, and he isn't sneezing.
      > any
      > dillinger: Two on the door. Two inside. One on the stairs. One on the roof, and he isn't sneezing. I like it.
    clyde: That's not a bank. That's a fort with a clock on it.
      > any
      > kelly: That ain't a bank. That's a fort with a clock on it. ...I left something in the car.`}),
  st('photograph',{at:B(DAL,4,8),objective:'Photograph the alley, the freight door and the drain cover',say:`clyde: Everything big goes in there. Coal, paper, money.
      > any
    bonnie: And that grating goes to the river.
      > any`}),
  go(F('dallas_hotel',0,3),'See who comes and goes at the Annex, where Mr. Whitlock dines',{onFoot:true,spawn:[who('whitlock','Harlan Whitlock','banker',F('dallas_hotel',2,3),'harlan_whitlock'),who('teller','Capt. Roy Teller','deputy',F('dallas_hotel',3,3),'roy_teller',{faction:'police'})],say:`whitlock: I want men in the street, Captain. I want them seen.
    teller: You'll have them. Shall we say the usual?
    whitlock: You may say it more quietly.`}),
  pick('It is Sunday night. A job this size wants a week. We have eleven hours, and time for one thing.',[
   ['teller','Give Captain Teller $75 to send his men to White Rock Lake','d_teller',{db_teller:true},{money:-75}],
   ['switch','Have Mabel Dunning at the Annex switchboard lose every call from the bank','d_switch',{db_switch:true}],
   ['cars','Leave a second car in the Commerce Street Garage, with the door up','d_cars',{db_cars:true}]]),
  label('d_teller'),
  use('@teller','Pay the Captain','Catch Captain Teller alone',{hold:2,say:`teller: White Rock. At eight in the morning. In March. What are they looking for?
    clyde: Fish.
      > any
    teller: (turning his ring) I've never caught one there myself.`}),
  jump('d_way'),
  label('d_switch'),
  use('@mabel','Ask her','Speak to the lady at the Annex switchboard',{hold:2,spawn:[who('mabel','Mabel Dunning','woman_town',I('dallas_hotel',0,-3),'mabel_dunning',{behavior:'work'})],say:`mabel: My husband is a policeman, dear. An honest one. I've very little patience with what he works for.
    mabel: I have forty lines and two hands. On a morning like that, I expect that something will get crossed.`}),
  jump('d_way'),
  label('d_cars'),
  st('steal',{vehicle:'spare_packard',deliver:'dallas_garage',objective:'Take a fast car and leave it at the Commerce Street Garage',spawn:[parked('spare_packard','packard','dallas_theatre',10,{locked:true})],say:`clyde: Nobody ever looked twice at a Packard with its nose in a garage.
      > any`}),
  label('d_way'),
  pick('How do we get into a fort?',[
   ['front','At eight, through the front, with three hundred people behind us','d_front',{bk_dallas_door:true}],
   ['car','In the armored car. Take it before it gets there, and deliver ourselves','d_car',{bk_dallas_con:true}],
   ['under','Tonight, by the drain. Hide in the cellar until the time lock lets go','d_under',{bk_dallas_dark:true}]],{checkpoint:true}),

  label('d_front'),
  go(F(DAL,0,5),'Join the line at five to eight',{onFoot:true,hour:7.9,music:'tension',spawn:[ped('line','woman_town',F(DAL,3,6),{name:'Depositor',count:7,spread:8,faction:'civilian',essential:true}),ped('dguard','guard',I(DAL,3,3),{name:'Bank guard',count:3,spread:7,behavior:'guard',weapon:'revolver',faction:'guard'})],say:`clyde: What are you folks waiting to take out?
      > any
    line_0: Out? I'm putting it back. I had it in a coffee can. The President came on the radio last night and explained it.
    line_1: I sewed mine in a corset.
    bonnie: (low) Clyde. They're bringing it IN.
      > bonnie: (low) {other}. They're bringing it IN.
      > any: (low) {other}. They're bringing it IN.
      > dillinger: (low) They're bringing it IN. I've never seen that in my life.`}),
  st('hold_up',{key:'dguard_0',objective:'Take the lobby before the guards know it is taken',music:'shootout',failIf:[{dead:'line_0'},{dead:'line_1'}],say:`clyde: Everybody sit down! Not you, ma'am, you've got a corset.
      > any
      > ma_barker: Everybody sit down, please! Not you, dear, you've got a corset.
      > dillinger: (from the top of the counter) Everybody sit down! Not you, ma'am, you've got a corset!
      > nelson: Sit DOWN! All of you! Not you, lady, I heard about the corset!`,onDone:{heat:2}}),
  jump('d_vault'),
  label('d_car'),
  st('steal',{vehicle:'money_car',objective:'Take the armored car on the Commerce Street bridge',hour:7.4,music:'tension',spawn:[car('money_car','bank_car',on('dallas_station',DAL,.45),RH(DAL,-20),{driver:'money_driver'}),ped('money_driver','guard',on('dallas_station',DAL,.45),{name:'Armored car driver',behavior:'drive',weapon:'shotgun',faction:'guard'})],failIf:[{dead:'money_driver'},{vehicleDestroyed:'money_car'}],say:`money_driver: You can't rob it NOW. It hasn't got there!
    clyde: We're not robbing it. We're delivering it. Lend me your hat.
      > any`}),
  go(B(DAL,4,6),'Drive it to the freight door, on time and at the speed limit',{inVehicle:true,checkpoint:true,failIf:[{heatAbove:1},{vehicleDestroyed:'money_car'}],spawn:[ped('dguard','guard',I(DAL,3,-5),{name:'Bank guard',count:3,spread:5,behavior:'guard',weapon:'revolver',faction:'guard'})],say:`dguard_0: You're a new man.
    clyde: New bills, new man.
      > any
      > ma_barker: His mother. He forgot his lunch.
    dguard_0: Who's she?
    bonnie: The Federal Reserve.
      > any: The Federal Reserve.`}),
  jump('d_vault'),
  label('d_under'),
  go({...B(DAL,3,9),layer:'drain'},'Go in by the grating and up the storm drain',{onFoot:true,hour:23,music:'tension'}),
  st('minigame',{game:'lockpick',opts:{difficulty:3,label:'Coal cellar door'},objective:'Open the coal cellar from below'}),
  st('sneak',{at:{...I(DAL,0,-4),layer:'cellar'},detectors:['dnight'],objective:'Get behind the boiler without the night man seeing',checkpoint:true,failIf:[{detected:true}],spawn:[ped('dnight','guard',{...I(DAL,3,0),layer:'cellar'},{name:'Night watchman',behavior:'wander',weapon:'revolver',faction:'guard'}),ped('dguard','guard',I(DAL,3,3),{name:'Bank guard',count:2,spread:6,behavior:'guard',weapon:'revolver',faction:'guard'})]}),
  talk(`bonnie: What time is it?
      > any
   clyde: Ten past one.
      > any
   bonnie: What time is it now?
      > any
   clyde: ...Tell me the one about the end of the line.
      > any
   bonnie: It isn't finished. I've only got the last verse.
      > any`,{hour:1.2,objective:'Wait for eight o\'clock'}),
  st('sneak',{at:{...I(DAL,0,-6),layer:'cellar'},hour:7.98,detectors:['dnight'],objective:'It is nearly eight. The night man is on his last round. Be beside the lock when it lets go',failIf:[{detected:true}],failGoto:'d_seen',say:`clyde: Hear it? Tick, tick, tick. ...There. That's the prettiest sound in Texas.
      > any`}),

  jump('d_vault'),
  label('d_seen'),
  talk(`dnight: Who's... Oh, Lord. How long have you been there?
   clyde: Since eleven.
      > any
   dnight: I walked past that boiler nine times.
   bonnie: You sing very nicely. Sit down, please. It's nearly eight.
      > any`,{with:'dnight',objective:'Keep him quiet until the lock lets go',onDone:{heat:1}}),

  label('d_vault'),
  go({...I(DAL,0,-5),layer:'cellar'},'Get down to the vault while it stands open',{onFoot:true,checkpoint:true,music:'shootout'}),
  st('collect',{keys:['cash_a','cash_b','cash_c','cash_d'],objective:'Four trolleys of new bills, and the lock closes itself at five past. Take what you can',timeLimit:65,onFail:{money:1500,heat:1.5},spawn:[prop('cash_a','sack',{...I(DAL,-3,-6),layer:'cellar'}),prop('cash_b','sack',{...I(DAL,3,-6),layer:'cellar'}),prop('cash_c','sack',{...I(DAL,-2,-8),layer:'cellar'}),prop('cash_d','sack',{...I(DAL,2,-8),layer:'cellar'})],say:`bonnie: It's all brand new. It isn't even creased. It smells like shoes.
      > any
    clyde: Sixty seconds. Don't smell it, bag it.
      > any`,onDone:{money:2600,heat:1}}),
  pick('The street is filling up. There is a private box on the second floor, and there is another trolley down here.',[
   ['both','Split up. One goes up and one stays down, and nobody waits for the other','d_box',{db_box:true,db_split:true},{money:900,heat:1.5}],
   ['box','Go up to the second floor for Mr. Whitlock\'s private box','d_box',{db_box:true}],
   ['more','Fill another bag down here','d_leave',null,{money:1400,heat:1}],
   ['go','Go. Now. While the clock still says five past','d_leave']]),
  label('d_box'),
  go({...I(DAL,2,-3),level:'top'},'Go up the marble stairs to the president\'s office',{onFoot:true,spawn:[who('whitlock','Harlan Whitlock','banker',{...I(DAL,2,-4),level:'top'},'harlan_whitlock')],say:`whitlock: Do you know who I am?
    bonnie: Yes. Do they?
      > any
      > st_clair: Yes. I know your kind to the penny. Do they?
      > floyd: Yes, sir. I met you in Sallisaw. You had another name and the same chair.`}),
  use('@whitlock','Hold out your hand','Take the box',{hold:3,failIf:[{dead:'whitlock'}],say:`whitlock: You may have anything in the building but that. I will write you a check.
    bonnie: From this bank?
      > any
    whitlock: ...No. No, I see.`,onDone:{money:900,opinions:{harlan_whitlock:-20}}}),
  talk(`bonnie: Deeds. Boise City. Boise City. West Dallas. There must be sixty farms in here. And a list of who was told to take their money out before the bank shut.
      > any
   clyde: Who was told?
      > any
   bonnie: Eleven people. The rest were told to have faith.
      > any
      > blanche: Eleven people. The rest were told to have faith. My father would have had something to say about that word.`,{objective:'Look in the box'}),
  label('d_leave'),
  talk(`moses: (at the window, hat in hand) Good morning. I'd like to make a deposit.
   clyde: You picked a day for it, mister.
      > any
   moses: I did. I said I'd be here. I wanted to see which way it went.`,{with:'moses',objective:'There is one customer still standing up',spawn:[who('moses','Moses Tate','man_town',I(DAL,-2,1),'moses_tate')]}),
  pick('Outside, three hundred people have their life savings in coffee cans. They can see the bags.',[
   ['back','Leave the depositors\' cash. Take only what came in the armored car',null,{db_back:true},{money:-1200,sympathy:15,opinions:{moses_tate:15}}],
   ['all','Take it all',null,{db_all:true},{sympathy:-15,heat:1,opinions:{moses_tate:-20}}]]),
  st('enter',{vehicle:'any',objective:'Get out and get to a car',checkpoint:true,music:'chase',heat:3}),
  ...branch([
   ['db_teller',[st('defend',{at:R(DAL,20),seconds:30,objective:'Hold off the guards at the door until the bags are in',waves:[{delay:4,spawn:[ped('rear','guard',F(DAL,0,3),{name:'Bank guard',count:3,spread:5,behavior:'hostile',weapon:'revolver',faction:'guard'})]}],say:`clyde: Where's the police?
      > any
      bonnie: Fishing.
      > any`,onDone:{heat:-1.5}})]],
   ['db_switch',[go(R(DAL,120),'Get as far as you can before anybody reaches a telephone that works',{inVehicle:true,say:`mabel: (on the line) Police headquarters? I'm connecting you. ...You're through to the Farmers Market, dear. Try again.`,onDone:{heat:-1.5}})]]],
   [go('dallas_garage','Get to the garage and pull the door down',{inVehicle:true}),st('enter',{vehicle:'spare_packard',objective:'Change cars',say:`bonnie: Which way?
      > any
      clyde: Slow. With your elbow out of the window. We're rich, we've got nowhere to be.
      > any`,onDone:{heat:-1.5}})]),
  st('survive',{seconds:60,objective:'Every car in Dallas is behind you. Stay ahead of them',music:'chase',say:`clyde: Hold on to something.
      > any
      > nelson: Hold on. I'm not stopping for anybody.
    bonnie: I'm holding on to the Federal Reserve!
      > any`}),
  go('west_dallas','Over the viaduct, and home',{inVehicle:true,checkpoint:true}),
  st('escape',{heatBelow:1,objective:'Lose them in the streets you grew up in'}),
  go(B('dallas_barber',0,3),'Go and see Moses Tate after closing',{hour:21,music:'explore',spawn:[who('moses','Moses Tate','man_town',B('dallas_barber',0,2),'moses_tate')]}),
  jump('d_boxed','db_box'),jump('d_talk'),
  label('d_boxed'),
  pick('The box is on the barber\'s chair, under a towel.',[
     ['opal','Give it to Opal Reeves at the Dispatch','d_opal',{db_whitlock_printed:true},{sympathy:10,opinions:{opal_reeves:12,harlan_whitlock:-20}}],
     ['burn','Burn the deeds','d_burn',{db_deeds_burned:true},{sympathy:14}],
     ['sell','Sell it back to Whitlock','d_sell',{db_sold_back:true},{money:1500,sympathy:-8,opinions:{harlan_whitlock:10,moses_tate:-8}}]]),
  label('d_opal'),
  talk(`moses: She'll print it.
   bonnie: Page nine. Under the corsets.
      > any
   moses: I read page nine. Everybody I know reads page nine.`,{with:'moses',objective:'Send it to the paper'}),jump('d_talk'),
  label('d_burn'),
  talk(`moses: That's somebody's hog farm. That's somebody's mother's porch. (He turns them over one at a time, so that they catch.)
   clyde: Won't he have copies?
      > any
   moses: A man like that? He'd be ashamed to.`,{with:'moses',objective:'Feed the stove'}),jump('d_talk'),
  label('d_sell'),
  talk(`moses: That's your business.
   bonnie: You think we shouldn't.
      > any
   moses: I think it's a good price. I've heard that said about a lot of things, in this chair.`,{with:'moses',objective:'Make the telephone call'}),
  label('d_talk'),
  ...branch([['db_back',[talk(`moses: I made my deposit, after. Forty dollars. The girl's hands were shaking. She wrote it in the book, and she looked at it, and she said, "It's really there."
     moses: They stood in that line until three o'clock. Nobody went home.
     clyde: We robbed the biggest bank in Texas and they put it back in the same day.
      > any
      > dillinger: I robbed the biggest bank in Texas and they put it back in the same day. That's never happened in Indiana.
      > st_clair: They stood in line to give a bank their money again. After everything. I shall never understand it, and I am very moved.
     moses: That's about the size of it, Mr. Barrow. I'd have paid forty dollars to see it.
      > any: That's about the size of it, {name}. I'd have paid forty dollars to see it.`,{with:'moses',objective:'Hear how it ended',onDone:{flags:{bk_dallas_done:true}}})]]],
   [talk(`moses: They closed the doors again at ten. There was a lady with a coffee can. She stood there a good while with it. Then she took it home.
     bonnie: How much was in it?
      > any
     moses: I didn't ask. It didn't make much noise.
     moses: You did what you came for. I got to see which way it went.`,{with:'moses',objective:'Hear how it ended',onDone:{flags:{bk_dallas_done:true}}})])],
 rewards:{money:0,sympathy:0,fame:15,items:{},unlock:{flags:{bk_dallas_done:true,bk_all_done:true}},places:{dallas_bank:{guarded:true}}},
 medals:[{id:'db_none',text:'Nobody dies for it',test:'noKills'},{id:'db_clean',text:'Not a scratch on you',test:'noDamage'},{id:'db_shot',text:'Three shots in five find their mark',test:'accuracy>60'}],
 news:{headline:'MERCHANTS BANK ROBBED IN FIRST HOUR',body:'The bank had been open for five minutes. Mr. H. Whitlock states that no depositor will lose a cent, and that he has nothing to say about a box. Captain R. Teller was unavailable.'},
 epilogue:'The Bankers\' Association met on Tuesday and raised the reward. Mr. Whitlock moved the motion himself. He had proposed less.' };

export default withCrew([grapevine,gibsland,boise,kilgore,joplin,dallas],{
 bk_grapevine:{text:{'Sign it "Clyde Barrow"':'Sign it with your own name'}},
 bk_gibsland:{text:{'Bonnie hums':'Hum "Abide with Me", slowly, against the wall'}},
 bk_kilgore:{text:{'Bonnie takes the window':'Take the window yourselves and pay the men, out loud, before noon'}},
 bk_joplin:{text:{'Clyde is at window two':'One of you is at window two, back to the Chief. "You are not from Joplin," says the Chief, and starts to turn his chair.'}}
});
