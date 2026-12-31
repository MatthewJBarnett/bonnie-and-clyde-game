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
 blurb:'Grapevine has a small bank that is open two hours a week, on Monday mornings. There is one guard, one clerk and one road out of town. The clerk brings the money with him in his lunch pail.',
 setup:{hour:8.5,weather:'clear',weapons:{revolver:24},holds:[BANK]},
 stages:[
  talk(`knuckles: I've got a bank for you two, if you want the work. Have you ever robbed one?
   clyde: No. Filling stations and one grocery.
      > any
      > dillinger: Not since the grocery store that got me nine years in prison.
      > nelson: A few. Mostly I steal cars. Why do you ask?
      > kelly: Sure. Plenty of them. Ask anybody.
      > ma_barker: No. My boys have. I know how it's done.
      > st_clair: No. I ran a numbers bank in Harlem, so I know how money is kept.
      > floyd: A payroll in St. Louis. I got caught.
   knuckles: Then start with a small one, the Home Bank of Grapevine. It's open from ten to twelve on Mondays, and shut the rest of the week.
   bonnie: Who works there?
      > any
   knuckles: A clerk named Frye. He's been held up four times and he never fights back. There's one old guard who sits in a chair. The safe is older than the town.
   clyde: That sounds too easy. What's the trouble with it?
      > any
      > st_clair: Then why are you selling it to us? What is wrong with it?
      > ma_barker: If it's that easy, why hasn't somebody done it? What's wrong with it?
   knuckles: There's only one road into Grapevine, and it's the same road out. The last men who robbed that bank got the money, and the police stopped them on the road.
   knuckles: So go and look at it first. If you do it, I want ten percent.`,{with:'knuckles',objective:'Hear about the bank from Knuckles Doyle',spawn:[who('knuckles','Knuckles Doyle','gangster',I('dallas_boxing',0,-2),'knuckles_doyle')]}),

  // ---- 1. case it
  go(R(BANK,-45),'Drive to Grapevine and stop short of the bank',{inVehicle:true,checkpoint:true,music:'town',doors:{'grapevine_bank/vault':'open'},
   spawn:[who('frye','Leland Frye','banker',on_(I(BANK,0,-3),'work:teller'),'leland_frye',{behavior:'work'}),folk('askew','guard','Dewey Askew',on_(I(BANK,3,1),'seat:customer'),{behavior:'sit',weapon:'shotgun',faction:'guard',essential:true}),
    who('abner','Abner Hobbs','man_town',F(STORE,1,2),'abner_hobbs'),folk('loomis','woman_town','Mrs. Loomis',on_(I(BANK,-1,1),'stand:customer'),{behavior:'idle',essential:true}),parked('broom_car','chevrolet_confederate',STORE,14,{color:'#5a2a22'}),car('hay_wagon','wagon',R(STORE,-30,5),RH(STORE,-30))],
   say:`bonnie: Is that the whole bank? It's just one room.
      > any
      > st_clair: Is that the whole bank? It is one room.
      > kelly: That's it? I figured it'd be bigger.
      > blanche: Is that the whole bank? Our Sunday school was bigger.
      > dillinger: Is that the whole bank? That's good. One room, one counter, one door.
    clyde: Leave your gun in the car. Today we only look around.
      > any
      > ma_barker: Leave the guns in the car. Today we only look around.`}),
  use('@frye','Open an account with one dollar','Go in as a customer and open an account',{onFoot:true,hold:2,failIf:[{kills:1}],say:`frye: Good morning. Is it a deposit? Oh, good. We don't get many new customers.
    frye: I need your name, your address and your job. You may leave out the job if you like.
    bonnie: Is my money safe here, Mr. Frye?
      > any
      > ma_barker: Is my money safe here, young man?
      > st_clair: Is my money safe here, Mr. Frye? I have lost money in a bank before.
      > nelson: Is it safe in here? It don't look safe.
      > floyd: Is it safe here, Mr. Frye? My daddy's bank said it was, and then it closed.
    frye: Perfectly safe. I bring the money over from Kilgore myself every Monday, and nobody knows how I carry it.
    clyde: Is that your lunch in that pail?
      > any
      > ma_barker: Is that your lunch in that pail?
    frye: Yes. My lunch. It says "lunch" on the lid.`}),
  st('photograph',{at:on_(I(BANK,0,-5),'safe'),objective:'Get a good look at the safe behind the counter',say:`bonnie: The handle on that safe is bent, and the door is scuffed near the bottom. Somebody kicks it.
      > any
    loomis: Mr. Frye kicks it. It won't open unless he hits the third rivet from the bottom.`}),
  use('@askew','Talk to the guard','Find out about the guard',{hold:1.5,say:`askew: I'm awake. I was only resting my eyes.
    clyde: Are you here all day?
      > any
    askew: All day and all night. I sleep from one to two. After dark I walk around the building with a lantern.`}),
  go(B(BANK,2,3),'Go round the back and see what is there',{onFoot:true,checkpoint:true,spawn:[prop('wire_pole','telephone_pole',B(BANK,4,8))],say:`clyde: Here's the back door. That's a cheap lock. I could open it.
      > any
      > dillinger: Here's the back door. That's a cheap lock. I could open it in a minute.
    bonnie: And there's the telephone wire. It's the only one, and it runs across the road to the store.
      > any
    clyde: So that's how they do it. The store calls Dallas, and the police wait for you on Dove Road.
      > any`}),

  // ---- 2. prepare one thing
  pick('The bank closes at noon, and Mr. Frye takes the money home with him. You have time to prepare one thing.',[
   ['wire','Cut the telephone wire, so nobody can call the police','p_wire',{gv_wire:true}],
   ['car','Leave a second car at Dove Road, so you can change cars','p_car',{gv_car:true}],
   ['hay','Move the hay wagon to where the road is narrow, to block it behind you','p_hay',{gv_hay:true}]]),
  label('p_wire'),
  use(B(BANK,4,8),'Cut the wire','Cut the telephone wire behind the bank',{hold:4,cuts:BANK,say:`bonnie: What if somebody in town needs a doctor, and can't call one?
      > any
      > blanche: What if somebody in town needs a doctor, and can't call one?
      > nelson: Hurry up. Somebody's going to see you up there.
    clyde: Then let's be quick, so they can mend it soon.
      > any
    abner: (from across the road) Hello? Cora? The telephone's gone dead!`,onDone:{opinions:{abner_hobbs:-4}}}),
  jump('plan'),
  label('p_car'),
  st('steal',{vehicle:'broom_car',deliver:'grapevine_road',objective:'Take the broom salesman\'s Chevrolet and leave it at Dove Road',say:`clyde: I'll drive this one. You follow me in our car.
      > any
    bonnie: There are brooms all over the back seat.
      > any
    clyde: It belongs to a broom salesman. Good. Nobody will think it's ours.
      > any`}),
  go(R(BANK,-45),'Ride back to the bank',{inVehicle:true}),
  jump('plan'),
  label('p_hay'),
  st('steal',{vehicle:'hay_wagon',deliver:ROAD,objective:'Drive the hay wagon to the narrow part of the road and leave a gap to get by',say:`bonnie: Do you know how to drive a mule?
      > any
      > floyd: I'll take the mule. I grew up behind one of these.
      > st_clair: I do not know how to drive a mule. You will have to.
    clyde: No. Do you?
      > any
      > floyd: Since I was six. Get in.
      > ma_barker: My husband kept two. Get in.
    bonnie: Leave a gap so our car can get by. After the robbery we pull the wagon across the road behind us.
      > any`}),
  go(R(BANK,-45),'Go back to the bank',{}),
  label('plan'),

  // ---- 3. the way in
  pick('It is ten minutes to twelve. How do you want to do it?',[
   ['door','Go in the front door with guns. It is quick, but the guard is awake','door',{bk_grapevine_door:true}],
   ['con','Pretend to be the state bank examiner. It is slow, but nobody gets hurt','con',{bk_grapevine_con:true}],
   ['dark','Come back tonight. The bank is empty, but most of the money goes home with Mr. Frye at noon','dark',{bk_grapevine_dark:true}]],{checkpoint:true,hour:11.8}),

  // ---- 3a. the front door
  label('door'),
  go(F(BANK,0,1),'Walk up to the front door',{onFoot:true,music:'tension',say:`clyde: We take two minutes, no more. I'll get the money. You watch the door and the lady.
      > any
      > dillinger: We take two minutes, no more. I'm going over the counter. You watch the door and the lady.
      > nelson: Two minutes. If anybody reaches for a gun, I shoot.
      > ma_barker: Two minutes, no more. I'll talk to the clerk. You watch the door, and be polite to that lady.
    bonnie: All right. And don't frighten her.
      > any
      > nelson: Nobody has to get shot. They're old.
      > floyd: Yes, ma'am.`}),
  st('hold_up',{key:'askew',objective:'Get the drop on the guard before he stands up',failIf:[{dead:'askew'},{dead:'loomis'}],music:'shootout',say:`clyde: Morning. Put your gun on the floor.
      > any
      > ma_barker: Put your gun on the floor, please, before somebody gets hurt.
      > kelly: This is a stickup! Put your gun on the floor!
      > st_clair: Good morning. This is a robbery. Put your gun on the floor, please.
    askew: It's on the floor already. I take it off when I sit down.
    loomis: Leland, is this a robbery?
    frye: Yes, Mrs. Loomis. Sit still and they won't hurt you. I've been through it before.`}),
  st('rob',{at:BANK,min:340,till:'Take the lunch pail',objective:'Take the money out of the lunch pail',failIf:[{dead:'frye'},{dead:'askew'},{dead:'loomis'}],say:`clyde: Mr. Frye, give me the lunch pail.
      > any
      > ma_barker: Mr. Frye, give me the lunch pail, please.
      > st_clair: Mr. Frye, I would like the lunch pail, please.
      > nelson: The pail. Give me the lunch pail.
    frye: How did you know the money was in there?
    bonnie: Clyde, there's a sandwich in here with the money.
      > bonnie: {other}, there's a sandwich in here with the money.
      > any: {other}, there's a sandwich in here with the money.
      > ma_barker: {other}, there's a sandwich in here with the money. Give it back to him. He has to eat.
    frye: That one really is my lunch.`,onDone:{heat:1.5}}),
  pick('You have the money from the drawer and the pail. The old safe is still shut, and somebody across the road is ringing a bell.',[
   ['safe','Stay and open the safe','door_safe'],
   ['leave','Leave now with what you have','box']]),
  label('door_safe'),
  use(on_(I(BANK,0,-5),'safe'),'Kick the safe where he shows you','Open the safe. It sticks',{hold:7,failIf:[{dead:'frye'},{dead:'loomis'}],say:`frye: You have to kick the third rivet from the bottom. Harder than that.
    loomis: I always say sorry to it. It's only a habit.
    clyde: I'm not going to say sorry to a safe.
      > any
      > nelson: I'm not going to say sorry to a safe.
      > dillinger: Let me try. I've opened worse than this.
      > floyd: Let me try. My daddy's stove was the same.
    frye: There. It's open.`,onDone:{money:180,heat:1}}),
  jump('box'),

  // ---- 3b. the con
  label('con'),
  use('@frye','Introduce yourselves','Tell Mr. Frye you are from the state',{onFoot:true,hold:2,music:'tension',say:`bonnie: Are you Mr. Leland Frye? This is Mr. Penhallow from the State Banking Department. I'm his secretary. He has come to examine the bank.
      > as: secretary
      > any
    frye: Today? But nobody told me!
    clyde: Hm.
      > as: examiner
      > any
    frye: But you were here this morning, and opened an account. Oh, I see. You were testing me.`}),
  pick('Mr. Frye picks up a pencil. "Which form will you need, Mr. Penhallow, the short one or the long one?"',[
   ['quiet','Say nothing and write something down','con_ok'],
   ['long','"The long form, Mr. Frye."','con_ok'],
   ['smart','"The new form, from Austin."','con_doubt',{gv_doubt:true}]]),
  label('con_doubt'),
  talk(`frye: There is a new form?
   bonnie: Yes. It came out on Thursday.
      > as: secretary
      > any
   frye: That's odd. My friend Miss Tuttle works at a bank in Oklahoma. She writes to me about every new form, and she hasn't said a word.
   clyde: Hm.
      > as: examiner
      > any
   frye: I'll write and ask her about it afterwards.`,{with:'frye',objective:'Keep him from thinking about it'}),
  label('con_ok'),
  talk(`frye: The safe sticks, and it's embarrassing how I open it. Would you both turn around, please?
    clyde: (turning around) Hm.
      > as: examiner
      > any
    loomis: Leland, why does the sign on the door say Closed? It's never closed at this time. Who are these people?`,{with:'frye',objective:'Turn around, and do not look back',move:{frye:on_(I(BANK,0,-5),'safe'),loomis:I(BANK,0,2)}}),
  ...quiz('con_jar',14,'Behind you, Mr. Frye is opening the safe. In front of you, Mrs. Loomis is holding a jar of pennies and waiting for an answer.',[
   ['count','"We are counting all the money today, ma\'am. May we count yours?"',true],['shush','Put a finger to your lips and point at the safe',true],['out','"The bank is closed. Come back tomorrow"',false]],
   `loomis: Good. It's time somebody checked. There should be four hundred and eleven pennies in there. I'll wait.
    frye: (to the safe, quietly) Three turns to the left. Come on.
    bonnie: Four hundred and nine, four hundred and ten, four hundred and eleven. You're right, Mrs. Loomis.
      > as: secretary
      > any`,
   `loomis: You're not open tomorrow! It's only Mondays! I'm going across to ask Abner what's going on here.
    bonnie: (quietly) She's going to get the storekeeper, and he has a telephone. We have about two minutes.
      > as: secretary
      > any`,{heat:1}),
  use(on_(I(BANK,0,-5),'safe'),'Turn round now','Mr. Frye has got it open',{hold:2,failIf:[{kills:1},{heatAbove:3}],say:`frye: There. With the drawer and the pail, that's everything in the bank. Six hundred and ten dollars.
    bonnie: Mr. Penhallow will take it to Dallas and count it there.
      > as: secretary
      > any
    frye: All of it? Well, if the state says so.`}),
  use('@frye','Sign for it','Sign Mr. Frye\'s receipt',{hold:1.5,say:`frye: Would you sign a receipt for it, please? I need one for my books.`}),
  pick('He turns the receipt book around and gives you the pen.',[
   ['name','Sign it "H. Penhallow, Examiner"','con_out'],
   ['true','Sign it "Clyde Barrow"','con_true',{gv_signed:true},{fame:3,heat:1}]]),
  label('con_true'),
  talk(`frye: Thank you. That's very clear. "Clyde Barrow."
      > any: Thank you. That's very clear. "{full}."
   frye: Oh. I know that name from the newspaper. You aren't from the state.
   frye: You're robbing me. But you did sign for it, and nobody ever has. Now I can show my directors where the money went.
   bonnie: Good afternoon, Mr. Frye. Please stay inside for ten minutes.
      > any`,{with:'frye',objective:'Let him read it'}),
  label('con_out'),
  st('wait',{seconds:2,onDone:{money:610,heat:1}}),
  jump('box'),

  // ---- 3c. after dark
  label('dark'),
  go(R(BANK,-60),'Wait for night, down the road with the lamps off',{inVehicle:true,hour:23,music:'tension',checkpoint:true,spawn:[folk('askew','guard','Dewey Askew',F(BANK,2,2),{behavior:'wander',weapon:'shotgun',faction:'guard',essential:true})],remove:['loomis','frye'],
   say:`bonnie: The guard's going around the side with his lantern. Now he's stopped.
      > any
    clyde: What's he doing?
      > any
    bonnie: He's talking to himself. We go when he walks on.
      > any`}),
  st('sneak',{at:{...B(BANK,0,1),door:'back'},detectors:['askew'],objective:'Reach the back door while the guard walks round the front',failIf:[{detected:true}],failMessage:'The guard saw you and called for help',say:`askew: (to himself) Four robberies in four years. I ought to ask for more money.`}),
  st('minigame',{game:'lockpick',at:{...B(BANK,0,1),door:'back'},opts:{difficulty:1,label:'Back door'},objective:'Open the back door'}),
  st('minigame',{game:'safecrack',at:on_(I(BANK,0,-5),'safe'),doors:{'grapevine_bank/back':'open','grapevine_bank/vault':'open'},opts:{difficulty:2,label:'The old safe'},objective:'Open the safe quietly',checkpoint:true,say:`clyde: Don't kick it like Frye does. The guard will hear.
      > any
    bonnie: Then how do we open it?
      > any
    clyde: Slowly. Turn it, and listen for the click.
      > any
      > dillinger: Slowly. Three turns to the left, and listen for the click.`}),
  st('wait',{seconds:2,objective:'Empty the safe',say:`bonnie: There's only a hundred and twelve dollars in here. And a drawing of footprints with numbers on them.
      > any
    clyde: Footprints? What for?
      > any
    bonnie: He's learning to dance the waltz. Put it back.
      > any`,onDone:{money:112}}),

  // ---- 4. what else was in it
  label('box'),
  pick('At the back of the safe is a cigar box. A label on the lid says "Methodist Church roof, $61.40, please."',[
   ['leave','Leave it there',null,{gv_roof_left:true},{sympathy:3,opinions:{leland_frye:5,abner_hobbs:5}}],
   ['take','Take it','roof_taken',{gv_roof_taken:true},{money:61.4,sympathy:-5,opinions:{leland_frye:-8,abner_hobbs:-12}}],
   ['add','Leave it, and put in five dollars',null,{gv_roof_left:true},{money:-5,sympathy:6,opinions:{leland_frye:8,abner_hobbs:9}}]]),
  talk(`bonnie: Those people have been saving a long time for that roof.
      > any
   clyde: Then leave it to them. Come on, let's go.
      > any`,{objective:'Close the lid'}),
  jump('part'),
  label('roof_taken'),
  talk(`bonnie: That money belongs to the church.
      > any
   clyde: It's sixty-one dollars. We need it.
      > any
      > nelson: It's money. We came here for money.
      > st_clair: It is sixty-one dollars, and forty people gave it. I collected money that way for years.
   bonnie: They need it to mend their roof, Clyde.
      > bonnie: They need it to mend their roof, {other}.
      > any: They need it to mend their roof, {other}.
      > blanche: They need it to mend their roof. My father's church kept a box just like that.`,{objective:'Pick up the box'}),
  label('part'),
  jump('out','bk_grapevine_dark'),jump('out','bk_grapevine_con'), // at night nobody is there, and the examiner has already said his goodbyes
  pick('Mr. Frye is standing behind the counter, waiting for you to leave.',[
   ['bye','Say goodbye','said',{gv_goodbye:true},{sympathy:2,opinions:{leland_frye:12}}],
   ['go','Just go','out']]),
  label('said'),
  talk(`bonnie: Goodbye, Mr. Frye. I'm sorry for the trouble.
      > any
   frye: Goodbye! You're the second ones who ever said goodbye to me.`,{with:'frye',objective:'Say goodbye'}),

  // ---- 5. one road out
  label('out'),
  st('enter',{vehicle:'any',objective:'Get to a car',checkpoint:true,music:'chase'}),
  ...branch([
   ['gv_wire',[go(ROAD,'Take the road out of Grapevine. It is the only one',{inVehicle:true,say:`clyde: We're coming to Dove Road. This is where the police stopped the last men.
      > any
     bonnie: I don't see anybody.
      > any
     clyde: Because nobody could call them.
      > any`,onDone:{heat:-1}})]],
   ['gv_car',[go('grapevine_road','Get to the car you left at Dove Road',{inVehicle:true,say:`bonnie: They've got our plate number by now.
      > any
      clyde: That's why we have the other car.
      > any
      > kelly: That's why we have the other car. Did they get my name too?`}),
     st('enter',{vehicle:'broom_car',objective:'Change cars',say:`bonnie: Move those brooms so I can get in.
      > any
      > ma_barker: Move those brooms so I can get in, please.
      > st_clair: Please move those brooms, so I can get in.
      clyde: There's no room to put them anywhere.
      > any
      bonnie: Then hold them in your lap.
      > any`,onDone:{heat:-1.5}})]]],
   [go(ROAD,'Get past the hay wagon',{inVehicle:true,say:`clyde: Drive through the gap, slowly. Don't scrape the car.
      > any`}),
    use(ROAD,'Pull the wagon across','Close the road behind you',{hold:4,onFoot:true,across:'hay_wagon',say:`bonnie: Come on, mule, pull!
      > any
     clyde: That blocks the road. They'll have to find the farmer to move it.
      > any`,onDone:{heat:-1.5}}),
    st('enter',{vehicle:'any',objective:'Back in the car'})]),
  // the examiner's trick lasts until Frye checks the form
  jump('doubt_on','gv_doubt'),jump('lose'),
  label('doubt_on'),
  st('survive',{seconds:40,objective:'Mr. Frye has found out you were lying. Hold off the first police car',spawn:[parked('law_car','ford_police',STORE,-40,{driver:'constable'}),ped('constable','deputy',R(STORE,-40,2),{name:'County constable',faction:'police',behavior:'hostile',weapon:'revolver'})],heat:2,say:`bonnie: Mr. Frye must have checked up on that new form.
      > any
    clyde: He did. There's a police car behind us.
      > any`}),
  label('lose'),
  st('escape',{heatBelow:1,objective:'Lose the law before you go back to Dallas',checkpoint:true}),

  // ---- 6. the split
  go(F('dallas_boxing',0,3),'Take Knuckles Doyle his ten percent',{music:'explore',spawn:[who('knuckles','Knuckles Doyle','gangster',I('dallas_boxing',0,-2),'knuckles_doyle')]}),
  ...branch([
   ['bk_grapevine_con',[talk(`knuckles: You're telling me Frye opened the safe for you himself?
     clyde: Hm.
      > any
     bonnie: Yes. He thought Clyde was a bank examiner from the state.
      > any
     knuckles: And nobody fired a shot. I've been in this business thirty years, and I never thought of that.`,{with:'knuckles',objective:'Split the money',onDone:{money:-61}})]],
   ['bk_grapevine_dark',[talk(`knuckles: A hundred and twelve dollars? That's all?
     bonnie: Nobody woke up. That was the idea.
      > any
     knuckles: I told you, he takes the money home at noon in the lunch pail. You went there at night, so you missed it.
     clyde: Nobody got hurt, either.
      > any
     knuckles: Fine. Then my ten percent is eleven dollars.`,{with:'knuckles',objective:'Split the money',onDone:{money:-11}})]]],
   [talk(`knuckles: I heard about it on the police radio. They say it was five men with a machine gun.
     bonnie: It was just the two of us.
      > any: It was just the two of us.
     knuckles: The next time, they'll say ten. It makes people scared of you, and that's good for business.`,{with:'knuckles',objective:'Split the money',onDone:{money:-35}})])],
 rewards:{money:0,sympathy:0,fame:4,items:{},unlock:{flags:{bk_grapevine_done:true}},opinions:{knuckles_doyle:6},places:{grapevine_bank:{guarded:true}}},
 medals:[{id:'gv_quiet',text:'Nobody sees a thing',test:'stealth'},{id:'gv_gentle',text:'Nobody is hurt',test:'noKills'},{id:'gv_clean',text:'Not a scratch on you',test:'noDamage'},{id:'gv_quick',text:'Done inside fifteen minutes',test:'time<900'}],
 news:{headline:'GRAPEVINE BANK LOSES ITS LUNCH',body:'The Home Bank of Grapevine was robbed on Monday. Mr. L. Frye, clerk, was not hurt. The Methodist ladies say that they are counting the money for their church roof.'},
 epilogue:'The next Monday, Mr. Frye carried the money to Grapevine in a hat box.' };


