// The bank robberies (docs/HEISTS.md). One to six players, any of the ten characters; the dialogue is written for Clyde and Bonnie, who are always in the story.
// Every job: case it, prepare one thing, choose a way in (door, con or dark), take the money, get away, split it.
// Flags. bk_<town>_done, and how: bk_<town>_door | _con | _dark.  Grapevine also: gv_wire | gv_car | gv_hay (what was prepared) gv_doubt gv_roof_left | gv_roof_taken gv_goodbye gv_signed.
import {F,I,B,R,go,talk,pick,use,st,label,jump,branch,ped,who,parked,car,thing,prop,on,RH,giver} from './_story_kit.js';
const BANK='grapevine_bank',STORE='grapevine_store';
// The one road out: from the store towards West Dallas.
const ROAD=on(STORE,'west_dallas',.3);
const folk=(key,preset,name,at,x={})=>ped(key,preset,at,{name,faction:'civilian',...x});

const grapevine={ id:'bk_grapevine', title:'Lunch', kind:'side', theme:'bank', giver:giver('Knuckles Doyle','gangster','dallas_boxing','knuckles_doyle'),
 requires:{missions:[],flags:{},heatMax:1,afterDay:122}, date:'July 1932',
 blurb:'Grapevine has a bank that opens two hours a week. It has one guard, one clerk, one old safe and one road out. On Mondays the money comes to work in a lunch pail.',
 setup:{hour:8.5,weather:'clear',weapons:{revolver:24}},
 stages:[
  talk(`knuckles: You two ever do a bank? I mean on purpose.
   clyde: Filling stations. A grocery.
   knuckles: Then start small. Home Bank of Grapevine. It's a branch. It's a branch of a branch. Ten to twelve on a Monday, and the rest of the week it's a room with a door on it.
   bonnie: Who minds it?
   knuckles: Clerk by the name of Frye. Been stuck up four times and says "excuse me" to the guns. One guard, sits down for a living. Safe's older than the town.
   clyde: So what's wrong with it?
   knuckles: One road. In on it, out on it. Everybody who ever hit that bank did the bank fine.
   knuckles: Look it over first. Ten percent for the tip, and you never met me.`,{with:'knuckles',objective:'Hear about the bank from Knuckles Doyle',spawn:[who('knuckles','Knuckles Doyle','gangster',I('dallas_boxing',0,-2),'knuckles_doyle')]}),

  // ---- 1. case it
  go(R(BANK,-45),'Drive to Grapevine and stop short of the bank',{inVehicle:true,checkpoint:true,music:'town',
   spawn:[who('frye','Leland Frye','banker',I(BANK,0,-3),'leland_frye',{behavior:'work'}),folk('askew','guard','Dewey Askew',I(BANK,3,1),{behavior:'sit',weapon:'shotgun',faction:'guard',essential:true}),
    who('abner','Abner Hobbs','man_town',F(STORE,1,2),'abner_hobbs'),folk('loomis','woman_town','Mrs. Loomis',I(BANK,-1,1),{behavior:'idle',essential:true}),parked('broom_car','chevrolet_confederate',STORE,14,{color:'#5a2a22'}),car('hay_wagon','wagon',R(STORE,-30,5),RH(STORE,-30))],
   say:`bonnie: That's the bank? I've had bigger closets.
    clyde: Leave your gun under the seat. We're only looking.`}),
  use('@frye','Open an account with one dollar','Go in as a customer and open an account',{onFoot:true,hold:2,failIf:[{kills:1}],say:`frye: Good morning, is it a deposit? It is? (It's a deposit.) Oh, this is very nice.
    frye: Name, address, occupation. You may leave occupation. People do.
    bonnie: Is it safe here, Mr. Frye? My dollar and I have been through a lot.
    frye: Perfectly. I bring the week's money over from Kilgore myself. No one ever suspects the, um. The arrangement.
    clyde: That your lunch?
    frye: Yes. It says so.`}),
  st('photograph',{at:I(BANK,0,-5),objective:'Get a good look at the safe behind the counter',say:`bonnie: Handle's worn on one side. Low down. Like something's been kicking it.
    loomis: He does kick it. Third one from the bottom, and he begs its pardon.`}),
  use('@askew','Pass the time of day','Find out about the guard',{hold:1.5,say:`askew: I'm not asleep.
    clyde: Never said you were.
    askew: I sleep between one and two. It's in my terms. Nights I walk round it with a lantern, and that's worse, because then it's just me and the building.`}),
  go(B(BANK,2,3),'Go round the back and see what is there',{onFoot:true,checkpoint:true,spawn:[prop('wire_pole','telephone_pole',B(BANK,4,8))],say:`clyde: Back door. Two-dollar lock.
    bonnie: And one telephone wire, all by itself, going over to the store and off to Dallas. Looks lonesome.
    clyde: That wire's how come nobody gets past Dove Road.`}),

  // ---- 2. prepare one thing
  pick('Frye goes home at noon and takes the pail with him. There is time to do one thing first.',[
   ['wire','Cut the telephone wire. Nobody calls ahead of us','p_wire',{gv_wire:true}],
   ['car','Leave a second car at Dove Road. They will be looking for ours','p_car',{gv_car:true}],
   ['hay','Move that hay wagon to where the road is narrow','p_hay',{gv_hay:true}]]),
  label('p_wire'),
  use(B(BANK,4,8),'Cut the wire','Cut the telephone wire behind the bank',{hold:4,say:`bonnie: What if somebody needs a doctor?
    clyde: Then we'll be quick.
    abner: (from across the road) Hello? Hello, Cora? ...Well, she's hung up on me. She's never hung up on me.`,onDone:{opinions:{abner_hobbs:-4}}}),
  jump('plan'),
  label('p_car'),
  st('steal',{vehicle:'broom_car',deliver:'grapevine_road',objective:'Take the broom salesman\'s Chevrolet and leave it at Dove Road',say:`clyde: Follow me in ours.
    bonnie: There's four dozen brooms in the back of that.
    clyde: Then nobody'll wonder why it's sitting there. Who'd steal it?`}),
  go(R(BANK,-45),'Ride back to the bank',{inVehicle:true}),
  jump('plan'),
  label('p_hay'),
  st('steal',{vehicle:'hay_wagon',deliver:ROAD,objective:'Drive the hay wagon to the narrow part of the road and leave a gap to get by',say:`bonnie: You ever driven a mule?
    clyde: I've been driven by one.
    bonnie: Leave room for us. Then we pull it across behind.`}),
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
    bonnie: And you watch your manners.`}),
  st('hold_up',{key:'askew',objective:'Get the drop on the guard before he stands up',failIf:[{dead:'askew'},{dead:'loomis'}],music:'shootout',say:`clyde: Morning. Leave it on the floor.
    askew: It is on the floor. I can't reach it from here. That's what I told them when they bought the chair.
    loomis: Is this a robbery? Leland, is this one?
    frye: Yes, Mrs. Loomis. (It's all right. I know this part.)`}),
  st('rob',{at:BANK,min:340,objective:'Take the money out of the lunch pail',failIf:[{dead:'frye'},{dead:'askew'},{dead:'loomis'}],say:`clyde: Mr. Frye. I'd like your lunch.
    frye: How did you... (Everyone always knows. I can't understand it.)
    bonnie: Clyde, there's a sandwich.
    frye: Egg.`,onDone:{heat:1.5}}),
  pick('The drawer and the pail are empty. The old safe is still shut, and a bell has started ringing across the road.',[
   ['safe','Stay for the safe','door_safe'],
   ['leave','Leave it. We have what we came for','box']]),
  label('door_safe'),
  use(I(BANK,0,-5),'Kick the safe where he shows you','Open the safe. It sticks',{hold:7,failIf:[{dead:'frye'},{dead:'loomis'}],say:`frye: Third rivet from the bottom. Not so hard. No, harder than that.
    loomis: Say you're sorry to it.
    clyde: I'm not saying sorry to a safe.
    frye: It does help.`,onDone:{money:180,heat:1}}),
  jump('box'),

  // ---- 3b. the con
  label('con'),
  use('@frye','Introduce yourselves','Tell Mr. Frye the examiners are here',{onFoot:true,hold:2,music:'tension',say:`bonnie: Mr. Leland Frye? This is Mr. Penhallow, of the State Banking Department. I am his secretary. He does not shake hands.
    frye: Oh, good heavens. On a Monday?
    clyde: Hm.
    frye: You were in this morning. You opened an account. (You were testing me. That is so thorough.)`}),
  pick('He has a pencil ready. "Will you want it by the short form, Mr. Penhallow, or the long?"',[
   ['quiet','Say nothing. Look at him, and write something down','con_ok'],
   ['long','"The long form, Mr. Frye. I have all day."','con_ok'],
   ['smart','"The new form. From Austin."','con_doubt',{gv_doubt:true}]]),
  label('con_doubt'),
  talk(`frye: There is a new form?
   bonnie: Since Thursday.
   frye: Prudence would have written. She writes to me about forms. (We're quite open with each other about forms.)
   clyde: Hm.
   frye: No. No, of course. I'll just look into it afterwards.`,{with:'frye',objective:'Do not let him think about it'}),
  label('con_ok'),
  use(I(BANK,0,-5),'Stand and watch him open it','Let Mr. Frye show you the safe',{hold:4,failIf:[{kills:1},{heatAbove:2}],say:`frye: It sticks. One has to... would you turn round, please? I beg its pardon, and I would rather not be watched.
    frye: There. That is the float, that is the drawer, that is the pail, and that is everything. Six hundred and ten dollars. And a sandwich.
    bonnie: Mr. Penhallow will take it to Dallas to be counted.
    frye: All of it? They usually leave me the pennies.`}),
  use('@frye','Sign for it','Sign Mr. Frye\'s receipt',{hold:1.5,say:`frye: Would you mind signing for it? (I always ask. Nobody ever has.)`}),
  pick('He turns the book round and holds out the pen with both hands.',[
   ['name','Sign it "H. Penhallow, Examiner"','con_out'],
   ['true','Sign it "Clyde Barrow"','con_true',{gv_signed:true},{fame:3,heat:1}]]),
  label('con_true'),
  talk(`frye: Thank you. That's a very clear hand. "Clyde Barr..."
   frye: Oh.
   frye: You signed. You actually signed for it. Do you know how much easier this makes my Tuesday?
   bonnie: Have a good afternoon, Mr. Frye.`,{with:'frye',objective:'Let him read it'}),
  label('con_out'),
  st('wait',{seconds:2,onDone:{money:610,heat:1}}),
  jump('box'),

  // ---- 3c. after dark
  label('dark'),
  go(R(BANK,-60),'Wait for night, down the road with the lamps off',{inVehicle:true,hour:23,music:'tension',checkpoint:true,spawn:[folk('askew','guard','Dewey Askew',F(BANK,2,2),{behavior:'wander',weapon:'shotgun',faction:'guard',essential:true})],remove:['loomis','frye'],
   say:`bonnie: There goes his lantern. Round the side. Now he's stopped.
    clyde: What's he doing?
    bonnie: Talking to the building.`}),
  st('sneak',{at:B(BANK,0,1),detectors:['askew'],objective:'Reach the back door while the guard walks round the front',failIf:[{detected:true}],failMessage:'Askew raised the lantern, and then the street',say:`askew: (to the wall) It's nothing to do with you. You're a good bank. It's them.`}),
  st('minigame',{game:'lockpick',opts:{difficulty:1,label:'Back door'},objective:'Open the back door'}),
  st('minigame',{game:'safecrack',opts:{difficulty:2,label:'The old safe'},objective:'Open the safe quietly',checkpoint:true,say:`clyde: Don't kick it. He'll hear.
    bonnie: What does it want, then?
    clyde: Same as anybody. Patience.`}),
  st('wait',{seconds:2,objective:'Empty the safe',say:`bonnie: A hundred and twelve dollars. And a page of footprints, numbered.
    clyde: Footprints?
    bonnie: It's a waltz. Put that back.`,onDone:{money:112}}),

  // ---- 4. what else was in it
  label('box'),
  pick('At the back there is a cigar box tied with ribbon. The lid says METHODIST ROOF, $61.40, PLEASE.',[
   ['leave','Leave it where it is',null,{gv_roof_left:true},{sympathy:3,opinions:{leland_frye:5,abner_hobbs:5}}],
   ['take','Take it. It is money','roof_taken',{gv_roof_taken:true},{money:61.4,sympathy:-5,opinions:{leland_frye:-8,abner_hobbs:-12}}],
   ['add','Leave it, and put five dollars in',null,{gv_roof_left:true},{money:-5,sympathy:6,opinions:{leland_frye:8,abner_hobbs:9}}]]),
  talk(`bonnie: Whoever tied that ribbon did it more than once.
   clyde: Come on. It's a roof. They can pray under it.`,{objective:'Close the lid'}),
  jump('part'),
  label('roof_taken'),
  talk(`bonnie: That's the church's.
   clyde: It's a cigar box.
   bonnie: It says please, Clyde.`,{objective:'Pick up the box'}),
  label('part'),
  jump('out','bk_grapevine_dark'),jump('out','bk_grapevine_con'), // at night nobody is there, and the examiner has already said his goodbyes
  pick('Mr. Frye is standing very straight behind the counter, waiting for you to go.',[
   ['bye','Say goodbye','said',{gv_goodbye:true},{sympathy:2,opinions:{leland_frye:12}}],
   ['go','Just go','out']]),
  label('said'),
  talk(`bonnie: Goodbye, Mr. Frye. Thank you for your trouble.
   frye: Goodbye! (That's two. That's two out of five.)`,{with:'frye',objective:'Say goodbye'}),

  // ---- 5. one road out
  label('out'),
  st('enter',{vehicle:'any',objective:'Get to a car',checkpoint:true,music:'chase'}),
  ...branch([
   ['gv_wire',[go(ROAD,'Take the road out of Grapevine. It is the only one',{inVehicle:true,say:`clyde: Dove Road's coming up. This is where they stand.
     bonnie: Nobody's standing.
     clyde: Nobody told them.`,onDone:{heat:-1}})]],
   ['gv_car',[go('grapevine_road','Get to the car you left at Dove Road',{inVehicle:true,say:`bonnie: They'll have our plate by now.
      clyde: Good. They can keep it.`}),
     st('enter',{vehicle:'broom_car',objective:'Change cars',say:`bonnie: Move the brooms.
      clyde: There's no place to move them to.
      bonnie: Then hold some.`,onDone:{heat:-1.5}})]]],
   [go(ROAD,'Get past the hay wagon',{inVehicle:true,say:`clyde: Through the gap. Mind the paint.`}),
    use(ROAD,'Pull the wagon across','Close the road behind you',{hold:4,onFoot:true,say:`bonnie: Pull, you ugly thing. Not you, honey.
     clyde: That'll hold them till somebody finds the man who owns the mule.`,onDone:{heat:-1.5}}),
    st('enter',{vehicle:'any',objective:'Back in the car'})]),
  // the examiner's trick lasts until Frye checks the form
  jump('doubt_on','gv_doubt'),jump('lose'),
  label('doubt_on'),
  st('survive',{seconds:40,objective:'Frye has looked up the form. Hold off the first police car',spawn:[parked('law_car','ford_police',STORE,-40,{driver:'constable'}),ped('constable','deputy',R(STORE,-40,2),{name:'County constable',faction:'police',behavior:'hostile',weapon:'revolver'})],heat:2,say:`bonnie: He wrote to Prudence, didn't he.
    clyde: He didn't have to write. Look behind you.`}),
  label('lose'),
  st('escape',{heatBelow:1,objective:'Lose the law before you go back to Dallas',checkpoint:true}),

  // ---- 6. the split
  go(F('dallas_boxing',0,3),'Take Knuckles Doyle his ten percent',{music:'explore',spawn:[who('knuckles','Knuckles Doyle','gangster',I('dallas_boxing',0,-2),'knuckles_doyle')]}),
  ...branch([
   ['bk_grapevine_con',[talk(`knuckles: He showed you the safe. He opened it for you.
     clyde: Hm.
     bonnie: He's still doing it. He's been Mr. Penhallow since noon.
     knuckles: Nobody fired a shot, nobody's looking for nobody. I been in this business thirty years and I never once thought of asking.`,{with:'knuckles',objective:'Split the money',onDone:{money:-61}})]],
   ['bk_grapevine_dark',[talk(`knuckles: A hundred and twelve dollars.
     bonnie: And nobody woke up.
     knuckles: The money goes home at noon, sweetheart. I told you it was a lunch pail. You went for supper.
     clyde: Nobody got scared, neither.
     knuckles: Sure. Eleven bucks. I'll buy a hat.`,{with:'knuckles',objective:'Split the money',onDone:{money:-11}})]]],
   [talk(`knuckles: I heard it on the police radio. They got you down as five men with a machine gun.
     bonnie: It was the two of us and a lady with a pass book.
     knuckles: It'll be ten men by Friday. That's how you get a name. Enjoy it, it's the only thing you don't have to split.`,{with:'knuckles',objective:'Split the money',onDone:{money:-35}})])],
 rewards:{money:0,sympathy:0,fame:4,items:{},unlock:{flags:{bk_grapevine_done:true}},opinions:{knuckles_doyle:6},places:{grapevine_bank:{guarded:true}}},
 medals:[{id:'gv_quiet',text:'Nobody sees a thing',test:'stealth'},{id:'gv_gentle',text:'Nobody is hurt',test:'noKills'},{id:'gv_clean',text:'Not a scratch on you',test:'noDamage'},{id:'gv_quick',text:'Done inside fifteen minutes',test:'time<900'}],
 news:{headline:'GRAPEVINE BANK LOSES ITS LUNCH',body:'The Home Bank of Grapevine reported a loss on Monday. Mr. L. Frye, clerk, was unhurt. He has asked whether anybody signed for it. The Methodist ladies state that their roof fund is being counted.'},
 epilogue:'The next Monday Mr. Frye carried the money to Grapevine in a hat box. On the lid he had painted HAT.' };

export default [grapevine];