// ---------------------------------------------------------------- 2. GIBSLAND: a banker who is afraid of thunder, and a town that shoots back
const GIB='gibsland_bank';
const gibsland={ id:'bk_gibsland', title:'Thunder', kind:'side', theme:'bank', giver:giver('Lucille Broussard','woman_town','gibsland_store','lucille_broussard'),
 requires:{missions:['bk_grapevine'],flags:{},heatMax:1,afterDay:153}, date:'August 1932',
 blurb:'The president of the bank in Gibsland is afraid of thunder. When there is a storm he shuts himself in the vault and leaves the money drawers open. The sheriff\'s office is next door, and nearly everybody in town owns a shotgun.',
 setup:{hour:12.5,weather:'heat',weapons:{revolver:24}},
 stages:[
  talk(`lucille: I know who you two are. I run the post office, so I see the letters. Mr. Frye from Grapevine plays chess by mail with our banker here, and in July he wrote to him about you.
   bonnie: You're mistaken, ma'am. We came in to buy thread.
      > any
      > kelly: You're mistaken, lady. We came in to buy thread.
      > dillinger: You're mistaken, ma'am. I came in to buy thread.
      > nelson: You're mistaken, lady. We came to buy thread.
      > floyd: You're mistaken, ma'am. We came in to buy thread.
   lucille: Our banker is Auguste Lemoine. In May he wrote a letter to me, and he put it in his desk and never sent it. I want that letter.
   clyde: You want us to rob a bank for a letter?
      > any
      > dillinger: You want us to rob a bank for a letter?
      > st_clair: You want us to rob a bank for a letter?
   lucille: Rob it for the money. I only ask you to bring me the letter from his desk when you do.
   lucille: I'll tell you how to do it. Auguste is terrified of thunder. When it thunders, he hides in the vault, and he leaves the money drawers open.`,{with:'lucille',objective:'Hear what the postmistress wants',spawn:[who('lucille','Lucille Broussard','woman_town',I('gibsland_store',0,-2),'lucille_broussard')]}),
  go(I(GIB,0,2),'Call at the Bienville Parish Bank',{onFoot:true,checkpoint:true,music:'town',spawn:[who('lemoine','Auguste Lemoine','banker',I(GIB,0,-3),'auguste_lemoine',{behavior:'work'})],
   say:`lemoine: Good afternoon. I am Auguste Lemoine. Please excuse me if I do not stand up.
    bonnie: What's that noise behind the wall?
      > any
    lemoine: That is Sheriff Kern, snoring. His office is next door, and he sleeps all afternoon.`}),
  use('@lemoine','Ask him for a loan of forty dollars','Ask Mr. Lemoine for something',{hold:2,say:`lemoine: Forty dollars. What can you offer as security?
    clyde: Only my word.
      > any
      > floyd: My family name. People at home know it's good.
      > st_clair: My word, monsieur. I have always paid.
      > kelly: Don't you know who I am? No? Then you'll have to take my word.
    lemoine: I believe you. But I once refused a man forty dollars who had only his word, and it ended badly. I still think of him.
    lemoine: And still, I am sorry, I must say no. I have never been able to take a risk.`}),
  st('photograph',{at:I(GIB,1,-5),objective:'Look at the vault and the desk',say:`bonnie: That vault closes from the inside. Why would anybody want that?
      > any
      > dillinger: That vault closes from the inside. Why would anybody want that?
    clyde: So he can lock himself in when he's scared.
      > any`}),
  go(F('gibsland_cafe',0,3),'Walk as far as the cafe and count the shotguns',{onFoot:true,say:`clyde: There's a shotgun behind the counter, one over that door, and one in that baby carriage.
      > any
    bonnie: That one in the carriage is a parasol.
      > any
    clyde: All right, two shotguns, then. And we've only walked past four doors.
      > any`}),
  pick('The only policeman here is asleep. But if somebody rings the church bell, the whole town will come after you with shotguns. You have time to prepare one thing.',[
   ['bell','Tie up the church bell, so nobody can ring it','g_bell',{gb_bell:true}],
   ['boat','Leave a car across the river at the docks, so you can escape by boat','g_boat',{gb_boat:true}],
   ['tin','Borrow a sheet of roofing tin. If you shake it, it sounds like thunder','g_tin',{gb_tin:true}]]),
  label('g_bell'),
  use(F('gibsland_church',1,1),'Tie the bell rope','Tie up the bell rope at Mount Zion',{hold:4,spawn:[who('odessa','Sister Odessa','woman_town',F('gibsland_church',4,3),'sister_odessa')],say:`odessa: That bell is old and it's cracked. Tie the rope gently.
    bonnie: Yes, ma'am. Would you leave it tied until we're gone?
      > any
    odessa: I'm going out to my bean patch. When I come back, I'll untie it. I won't hurry.`}),
  jump('g_way'),
  label('g_boat'),
  go('shreveport_docks','Leave a car at the Red River docks',{inVehicle:true,say:`clyde: There's a rowboat on the other side for us. I'll leave the owner a dollar for it.
      > any
      > ma_barker: There's a rowboat on the other side for us. Leave the owner a dollar for it. We aren't stealing from a fisherman.`}),
  go(R(GIB,-40),'Come back to Gibsland',{}),
  jump('g_way'),
  label('g_tin'),
  use(B('gibsland_store',2,3),'Take the roofing tin','Fetch the tin from behind the Mercantile',{hold:2,say:`lucille: (through the window) Take the third sheet. It makes the most noise. I didn't see you.`}),
  label('g_way'),
  pick('Dark clouds are coming from the west. How do you want to do it?',[
   ['storm','Rob the bank during the storm, while Mr. Lemoine hides in the vault','storm',{bk_gibsland_door:true}],
   ['ask','Go back and ask him for a loan again','ask',{bk_gibsland_con:true}],
   ['night','Come back at night, and move only while the sheriff is snoring','night',{bk_gibsland_dark:true}]],{checkpoint:true}),

  label('storm'),
  jump('storm_tin','gb_tin'),
  st('wait',{seconds:14,weather:'storm',hour:15,objective:'Wait for the storm to reach the town',say:`bonnie: I saw the lightning. Count until the thunder. One. Two. Three.
      > any`}),jump('storm_in'),
  label('storm_tin'),
  use(B(GIB,0,2),'Shake the tin','Make it thunder',{hold:5,say:`clyde: That wasn't loud enough. Do it again.
      > any
    bonnie: The real storm is still over Arcadia, so this will have to do.
      > any
    lemoine: (inside) Thunder! Oh, God help me!`}),
  label('storm_in'),
  st('rob',{at:GIB,min:420,objective:'Empty the drawers while he is in the vault',music:'tension',failIf:[{dead:'lemoine'}],say:`lemoine: (behind the vault door) Is somebody there? Is the storm over?
    bonnie: Not yet, Mr. Lemoine. Stay in there.
      > any
      > blanche: Not yet, Mr. Lemoine. Stay in there and say a prayer.
    lemoine: Thank you. Would you please close the shutters?`,onDone:{heat:.5}}),
  pick('The drawers are empty. The rest of the money is in the vault, with Mr. Lemoine.',[
   ['talk','Tell him the storm is over, so he comes out','storm_out'],
   ['leave','Leave him in there, and go','g_desk']]),
  label('storm_out'),
  use(I(GIB,1,-5),'Hold the vault door for him','Coax Mr. Lemoine out of the vault',{hold:5,failIf:[{dead:'lemoine'}],say:`bonnie: The storm's over, Mr. Lemoine. The sun is out. You can come out now.
      > any
    lemoine: (opening the door a little) Are you certain that it is over? Oh. You have a gun.
    clyde: Sit down, Mr. Lemoine. We only want the money. Nobody will hurt you.
      > any
      > nelson: Sit down, and stay sitting. I only want the money.`,onDone:{money:380,heat:1}}),
  jump('g_desk'),

  label('ask'),
  use('@lemoine','Ask again','Sit down with Mr. Lemoine',{onFoot:true,hold:2,music:'town',spawn:[who('kern','Sheriff Amos Kern','deputy',B(GIB,-6,-2),'amos_kern',{behavior:'scripted',faction:'police'})],say:`lemoine: You have come back. Most people do not, after I have refused them.
    clyde: I'll ask you once more. Would you lend us money, with nothing but our word for it?
      > any
      > floyd: I'll ask you once more. A banker who wouldn't wait took my family's farm. Would you lend us money, with nothing but our word for it?
      > st_clair: I will ask you once more. I have lent money on people's word for years, and most of them paid. Would you do it, just once?`}),
  pick('Mr. Lemoine takes off his glasses and thinks about it.',[
   ['truth','Tell him the truth. "If you don\'t, we will have to rob you."','ask_yes'],
   ['farm','Tell him it is for a farm','ask_yes'],
   ['man','Ask him about the man who wanted forty dollars','ask_man',null,{sympathy:2,opinions:{auguste_lemoine:10}}]]),
  label('ask_man'),
  talk(`lemoine: He wanted to go to Shreveport, because there was work there and he had a brother. I asked what he could offer as security, and he had nothing. So I refused.
   lemoine: He tried to walk there in the winter, and he drowned in the river. It was only forty dollars. I still have his application here.
   lemoine: How much do you need?`,{with:'lemoine',objective:'Listen'}),
  label('ask_yes'),
  use('@lemoine','Sign the note','Sign for the loan',{hold:2,say:`lemoine: Five hundred dollars at six percent, with no security. I have never done this before. I feel dizzy.
    lemoine: (stopping, with the pen in the air) Listen.
    bonnie: I don't hear anything.
      > any
    lemoine: That is what I mean. The sheriff has stopped snoring.`}),
  ...quiz('g_snore',12,'Next door, Sheriff Kern is awake. You hear his chair creak.',[
   ['hum','Bonnie hums "Abide with Me", slowly, against the wall',true],['still','Keep still and make no sound',true],['go','Snatch the money and run for the door',false]],
   `kern: (through the wall) Is that you singing, Odessa? That's nice.
    lemoine: Wait. He is going back to sleep. There, he is snoring again.
    lemoine: You have a lovely voice, miss. It worked.`,
   `lemoine: Please, you do not need to run! It is a loan! You signed for it!
    kern: (through the wall) Auguste? Are you being robbed?
    lemoine: No, Amos! I am lending these people money!
    kern: (through the wall) All right. Then keep the noise down.`,{heat:.5}),
  use('@lemoine','Take the envelope','Take the five hundred dollars he has counted out',{hold:1.5,say:`lemoine: Will you write to me, and tell me how you are getting on?`,onDone:{money:500,opinions:{auguste_lemoine:15}}}),
  talk(`bonnie: We will. And we're going past the post office now, if you have a letter to send.
      > any
   lemoine: I have. It is for Miss Broussard, the postmistress. I have written it eleven times, and I do not know which one is right. Would you take her this one?`,{with:'lemoine',objective:'Offer to post something for him'}),
  jump('g_stamp'),

  label('night'),
  go(R(GIB,-45),'Wait up the road until the lamps go out',{inVehicle:true,hour:23.5,music:'tension',remove:['lemoine'],spawn:[who('kern','Sheriff Amos Kern','deputy',B(GIB,-6,-2),'amos_kern',{behavior:'scripted',faction:'police'})],say:`bonnie: Listen to the sheriff snoring through the wall. We only walk when he snores.
      > any
    clyde: And when he stops, we stop.
      > any`}),
  st('sneak',{at:I(GIB,1,-4),detectors:['kern'],objective:'Cross the bank to the vault. Move only while the sheriff is snoring',failIf:[{detected:true}],failMessage:'The sheriff stopped snoring, and woke up',say:`clyde: (whispering) ...Now. ...Stop. ...Now.
      > any`}),
  st('minigame',{game:'safecrack',opts:{difficulty:3,label:'Vault, Bienville Parish Bank'},objective:'Open the vault. Quietly'}),
  st('wait',{seconds:2,objective:'Fill the bag',onDone:{money:760}}),

  label('g_desk'),
  use(I(GIB,0,-3),'Open the desk drawer','Find the letter in his desk',{hold:2,say:`bonnie: Here it is. "My dear Miss Broussard." But there are eleven letters, Clyde, and they're all to her.
      > bonnie: Here it is. "My dear Miss Broussard." But there are eleven letters, and they're all to her.
      > any: Here it is. "My dear Miss Broussard." But there are eleven letters, and they're all to her.`}),
  label('g_stamp'),
  pick('Only the newest one has a stamp on it.',[
   ['post','Take that one to her',null,{gb_letter:true},{sympathy:2,opinions:{lucille_broussard:12,auguste_lemoine:4}}],
   ['leave','Put them back. He has to send it himself',null,{gb_letter_left:true},{opinions:{auguste_lemoine:6}}]]),
  st('enter',{vehicle:'any',objective:'Get to a car',checkpoint:true,music:'chase'}),
  jump('g_quiet','bk_gibsland_con'),
  jump('g_belled','gb_bell'),jump('g_boated','gb_boat'),
  st('lose',{key:'town_0',distance:160,objective:'The whole town is out with shotguns. Lose them, and do not shoot back',failIf:[{kills:1}],spawn:[ped('town','farmer',F(GIB,-8,14),{name:'Gibsland man',count:5,spread:9,behavior:'hostile',weapon:'shotgun',faction:'civilian'})],heat:1,say:`town_0: They're robbing the bank! They're robbing our bank!
    town_1: Where's Sheriff Kern?
    town_2: Asleep, like always! Come on!`}),
  jump('g_kern'),
  label('g_belled'),
  go(R(GIB,90),'Drive out before anybody thinks to ring the bell',{inVehicle:true,say:`clyde: Is that the bell?
      > any
    bonnie: I don't hear anything.
      > any
    clyde: No. Sister Odessa kept her promise. It's still tied up.
      > any`,onDone:{heat:-.5}}),
  jump('g_kern'),
  label('g_boated'),
  go(R(GIB,90),'Leave the road and cut down to the river',{say:`bonnie: Can you row a boat?
      > any
    clyde: No. But I can swim. Can you?
      > any
      > nelson: No. I'm from Chicago. You row.`,onDone:{heat:-.5}}),
  label('g_kern'),
  talk(`kern: Afternoon. I've been waiting for you here.
   clyde: You were asleep when we left!
      > any
      > ma_barker: You were asleep when we left!
   kern: The shouting woke me up. I'm too old to chase anybody, but I knew that you'd have to come to this landing.
   kern: I won't draw on you. But listen. The money from the front drawer belongs to nineteen families here, and they have nothing else. I know every one of them.`,{with:'kern',teleport:'shreveport_docks',objective:'Sheriff Kern is sitting on the landing, facing the water',music:'sorrow',spawn:[who('kern','Sheriff Amos Kern','deputy',F('shreveport_docks',3,8),'amos_kern',{behavior:'sit',faction:'police',weapon:'revolver'})]}),
  pick('Sheriff Kern moves over on the bench to make room for you.',[
   ['give','Give him back the money from the front drawer','g_gave',{gb_gave:true},{money:-300,sympathy:8,heat:-2,opinions:{amos_kern:15,auguste_lemoine:8}}],
   ['run','Keep all of it and go','g_ran',null,{sympathy:-4,heat:1.5,opinions:{amos_kern:-10}}]]),
  label('g_gave'),
  talk(`kern: Thank you. I'll tell them I found it here on the bench.
   bonnie: What about the rest of it?
      > any
   kern: The rest belongs to the bank, and the bank is insured. You can go.`,{with:'kern',objective:'Put it on the bench'}),
  jump('g_end'),
  label('g_ran'),
  st('escape',{heatBelow:1,objective:'Get clear of Bienville Parish',checkpoint:true,say:`kern: (getting up slowly) All right. Then I'll have to come after you.`}),
  jump('g_end'),
  label('g_quiet'),
  go(R(GIB,90),'Drive away, at a reasonable speed',{inVehicle:true,say:`clyde: Did we just take out a loan, from a bank?
      > any
      > nelson: Wait. We have to pay this back?
      > dillinger: Did I just take out a loan? From a bank?
    bonnie: Yes, Clyde. At six percent.
      > bonnie: Yes, {other}. At six percent.
      > any: Yes, {other}. At six percent.
      > st_clair: Yes. At six percent. That is a fair rate.`}),
  label('g_end'),
  ...branch([['gb_letter',[go(F('gibsland_store',0,2),'Take the postmistress her letter',{checkpoint:true,spawn:[who('lucille','Lucille Broussard','woman_town',F('gibsland_store',0,1),'lucille_broussard')]}),
    talk(`lucille: This is it. It isn't even sealed.
     lucille: (reading) Oh.
     bonnie: What does he say?
      > any
     lucille: He asks me to marry him, Miss Parker. And I'm going to walk over there and say yes.
      > any: He asks me to marry him, {name}. And I'm going to walk over there and say yes.`,{with:'lucille',objective:'Give her the letter',onDone:{flags:{bk_gibsland_done:true}}})]]],
   [talk(`bonnie: Miss Broussard is going to ask us about her letter.
      > any
     clyde: Tell her we didn't find it.
      > any
     bonnie: That would be a lie. I'd rather tell her he has to send it himself.
      > any`,{objective:'Head for home',onDone:{flags:{bk_gibsland_done:true}}})])],
 rewards:{money:0,sympathy:0,fame:5,items:{},unlock:{flags:{bk_gibsland_done:true}},places:{gibsland_bank:{guarded:true}}},
 medals:[{id:'gb_kind',text:'Not one shot fired in Gibsland',test:'noKills'},{id:'gb_soft',text:'The sheriff never woke',test:'stealth'},{id:'gb_whole',text:'Not a scratch on you',test:'noDamage'}],
 news:{headline:'PARISH BANK STRUCK DURING BAD WEATHER',body:'The Bienville Parish Bank was robbed on Friday. Mr. A. Lemoine, president, was not hurt. Sheriff Kern asks the people of Gibsland to put their shotguns away.'},
 epilogue:'It thundered again that Friday. Mr. Lemoine did not hide in the vault. He took his umbrella and went for a walk.' };

// ---------------------------------------------------------------- 3. BOISE CITY: the banker who wants to be robbed
// Agrees with sm_dustbowl_crane (March 1933): the vault has been empty since June 1932, only Crane and Whitlock know it, and Crane has never seen Bonnie's face:
// in dust weather the whole town goes about with a wet cloth tied over nose and mouth, and so do the players from the first scene to the last.
const BOI='boise_bank';
const boise={ id:'bk_boise', title:'Forty Thousand Dollars', kind:'side', theme:'bank', giver:giver('Hattie Yoder','woman_town','boise_store','hattie_yoder'),
 requires:{missions:['bk_grapevine'],flags:{},heatMax:1,afterDay:214}, date:'October 1932',
 blurb:'The bank in Boise City keeps the farmers\' debt papers in the same safe as its money. If those papers burn, forty-one families can keep their mules and their land. And the banker seems oddly glad to see you.',
 setup:{hour:9,weather:'cloudy',weapons:{revolver:24}},
 stages:[
  talk(`hattie: My friend Prudence Tuttle works at the bank here. She gets letters from a Mr. Frye in Texas, and he wrote that you robbed him and nobody got hurt. That's why I asked you to come.
   hattie: Forty-one families here borrowed money for seed. It didn't rain, so nothing grew, and they can't pay. On Saturday the banker, Silas Crane, will take their mules and their plows.
   clyde: And you want the debt papers to disappear.
      > any
      > floyd: And you want the debt papers to disappear. I've done that before, ma'am. I'd be glad to.
   hattie: I want you to burn them. But don't hurt Silas. I taught him to read when he was a boy.
   hattie: Take these cloths and tie them over your faces. Everybody here wears one this month because of the dust, so nobody will know you.
   bonnie: What about the money in the bank?
      > any
      > nelson: What about the money in the bank?
   hattie: I can't stop you from taking it. But please remember that it belongs to these same farmers.`,{with:'hattie',objective:'Hear Hattie Yoder out',spawn:[who('hattie','Hattie Yoder','woman_town',I('boise_store',0,-2),'hattie_yoder')]}),
  go(I(BOI,0,2),'Look over the Cimarron State Bank',{onFoot:true,checkpoint:true,music:'town',spawn:[who('crane','Mr. Silas Crane','banker',I(BOI,2,-4),'silas_crane',{behavior:'work'}),who('tuttle','Prudence Tuttle','woman_town',I(BOI,-1,-2),'prudence_tuttle',{behavior:'work'})],
   say:`bonnie: Keep the cloth over your face. Everybody in here is wearing one.
      > any
    tuttle: We're open until two. But you're the first customers this week.
    crane: Miss Tuttle, do not tell people that nobody comes here.`}),
  use('@tuttle','Ask to change a dollar','See what is in the drawer',{hold:2,say:`tuttle: I can't change that. I'd need Mr. Crane to open the vault, and he won't. He says the dust would get in.
    bonnie: When did he last open it?
      > any
    tuttle: In June. That's four months ago. I wrote it down.`}),
  use('@crane','Say good morning to him','Meet the banker',{hold:1.5,say:`crane: You are strangers here. And you have a fast car.
    crane: Then you should know that there are thieves about. Our back door does not close properly, and the deputy sleeps until noon. So be careful.
    clyde: Thank you for telling us.
      > any
    bonnie: (outside) Clyde, he just told us how to rob his bank. Why would he do that?
      > bonnie: (outside) He just told us how to rob his bank. Why would he do that?
      > any: (outside) He just told us how to rob his bank. Why would he do that?
      > dillinger: (outside) He just told us how to rob his bank. Why would he do that?`}),
  pick('A dust storm is coming from the west. You have time to prepare one thing.',[
   ['rope','Tie a rope from the bank to the car, so you can find it in the dust','b_rope',{bb_rope:true}],
   ['masks','Get wet cloths and goggles from the Mercantile, so you can breathe and see','b_masks',{bb_masks:true}],
   ['deputy','Let the air out of Deputy Beecham\'s tires, so he cannot follow you','b_deputy',{bb_deputy:true}]]),
  label('b_rope'),
  use(F(BOI,1,1),'Tie the rope','Run a rope from the bank to the road',{hold:3,say:`bonnie: The farmers here do this so they can find the barn in a dust storm.
      > any
    clyde: We'll use it to find the car.
      > any: We'll use it to find the car.`}),
  jump('b_way'),
  label('b_masks'),
  use(I('boise_store',1,-2),'Take the goggles','Fetch goggles and wet cloths from Clem\'s shelf',{hold:2,say:`hattie: You can borrow those. I need them back for the threshing.`}),
  jump('b_way'),
  label('b_deputy'),
  use(R(BOI,40,4),'Let the air out','See to the deputy\'s car',{hold:4,spawn:[parked('beecham_car','ford_police',BOI,40)],say:`clyde: Do two tires. He only has one spare.
      > any`}),
  label('b_way'),
  pick('The dust storm will be here in ten minutes. How do you want to do it?',[
   ['storm','Rob the bank during the storm','b_storm',{bk_boise_door:true}],
   ['bond','Pretend to be from the bank\'s insurance company','b_bond',{bk_boise_con:true}],
   ['dark','Wait until tonight, when the storm is over','b_dark',{bk_boise_dark:true}]],{checkpoint:true}),

  label('b_storm'),
  go(F(BOI,0,1),'Cross the street in the dust. Stay close together',{onFoot:true,weather:'duststorm',music:'tension',say:`bonnie: I can't see you!
      > any
    clyde: I'm right here! You're standing on my foot!
      > any
      > kelly: I'm right here! You're standing on my foot!`}),
  st('hold_up',{key:'crane',objective:'Hold up Mr. Crane',failIf:[{dead:'crane'},{dead:'tuttle'}],say:`crane: At last! I mean, help! Thieves!
    tuttle: Mr. Crane, why have you got your hands up? They haven't taken out their guns yet.`}),
  jump('b_safe'),
  label('b_bond'),
  use('@crane','Present your card','Tell him you are from Lone Star Surety',{onFoot:true,hold:2,music:'tension',say:`bonnie: I'm Miss Harrow, and this is Mr. Coe. We're from Lone Star Surety, the company that insures your bank against robbery. Please excuse the masks.
      > as: surety
      > any: I'm Harrow, and this is Coe. We're from Lone Star Surety, the company that insures your bank against robbery. Please excuse the masks.
    crane: Ah, the insurance. Remind me, how much would you pay if we were robbed?
    bonnie: Up to forty thousand dollars.
      > any
    crane: (quietly) Forty thousand dollars.`}),
  talk(`crane: Suppose somebody robbed the bank this afternoon. How soon would your company pay me?
   clyde: That depends on how much was in the vault.
      > any
      > st_clair: That would depend on how much was in the vault, monsieur.
   crane: The vault was full. I would swear to it in court.`,{with:'crane',objective:'Let him talk'}),
  jump('b_safe'),
  label('b_dark'),
  go(B(BOI,0,2),'Try the back door after dark',{onFoot:true,hour:22,music:'tension',remove:['tuttle'],spawn:[who('crane','Mr. Silas Crane','banker',I(BOI,2,-4),'silas_crane',{behavior:'sit'})],say:`clyde: The door's open.
      > any
    bonnie: He told us it was. He wants us to come in.
      > any
    clyde: I don't like this. Go slowly.
      > any`}),
  talk(`crane: Do not shoot! I have no gun. I have been sitting here for three nights.
   bonnie: What for?
      > any
   crane: I was waiting for somebody to rob me.`,{with:'crane',objective:'Somebody is sitting inside in the dark'}),
  label('b_safe'),
  use(I(BOI,2,-5),'Open the small safe','Take the drawer money and the seed notes',{hold:4,failIf:[{dead:'crane'}],say:`crane: Here are the debt papers, and here is the drawer. There are two hundred and twelve dollars in it. Take everything.
    clyde: We want what's in the vault, too.
      > any
    crane: The vault is broken. The dust got into the lock. You cannot open it, and nobody else can either.
    crane: And one thing more. In the newspaper you will read that you took forty thousand dollars. Do not be surprised.`,onDone:{money:212,heat:1}}),
  jump('b_duster','bk_boise_door'),jump('b_count'),
  label('b_duster'),
  go(F(BOI,0,2),'Get out with the papers and the money',{onFoot:true,timeLimit:40,onFail:{money:-60},weather:'duststorm',music:'tension',spawn:[who('beecham','Deputy Lon Beecham','deputy',F(BOI,2,16),'lon_beecham',{behavior:'scripted',faction:'police',weapon:'revolver'})],say:`bonnie: Hold the bag shut! The wind's taking the papers!
      > any
    clyde: I've got it! Hold on to me!
      > any`}),
  jump('b_ropeend','bb_rope'),
  st('sneak',{at:F(BOI,-3,11),detectors:['beecham'],objective:'Somebody is out here with a lantern. Keep out of the light',failIf:[{detected:true}],failGoto:'b_met',say:`beecham: (somewhere) Silas? Is that you? I can't find the bank!
    clyde: (quietly) That's the deputy. Keep away from his lantern.
      > any`}),
  jump('b_count'),
  label('b_ropeend'),
  talk(`clyde: Somebody's pulling on the rope.
      > any
   bonnie: That's you.
      > any
   clyde: No, it isn't. I'm not pulling.
      > any
   beecham: (coughing) Who put this rope here? I can't see a thing! I'm coming along it! Who's there?`,{with:'beecham',objective:'Somebody else is holding your rope'}),
  label('b_met'),
  ...quiz('b_dep',12,'It is Deputy Beecham, with a lantern and a cloth over his face. He is right in front of you, and he cannot see who you are.',[
   ['hattie','"It\'s Hattie Yoder! Go indoors, Lon!"',true],['hand','Turn him around, and send him back along the rope',true],['gun','Take his gun',false]],
   `beecham: Yes, Mrs. Yoder. You go home too. There are bank robbers about.
    bonnie: He's following the rope the wrong way. It goes to our car.
      > any
    clyde: Then we'll have to get there before he does.
      > any`,
   `beecham: Mrs. Yoder doesn't own a pistol. You're the robbers!
    clyde: Give me your gun and hold on to the rope. It'll take you back to the bank.
      > any
    beecham: I'll have to report this. But I didn't see your faces.`,{heat:1}),
  label('b_count'),
  talk(`bonnie: That vault is empty. He's already taken the money himself, and he's going to say that we did it, so the insurance pays him.
      > any
   clyde: Forty thousand dollars. And we got two hundred and twelve.
      > any
      > st_clair: Forty thousand dollars. And we have two hundred and twelve.
      > nelson: Forty grand! And we got two hundred bucks!
      > dillinger: Forty thousand. And we got two hundred and twelve.
   bonnie: It's worse than that. Everybody in this county will believe we stole their savings.
      > any
      > floyd: It's worse than that. These are farmers like my own people, and they'll believe I stole their savings.
      > blanche: It's worse than that. Everybody in this county will believe we stole their savings.`,{objective:'Work out what Mr. Crane is doing'}),
  use(F(BOI,-3,6),'Strike a match','Burn the debt papers where people can see it',{hold:3,onFoot:true,checkpoint:true,spawn:[prop('barrel','barrel',F(BOI,-3,6)),ped('neighbor','farmer',F(BOI,-7,10),{name:'Neighbor',count:4,spread:5,faction:'civilian'})],say:`neighbor_0: What are they burning over there?
    neighbor_1: Our debt papers. Look, there's my name. They were going to take my mule for that.
    neighbor_0: So now he can't take it?
    neighbor_1: Not without the paper. He's got nothing to show the judge.`,onDone:{sympathy:8,opinions:{hattie_yoder:12,clem_yoder:8,silas_crane:-4}}}),
  st('enter',{vehicle:'any',objective:'Get to the car',music:'chase'}),
  ...branch([
   ['bb_rope',[go(R(BOI,60),'Follow the rope, then the fence posts, out of town',{inVehicle:true,say:`clyde: Follow the fence posts and count them. There's a turn at the twentieth.
      > any`,onDone:{heat:-1}})]],
   ['bb_masks',[go(R(BOI,60),'Drive with your heads out. You can breathe, and he cannot',{inVehicle:true,say:`bonnie: Those goggles work. I can see the road.
      > any
      clyde: So can I. The deputy can't, so drive on.
      > any`,onDone:{heat:-1}})]]],
   [st('wait',{seconds:4,objective:'Listen for the deputy',say:`clyde: Hear that? That's the deputy. He's found his flat tire.
      > any
     bonnie: He'll change it, and then he'll find the second one.
      > any`,onDone:{heat:-1}})]),
  st('escape',{heatBelow:1,objective:'Lose whoever is still behind you',checkpoint:true}),
  pick('Everybody will believe Mr. Crane, unless somebody tells the truth. Prudence Tuttle counted the money in the drawer that morning, and Sparks Delgado could read it out on the radio.',[
   ['air','Get Prudence Tuttle\'s written count, and take it to Sparks Delgado','b_air',{bb_told:true}],
   ['let','Leave it. Let people believe what they want','b_let',{bb_blamed:true},{fame:6,sympathy:-10}]]),
  label('b_air'),
  go(F('boise_hotel',2,3),'Meet Miss Tuttle behind the Crystal Hotel',{onFoot:true,spawn:[who('tuttle','Prudence Tuttle','woman_town',F('boise_hotel',2,2),'prudence_tuttle')],say:`tuttle: I counted the drawer at nine and again at ten. There were two hundred and twelve dollars in it. Here it is in writing, with my name on it.
    tuttle: I can't tell you what was in the vault. But he hasn't let anybody look inside since June. I wrote that down too.`}),
  go(F('radio_mast',0,4),'Take the slip to the Border Radio Station',{checkpoint:true,spawn:[who('sparks','Sparks Delgado','worker',F('radio_mast',0,3),'sparks_delgado')]}),
  talk(`sparks: "One drawer. Two hundred and twelve dollars. Counted twice. Prudence Tuttle, Cimarron State Bank." Is this real?
   bonnie: Yes. She works there. Can you read it on the air?
      > any
   sparks: Sure I can. The banker says forty thousand, and his own clerk says two hundred and twelve. People will want to hear that.
   clyde: Will they believe her?
      > any
   sparks: She signed it, and he won't open the vault. I'd believe her. I'll read it at nine o'clock.`,{with:'sparks',objective:'Have him read it on the radio',onDone:{sympathy:12,opinions:{prudence_tuttle:10,sparks_delgado:6},flags:{bk_boise_done:true}}}),
  jump('b_end'),
  label('b_let'),
  talk(`clyde: If they believe we took forty thousand dollars, we'd be the most famous robbers in the country.
      > any
      > kelly: If they believe I took forty thousand dollars, I'd be the most famous robber in the country.
      > nelson: If they believe I took forty thousand dollars, I'd be bigger than Dillinger. Let him say it.
   bonnie: They'd also believe we took it from poor farmers. And we didn't.
      > any
   clyde: Yeah. I don't like that part.
      > any`,{objective:'Drive',onDone:{flags:{bk_boise_done:true}}}),
  label('b_end')],
 rewards:{money:0,sympathy:0,fame:4,items:{},unlock:{flags:{bk_boise_done:true}}},
 medals:[{id:'bb_gentle',text:'Nobody is hurt',test:'noKills'},{id:'bb_clean',text:'Not a scratch on you',test:'noDamage'},{id:'bb_quick',text:'Out before the storm is over',test:'time<900'}],
 news:{headline:'BOISE CITY BANK CLAIMS LOSS OF $40,000',body:'Mr. S. Crane, president, says that robbers took forty thousand dollars, and that the bank was insured. He would not open the vault for this newspaper. The insurance company is sending a man.'},
 epilogue:'The insurance company\'s man had the vault opened, and it was empty. The company paid Mr. Crane nothing, but nobody could prove that he had taken the money, so he kept his bank. Forty-one families planted wheat that month, on land nobody could take from them.' };

// ---------------------------------------------------------------- 4. KILGORE: payday, Mr. Frye again, and two hundred men in the street
const KIL='kilgore_bank';
const kilgore={ id:'bk_kilgore', title:'Payday', kind:'side', theme:'bank', giver:giver('Dixie Rowe','woman_town','kilgore_saloon','dixie_rowe'),
 requires:{missions:['bk_grapevine'],flags:{},heatMax:1,afterDay:245}, date:'November 1932',
 blurb:'On Thursday the wages for four oil rigs will be in the Kilgore bank. Two hundred men will be standing outside, waiting to be paid. The bank\'s new manager is Mr. Frye, who has met you before.',
 setup:{hour:9,weather:'clear',weapons:{revolver:24}},
 stages:[
  talk(`dixie: I dance with the oil workers for a nickel a dance. On Thursday they're supposed to get their wages. But I heard something, and I don't think they will.
   bonnie: Why wouldn't they get paid?
      > any
   dixie: Three men in overcoats sat at my table and talked. Mr. Rusk owns the rigs, and he owes them money. The wages come to the Drillers Bank at eleven. At noon those three take it all out the back door.
   clyde: And the workers outside get nothing?
      > any
      > floyd: And those boys outside get nothing? I've stood in a line like that.
   dixie: Nothing. They're owed four and a half dollars each, and they've been told to wait since September.
   dixie: That money is going to be stolen on Thursday either way. I'd rather you stole it, and gave some to the men.`,{with:'dixie',objective:'Hear what Dixie Rowe overheard',spawn:[who('dixie','Dixie Rowe','woman_town',I('kilgore_saloon',0,-2),'dixie_rowe')]}),
  go(I(KIL,0,2),'Drop in at the Kilgore Drillers Bank',{onFoot:true,checkpoint:true,music:'town',spawn:[who('frye','Leland Frye','banker',I(KIL,0,-3),'leland_frye',{behavior:'work'}),ped('overcoat','gangster',I(KIL,3,0),{name:'Man in an overcoat',count:2,spread:2,behavior:'guard',faction:'criminal',weapon:'revolver'})]}),
  ...branch([
   ['gv_goodbye',[talk(`frye: Good morning. Is it... Oh. It's you, from Grapevine.
     frye: You were polite, and you said goodbye. I told Miss Rowe about you. Are you going to rob me again today?`,{with:'frye',objective:'Mr. Frye recognizes you'})]],
   ['gv_signed',[talk(`frye: Mr. Barrow! You signed my receipt book in Grapevine. I still have it.
      > any: {name}! You signed my receipt book in Grapevine. I still have it.
     frye: Are you going to rob me again today?`,{with:'frye',objective:'Mr. Frye recognizes you'})]]],
   [talk(`frye: Good morning. Is it a deposit?
     frye: Oh, dear. I know you. You robbed me in Grapevine. Are you going to do it again today?`,{with:'frye',objective:'Mr. Frye recognizes you'})]),
  use('@frye','Ask about the men in overcoats','Find out who they are',{hold:2,say:`frye: They lent Mr. Rusk money. At noon I have to give them all the wages. Then I have to go outside and tell two hundred men that there's nothing for them.
    frye: I've tried to write down what I'm going to say. I don't know how to tell them.
    clyde: Is it true that this used to be a hen house?
      > any
      > floyd: This was a hen house, wasn't it? I can smell it.
    frye: Yes. The hatch for the hens is still there, behind the ledgers. I never nailed it shut. A person could crawl through.`}),
  pick('It is Thursday, ten o\'clock. The men are already standing in line. You have time to prepare one thing.',[
   ['beer','Pay the saloon to give out free beer at noon, so the street is empty','k_beer',{kb_beer:true},{money:-25}],
   ['truck','Hide a pipe truck among the derricks, so you can change cars','k_truck',{kb_truck:true}],
   ['calvin','Tell Calvin Tate and the workers the truth, so they help you','k_calvin',{kb_calvin:true},{sympathy:3}]]),
  label('k_beer'),
  use('@dixie','Pay for the beer','Give Dixie twenty-five dollars for beer',{hold:1.5,say:`dixie: Free beer at noon. Every man in Kilgore will come. The street in front of the bank will be yours.`}),
  jump('k_way'),
  label('k_truck'),
  st('steal',{vehicle:'pipe_truck',deliver:'kilgore_field',objective:'Take the pipe truck and leave it among the derricks',spawn:[parked('pipe_truck','truck_flatbed',KIL,-40)],say:`clyde: There are two hundred trucks like this one here. Nobody will find us in it.
      > any`}),
  go(R(KIL,-30),'Get back to the bank',{}),
  jump('k_way'),
  label('k_calvin'),
  use('@calvin','Tell him','Find Calvin Tate in the line',{hold:2,spawn:[who('calvin','Calvin Tate','worker',R(KIL,-20,3),'calvin_tate')],say:`calvin: So they're going to take our wages out the back at noon, while we're standing at the front.
    calvin: What do you want us to do?
    clyde: We'll take the money before they do. When we drive off, stand in the road, so nobody can follow us.
      > any`}),
  label('k_way'),
  pick('The wages have arrived, and somebody inside is unlocking the cash box. How do you want to do it?',[
   ['front','Go in by the front door with guns, past two hundred men','k_front',{bk_kilgore_door:true}],
   ['pay','Bonnie takes the window and pays the men, out loud, before noon','k_pay',{bk_kilgore_con:true}],
   ['hatch','Crawl in through the hen hatch, behind the ledgers','k_hatch',{bk_kilgore_dark:true}]],{checkpoint:true,hour:11.4}),

  label('k_front'),
  st('hold_up',{key:'overcoat_0',objective:'Take the guns off the men in overcoats',music:'shootout',failIf:[{dead:'frye'}],say:`overcoat_0: Do you know whose money this is?
    clyde: Yes. It belongs to those men outside.
      > any
      > floyd: Yes. It belongs to those men outside, and they worked for it.
      > nelson: Mine, now. Put your hands up.
      > st_clair: Yes. Their names are on the envelopes.
    frye: (getting under the counter) I'm under the counter! Please don't shoot this way!`}),
  st('rob',{at:KIL,min:900,objective:'Take the payroll. Two minutes, by the clock over the door',timeLimit:150,failIf:[{dead:'frye'}],onDone:{heat:2,flags:{kb_have:true}}}),
  jump('k_choice'),
  label('k_pay'),
  use(I(KIL,0,-3),'Put on the eyeshade','Take Mr. Frye\'s place at the window',{onFoot:true,hold:2,music:'tension',spawn:[ped('calvin_line','worker',I(KIL,0,3),{name:'Man in the line',faction:'civilian',essential:true,behavior:'idle'})],say:`bonnie: Mr. Frye, you look sick. Go and lie down, and let me take the window.
      > as: cashier
      > any
      > ma_barker: Mr. Frye, you look sick. Go and lie down, and let me take the window.
      > st_clair: Mr. Frye, you look sick. Lie down, and let me take the window. I have paid out more than this before breakfast.
    frye: But I'm not... Oh! Yes, I am. Thank you.
    bonnie: Next!
      > as: cashier
      > any`}),
  ...quiz('k_one',16,'The pay sheet says two dollars and a quarter a day. The first man says: "Amberson. I worked two days."',[['a','"Two dollars and a quarter"',false],['b','"Four dollars and a half"',true],['c','"Six seventy-five"',false]],
   `bonnie: Amberson, two days. That's four dollars and a half. Count it, please, and sign here. Next!
    overcoat_0: Hey! What's she doing?
      > any: Hey! What's {he|she} doing?
    clyde: She's paying them!
      > any`,
   `calvin_line: That's not right, lady. I worked two days.
      > any: That's not right, {mister|lady}. I worked two days.
    bonnie: You're right. It's four and a half. I'm sorry, Mr. Amberson.
      > as: cashier
      > any
    overcoat_0: Hey. Who is that at the window? That isn't Frye.`,{flags:{kb_slow:true}},{sympathy:2}),
  ...quiz('k_two',13,'The next man says: "Dugan. One day and a half, and I owe fifty cents for a lamp." One of the men in overcoats has put down his newspaper and is watching you.',[['a','"Three thirty-seven, and forget the lamp"',true],['b','"Two eighty-seven. I have to take off the lamp"',true],['c','"Come back Monday"',false]],
   `bonnie: Here you are, Mr. Dugan. Next! Ellery! There's enough for everybody today, so please don't push!
    overcoat_0: Stop that! That's our money!
    clyde: No, it's their wages. Go outside and tell them they can't have it.
      > any
      > ma_barker: No, it's their wages. Go outside and tell them they can't have it.`,
   `calvin_line: Monday? They've been telling us Monday since September!
    bonnie: I'm sorry, that was a mistake. You get it today, all of it. Dugan!
      > as: cashier
      > any
    overcoat_0: Hey! She's giving away our money!
      > any: Hey! {He's|She's} giving away our money!`,{flags:{kb_slow:true}},{sympathy:3}),
  ...quiz('k_three',11,'A boy of about nineteen comes to the window. "Pruitt. The money is for my father. He worked on Number Six, and he was killed there." The sheet says seven dollars. Next to it Mr. Rusk has written: do not pay.',[['a','"Seven dollars, Mr. Pruitt. Sign for him, please"',true],['b','"I can only pay the man himself"',false],['c','Give him fourteen dollars',true]],
   `bonnie: Here is your father's money. Sign on his line, please. I'm sorry about him.
    frye: (from under the desk) I've been told to hold that one back for a month. I should have paid it.
    bonnie: You can tell Mr. Rusk that I did it.
      > as: cashier
      > any`,
   `frye: (from under the desk) Miss, he can't come. He was killed on Tuesday, on Number Six.
    bonnie: I'm so sorry, Mr. Pruitt. Here are his seven dollars. Sign there, please.
      > as: cashier
      > any`,{flags:{kb_slow:true}},{sympathy:4}),
  jump('k_rush','kb_slow'),
  st('survive',{seconds:30,objective:'The men in overcoats are coming to stop you. Stay between them and the window until everybody is paid',failIf:[{dead:'frye'}],say:`overcoat_1: Close that window. There are three of us, and you're alone.
    clyde: I'm not alone. There are two hundred men outside, and they want their wages. Look.
      > any
      > nelson: I'm not alone. There are two hundred men outside, and they want their wages. Go on, try it.
      > kelly: I'm not alone. There are two hundred men outside, and they want their wages. Look.`,onDone:{heat:.5,sympathy:5,flags:{kb_paid:true}}}),
  jump('k_window'),
  label('k_rush'),
  st('hold_up',{key:'overcoat_0',objective:'They know that you do not work here. Get the drop on them before they reach the window',music:'shootout',timeLimit:25,onFail:{heat:1.5},failIf:[{dead:'frye'}],say:`overcoat_0: Get away from that drawer! That's our money!
    calvin_line: Boys, he says your wages belong to him!
    calvin_line: Whose money? Say that again!`,onDone:{heat:1}}),
  st('wait',{seconds:1,objective:'Pay the rest of the line',onDone:{sympathy:5,flags:{kb_paid:true}}}),
  label('k_window'),
  talk(`bonnie: Everybody's been paid. But there are four hundred and ten dollars left over.
      > any
   frye: Those are for the men who were killed. Mr. Rusk never took them off the sheet, so nobody will ever come for it. You may as well take it.`,{with:'frye',objective:'Close the window',onDone:{money:410}}),
  jump('k_out'),
  label('k_hatch'),
  st('sneak',{at:I(KIL,-2,-5),detectors:['overcoat_0','overcoat_1'],objective:'Crawl in by the hen hatch and reach the sacks behind the counter',music:'tension',failIf:[{detected:true}],failMessage:'You sneezed, and they heard you',say:`clyde: There's an egg in here.
      > any
      > floyd: There's an egg in here, and it's still warm. They still have a hen.
    bonnie: Leave it. Come on, crawl through.
      > any
      > ma_barker: Leave it there. Come on, crawl through.`}),
  use(I(KIL,-1,-4),'Swap the sacks','Swap the payroll for sacks of chicken feed',{hold:5,failIf:[{detected:true}],say:`frye: (loudly) I'm going to look out of the front window for a while! I won't turn around!`,onDone:{money:900,flags:{kb_have:true}}}),

  label('k_choice'),
  pick('You have three sacks of money. Each envelope in them has a worker\'s name on it.',[
   ['pay','Throw all the envelopes to the men they belong to',null,{kb_paid:true},{money:-780,sympathy:16,heat:-1,opinions:{leland_frye:12,dixie_rowe:12,calvin_tate:15}}],
   ['half','Keep a third and throw them the rest',null,{kb_third:true},{money:-600,sympathy:2,opinions:{dixie_rowe:-4,calvin_tate:-4}}],
   ['keep','Keep all of it',null,{kb_kept:true},{sympathy:-14,heat:1,opinions:{leland_frye:-10,dixie_rowe:-20,calvin_tate:-25}}]]),
  label('k_out'),
  st('enter',{vehicle:'any',objective:'Get to a car',checkpoint:true,music:'chase'}),
  jump('k_helped','kb_paid'),
  ...branch([
   ['kb_truck',[go('kilgore_field','Get to the pipe truck among the derricks',{inVehicle:true}),st('enter',{vehicle:'pipe_truck',objective:'Change to the truck, and drive slowly',onDone:{heat:-1.5}})]],
   ['kb_beer',[go(R(KIL,60),'Drive through while they are all looking at the beer',{inVehicle:true,say:`dixie: (from the step) FREE BEER! FREE BEER AT THE SALOON!`,onDone:{heat:-1}})]]],
   [st('lose',{key:'overcoat_car',distance:180,objective:'The overcoats have a car. Lose it in the derricks',spawn:[parked('overcoat_car','buick_roadster',KIL,-30,{driver:'driver_c'}),ped('driver_c','gangster',R(KIL,-30,2),{name:'Man in an overcoat',behavior:'drive',faction:'criminal',weapon:'revolver'})]})]),
  jump('k_run'),
  label('k_helped'),
  go(R(KIL,60),'Drive out through the crowd. They will make room',{inVehicle:true,spawn:[who('calvin','Calvin Tate','worker',R(KIL,20,3),'calvin_tate')],say:`calvin: (outside the saloon) Free beer! Free beer at the saloon!`,onDone:{heat:-2}}),
  label('k_run'),
  st('escape',{heatBelow:1,objective:'Get clear of the oil field',checkpoint:true}),
  go(B('kilgore_saloon',0,3),'Meet Dixie behind the saloon after dark',{hour:20,music:'explore',spawn:[who('dixie','Dixie Rowe','woman_town',B('kilgore_saloon',0,2),'dixie_rowe')]}),
  ...branch([
   ['kb_paid',[talk(`dixie: They all got paid! I had two hundred and six dances tonight, and my feet hurt. Half of them are singing.
     dixie: Mr. Frye came too, and asked me to waltz. He's been practicing it from a drawing.
     bonnie: How did he do?
      > any
     dixie: He stepped on me eleven times, and he said sorry every time. I'm going to dance with him again on Saturday.`,{with:'dixie',objective:'Hear how it went'})]],
   ['kb_third',[talk(`dixie: The men got two thirds of their wages. That's more than they would have got without you.
     dixie: But a third of it is in your pocket, and they earned it. So I'm not going to thank you.`,{with:'dixie',objective:'Hear how it went'})]]],
   [talk(`dixie: That night I had nine dances. The rest of the men sat outside and didn't talk. They'd lost everything, and you had it.
     dixie: I told you about the money because I thought you'd be better than those three in the overcoats. You weren't.`,{with:'dixie',objective:'Hear how it went'})]),
  st('wait',{seconds:1,objective:'Go home',onDone:{flags:{bk_kilgore_done:true}}})],
 rewards:{money:0,sympathy:0,fame:7,items:{},unlock:{flags:{bk_kilgore_done:true}}},
 medals:[{id:'kb_none',text:'Nobody is killed on payday',test:'noKills'},{id:'kb_egg',text:'In and out through the hatch',test:'stealth'},{id:'kb_clean',text:'Not a scratch on you',test:'noDamage'}],
 news:{headline:'DRILLERS BANK ROBBED ON PAYDAY',body:'The Kilgore Drillers Bank was robbed on Thursday. Mr. J. Rusk says that the money was his. The workers say that it was theirs. Mr. L. Frye, manager, has asked the directors for a better door.'},
 epilogue:'The hatch was nailed shut on Friday. On Saturday Mr. Frye opened it again, so that the hen could get in.' };

// ---------------------------------------------------------------- 5. JOPLIN: company money, a brave teller, and the police chief at lunch
const JOP='joplin_bank',LINE={x:335,z:-1010,snap:'road'};
const joplin={ id:'bk_joplin', title:'Sundries', kind:'side', theme:'bank', giver:giver('Big Stan Kowalski','worker','commerce_mine','stan_kowalski'),
 requires:{missions:['bk_grapevine'],flags:{},heatMax:1,afterDay:337}, date:'February 1933',
 blurb:'In Joplin the mine company cheats its workers out of half their pay every week, and hides it in the books under the name "Sundries". The woman who keeps those books wants you to steal them. The Chief of Police is her brother.',
 setup:{hour:8,weather:'snow',weapons:{revolver:24,dynamite:1}},
 stages:[
  talk(`stan: Miss Maddox at the bank has a friend, Mr. Frye. He wrote her that you rob a bank and nobody is shot. So I ask for you.
   stan: I work in the mine. Every Friday the company brings thirteen hundred dollars to the Miners State Bank, for our pay. We get only seven hundred.
   clyde: Where does the rest go?
      > any
   stan: Into another account. In the book it is called "Sundries". I ask who gets it. Nobody will tell me.
   stan: You can keep the money. I want the book. With the book I can prove to everybody that they steal from us.
   bonnie: What's the problem with the bank?
      > any
   stan: The Chief of Police eats his lunch inside, every day from twelve to one.`,{with:'stan',objective:'Hear Big Stan out',spawn:[who('stan','Big Stan Kowalski','worker',F('commerce_mine',2,4),'stan_kowalski')]}),
  go(I(JOP,0,2),'Look over the Miners State Bank',{onFoot:true,checkpoint:true,hour:10,music:'town',spawn:[who('effie','Effie Maddox','woman_town',I(JOP,0,-3),'effie_maddox',{behavior:'work'}),ped('jguard','guard',I(JOP,4,1),{name:'Bank guard',behavior:'guard',weapon:'revolver',faction:'guard'}),ped('sneezer','deputy',{...F(JOP,-16,18),layer:'roof'},{name:'Man on the feed store roof',behavior:'guard',weapon:'rifle',faction:'police'})],
   say:`effie: Come to window two, please. I'm Miss Maddox.
    bonnie: I'd like to ask about a savings account.
      > any
    effie: (quietly) I know why you're here. I'll talk about savings, and you look around.`}),
  use('@effie','Listen to her','Let Miss Maddox talk',{hold:2.5,say:`effie: (quietly) The pay comes at half past eleven, in two bags. At one o'clock the large bag goes to the mine. The small one is "Sundries", and nobody will tell me where that goes.
    effie: My brother is the Chief of Police. He sits at that table from twelve until one and eats his lunch, so nobody has ever dared to rob us.
    effie: I'm fifty years old, and I've kept quiet for twenty years. I don't want to any more.`}),
  go(F(JOP,-8,14),'Stand across the street a minute',{onFoot:true,say:`sneezer: (from the roof) Hah... hah... tchoo!
    clyde: There's a man with a rifle on that roof.
      > any
    bonnie: He's guarding the bank. And he's got hay fever.
      > any`}),
  pick('The state line is six minutes west, past the mine. The Missouri police cannot follow you across it. You have time to prepare one thing.',[
   ['roof','Put dried ragweed near the man on the roof, so he sneezes and cannot shoot','j_roof',{jb_roof:true}],
   ['coil','Take a wire out of the Chief\'s car, so it will not start','j_coil',{jb_coil:true}],
   ['tow','Leave a tow truck across Main Street, so nobody can follow you','j_tow',{jb_tow:true}]]),
  label('j_roof'),
  use(B('platte_doctor',3,4),'Take the ragweed','Fetch the dried ragweed from behind the drugstore',{hold:3,say:`bonnie: "Ragweed. Do not give to persons with hay fever."
      > any
    clyde: That's the one. Put it where the wind blows it to him.
      > any`}),
  jump('j_way'),
  label('j_coil'),
  st('sneak',{at:F('joplin_police',5,6),detectors:['jdesk'],objective:'Reach the Chief\'s car outside the police station',spawn:[parked('chief_car','plymouth','joplin_police',4),ped('jdesk','deputy',F('joplin_police',0,1),{name:'Desk sergeant',behavior:'idle',faction:'police'})],say:`clyde: Here's the wire. Without it the motor won't start.
      > any`}),
  jump('j_way'),
  label('j_tow'),
  st('steal',{vehicle:'wrecker',deliver:R(JOP,45),objective:'Borrow the wrecker from Commerce Motor and leave it on Main Street',spawn:[parked('wrecker','truck_flatbed','commerce_garage',6)],say:`clyde: Nobody can move this truck without the key.
      > any
    bonnie: Who has the key?
      > any
    clyde: I do.
      > any`}),
  label('j_way'),
  pick('It is Friday. The armored car has just brought the pay. How do you want to do it?',[
   ['quick','Go in now with guns, before the Chief comes for his lunch','j_quick',{bk_joplin_door:true}],
   ['lunch','Wait until noon. One of you talks to the Chief while the other takes the bags','j_lunch',{bk_joplin_con:true}],
   ['drain','Come up from below, through the storm drain','j_drain',{bk_joplin_dark:true}]],{checkpoint:true,hour:11.6}),

  label('j_quick'),
  st('hold_up',{key:'jguard',objective:'Disarm the guard',music:'shootout',failIf:[{dead:'effie'}],say:`effie: So this is a robbery. Please don't shoot, he won't fight you.`}),
  st('rob',{at:JOP,min:610,objective:'Three minutes. Get the bags from behind window two',timeLimit:180,failIf:[{dead:'effie'}],say:`effie: (quietly) The small bag is under my desk. Point the gun at me, so it looks right.`,onDone:{heat:2}}),
  jump('j_bags'),

  label('j_lunch'),
  go(I(JOP,3,2),'Sit down at the Chief\'s table',{onFoot:true,hour:12.1,music:'tension',spawn:[who('maddox','Chief Orrin Maddox','deputy',I(JOP,4,2),'orrin_maddox',{behavior:'sit',faction:'police',weapon:'revolver'})],say:`maddox: That chair's for customers.
    bonnie: I am a customer. Is that ham? It smells good.
      > any
      > floyd: I am a customer. Is that ham? We had that at home every Christmas.
      > ma_barker: I am a customer. Is that ham? Did you make it yourself?
    maddox: It's from my sister. She smokes it herself.`}),
  ...quiz('j_one',14,'Clyde is at window two, with his back to the Chief. "You are not from Joplin," says the Chief, and starts to turn around in his chair.',[['ham','"No. We don\'t get ham like that at home"',true],['wall','"Is that your father, in the photograph?"',true],['bank','"We only came in to look at the bank"',false]],
   `maddox: Yes, that's my father. He worked in the mine, in Number Four. The dust got into his lungs and killed him.
    bonnie: I'm sorry. Did the company help you?
      > any
    maddox: No. They never even told us what killed him. My sister Effie has worked in this bank ever since.`,
   `maddox: There's nothing to look at. Say, who's that man at Effie's window?
    effie: A gentleman with a great many pennies, Orrin. Eat your lunch.`,{money:90,heat:.5},{money:205}),
  ...quiz('j_two',12,'"That man at the window," says the Chief. "Is he with you?" He is trying to remember where he has seen Clyde before.',[['brother','"He\'s my brother. He isn\'t good at counting, so it takes him a while"',true],['which','"Which man?"',false],['deaf','"Yes. He\'s deaf, so there\'s no use calling him"',true]],
   `maddox: I had a sergeant like that. He counted on his fingers.
    bonnie: What happened to him?
      > any
    maddox: He works for the state now. Collecting taxes.`,
   `maddox: That one, at window two! (He points at Clyde. Everybody looks.)
    clyde: (not turning around) Afternoon.
      > any
    maddox: Why does he keep his back to me?`,{money:90,heat:.5},{money:205}),
  ...quiz('j_three',12,'The Chief looks at the clock. It is four minutes to one. He starts to get up.',[['catch','"Chief, how would you catch a bank robber?"',true],['pie','"Isn\'t there any pie?"',true],['bye','"It was nice to meet you"',false]],
   `maddox: (sitting down again) I'd put a roadblock at both ends of Main Street. Then he couldn't get out.
    bonnie: And what if he was still inside the bank?
      > any
    maddox: (laughing) Then I'd have him already! I'm sitting right here!
    bonnie: That's true. You're the best guard they have.
      > any`,
   `maddox: Nice to meet you too. (He stands up and goes to window two to say goodbye to his sister.) It's cold out today, isn't it, mister?
    clyde: Yes, it is.
      > any
    maddox: You've got a bad cough there. You should see a doctor.`,{money:90,heat:1},{money:200}),
  jump('j_bags'),

  label('j_drain'),
  go({...B('joplin_saloon',2,3),layer:'drain'},'Get down into the storm drain behind the House of Lords',{onFoot:true,music:'tension',say:`bonnie: Is this water, down here?
      > any
    clyde: It's a sewer. Don't think about it.
      > any`}),
  st('plant',{item:'dynamite',at:{...I(JOP,0,-6),layer:'drain'},fuse:8,objective:'Set half a stick under the bank floor, and wait for the noon whistle',say:`clyde: The whistle at the mine blows at twelve. We blow the hole when it does, so nobody hears us.
      > any`}),
  use({...I(JOP,-1,-5),layer:'cellar'},'Hand down the bags','Climb up behind window two and take the bags',{hold:4,failIf:[{dead:'effie'}],say:`effie: (looking at the hole) Oh, good. It's you.
    effie: My brother has just sat down to his lunch. He eats fast, so be quick.`,onDone:{money:610,heat:1}}),

  label('j_bags'),
  talk(`effie: Wait. You have the bags. I want you to take this book too.
   bonnie: Is that the ledger Stan wants?
      > any
   effie: Yes. Twenty years of it. The "Sundries" account is in my dead father's name, so nobody would ask questions. I'd have taken it to Mr. Kowalski myself, but my brother sits at that table every day.
   effie: Now go. I'll count to sixty, and then I'll scream, so nobody thinks I helped you.`,{with:'effie',objective:'Miss Maddox has one more thing'}),
  pick('The small bag is the stolen money, "Sundries". The large bag is the miners\' pay for this week.',[
   ['small','Take the small bag and the book. Leave the miners their pay',null,{jb_left:true},{sympathy:9,opinions:{effie_maddox:12,stan_kowalski:10}}],
   ['both','Take both bags',null,{jb_both:true},{money:700,sympathy:-15,heat:1,opinions:{effie_maddox:-25,stan_kowalski:-25}}]]),
  st('enter',{vehicle:'any',objective:'Miss Maddox is counting to sixty. Get to a car before she screams',checkpoint:true,music:'chase',timeLimit:60,onFail:{heat:2},say:`effie: (inside) Twenty-one. Twenty-two. Twenty-three.
    bonnie: I can hear her counting.
      > any
    clyde: Then we've got thirty-seven seconds. Walk, don't run.
      > any`,onDone:{heat:.5}}),
  talk(`effie: (inside) Help! Help! We've been robbed!
   bonnie: There she goes. Drive.
      > any`,{objective:'Miss Maddox has reached sixty'}),
  ...branch([
   ['jb_roof',[go(R(JOP,60),'Get away from the man on the feed store roof',{inVehicle:true,say:`sneezer: Halt or I'll... I'll... hah... tchoo!
      clyde: The ragweed's working!
      > any`})]],
   ['jb_coil',[go(R(JOP,60),'Drive right past the Chief\'s car',{inVehicle:true,say:`bonnie: The Chief's in his car. He's trying to start it.
      > any
      clyde: It won't start. I've got the wire in my pocket.
      > any`,onDone:{heat:-1}})]]],
   [go(R(JOP,60),'Get by on the sidewalk and leave the wrecker in the road',{inVehicle:true,say:`clyde: Watch out for the barber pole!
      > any`,onDone:{heat:-1}})]),
  go(LINE,'Run for the Oklahoma line, past the mine',{inVehicle:true,timeLimit:150,checkpoint:true,say:`bonnie: What happens when we reach the state line?
      > any
    clyde: They have to stop. They're Missouri police, and that's Oklahoma.
      > any`}),
  st('escape',{heatBelow:1,objective:'Keep going until they give up'}),
  go(F('commerce_mine',2,4),'Take Big Stan his book',{hour:19,music:'explore',spawn:[who('stan','Big Stan Kowalski','worker',F('commerce_mine',2,4),'stan_kowalski')]}),
  ...branch([['jb_left',[talk(`stan: (turning pages) Here is the week my brother lost his hand in the mine. That week they stole eight hundred dollars from us.
     stan: Twenty years, every week. She wrote it all down.
     clyde: What will you do with it?
      > any
     stan: There is a meeting on Tuesday. I will read it out to everybody.`,{with:'stan',objective:'Give him the ledger',onDone:{flags:{bk_joplin_done:true}}})]]],
   [talk(`stan: This is the book. Thank you.
     stan: But Friday we got no pay at all. The company says Clyde Barrow took it.
      > any: But Friday we got no pay at all. The company says {full} took it.
     stan: So I ask you. Did you take our pay?`,{with:'stan',objective:'Give him the ledger',onDone:{flags:{bk_joplin_done:true}}})])],
 rewards:{money:0,sympathy:0,fame:7,items:{},unlock:{flags:{bk_joplin_done:true}},places:{joplin_bank:{guarded:true}}},
 medals:[{id:'jb_none',text:'Nobody is hurt',test:'noKills'},{id:'jb_clean',text:'Not a scratch on you',test:'noDamage'},{id:'jb_line',text:'Over the line inside fifteen minutes',test:'time<900'}],
 news:{headline:'MINERS BANK ROBBED ON A FRIDAY',body:'The Miners State Bank was robbed on Friday. Chief O. Maddox was in the building at the time, eating his lunch. He has asked us not to print this. Miss E. Maddox, head teller, was not hurt.'},
 epilogue:'On Tuesday Big Stan read the book aloud at the miners\' meeting. It took two hours. Miss Maddox sat in the last row.' };

// ---------------------------------------------------------------- 6. DALLAS: the morning the banks opened
// Follows sm_robbery_express and sm_dustbowl_crane in time, needs neither. Monday 13 March 1933: the holiday ends and people queue to put their money BACK.
const DAL='dallas_bank';
const dallas={ id:'bk_dallas', title:'The Morning the Banks Opened', kind:'side', theme:'bank', giver:giver('Moses Tate','man_town','dallas_barber','moses_tate'),
 requires:{missions:['bk_gibsland','bk_boise','bk_kilgore','bk_joplin'],flags:{},heatMax:1,afterDay:372}, date:'March 1933',
 blurb:'All the banks in America have been closed for a week. On Monday morning they open again, and for one hour the vault of the biggest bank in Dallas will be open while the new money is brought in. It has six guards, a time lock, and three hundred customers waiting outside.',
 setup:{hour:16,weather:'cloudy',weapons:{revolver:36,shotgun:12}},
 stages:[
  talk(`moses: One of the guards at the Merchants Bank comes here for a shave every Saturday. He talks while I work. This week he told me something you should know.
   moses: The banks open again on Monday. At eight an armored car brings new money from the Federal Reserve, and at eight the time lock opens the vault. It stays open for one hour, while they count.
   bonnie: That's the good part. What else did he say?
      > any
   moses: That the president, Mr. Whitlock, keeps a private box in his office upstairs. It isn't on any list, and he told the guard never to mention it.
   clyde: What do you want for this, Mr. Tate?
      > any
   moses: I had forty dollars in that bank when it closed, and so did my church. I want to know if we'll get it back. Look in that box and tell me what he's hiding.`,{with:'moses',objective:'Sit down in Moses Tate\'s chair',spawn:[who('moses','Moses Tate','man_town',I('dallas_barber',0,-2),'moses_tate')]}),
  go(F(DAL,0,16),'Look at the Merchants Bank from across the street',{onFoot:true,checkpoint:true,music:'town',say:`bonnie: Two guards at the door, two inside, one on the stairs and one on the roof. That's six.
      > any
      > dillinger: Two guards at the door, two inside, one on the stairs and one on the roof. That's six. I still like it.
    clyde: That's more than we've ever gone up against.
      > any
      > kelly: That's a lot of guards. Maybe we should think about this.`}),
  st('photograph',{at:B(DAL,4,8),objective:'Photograph the alley, the freight door and the drain cover',say:`clyde: The deliveries go in through this alley. There's the freight door.
      > any
    bonnie: And that grating is the storm drain. It runs from the bank to the river.
      > any`}),
  go(F('dallas_hotel',0,3),'See who Mr. Whitlock meets at the Annex',{onFoot:true,spawn:[who('whitlock','Harlan Whitlock','banker',F('dallas_hotel',2,3),'harlan_whitlock'),who('teller','Capt. Roy Teller','deputy',F('dallas_hotel',3,3),'roy_teller',{faction:'police'})],say:`whitlock: I want your policemen in front of my bank on Monday, Captain, where people can see them.
    teller: You'll have them. For the usual price?
    whitlock: Yes, yes. Not so loud.`}),
  pick('It is Sunday night. The bank opens in eleven hours. You have time to prepare one thing.',[
   ['teller','Pay Captain Teller $75 to send his men somewhere else on Monday','d_teller',{db_teller:true},{money:-75}],
   ['switch','Ask Mabel Dunning at the telephone exchange not to connect any calls from the bank','d_switch',{db_switch:true}],
   ['cars','Leave a second car in the Commerce Street Garage, so you can change cars','d_cars',{db_cars:true}]]),
  label('d_teller'),
  use('@teller','Pay the Captain','Catch Captain Teller alone',{hold:2,say:`teller: You want me to send my men to White Rock Lake at eight in the morning? What do I tell them?
    clyde: Tell them you heard that we'd be hiding there.
      > any
    teller: Seventy-five dollars. All right. They'll be there until ten.`}),
  jump('d_way'),
  label('d_switch'),
  use('@mabel','Ask her','Speak to the lady at the Annex switchboard',{hold:2,spawn:[who('mabel','Mabel Dunning','woman_town',I('dallas_hotel',0,-3),'mabel_dunning',{behavior:'work'})],say:`mabel: My husband is an honest policeman, dear, and he works for Captain Teller, who isn't. I'm happy to make trouble for the Captain.
    mabel: On Monday, every call from that bank to the police will go to a wrong number. I'll say it was the rush.`}),
  jump('d_way'),
  label('d_cars'),
  st('steal',{vehicle:'spare_packard',deliver:'dallas_garage',objective:'Take a fast car and leave it at the Commerce Street Garage',spawn:[parked('spare_packard','packard','dallas_theatre',10,{locked:true})],say:`clyde: Nobody will look at one more car in a garage.
      > any`}),
  label('d_way'),
  pick('How do you want to get in?',[
   ['front','By the front door at eight, together with three hundred customers','d_front',{bk_dallas_door:true}],
   ['car','In the armored car. Take it on the way, and drive it in yourselves','d_car',{bk_dallas_con:true}],
   ['under','Tonight, through the storm drain. Hide in the cellar until the vault opens at eight','d_under',{bk_dallas_dark:true}]],{checkpoint:true}),

  label('d_front'),
  go(F(DAL,0,5),'Join the line at five to eight',{onFoot:true,hour:7.9,music:'tension',spawn:[ped('line','woman_town',F(DAL,3,6),{name:'Depositor',count:7,spread:8,faction:'civilian',essential:true}),ped('dguard','guard',I(DAL,3,3),{name:'Bank guard',count:3,spread:7,behavior:'guard',weapon:'revolver',faction:'guard'})],say:`clyde: Are you folks here to take your money out?
      > any
    line_0: No, we're putting it back in. President Roosevelt said on the radio last night that the banks are safe now. So I brought mine. It was in a coffee can.
    line_1: I had mine sewn into my corset.
    bonnie: (quietly) Clyde, they aren't taking money out. They're all bringing it in.
      > bonnie: (quietly) {other}, they aren't taking money out. They're all bringing it in.
      > any: (quietly) {other}, they aren't taking money out. They're all bringing it in.
      > dillinger: (quietly) They aren't taking money out. They're all bringing it in. I've never seen that before.`}),
  st('hold_up',{key:'dguard_0',objective:'Take the lobby before the guards know it is taken',music:'shootout',failIf:[{dead:'line_0'},{dead:'line_1'}],say:`clyde: This is a holdup! Everybody sit down on the floor, and nobody gets hurt!
      > any
      > ma_barker: This is a holdup! Everybody sit down on the floor, please, and nobody gets hurt!
      > dillinger: (from the top of the counter) This is a holdup! Everybody sit down on the floor, and nobody gets hurt!
      > nelson: This is a holdup! Sit down on the floor, all of you! Now!`,onDone:{heat:2}}),
  jump('d_vault'),
  label('d_car'),
  st('steal',{vehicle:'money_car',objective:'Take the armored car on the Commerce Street bridge',hour:7.4,music:'tension',spawn:[car('money_car','bank_car',on('dallas_station',DAL,.45),RH(DAL,-20),{driver:'money_driver'}),ped('money_driver','guard',on('dallas_station',DAL,.45),{name:'Armored car driver',behavior:'drive',weapon:'shotgun',faction:'guard'})],failIf:[{dead:'money_driver'},{vehicleDestroyed:'money_car'}],say:`money_driver: You can't rob me! There are guards waiting for this money!
    clyde: We know. We're going to drive it to them. Give me your cap and coat.
      > any`}),
  go(B(DAL,4,6),'Drive it to the freight door, on time and at the speed limit',{inVehicle:true,checkpoint:true,failIf:[{heatAbove:1},{vehicleDestroyed:'money_car'}],spawn:[ped('dguard','guard',I(DAL,3,-5),{name:'Bank guard',count:3,spread:5,behavior:'guard',weapon:'revolver',faction:'guard'})],say:`dguard_0: I don't know you. Where's the regular driver?
    clyde: He's sick. They sent me.
      > any
      > ma_barker: He's sick. They sent my son. I'm riding with him.
    dguard_0: And who's that with you?
    bonnie: I'm from the Federal Reserve. I have to count it.
      > any: I'm from the Federal Reserve. I have to count it.`}),
  jump('d_vault'),
  label('d_under'),
  go({...B(DAL,3,9),layer:'drain'},'Go in by the grating and up the storm drain',{onFoot:true,hour:23,music:'tension'}),
  st('minigame',{game:'lockpick',opts:{difficulty:3,label:'Coal cellar door'},objective:'Open the coal cellar from below'}),
  st('sneak',{at:{...I(DAL,0,-4),layer:'cellar'},detectors:['dnight'],objective:'Get behind the boiler without the night man seeing',checkpoint:true,failIf:[{detected:true}],spawn:[ped('dnight','guard',{...I(DAL,3,0),layer:'cellar'},{name:'Night watchman',behavior:'wander',weapon:'revolver',faction:'guard'}),ped('dguard','guard',I(DAL,3,3),{name:'Bank guard',count:2,spread:6,behavior:'guard',weapon:'revolver',faction:'guard'})]}),
  talk(`bonnie: What time is it?
      > any
   clyde: Ten past one.
      > any
   bonnie: That's seven hours to wait.
      > any
   clyde: Then read me one of your poems.
      > any
   bonnie: I have a new one. It isn't finished yet.
      > any`,{hour:1.2,objective:'Wait for eight o\'clock'}),
  st('sneak',{at:{...I(DAL,0,-6),layer:'cellar'},hour:7.98,detectors:['dnight'],objective:'It is nearly eight. The watchman is on his last round. Be at the vault when the time lock opens',failIf:[{detected:true}],failGoto:'d_seen',say:`clyde: Do you hear that? That's the time lock. It's opening.
      > any`}),

  jump('d_vault'),
  label('d_seen'),
  talk(`dnight: Who's there? Oh, Lord. How long have you been in here?
   clyde: Since eleven last night.
      > any
   dnight: I walked past that boiler nine times and never saw you.
   bonnie: Sit down there, please, and keep quiet. It's nearly eight. We won't hurt you.
      > any`,{with:'dnight',objective:'Keep him quiet until the time lock opens',onDone:{heat:1}}),

  label('d_vault'),
  go({...I(DAL,0,-5),layer:'cellar'},'Get down to the vault while it stands open',{onFoot:true,checkpoint:true,music:'shootout'}),
  st('collect',{keys:['cash_a','cash_b','cash_c','cash_d'],objective:'The vault closes by itself at five past eight. Take as much as you can',timeLimit:65,onFail:{money:1500,heat:1.5},spawn:[prop('cash_a','sack',{...I(DAL,-3,-6),layer:'cellar'}),prop('cash_b','sack',{...I(DAL,3,-6),layer:'cellar'}),prop('cash_c','sack',{...I(DAL,-2,-8),layer:'cellar'}),prop('cash_d','sack',{...I(DAL,2,-8),layer:'cellar'})],say:`bonnie: Look at this. It's all brand-new bills.
      > any
    clyde: We've got sixty seconds. Fill the bags.
      > any`,onDone:{money:2600,heat:1}}),
  pick('More guards are coming down the street. You could still get Mr. Whitlock\'s private box from the second floor, or fill another bag down here.',[
   ['both','Split up. One goes upstairs and the other fills another bag','d_box',{db_box:true,db_split:true},{money:900,heat:1.5}],
   ['box','Go upstairs for Mr. Whitlock\'s private box','d_box',{db_box:true}],
   ['more','Fill another bag down here','d_leave',null,{money:1400,heat:1}],
   ['go','Leave now','d_leave']]),
  label('d_box'),
  go({...I(DAL,2,-3),level:'top'},'Go up the marble stairs to the president\'s office',{onFoot:true,spawn:[who('whitlock','Harlan Whitlock','banker',{...I(DAL,2,-4),level:'top'},'harlan_whitlock')],say:`whitlock: How dare you come in here! Do you know who I am?
    bonnie: Yes. You're Mr. Whitlock, and you have a private box. Give it to me.
      > any
      > st_clair: Yes. You are Mr. Whitlock, and you have a private box. Give it to me.
      > floyd: Yes. You're Mr. Whitlock, and you have a private box. Give it to me.`}),
  use('@whitlock','Take the box from him','Take the box',{hold:3,failIf:[{dead:'whitlock'}],say:`whitlock: Take anything else, but not that box! I'll write you a check. Name the amount!
    bonnie: If it's worth that much to you, I want to see what's in it.
      > any
    whitlock: You don't understand. That box would ruin me.`,onDone:{money:900,opinions:{harlan_whitlock:-20}}}),
  talk(`bonnie: These are deeds to farms, about sixty of them. And here's a list of eleven people he told to take their money out before the bank closed.
      > any
   clyde: What about everybody else?
      > any
   bonnie: He told them their money was safe. Then he bought their farms cheap when they couldn't pay.
      > any
      > blanche: He told them their money was safe. Then he bought their farms cheap when they couldn't pay. That's wicked.`,{objective:'Look inside the box'}),
  label('d_leave'),
  talk(`moses: (at the window) Good morning. I'd like to pay in forty dollars.
   clyde: Mr. Tate? We're robbing this bank. Go home.
      > any
   moses: I can see that. I'll wait until you're finished. The rest of these people need their bank to open today, so please leave them their own money.`,{with:'moses',objective:'One customer is still standing at the window',spawn:[who('moses','Moses Tate','man_town',I(DAL,-2,1),'moses_tate')]}),
  pick('Outside, three hundred people are waiting to pay in their savings. They can see you carrying the bags.',[
   ['back','Leave the customers\' own savings. Take only the new money from the armored car',null,{db_back:true},{money:-1200,sympathy:15,opinions:{moses_tate:15}}],
   ['all','Take all of it',null,{db_all:true},{sympathy:-15,heat:1,opinions:{moses_tate:-20}}]]),
  st('enter',{vehicle:'any',objective:'Get out and get to a car',checkpoint:true,music:'chase',heat:3}),
  ...branch([
   ['db_teller',[st('defend',{at:R(DAL,20),seconds:30,objective:'Hold off the guards at the door until the bags are in',waves:[{delay:4,spawn:[ped('rear','guard',F(DAL,0,3),{name:'Bank guard',count:3,spread:5,behavior:'hostile',weapon:'revolver',faction:'guard'})]}],say:`clyde: Where are the police?
      > any
      bonnie: At White Rock Lake, looking for us.
      > any`,onDone:{heat:-1.5}})]],
   ['db_switch',[go(R(DAL,120),'Get as far as you can before anybody reaches a telephone that works',{inVehicle:true,say:`mabel: (on the telephone) You want police headquarters, sir? One moment. I'm sorry, that's the Farmers Market. Please try again.`,onDone:{heat:-1.5}})]]],
   [go('dallas_garage','Get to the garage and close the door',{inVehicle:true}),st('enter',{vehicle:'spare_packard',objective:'Change cars',say:`bonnie: Which way do we go?
      > any
      clyde: Out the back, and slowly. They're looking for the other car.
      > any`,onDone:{heat:-1.5}})]),
  st('survive',{seconds:60,objective:'Every car in Dallas is behind you. Stay ahead of them',music:'chase',say:`clyde: Hold on tight!
      > any
      > nelson: Hold on! I'm not stopping!
    bonnie: I'm holding on! Just drive!
      > any`}),
  go('west_dallas','Over the viaduct, and home',{inVehicle:true,checkpoint:true}),
  st('escape',{heatBelow:1,objective:'Lose them in the streets of West Dallas'}),
  go(B('dallas_barber',0,3),'Go and see Moses Tate after closing',{hour:21,music:'explore',spawn:[who('moses','Moses Tate','man_town',B('dallas_barber',0,2),'moses_tate')]}),
  jump('d_boxed','db_box'),jump('d_talk'),
  label('d_boxed'),
  pick('You bring Mr. Whitlock\'s box to Moses Tate. What do you want to do with it?',[
     ['opal','Give it to Opal Reeves at the Dispatch, so she can print it','d_opal',{db_whitlock_printed:true},{sympathy:10,opinions:{opal_reeves:12,harlan_whitlock:-20}}],
     ['burn','Burn the deeds, so nobody can take those farms','d_burn',{db_deeds_burned:true},{sympathy:14}],
     ['sell','Sell it back to Mr. Whitlock','d_sell',{db_sold_back:true},{money:1500,sympathy:-8,opinions:{harlan_whitlock:10,moses_tate:-8}}]]),
  label('d_opal'),
  talk(`moses: Opal Reeves will print it.
   bonnie: On page nine, where nobody looks.
      > any
   moses: My customers look. Everybody I know will have read it by tomorrow night.`,{with:'moses',objective:'Send it to the paper'}),jump('d_talk'),
  label('d_burn'),
  talk(`moses: These are people's farms. I know some of these names.
   clyde: Won't Whitlock have copies?
      > any
   moses: Copies aren't worth anything without the signed ones. Burn them.`,{with:'moses',objective:'Feed the stove'}),jump('d_talk'),
  label('d_sell'),
  talk(`moses: It's your box. You can sell it if you want to.
   bonnie: But you don't think we should.
      > any
   moses: No, I don't. Sixty families will lose their farms, so that you get a little more money.`,{with:'moses',objective:'Make the telephone call'}),
  label('d_talk'),
  ...branch([['db_back',[talk(`moses: I paid in my forty dollars after you left, and the bank stayed open. You only took the Federal Reserve's money.
     moses: People stood in line until three o'clock to pay in their savings. Nobody went home.
     clyde: We robbed the biggest bank in Texas, and people still trusted it with their money the same day.
      > any
      > dillinger: I robbed the biggest bank in Texas, and people still trusted it with their money the same day.
      > st_clair: We robbed them in the morning, and by the afternoon people trusted that bank with their money again. I do not understand it.
     moses: They have to trust something, Mr. Barrow. You left them their own money, and they saw that.
      > any: They have to trust something, {name}. You left them their own money, and they saw that.`,{with:'moses',objective:'Hear how it ended',onDone:{flags:{bk_dallas_done:true}}})]]],
   [talk(`moses: The bank had to close again at ten, because you'd taken everything. There was a lady in line with her savings in a coffee can. She took them home again.
     bonnie: How much did she have?
      > any
     moses: Not much, by the look of it. She won't trust a bank again.
     moses: You got what you came for. The people in that line are the ones who paid.`,{with:'moses',objective:'Hear how it ended',onDone:{flags:{bk_dallas_done:true}}})])],
 rewards:{money:0,sympathy:0,fame:15,items:{},unlock:{flags:{bk_dallas_done:true,bk_all_done:true}},places:{dallas_bank:{guarded:true}}},
 medals:[{id:'db_none',text:'Nobody dies for it',test:'noKills'},{id:'db_clean',text:'Not a scratch on you',test:'noDamage'},{id:'db_shot',text:'Three shots in five find their mark',test:'accuracy>60'}],
 news:{headline:'MERCHANTS BANK ROBBED IN FIRST HOUR',body:'The Merchants & Optimists Bank was robbed on Monday, five minutes after it opened. Mr. H. Whitlock says that no customer will lose any money. He would not answer questions about a missing box. Captain R. Teller could not be reached.'},
 epilogue:'The next day the Bankers\' Association raised the reward for the robbers. Mr. Whitlock had asked for it.' };

export default withCrew([grapevine,gibsland,boise,kilgore,joplin,dallas],{
 bk_grapevine:{text:{'Sign it "Clyde Barrow"':'Sign it with your own name'}},
 bk_gibsland:{text:{'Bonnie hums':'Hum "Abide with Me", slowly, against the wall'}},
 bk_kilgore:{text:{'Bonnie takes the window':'Take the window yourselves and pay the men, out loud, before noon'}},
 bk_joplin:{text:{'Clyde is at window two':'One of you is at window two, back to the Chief. "You are not from Joplin," says the Chief, and starts to turn around in his chair.'}}
});
