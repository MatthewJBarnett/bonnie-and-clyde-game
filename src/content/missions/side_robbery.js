// Eleven robbery side missions (no banks: those are in side_banks.js). Plain data once built; the helpers below only shorten the writing.
// Sol Adler's pearls form the one chain: paste > coat > express. Everything else stands alone but remembers the others through rob_* flags.
// Flags: rob_paste_done rob_coat_done rob_right_coat rob_pearls_home rob_mail_spared|rob_mail_taken rob_bonds_returned|rob_bonds_kept rob_teague_met (Sol, Lila, Opal, Whitlock)
//  rob_manna_done rob_wes_met rob_crew_paid|rob_crew_stiffed  rob_miners_paid rob_leo_covered|rob_leo_named  rob_yoder_friend|rob_yoder_cheated
//  rob_things_home rob_gold_shared|rob_gold_kept  rob_circus_done rob_coombs_friend rob_guns_drowned|rob_guns_sold  rob_beer_done rob_ruby_partner|rob_ruby_robbed
//  rob_inventory_done rob_teller_exposed|rob_teller_paid  rob_belle_rive_free rob_delphine_safe|rob_delphine_gone.   Also reads dr_odessa_drives (side_driving).
//  Set when a task is lost (onFail): rob_fenn_burned rob_manna_late rob_manna_beaten rob_payday_loud rob_coat_seen rob_coat_blown rob_inv_loud rob_thorne_heard rob_ledger_short.
//  Also rob_fenn_photo rob_rusk_brawl rob_inv_portrait rob_delphine_docked.
// Hints beyond the base contract, safe to ignore: opinions/places in effects and rewards (life system), layer and level on a position (floor meant), quest:true on story pickups,
// train:{stop:id}|{roll:[from,to]} on two stages (traffic system: halt the northbound, or let one boxcar run down the spur). Spawning a key again moves that actor.
import {F,I,B as BK,R,RH,on,withCrew,L} from './_story_kit.js';
// Positions come from the shared kit, which knows which way each building faces: F in front, I inside, B behind, R on the road outside.
const LEVEL={cellar:'cellar',drain:'drain',mine:'tunnel'},deep=(p,layer)=>({...p,layer,...(LEVEL[layer]?{level:LEVEL[layer]}:{})});
const at=(loc,dx=0,dz=0,layer)=>layer?deep({loc,dx,dz},layer):{loc,dx,dz};
const In=(id,right=0,out=0,layer='inside')=>deep(I(id,right,out),layer);
// The kit assumes a small lot until its measurements are regenerated; these places are deep, so make sure "behind" clears the building either way.
const DEEP={dallas_station:30,kansas_grain:50,enid_armory:34,commerce_mine:60};
const B=(id,right=0,back=6)=>{const p=BK(id,right,back);if(!DEEP[id])return p;const o=I(id,0,0),q=I(id,0,-10),bx=(q.x-o.x)/10,bz=(q.z-o.z)/10,push=Math.max(0,DEEP[id]/2+back-((p.x-o.x)*bx+(p.z-o.z)*bz));return{...p,x:Math.round((p.x+bx*push)*10)/10,z:Math.round((p.z+bz*push)*10)/10}};
const parked=(key,model,id,d=10,o={})=>({key,type:'vehicle',model,at:R(id,d,3),heading:RH(id,d),...o});
// Open ground beside the dirt road between White Rock Lake and the oil field, short of the real drop.
const W=on('white_rock','kilgore_field',.4),field=(dx=0,dz=0)=>({x:Math.round(W.x+30+dx),z:Math.round(W.z+dz)});
// Named residents: [display name, preset, resident id].
const WHO={sol:['Sol Adler','banker','sol_adler'],lila:['Lila Fontaine','woman_town','lila_fontaine'],marco:['Marco Bellini','man_town','marco_bellini'],opal:['Opal Reeves','woman_town','opal_reeves'],
 whitlock:['Harlan Whitlock','banker','harlan_whitlock'],moses:['Moses Tate','man_town','moses_tate'],wes:['Wes Tolliver','worker','wes_tolliver'],rusk:['Jack Rusk','man_town','jack_rusk'],stan:['Big Stan Kowalski','worker','stan_kowalski'],
 ruby:['Ruby Lamar','woman_town','ruby_lamar'],hattie:['Hattie Yoder','woman_town','hattie_yoder'],clem:['Clem Yoder','man_town','clem_yoder'],june:['June Hadley','woman_town','june_hadley'],
 remy:['Remy Thibodeaux','drifter','remy_thibodeaux'],kern:['Sheriff Amos Kern','deputy','amos_kern'],odessa:['Sister Odessa','woman_town','sister_odessa'],
 knuckles:['Knuckles Doyle','worker','knuckles_doyle'],tully:['Tully Banks','worker','tully_banks'],dunning:['Sgt. Walt Dunning','deputy','walt_dunning'],teller:['Capt. Roy Teller','deputy','roy_teller'],
 finch:['Doc Hollis Finch','doctor','hollis_finch'],maddox:['Chief Orrin Maddox','deputy','orrin_maddox']};
const who=(key,pos,o={})=>{const[name,preset,resident]=WHO[key];return{key,type:'ped',preset,name,resident,at:pos,behavior:'idle',faction:'civilian',...o}};
const giver=(key,location)=>{const[name,preset,resident]=WHO[key];return{name,preset,location,resident}};
const ped=(key,preset,name,pos,o={})=>({key,type:'ped',preset,name,at:pos,behavior:'idle',faction:'civilian',...o});
const pick=(key,item,pos,label)=>({key,type:'pickup',item,at:pos,label,quest:true});
const label=name=>({type:'label',name}),jump=(to,flag)=>flag?{type:'jump',to,if:{flag}}:{type:'jump',to};
// Two versions of one conversation, chosen by something the player did in another mission.
const recall=(id,flag,yes,no)=>[jump(id+'_yes',flag),{type:'dialogue',...no},jump(id+'_end'),label(id+'_yes'),{type:'dialogue',...yes},label(id+'_end')];

// Which crews may play, Bonnie's limp after the burn, and what other crews read. See "Any crew" in docs/ARCHITECTURE.md.
export default withCrew([
// ---------------------------------------------------------------- 1. JEWELLER
{ id:'sm_robbery_paste', title:'Paste', kind:'side', theme:'robbery', giver:giver('sol','dallas_pawn'), requires:{missions:[],flags:{},heatMax:1,afterDay:15}, date:'March 1932',
  blurb:'Sol Adler will buy anything you carry through his door. For once he is not buying. There is a string of pearls in a Joplin window that used to be his wife\'s.',
  setup:{hour:17,weather:'clear'},
  stages:[
   {type:'dialogue',with:'sol',objective:'Hear Sol out',spawn:[who('sol',In('dallas_pawn',0,-3))],lines:[
     ['sol','Joplin. Neosho Milling Jewelers, center case. One strand of pearls, gold clasp, two little birds on it. I would like it back.'],
     ['bonnie','Back?',{any:true,st_clair:'"Back"? Then it was yours.'}],
     ['sol','It was my Miriam\'s. In the winter of 1930 I put it up against a loan. The word is "collateral". It is a long word for losing a thing.'],
     ['clyde','So we walk in, I show the man a gun, we walk out.',{any:'So we walk in, somebody shows the man a gun, and we walk out.',dillinger:'So I hop the counter, I say good afternoon, I hop back.',nelson:'So I walk in, I show the guy a gun, I walk out. What\'s hard?'}],
     ['sol','A robbery everyone notices is worth half. Here. A copy, glass and fish scale, nine dollars. She tries on his, she hands back mine. Nobody is robbed until somebody is clever.'],
     ['bonnie','I could be somebody\'s fiancee for an hour.',{any:'It\'ll want somebody who looks engaged. For an hour.',blanche:'I could be somebody\'s wife for an hour. I\'m somebody\'s wife all day.',nelson:'I\'ll say it\'s for Helen. She\'d like that. She\'d like a REAL one.',kelly:'I\'ll be a man of means, buying for his wife. That\'s just the truth, with a different necklace.',ma_barker:'I can be somebody\'s mother for an hour. I\'ve the gloves for it.',st_clair:'I shall be buying for my niece. I\'ve no niece. She\'s very particular.'}],
     ['sol','Take a photograph of the clasp first. I have been wrong about those birds in dreams.']]},
   {type:'goto',at:'joplin_jeweler',radius:7,onFoot:true,objective:'Walk to Neosho Milling Jewelers',music:'town',spawn:[ped('fenn','banker','Lucian Fenn',In('joplin_jeweler',0,-3),{behavior:'work',essential:true}),ped('floorman','guard','Store guard',In('joplin_jeweler',3,3),{behavior:'wander',weapon:'revolver',faction:'guard'})],
     say:[['clyde','I\'ll stand here and look like a man who can\'t afford it.',{any:'Some of us can stand here and look like people who can\'t afford it.',if:{party:2}}],['bonnie','Honey, you won\'t have to act.',{any:'That won\'t take acting.',nelson:'Who can\'t afford it? I could afford it. I could afford the WINDOW.',if:{party:2}}]]},
   {type:'switch',to:'bonnie',objective:'This part is Bonnie\'s'},
   {type:'photograph',key:'fenn',objective:'Photograph Mr. Fenn holding up the pearls',failIf:[{kills:1}],say:[['fenn','A keepsake of the happy choice! Of course. Do get the clasp in, madam. Doves, for fidelity.',{any:'A keepsake of the happy choice! Of course. Do get the clasp in. Doves, for fidelity.'}],['bonnie','Hold them up to the light for me. There.',{any:'Hold them up to the light. There.',kelly:'Up to the light, my good man. Now the jaw. YOUR jaw. There.',ma_barker:'Hold them up properly, young man, I\'ve not got my other glasses.',as:'buyer'}]]},
  {type:'interact',key:'fenn',prompt:'Ask to try them on',hold:1.5,checkpoint:true,objective:'Get the pearls off the counter and round a neck',failIf:[{kills:1}],say:[['fenn','They warm to the skin, madam. Oriental. Nine thousand dollars, and worth the envy.',{any:'They warm to the skin, you will find. Oriental. Nine thousand dollars, and worth the envy.'}],['fenn','There is a better mirror at the far end. Grady will walk with you. Grady walks with everybody.']]},
  {type:'sneak',at:In('joplin_jeweler',-4,2),radius:2.5,timeLimit:50,detectors:['floorman'],objective:'Make the switch at the far mirror while the guard is looking somewhere else. Friends could give him something to look at',failIf:[{detected:true}],onFail:{flags:{rob_fenn_leaned:true,rob_fenn_two:true},heat:.5},
    say:L(`clyde: Say, mister. What would a fella pay for that clock? No, the big one. The one behind you.
> any
floorman: It's got the price on it.
clyde: I left my glasses in my other car.
> any`)},
  jump('two','rob_fenn_two'),
  {type:'dialogue',objective:'Something is wrong with the pearls',lines:[
     ['bonnie','(low) Clyde. A real pearl drags on your tooth, like fine sand. Mama had one. One.',{any:'(Low.) A real pearl drags on your tooth, like fine sand. This doesn\'t drag.',bonnie:'(Low.) A real pearl drags on your tooth, like fine sand. Mama had one. One.',dillinger:'(Low.) You\'re supposed to bite them. A fellow in Michigan City told me. Good ones drag, like sand.',st_clair:'(Low.) I have owned pearls. You draw them across the tooth, and they drag, like fine sand. These don\'t.',as:'buyer'}],['clyde','And?',{any:true,if:{party:2}}],['bonnie','These are smooth as a doorknob. I just tried to swap his fake for our fake.',{any:'These are smooth as a doorknob. We\'ve been trying to swap his fake for our fake.',st_clair:'These are glass. I have been at some trouble to exchange his forgery for ours.',as:'buyer'}],
     ['clyde','Then where in hell are Sol\'s?',{any:true,ma_barker:'Then where are that poor woman\'s pearls?',if:{party:2}}],['bonnie','He knows. Look at him sweat. It\'s sixty degrees in here.',{any:true}]]},
   {type:'choice',prompt:'Fenn sold the real pearls and kept a copy in the case. His books will say who bought them.',options:[
     {id:'lean',text:'Put it to him now. Quick and loud',goto:'lean',effects:{flags:{rob_fenn_leaned:true}}},
     {id:'cellar',text:'Wait for closing and read his books by the coal cellar',goto:'cellar',effects:{flags:{rob_fenn_cellar:true}}}]},
  label('two'),
  {type:'dialogue',with:'fenn',spawn:[ped('floorman','guard','Store guard',In('joplin_jeweler',-3,1),{weapon:'revolver',faction:'guard'})],lines:L(`floorman: Mr. Fenn? There's two of them.
fenn: Two of what, Grady?
floorman: Necklaces. This one, and one just the same up the sleeve.
fenn: Give me that. Give me both. Now, ours is the... it's the...
bonnie: You can't tell either, can you? You'd better bite one.
> any
> st_clair: You cannot tell them apart. How very interesting, in a jeweler.`)},
  label('lean'),
   {type:'hold_up',key:'fenn',objective:'Make Mr. Fenn explain',onDone:{heat:1.5},failIf:[{dead:'fenn'}],say:[['bonnie','Mr. Fenn. Bite one.',{any:true,nelson:'Hey. Bite one.',ma_barker:'Young man. Put one in your mouth.'}],['fenn','Madam, I hardly think...',{any:'I beg your pardon, I hardly think...'}],['clyde','Bite it, mister.',{any:true,nelson:'BITE IT!'}],['fenn','January! I sold them in January! The ledger, under the counter, take it, take it!']]},
  {type:'chase',key:'fenn',distance:3.5,timeLimit:28,checkpoint:true,heat:1.5,music:'chase',path:[In('joplin_jeweler',0,-6),B('joplin_jeweler',0,4),B('joplin_jeweler',12,5),In('joplin_jeweler',2,-3,'cellar')],
    objective:'He has thrown his own paperweight through his own window, and he is running for the furnace with the ledger. Catch him',onFail:{flags:{rob_fenn_burned:true}},
    say:L(`fenn: Thieves! I have been ROBBED! Grady, I have been robbed!
floorman: Who by, Mr. Fenn? They're stood right here.
fenn: The window, you oaf! They came in by the window!`)},
  jump('burnt','rob_fenn_burned'),
  jump('ledger'),
  label('cellar'),
   {type:'wait',seconds:12,objective:'Wait for the shutters to come down',say:[['clyde','Six o\'clock. There goes the guard, once round and back to his chair.',{any:true,dillinger:'Six o\'clock. There goes the guard, once round and back to his chair. God bless a man with habits.'}]]},
   {type:'sneak',at:In('joplin_jeweler',0,-4,'cellar'),detectors:['floorman'],objective:'Slip in by the coal cellar without waking the guard',checkpoint:true,failIf:[{detected:true}],onFail:{flags:{rob_fenn_burned:true},heat:1},say:[['bonnie','Mind the coal. This is my good hem.',{any:'Mind the coal.',bonnie:'Mind the coal. This is my good hem.',kelly:'Mind the coal. This is camel hair.',ma_barker:'Mind the coal. This is my good hem.'}]]},
  jump('burnt','rob_fenn_burned'),
  {type:'minigame',game:'safecrack',opts:{difficulty:2,label:'Fenn\'s private safe'},timeLimit:90,objective:'Open Fenn\'s private safe. Somebody is walking about upstairs',onFail:{flags:{rob_fenn_burned:true}},
    say:L(`clyde: That's not the guard. The guard's asleep. That's somebody in good shoes, being careful.
> any`)},
  jump('burnt','rob_fenn_burned'),
  {type:'photograph',key:'fenn',optional:true,timeLimit:35,objective:'That was the shop window. It is Mr. Fenn, breaking it from the inside. Get up there and photograph him at it',spawn:[ped('fenn','banker','Lucian Fenn',In('joplin_jeweler',1,5),{behavior:'work',essential:true})],
    onDone:{flags:{rob_fenn_photo:true},sympathy:1},onFail:{flags:{rob_fenn_unseen:true}},say:L(`fenn: Harder. It must look as if they meant it.
bonnie: He's robbing himself. He's not even good at it.
> any
> dillinger: He's robbing himself. I ought to charge him for the lesson.`)},
  jump('ledger'),
  label('burnt'),
  {type:'interact',at:In('joplin_jeweler',2,-3,'cellar'),prompt:'Pull the book out of the furnace',hold:2,timeLimit:45,checkpoint:true,objective:'The ledger is in the furnace. Get what is left of it',say:L(`bonnie: "January ninth. Pearls, dove clasp, the genuine. H. W..." The rest of him's on fire.
> any
clyde: Who's H. W.?
> any
> if party 2
bonnie: The street's still here. Swiss Avenue, Dallas. Somebody in Sol's own town.
> any`)},
  jump('run'),
  label('ledger'),
   {type:'interact',at:In('joplin_jeweler',-2,-4),prompt:'Read the ledger',hold:2,checkpoint:true,objective:'Find who bought the real pearls',say:[
     ['bonnie','January ninth. "Pearls, dove clasp, the genuine. H. Whitlock, Swiss Avenue, Dallas."',{any:true,st_clair:'January ninth. "Pearls, dove clasp, the genuine. H. Whitlock, Swiss Avenue, Dallas." He writes a clear hand, for a coward.'}],['clyde','Whitlock. That\'s the bank Sol borrowed from. Man took the pearls, sold them, then bought them back cheap.',{any:true,st_clair:'Whitlock. That\'s the bank Mr. Adler borrowed from. He took the pearls, sold them on, and bought them back cheap. He\'s his own fence.'}],
     ['bonnie','And look at this. Insurance against robbery, taken out Monday. Nine thousand dollars. He\'s been sitting here all week praying for us.',{any:true,st_clair:'And here is his insurance against robbery, taken out Monday. Nine thousand dollars. He has been sitting here all week praying for us.'}]]},
  label('run'),
   {type:'interact',at:R('joplin_jeweler',10,1),prompt:'Tip the whole tray into the road',hold:2,timeLimit:35,music:'chase',checkpoint:true,objective:'Half of Joplin has come out to see the window, with both of its policemen in front. You have a tray of glass that everybody believes is nine thousand dollars. Throw it where they will have to pick it up',
     onFail:{heat:1.5,flags:{rob_tray_kept:true}},spawn:[ped('jop_crowd','man_town','Citizen of Joplin',R('joplin_jeweler',14,3),{count:6,spread:8,behavior:'wander'}),ped('jop_cop','deputy','Joplin policeman',R('joplin_jeweler',20,2),{essential:true,behavior:'idle'})],failIf:[{character:'dead'}],
     say:L(`fenn: Thieves! Bandits! Nine thousand dollars! NINE!
clyde: It's all yours, folks! Every bit of it!
> any
> kelly: Ladies! Gentlemen! With the compliments of George Kelly!
jop_crowd_0: That one's mine! I saw it first! Officer, he's standing on my diamond!
jop_cop: Nobody touch the... is that a ruby?`)},
  jump('tray_kept','rob_tray_kept'),
  {type:'dialogue',lines:L(`bonnie: He's on his hands and knees. The policeman's on his hands and knees.
> any
clyde: Walk. Don't run. Nobody's ever going to look up.
> any`)},
  jump('tray_end'),
  label('tray_kept'),
  {type:'goto',at:R('joplin_jeweler',-70,4),radius:9,onFoot:true,objective:'They are looking at you, and not at the glass. Down the hill, and round the corner of the depot road'},
  label('tray_end'),
   {type:'goto',at:'dallas_pawn',radius:8,objective:'Take the news back to Sol',checkpoint:true},
  jump('page','rob_fenn_burned'),
  jump('snap','rob_fenn_photo'),
  jump('birds'),
  label('page'),
  {type:'dialogue',with:'sol',spawn:[who('sol',In('dallas_pawn',0,-3))],lines:L(`sol: Half a page, and it smells of somebody's chimney. "H. W., Swiss Avenue."
sol: You see, I do not need the other half. I have his signature upstairs. I look at it on bad days.`)},
  jump('birds'),
  label('snap'),
  {type:'dialogue',with:'sol',spawn:[who('sol',In('dallas_pawn',0,-3))],lines:L(`sol: This is a jeweler breaking his own window. In a waistcoat.
sol: I will post it to his insurance company. No name, no letter. Let them wonder who loves them.`)},
  label('birds'),
  {type:'dialogue',with:'sol',spawn:[who('sol',In('dallas_pawn',0,-3))],lines:[
     ['sol','Yes. Those are the birds. One of them has no eye. She said he was winking.'],['bonnie','Harlan Whitlock has them, Mr. Adler.',{any:true}],
     ['sol','I signed the note at his desk. He told me he was sorry for my trouble. He had a very good carpet.'],['clyde','We can go see that carpet.',{any:true,nelson:'So let\'s go see his carpet.',st_clair:'I should like to see that carpet, Mr. Adler.'}],
     ['sol','Not yet. A man like that opens his house once a year. I will find you when he does. Here, for the gasoline. And for the photograph, nothing. A photograph I cannot price.']]}],
  rewards:{money:85,sympathy:2,fame:2,items:{stethoscope:1,brooch:1},opinions:{sol_adler:10},places:{joplin_jeweler:{guarded:true}},unlock:{flags:{rob_paste_done:true}}},
  medals:[{id:'quiet',text:'Kill nobody',test:'noKills'},{id:'whole',text:'Take no damage',test:'noDamage'},{id:'quick',text:'Finish inside 12 minutes',test:'time<720'}],
  news:{headline:'JEWELER CLAIMS $9,000 LOSS; INSURER UNMOVED',body:'Mr. Lucian Fenn of Joplin told police that bandits took his finest pearls. The insurance company\'s man, examining a bead left on the floor, declared it glass, and asked Mr. Fenn to call at the office at his earliest convenience.'},
  epilogue:'Lucian Fenn left for Tulsa that week. The man who bought the shop, a Mr. Clore, asked a great many questions about the insurance.' },

// ---------------------------------------------------------------- 2. OIL PAYROLL
{ id:'sm_robbery_manna', title:'Manna', kind:'side', theme:'robbery', giver:giver('moses','dallas_barber'), requires:{missions:[],flags:{},heatMax:2,afterDay:153}, date:'August 1932',
  blurb:'Kilgore\'s roads are so bad with hijackers that the oil payroll now falls out of an airplane, onto a bedsheet, beside a smudge of smoke. Moses Tate wonders what would happen if there were two bedsheets.',
  setup:{hour:14.5,weather:'clear'},
  stages:[
   {type:'dialogue',with:'moses',objective:'Sit down in Moses Tate\'s chair',spawn:[who('moses',In('dallas_barber',0,-2),{behavior:'work'})],lines:[
     ['moses','Keep your head still, Mr. Barrow. I talk, the scissors talk, nobody hears either one.',{any:'Keep your head still. I talk, the scissors talk, nobody hears either one.',st_clair:'I do not often have a lady in this chair, madam. Keep your head still. I talk, the scissors talk, nobody hears either one.'}],
     ['moses','My nephew Calvin roughnecks for Jack Rusk. Rusk is scared of the roads, so his payroll flies. The pilot looks for a white cross on the ground and smoke beside it. Drops the sack and goes home.'],
     ['clyde','And if a fella had his own cross?',{any:'And if somebody had a cross of their own?'}],
     ['moses','I would not know. I would only say that Calvin has not been paid in five weeks, and that sack has dropped every Friday. A man could wonder what is in it.'],
     ['bonnie','You want us to rob it, or look in it?',{any:true}],['moses','I want somebody to open it who is not Jack Rusk. Tilt your chin.']]},
   {type:'goto',at:'love_field',radius:14,objective:'Learn today\'s drop signal at Love Field',spawn:[who('wes','love_field',{behavior:'work'})]},
   {type:'dialogue',with:'wes',lines:[
     ['wes','Help you folks? Rides are a dollar. Landings are free, so far.'],['bonnie','We just love to watch them go up. Is it hard, finding your way?',{any:true,nelson:'Must be hard, finding your way. ...What? I\'m being NICE.'}],
     ['wes','Railroad tracks and prayer. Today I\'m a delivery boy: two smokes, white cross, southeast of the lake. I let go and I don\'t look back. I dust crops the rest of the week. Crops tip better.',{any:true}]]},
   {type:'collect',keys:['sheet_0','sheet_1'],objective:'Take two bedsheets from the line at the White Rock boathouse',checkpoint:true,failIf:[{kills:1}],
     spawn:[pick('sheet_0','dress_cloth',at('white_rock',30,20),'Bedsheet'),pick('sheet_1','dress_cloth',at('white_rock',34,20),'Bedsheet')],
     say:[['clyde','Robbing a payroll with some lady\'s laundry.',{any:true,blanche:'I don\'t like taking a woman\'s sheets. I know what it is to iron one.'}],['bonnie','I\'ll leave her a dollar. That\'s more than the sheets.',{any:'Leave her a dollar. That\'s more than the sheets.',ma_barker:'We\'ll leave her two dollars. That\'s good percale.',if:{party:2}}]]},
  {type:'goto',at:field(0,-14),radius:16,checkpoint:true,objective:'Take the sheets to the bare ground between the lake and the oil field'},
  {type:'interact',timeLimit:45,onFail:{flags:{rob_manna_late:true}},at:field(0,0),prompt:'Lay out the white cross',hold:3,objective:'It is ten to four. Lay a false cross short of the oil field',checkpoint:true,say:[['clyde','Tails into the wind, he said. Or was it heads?',{any:true,kelly:'Tails into the wind. I took a course in this. Or was it heads?'}],['bonnie','It\'s a cross, Clyde. It hasn\'t got a head.',{any:'It\'s a cross. It hasn\'t got a head.',bonnie:'It\'s a cross, {other}. It hasn\'t got a head.',if:{party:2}}]]},
  {type:'interact',at:field(34,8),prompt:'Light the smudge fire',hold:2,timeLimit:30,objective:'That is his engine. Light the first smoke',onFail:{flags:{rob_manna_late:true}}},
  {type:'interact',at:field(-34,10),prompt:'Light the smudge fire',hold:2,timeLimit:26,objective:'Two smokes, he said. Light the second, on the other side',onFail:{flags:{rob_manna_late:true}}},
  jump('overhead','rob_manna_late'),
   {type:'cutscene',title:'Friday, four o\'clock',shots:[
     {cam:{at:field(0,0),from:[14,2.2,18],look:field(0,0),fov:38,move:[-3,.6,0]},dur:4.5,lines:[['bonnie','There. Hear him?',{any:true}]]},
     {cam:{at:field(0,0),from:[-6,28,30],look:field(0,0),fov:46,move:[0,-6,-8]},dur:4.5,lines:[['clyde','Come on, crop man. Come on. Let it go.',{any:true,nelson:'Come on, crop guy. Drop it. DROP it.',if:{party:2}}]]}]},
  {type:'collect',keys:['sack'],timeLimit:40,objective:'He has thrown it wide, and men are running for it from the oil field. Get there first',music:'chase',onFail:{flags:{rob_manna_beaten:true}},
    spawn:[pick('sack','satchel',field(88,52),'Payroll sack'),ped('calvin','worker','Calvin Tate',field(170,100),{resident:'calvin_tate',essential:true,behavior:'follow'}),ped('crew','worker','Roughneck',field(178,106),{count:4,spread:5,behavior:'follow'})],
    say:L(`crew_0: That's ours! That's our Friday!
clyde: Weighs right. Weighs just fine.
> any
> st_clair: It weighs right. That's twenties, or it's a very good liar.`)},
  jump('opened','rob_manna_beaten'),
  {type:'dialogue',objective:'Open the sack',lines:[
     ['bonnie','Clyde. It\'s newspaper. It\'s cut-up newspaper and a note.',{any:'It\'s newspaper. It\'s cut-up newspaper and a note.',bonnie:'{other}. It\'s newspaper. It\'s cut-up newspaper and a note.',kelly:'It\'s newspaper! It\'s cut-up... that\'s ME! That\'s my Sunday piece! He\'s cut me in half!'}],['clyde','Read it.',{any:true,if:{party:2}}],['bonnie','"Boys, hold on one more Friday, the well is good for it. Your friend, Jack Rusk."',{any:true}],
     ['calvin','That\'s our smoke. That\'s not our field, but that\'s our smoke. Who are you two?',{any:'That\'s our smoke. That\'s not our field, but that\'s our smoke. Who the heck are you?'}]]},
   {type:'choice',prompt:'Five unpaid roughnecks have you standing over their payroll.',options:[
     {id:'truth',text:'Hand Calvin the note',goto:'truth',effects:{sympathy:2}},
     {id:'bluff',text:'"Company paymasters. Stand back, boys"',goto:'bluff'}]},
   label('bluff'),
   {type:'survive',seconds:25,objective:'They do not believe you. Stay on your feet, and do not shoot',music:'tension',failIf:[{dead:'calvin'},{kills:1}],say:[['crew_0','Paymasters! Five weeks we been waiting to meet you!'],['bonnie','Clyde, I told you that was a bad idea.',{any:'{other}, that "paymasters" business was a bad idea.',bonnie:'{other}, I told you that was a bad idea.',if:{party:2}}]]},
   {type:'dialogue',with:'calvin',lines:[['calvin','Enough! Look at the sack, fellas. They been cheated same as us.'],['clyde','That\'s the first true thing anybody\'s said today.',{any:true,floyd:'That\'s so. Same as you.'}]]},
  jump('calvin_tells'),
  label('overhead'),
  {type:'goto',at:'kilgore_field',radius:22,inVehicle:true,timeLimit:220,checkpoint:true,music:'chase',objective:'He has flown straight over you, waving. Follow the airplane to the real cross',
    spawn:[ped('calvin','worker','Calvin Tate',F('kilgore_field',5,6),{resident:'calvin_tate',essential:true}),ped('crew','worker','Roughneck',F('kilgore_field',9,8),{count:4,spread:5,behavior:'sit'})],
    say:L(`bonnie: He waved. He's a nice man. I could shoot him.
> any
> nelson: He WAVED at me. I'll wave at him.`)},
  label('opened'),
  {type:'dialogue',with:'calvin',lines:L(`calvin: You want to rob us? Get in line. Go on, it's open. Help yourself.
crew_0: It's newspaper. It ain't even all from the one week.
calvin: "Boys, hold on one more Friday, the well is good for it. Your friend, Jack Rusk." He wrote that one in July, too.
bonnie: Your uncle Moses worries about you.
> any
calvin: Uncle Moses sent bank robbers? He must be real worried.`)},
  jump('calvin_tells'),
   label('truth'),
   {type:'dialogue',with:'calvin',lines:[['calvin','"One more Friday." He wrote that one in July, too.'],['bonnie','Your uncle Moses worries about you.',{any:true}],['calvin','Uncle Moses sent bank robbers? He must be real worried.']]},
   label('calvin_tells'),
   {type:'goto',at:'kilgore_saloon',radius:9,onFoot:true,checkpoint:true,objective:'Rusk is in the back room of the Boomtown Dance Hall. Find him',music:'speakeasy',
     spawn:[who('rusk',In('kilgore_saloon',2,-6),{behavior:'sit',essential:true}),ped('calvin','worker','Calvin Tate',F('kilgore_saloon',3,3),{resident:'calvin_tate',essential:true}),ped('crew','worker','Roughneck',F('kilgore_saloon',6,3),{count:4,spread:4}),ped('rusk_man','gangster','Rusk\'s man',In('kilgore_saloon',-3,-4),{behavior:'guard',weapon:'revolver',faction:'guard'})],
     say:[['calvin','He draws the money at noon, sends paper up in the plane, and sits down to cards with it. Everybody in the back room knows. Nobody at the well does.']]},
   {type:'dialogue',with:'rusk',lines:[
     ['rusk','Sit, sit! Always room for fresh money. That pile? That\'s not payroll, friend, that\'s capital. I\'m one good hand from a second well.'],
     ['clyde','And if it\'s a bad hand?',{any:true,st_clair:'And when it\'s a bad hand, Mr. Rusk? Who loses?'}],['rusk','Never happened yet two weeks running! Well. Five.'],['bonnie','Deal us in, Mr. Rusk. We\'ve got a sack here says we\'re good for it.',{any:'Deal us in, Mr. Rusk. There\'s a sack here says we\'re good for it.',dillinger:'Deal me in, Mr. Rusk. I\'ve a sack here says I\'m good for it.'}]]},
  {type:'choice',prompt:'Five weeks of wages are stacked by Jack Rusk\'s elbow. Two hundred people are dancing on the other side of the door.',checkpoint:true,options:[
    {id:'cards',text:'Play him for it',goto:'cards'},
    {id:'crew',text:'Open the alley door, and let five unpaid men come in and look at it',goto:'crew',effects:{flags:{rob_rusk_brawl:true}}}]},
  label('cards'),
   {onFail:{flags:{sm_robbery_manna_lost_poker:true}},type:'minigame',game:'poker',opts:{stake:40,opponents:['Jack Rusk','Tool-pusher','Lease man'],target:'bust'},objective:'Win the payroll off Jack Rusk',checkpoint:true},
  jump('busted','sm_robbery_manna_lost_poker'),
  jump('won'),
  label('busted'),
  {type:'dialogue',with:'rusk',lines:L(`rusk: Oh, that's a cruel river. Well! Sleep well. Watch the step.
calvin: Mr. Rusk? That's my July you're stacking.
rusk: Now, Calvin. Who let you in from the field?`)},
  label('crew'),
  {type:'eliminate',keys:['rusk_man','floor_0','floor_1','floor_2'],checkpoint:true,music:'speakeasy',objective:'Fists only, there are people dancing. Put Rusk\'s men on the floor',failIf:[{kills:1}],
    spawn:[ped('floor','gangster','Dance hall bouncer',In('kilgore_saloon',0,2),{count:3,spread:5,behavior:'hostile',weapon:'fists',faction:'criminal'}),ped('crew','worker','Roughneck',In('kilgore_saloon',-2,-1),{count:4,spread:4,behavior:'follow',faction:'gang'})],
    say:L(`Bandleader: Keep playing! Whatever happens, keep playing! Take it FASTER!
crew_1: That's for June!
crew_2: That's for the newspaper! I read that Dispatch already!`)},
  {type:'collect',keys:['pot'],objective:'Take the money off the table',spawn:[pick('pot','bank_sack',In('kilgore_saloon',2,-5),'Five weeks of wages')],say:L(`rusk: That's capital! You can't just carry off a man's CAPITAL!
calvin: It's got my name on it, Mr. Rusk. Every Friday.`)},
  label('won'),
   {type:'choice',prompt:'Five weeks of wages, got back fair, more or less.',options:[
     {id:'pay',text:'Take it to the men at the well',goto:'pay',effects:{opinions:{moses_tate:20,jack_rusk:-15},flags:{rob_crew_paid:true},sympathy:8,money:40}},
     {id:'keep',text:'Cards are cards. Keep it',goto:'keep',effects:{opinions:{moses_tate:-15,jack_rusk:-25},places:{kilgore_saloon:{guarded:true}},flags:{rob_crew_stiffed:true},money:260,sympathy:-7}}]},
   label('pay'),
   {type:'interact',at:'kilgore_field',prompt:'Pay the crew',hold:3,objective:'Hand out the wages at the Kilgore field',spawn:[ped('line','worker','Roughneck',F('kilgore_field',4,5),{count:5,spread:6})],
     say:[['line_0','Is that... that\'s money. That\'s real money.'],['line_1','Who do we say it was from?'],['bonnie','Say it fell out of the sky.',{any:true,floyd:'Tell them it fell out of the sky. It did, near enough.'}]]},
   jump('close'),
   label('keep'),
   {type:'sneak',at:R('kilgore_saloon',34,4),radius:7,onFoot:true,detectors:['kil_sheriff'],music:'tension',objective:'Rusk has called the law on his own card game, so the law has come, and is arresting everybody who is holding cards. Put yours down. Carry the pot out under the waitress\'s tray cloth',failIf:[{detected:true}],onFail:{heat:1.5,flags:{rob_pot_seen:true}},
     spawn:[ped('kil_sheriff','deputy','Oil field constable',F('kilgore_saloon',3,4),{essential:true,behavior:'guard'})],say:[['rusk','They cleaned me! Constable! That was payroll!'],['kil_sheriff','Payroll, on a card table. Sit down, Mr. Rusk. I want to hear all of that again, slower.'],['clyde','NOW it\'s payroll.',{any:true,st_clair:'NOW he calls it payroll.'}]]},
   label('close'),
   {type:'goto',at:'dallas_barber',radius:8,objective:'Tell Moses what was in the sack'},
   ...recall('manna_end','rob_crew_paid',
     {with:'moses',spawn:[who('moses',In('dallas_barber',0,-2))],lines:[['moses','Calvin telephoned. First time he ever did that sober. He said a lady paid him to the penny and spelled his name right.',{any:'Calvin telephoned. First time he ever did that sober. He said somebody paid him to the penny and spelled his name right.'}],['moses','You will not pay for a haircut in this chair again. Sit down. You look terrible.']]},
     {with:'moses',spawn:[who('moses',In('dallas_barber',0,-2))],lines:[['moses','So it was newspaper. And then it was cards. And then it was yours.'],['moses','That will be thirty-five cents for the haircut, Mr. Barrow. Everybody pays what they owe in here.',{any:'That will be thirty-five cents for the haircut. Everybody pays what they owe in here.'}]]})],
  rewards:{money:60,sympathy:0,fame:3,items:{jerrycan:1},unlock:{flags:{rob_manna_done:true,rob_wes_met:true}}},
  medals:[{id:'clean',text:'Kill nobody',test:'noKills'},{id:'whole',text:'Take no damage',test:'noDamage'},{id:'quick',text:'Finish inside 14 minutes',test:'time<840'}],
  news:{headline:'OIL MAN\'S PAYROLL WAS NEWSPAPER',body:'Laborers at the Kilgore field say wages dropped by airplane these five weeks were nothing but clippings of this very journal. Mr. Jack Rusk calls it "a bookkeeping delay". The Dispatch thanks him for his subscription.'},
  epilogue:'Rusk\'s second well came in that October. He named it Bedsheet Number One and told everybody it was his own idea.' },

// ---------------------------------------------------------------- 3. MINE PAYROLL
{ id:'sm_robbery_payday', title:'Payday, Less Deductions', kind:'side', theme:'robbery', giver:giver('stan','joplin_saloon'), requires:{missions:[],flags:{},heatMax:1,afterDay:184}, date:'September 1932',
  blurb:'Every Friday the Miners State Bank sends dollars up the hill. Every Friday the men are paid in company paper. Big Stan Kowalski wants to know where the dollars get off.',
  setup:{hour:9,weather:'cloudy',weapons:{dynamite:2}},
  stages:[
   {type:'dialogue',with:'stan',objective:'Talk to Big Stan at the House of Lords',spawn:[who('stan',In('joplin_saloon',0,2)),who('ruby',In('joplin_saloon',2,-5),{behavior:'work'})],lines:[
     ['stan','Look. Company scrip. One dollar, it says. At company store it buys sixty cents of beans. At church plate, it buys nothing. I tried.'],
     ['ruby','I take it at eighty. Don\'t tell anyone I\'m soft.'],
     ['stan','The bank sends dollars. I see the car. Virgil Odom, paymaster, sits on the box like a hen. At the mine he opens the box, and is paper. So I am a simple man. I ask, where does hen lay the egg?'],
     ['clyde','You want us to take the payroll.',{any:true,dillinger:'You\'re asking me to hold up a payroll, Stan? I thought you\'d never ask.'}],['stan','I want to be paid. You do the taking. Two sticks from the powder house, in case a door is shy.']]},
   {type:'goto',at:'joplin_bank',radius:35,inVehicle:true,objective:'Wait near the Miners State Bank, in a car',checkpoint:true,
     spawn:[ped('stroud','banker','Virgil Odom',F('joplin_bank',4,3),{essential:true}),parked('paycar','bank_car','joplin_bank',0,{driver:'stroud',locked:true})],
     say:[['bonnie','That him? He\'s got a cushion for the money and none for himself.',{any:true}]]},
   {type:'follow',key:'paycar',path:['joplin_station','commerce_mine'],min:18,max:130,objective:'Follow the payroll car. Not too close',checkpoint:true,onFail:{flags:{rob_payday_loud:true}},
     say:[['clyde','He\'s slowing at the depot. Side door. Half a minute. Now who mails a payroll?',{any:true,dillinger:'He\'s slowing at the depot. Side door. Half a minute. Nobody mails a payroll.'}],['bonnie','Nobody. He\'s getting rid of the guard. Whatever he does next, he does alone.',{any:'He\'s getting rid of the guard. Whatever he does next, he does alone.'}]]},
  jump('barred','rob_payday_loud'),
   {type:'sneak',at:F('commerce_mine',22,6),detectors:['mineguard_0','mineguard_1'],objective:'Get to the pay shack behind the headframe unseen',checkpoint:true,failIf:[{detected:true}],onFail:{flags:{rob_payday_loud:true},heat:1},music:'tension',
     spawn:[ped('mineguard','guard','Company guard',F('commerce_mine',0,5),{count:2,spread:9,behavior:'guard',weapon:'shotgun',faction:'guard'})],say:[['clyde','Shotguns. For a hill full of men with no money.',{any:true,floyd:'Shotguns. For a hill full of folks with no money. I seen that before.'}]]},
  jump('barred','rob_payday_loud'),
  jump('odom'),
  label('barred'),
  {type:'eliminate',keys:['mineguard_0','mineguard_1'],checkpoint:true,music:'shootout',objective:'Mr. Odom has seen you, and barred himself in the pay shack. Put down his guards',
    spawn:[ped('mineguard','guard','Company guard',F('commerce_mine',14,6),{count:2,spread:7,behavior:'hostile',weapon:'shotgun',faction:'guard'})],say:L(`mineguard_0: That's the car! That's the one that's been behind him since the bank!`)},
  {type:'destroy',keys:['shack_door'],objective:'Get into the pay shack. The door is company work, and will not take much',spawn:[{key:'shack_door',type:'prop',prop:'crate',at:F('commerce_mine',22,6)}]},
  label('odom'),
  {type:'hold_up',key:'stroud',checkpoint:true,objective:'Ask Mr. Odom where the dollars go',failIf:[{dead:'stroud'}],spawn:[ped('stroud','banker','Virgil Odom',F('commerce_mine',22,4),{essential:true})],say:[
     ['bonnie','Morning, Mr. Odom. We\'re from the deductions department.',{any:true,dillinger:'Morning, Mr. Odom. Deductions department.',st_clair:'Good morning, Mr. Odom. I\'m from the deductions department.'}],['stroud','I only carry it! Superintendent Kell has a cage down the Number Four drift. The old workings. It goes out the quarry side at night. I keep a list, every dollar, I keep a list!'],
     ['clyde','What for?',{any:true,nelson:'What\'s the list for?'}],['stroud','In case somebody ever asked. Nobody ever asked.']]},
   {type:'interact',at:deep(B('commerce_mine',-6,2),'mine'),prompt:'Go down the Number Four drift',hold:2,objective:'Find the mouth of the Number Four drift',checkpoint:true,say:[['clyde','Lamp first, me second, you third.',{any:'Lamp first, then me, then you.',dillinger:'Lamp first, me second, and don\'t anybody whistle.',if:{party:2}}],['bonnie','And who\'s fourth?',{any:'And who\'s behind you?',if:{party:2}}],['clyde','That\'s what bothers me about mines.',{any:'That\'s what bothers people about mines.',kelly:'I\'d like not to be last. Or first.',if:{party:2}}]]},
   {type:'plant',item:'dynamite',at:deep(B('commerce_mine',-10,4),'mine'),fuse:9,objective:'Blow the lock off Kell\'s cage and stand well back'},
   {type:'dialogue',with:'leo',objective:'Somebody was sitting beside the cage',spawn:[ped('leo','worker','Leo Marsh',deep(B('commerce_mine',-16,6),'mine'),{behavior:'surrender',essential:true}),
       ...[0,1,2].map(i=>pick('cash_'+i,'silver_coins',deep(B('commerce_mine',-9-i*2,5),'mine'),'Sack of wages'))],lines:[
     ['leo','Don\'t shoot! I got a lamp and a sandwich, that\'s all I got!'],['clyde','You\'re union. You were at the bar this morning. You held the hat for the strike fund.',{any:true}],
     ['leo','I\'m the treasurer. I\'m Stan\'s treasurer. Kell gives me nine dollars a week to sit by this cage and nine to tell him what Stan says at supper.'],
     ['leo','My girl is in the sanatorium at Mount Vernon. It\'s eighteen dollars a week. You can do the sum. I did it every night for a year and it only ever comes out one way.']]},
  {type:'collect',keys:['cash_0','cash_1'],checkpoint:true,music:'shootout',heat:1,objective:'The whole hill heard that. Get the first two sacks while somebody holds the drift',
    spawn:[ped('drift','guard','Company guard',deep(B('commerce_mine',-2,1),'mine'),{count:3,spread:3,behavior:'hostile',weapon:'revolver',faction:'guard'})],
    say:L(`Company guard: Lamps out! They can't find the way back up without a lamp!
leo: I can. I've sat here a year. I could walk it asleep, and I have.`)},
   {type:'choice',prompt:'Leo Marsh has sold his friends for the price of a hospital bed. He also knows another way out. Stan will ask who was down here.',options:[
     {id:'cover',text:'Nobody was. "Carry that third sack, Leo"',goto:'cover',effects:{opinions:{stan_kowalski:10},flags:{rob_leo_covered:true},sympathy:4}},
     {id:'name',text:'Stan has a right to know',goto:'named',effects:{flags:{rob_leo_named:true}}}]},
   label('named'),
   {type:'chase',key:'leo',distance:5,path:[F('commerce_mine',30,14),F('commerce_mine',60,40)],objective:'Leo has run for it with the third sack. Catch him',failIf:[{dead:'leo'}],say:[['leo','Tell him I\'m sorry! No, don\'t tell him anything!']]},
  jump('sack3'),
  label('cover'),
  {type:'collect',keys:['cash_2'],objective:'Take the third sack'},
  {type:'follow',key:'leo',path:[deep(B('commerce_mine',-26,10),'mine'),deep(B('commerce_mine',-44,18),'mine'),deep(B('commerce_mine',-66,24),'mine')],min:2,max:28,checkpoint:true,music:'tension',objective:'Lamps out. Follow Leo through the old workings, and hold on to the one in front',
    say:L(`leo: Mind the left. There isn't one.
clyde: How do you know where you're going?
> any
leo: Timber's got a different smell every forty foot. My girl thinks I'm making that up.
leo: This is as far as I come. There's daylight round the bend, and there'll be folks I know in it. You needn't say thank you to nobody.`)},
  {type:'hold_up',key:'kell',teleport:F('joplin_quarry',-18,10),checkpoint:true,objective:'There is a man waiting at the quarry mouth with a truck and an empty trunk. Good afternoon, Superintendent',failIf:[{dead:'kell'}],
    spawn:[ped('kell','banker','Superintendent Amory Kell',F('joplin_quarry',-12,8),{essential:true}),parked('kelltruck','truck_flatbed','joplin_quarry',14),who('stan','joplin_quarry'),ped('miners','worker','Miner',F('joplin_quarry',8,8),{count:7,spread:7})],
    say:L(`kell: You're early. Put it in the trunk. ...You're not Leo.
bonnie: No, sir. We're payday.
> any
> dillinger: No, sir. I'm payday.
kell: Whatever Kowalski is giving you, I can...
clyde: He's giving us an audience. Look behind you.
> any`)},
  {type:'interact',key:'kell',prompt:'Hand him the first sack, and a list',hold:4,checkpoint:true,objective:'Forty men have come over the hill with their scrip in their hands. Make the superintendent pay them himself',
    say:L(`stan: One at a time! Hats on! Today the superintendent pays you in person!
kell: Dolan. Nineteen dollars. Hruska. Twenty-two and... twenty-two dollars.
miners_0: Say "thank you, Mr. Hruska."
kell: ...Thank you, Mr. Hruska.
miners_1: Would you count mine again? Slower. I just like it.`)},
  jump('paid'),
  label('sack3'),
  {type:'collect',keys:['cash_2'],objective:'Take the third sack'},
   {type:'lose',key:'goon_car',distance:190,heat:1,music:'chase',objective:'Company guards, in the company car. It has a company radiator. Shake them on the hill',checkpoint:true,
     spawn:[ped('goon','guard','Company guard',F('commerce_mine',-14,12),{count:2,spread:6,behavior:'hostile',weapon:'shotgun',faction:'guard'}),ped('goon_drv','guard','Company guard at the wheel',R('commerce_mine',30,4),{behavior:'drive',faction:'guard'}),parked('goon_car','ford_model_a','commerce_mine',30,{driver:'goon_drv'})],
     say:[['clyde','No police. Maddox won\'t come. Kell pays him in scrip, too.',{any:true,nelson:'No cops. Maddox won\'t come. They pay him in the same funny money.'}]]},
   {type:'deliver',item:'silver_coins',at:'joplin_quarry',objective:'Bring the wages to Stan at the Reddings Mill quarry',checkpoint:true,spawn:[who('stan','joplin_quarry'),ped('miners','worker','Miner',F('joplin_quarry',8,8),{count:5,spread:7})]},
  label('paid'),
   ...recall('payday_end','rob_leo_covered',
     {with:'stan',lines:[['stan','Three sacks. Is every man, every week. Look at them. They are holding it up to the light.'],['stan','Who was at the cage?'],['clyde','Nobody.',{any:true,dillinger:'Nobody I knew, Stan.'}],
       ['stan','Nobody wears a size twelve boot with a split heel. It goes in front of yours all the way out of that hill. I mended that boot.'],['stan','So. Nobody will come to my house for supper on Sunday, and nobody will tell me about it himself. Thank you.']]},
     {with:'stan',lines:[['stan','Leo. He was best man for me. He held my hat.'],['bonnie','His little girl is sick, Mr. Kowalski.',{any:true,blanche:'His little girl is sick, Mr. Kowalski.'}],
       ['stan','I know she is sick. We take up collection for her every month. Leo counts it.'],['stan','Take your share. We are paid, all of us. I thought it would feel like more.']]})],
  rewards:{money:110,sympathy:4,fame:4,items:{flashlight:1},opinions:{stan_kowalski:15,ruby_lamar:5},places:{commerce_mine:{guarded:true},joplin_saloon:{priceFactor:.85}},unlock:{flags:{rob_miners_paid:true}}},
  medals:[{id:'nokill',text:'Kill nobody underground or above it',test:'noKills'},{id:'whole',text:'Take no damage',test:'noDamage'},{id:'car',text:'Bring the car home over 70%',test:'vehicleHealth>70'}],
  news:{headline:'MINE PAID MEN IN PAPER; DOLLARS FOUND IN DISUSED TUNNEL',body:'An explosion at the lead and zinc mine near Joplin has uncovered an iron cage in the Number Four drift. Paymaster V. Odom has given the county a list, in his own hand, of every dollar that went into it. Superintendent Amory Kell is away on business.'},
  epilogue:'Superintendent Kell did not come back. The company sent a Mr. Harker instead, who had never heard of any tunnel. Stan keeps one scrip note in his hat to remind himself.' },

// ---------------------------------------------------------------- 4. STORE
{ id:'sm_robbery_yoder', title:'Please Rob Us Quietly', kind:'side', theme:'robbery', giver:giver('hattie','boise_church'), requires:{missions:[],flags:{},heatMax:1,afterDay:245}, date:'November 1932',
  blurb:'Hattie Yoder is waiting behind the tabernacle with a favor to ask. She would like her own store robbed by four o\'clock, by somebody polite.',
  setup:{hour:14,weather:'cloudy'},
  stages:[
   {type:'dialogue',with:'hattie',objective:'Hear what Hattie Yoder wants',spawn:[who('hattie','boise_church')],lines:[
     ['hattie','You\'re the pair from the newspaper. Good. Stand up straight, I haven\'t long.',{any:'You\'ll be the ones from the newspaper. Good. Stand up straight, I haven\'t long.'}],
     ['hattie','There\'s two hundred and twelve dollars in our safe. Tomorrow Silas Crane comes for it, and the store after. Clem means to hand it over with a receipt. My husband would thank the hangman for the rope.'],
     ['bonnie','You want us to steal it from you.',{any:true,floyd:'You\'re asking me to rob you, ma\'am. Me. So the bank can\'t.'}],['hattie','I want it to be gone. You may keep fifty. I shall find the rest behind the hymnals on Sunday, by the grace of God.'],
     ['hattie','And you won\'t frighten him. Clem has a heart. The doctor drew me a picture of it. It\'s not a good picture.'],['clyde','Ma\'am, we never been booked before.',{any:'Ma\'am, nobody\'s ever been booked before.',clyde:'Ma\'am, we never been booked before.',dillinger:'Ma\'am, I\'ve never been asked nicely.',kelly:'Ma\'am, do you know, this is my first BOOKING.'}]]},
   {type:'goto',at:'boise_store',radius:7,onFoot:true,weather:'duststorm',objective:'Go to the Cimarron Mercantile. Mind the sky',music:'tension',spawn:[who('clem',In('boise_store',0,-3),{behavior:'work',health:60})],
     say:[['bonnie','Look north. That isn\'t weather. That\'s the ground standing up.',{any:true}],['clyde','Well, there won\'t be witnesses.',{any:true,dillinger:'Well. No witnesses.',if:{party:2}}]]},
   {type:'hold_up',key:'clem',checkpoint:true,objective:'Rob Clem Yoder. Gently',failIf:[{dead:'clem'}],say:[
     ['clyde','Afternoon, sir. This is a... well, it\'s a robbery. Whenever you\'re ready.',{any:true,dillinger:'Afternoon, sir. Now, this is a robbery, and I don\'t want you to worry about a thing. Whenever you\'re ready.',nelson:'Hands... no. Afternoon. It\'s a robbery. PLEASE.',kelly:'Good afternoon! This is... you may recognise... it\'s a robbery. Take your time.',ma_barker:'Good afternoon, dear. I\'m afraid that it\'s a robbery. Sit down. Have you eaten?'}],['clem','Oh, thank heaven. You\'re early. He said four o\'clock.'],['bonnie','Who said?',{any:true}]]},
   {type:'dialogue',with:'clem',lines:[
     ['clem','Mr. Rooker, out at the fairground. I paid him ten dollars to come and rob us, so Crane can\'t have it. You mustn\'t tell Hattie. She thinks I\'d just hand it over.'],
     ['bonnie','Oh, my Lord.',{any:true}],['clyde','Mr. Yoder, how many fellas has this Rooker got?',{any:'Mr. Yoder, how many men has this Rooker got?'}],['clem','He seemed very keen. He asked where we sleep.'],
     ['bonnie','Open the safe, honey.',{any:'Open the safe, Mr. Yoder.',ma_barker:'Open the safe, dear.'}],['clem','It\'s Hattie\'s birthday. I\'ve... it\'s in the spring? She\'ll be so cross.']]},
   {type:'minigame',game:'safecrack',opts:{difficulty:1,label:'Mercantile safe'},objective:'Open the safe, since Clem cannot remember his wife\'s birthday',say:[['clem','Might be April. There were lilacs. Or that was the funeral.']]},
   {type:'defend',key:'clem',seconds:80,checkpoint:true,music:'shootout',objective:'Rooker\'s men are here for the ten dollars, the safe and the Yoders. Keep Clem alive',failIf:[{dead:'clem'}],
     waves:[{delay:2,spawn:[ped('rook_a','drifter','Fairground tough',F('boise_store',16,4),{count:2,spread:4,behavior:'hostile',weapon:'bat',faction:'criminal'})]},
            {delay:28,spawn:[ped('rook_b','gangster','Fairground tough',F('boise_store',-16,4),{count:2,spread:4,behavior:'hostile',weapon:'revolver',faction:'criminal'})]},
            {delay:52,spawn:[ped('rooker','gangster','Dell Rooker',F('boise_store',4,12),{behavior:'hostile',weapon:'shotgun',faction:'criminal',health:140})]}],
     say:[['clem','That\'s him! That\'s the gentleman!'],['clyde','That\'s no gentleman. Get behind the flour!',{any:true,ma_barker:'That\'s no gentleman! Get behind that flour, and stay there!'}]]},
   {type:'enter',vehicle:'any',objective:'Clem is gray and holding his arm. Get to a car',say:[['clem','I\'ll just sit down a minute. Would you mind the till?'],['bonnie','Clyde, his lips are blue. There\'s a nurse out at the relief camp.',{any:'His lips are blue. There\'s a nurse out at the relief camp.',bonnie:'{other}, his lips are blue. There\'s a nurse out at the relief camp.',blanche:'Look at his lips. They\'re blue. Sit him up, loosen that collar. There\'s a nurse out at the relief camp.'}]],
     spawn:[parked('yoder_truck','truck_flatbed','boise_store',12)]},
   {type:'escort',key:'clem',at:'relief_camp',timeLimit:240,checkpoint:true,objective:'Drive Clem through the storm to Nurse Hadley at the relief camp',failIf:[{dead:'clem'}],spawn:[who('june','relief_camp',{behavior:'work'})],
     say:[['clyde','I can\'t see the hood.',{any:true,nelson:'I can\'t see the HOOD!'}],['bonnie','Follow the fence. When there isn\'t a fence, follow where it was.',{any:true,floyd:'Follow the fence. Where there ain\'t any fence, follow where it was.'}],['clem','April the ninth. I knew I had it. April the ninth.']]},
   {type:'dialogue',with:'june',spawn:[who('hattie',F('relief_camp',4,3))],lines:[
     ['june','Pulse a hundred and forty, thin as string. Digitalis, blanket, quiet. He\'ll do. Nineteen today with dust in the lungs and one with a sense of timing.'],
     ['hattie','Clem Yoder! You hired bandits?'],['clem','You hired bandits?'],['hattie','Mine were better.'],['clem','Yes, dear. They were very civil.']]},
   {type:'choice',prompt:'The Yoders\' two hundred and twelve dollars are in your coat.',options:[
     {id:'all',text:'Give back every dollar',effects:{opinions:{hattie_yoder:18,clem_yoder:18},places:{boise_store:{priceFactor:.75}},flags:{rob_yoder_friend:true},sympathy:8}},
     {id:'fee',text:'Keep the fifty, as agreed',effects:{opinions:{hattie_yoder:18,clem_yoder:18},places:{boise_store:{priceFactor:.75}},flags:{rob_yoder_friend:true},sympathy:4,money:50}},
     {id:'keep',text:'They asked for a robbery. Keep it all',effects:{opinions:{hattie_yoder:-35,clem_yoder:-10},places:{boise_store:{priceFactor:1.3,guarded:true}},flags:{rob_yoder_cheated:true},sympathy:-12,money:212}}]},
   ...recall('yoder_end','rob_yoder_friend',
     {with:'hattie',lines:[['hattie','You\'ll come to the back door from now on, and you\'ll wipe your feet. There\'s always coffee. We tell people it\'s chicory.'],['clem','April the ninth.'],['hattie','Yes, Clem.']]},
     {with:'hattie',lines:[['hattie','I see. Well. I did go to a robber and ask him to rob me. I suppose that was plain speaking on both sides.'],['clem','They were so civil, Hattie.']]})],
  rewards:{money:20,sympathy:2,fame:1,items:{coffee:2,groceries:1},unlock:{flags:{rob_yoder_done:true}}},
  medals:[{id:'fast',text:'Finish inside 9 minutes',test:'time<540'},{id:'whole',text:'Take no damage',test:'noDamage'},{id:'aim',text:'Accuracy over 60%',test:'accuracy>60'}],
  news:{headline:'MERCANTILE ROBBED TWICE IN ONE HOUR',body:'The Cimarron Mercantile at Boise City was held up on two occasions Friday during the dust storm. Mr. and Mrs. Yoder describe the first party as "very civil" and the second as "from the fairground". Mr. Silas Crane of the Cimarron State Bank is said to be displeased with both.'},
  epilogue:'The Mercantile hung a new sign in the window that winter: NO SOLICITORS, NO CREDIT, NO ROOKERS.' },

// ---------------------------------------------------------------- 5. MANSION (chain 2)
{ id:'sm_robbery_coat', title:'The Wrong Coat', kind:'side', theme:'robbery', giver:giver('lila','dallas_jazz'), requires:{missions:['sm_robbery_paste'],flags:{},heatMax:1,afterDay:290}, date:'New Year\'s Eve, 1932',
  blurb:'Harlan Whitlock is giving a New Year\'s ball while his depositors queue for soup. Lila Fontaine is singing, Marco Bellini is cooking, and Sol Adler\'s pearls are somewhere upstairs.',
  setup:{hour:20,weather:'clear'},
  stages:[
   {type:'dialogue',with:'lila',objective:'Talk to Lila Fontaine at the Jazz Hall',spawn:[who('lila',In('dallas_jazz',0,-6))],lines:[
     ['lila','Mr. Adler says you two owe a dead woman a necklace. That\'s a verse right there, sugar.',{any:'Mr. Adler says you owe a dead woman a necklace. That\'s a verse right there, sugar.'}],
     ['lila','Whitlock\'s paying me thirty dollars to come in by his kitchen and sing out in his ballroom. The study\'s off the back stairs. Marco\'s doing the food. Nobody on Swiss Avenue ever looked at a waiter\'s face.'],
     ['clyde','How long would we have?',{any:'How long would there be?',st_clair:'And how long would you give me?'}],
     ['lila','At midnight I give them "Auld Lang Syne". There\'s a note near the end. I can hold it till somebody faints. That\'s your time.'],['bonnie','And if we\'re slow?',{any:true,kelly:'And if one were, say, a little slow?'}],['lila','Then I\'ll take it again from the top, and I\'ll be cross.']]},
   {type:'goto',at:'dallas_cafe',radius:9,objective:'Meet Marco at the cafe',spawn:[who('marco',F('dallas_cafe',2,2)),parked('catering','truck_flatbed','dallas_cafe',14)]},
   {type:'dialogue',with:'marco',checkpoint:true,lines:[
     ['marco','Two hundred cannoli. Two hundred! Four days! And he sends me two criminals to carry them.',{any:'Two hundred cannoli. Two hundred! Four days! And he sends me criminals to carry them.'}],['bonnie','I waited tables here, Marco.',{any:'Somebody here must have waited tables, Marco.',bonnie:'I waited tables here, Marco.',blanche:'I can carry a tray, Mr. Bellini.',floyd:'I\'ve carried hods, mister. I never dropped a brick.'}],['marco','You, yes, you I trust. Him? Look at his hands. Those are not the hands of cannoli.',{any:'Look at these hands. Those are not the hands of cannoli.',bonnie:'You, yes, you I trust. The rest of them? Look at the hands. Those are not the hands of cannoli.'}],
     ['marco','You drive slow. You break one shell, I telephone the police myself.']]},
   {type:'enter',vehicle:'catering',objective:'Take Marco\'s catering truck'},
   {type:'deliver',vehicle:'catering',at:'dallas_mansion',checkpoint:true,objective:'Drive the food to Swiss Avenue. Gently',failIf:[{vehicleDestroyed:'catering'},{heatAbove:1}],
     spawn:[ped('butler','man_town','Mr. Pym, butler',In('dallas_mansion',3,2),{behavior:'work'}),ped('houseguard','guard','House detective',In('dallas_mansion',-4,-3),{behavior:'guard',weapon:'revolver',faction:'guard'}),
       ped('guests','man_town','Guest',In('dallas_mansion',2,5),{count:3,spread:3}),who('lila',In('dallas_mansion',-2,4))],
     say:[['clyde','I\'ve had bullets in a car I drove less careful than this.',{any:'Whisky never got driven this careful.',clyde:'I\'ve had bullets in a car I drove less careful than this.',nelson:'I\'m doing nine miles an hour. NINE. There\'s a dog passing us.',kelly:'I\'ve run forty cases out of Memphis less gently than this.'}],['bonnie','Bullets don\'t have ricotta in them.',{any:'Whisky doesn\'t have ricotta in it.',bonnie:'Bullets don\'t have ricotta in them.',if:{party:2}}]]},
   {type:'interact',key:'butler',prompt:'Hand over the cannoli',hold:1.5,objective:'Carry the trays to the butler',disarm:true,failIf:[{kills:1}],say:[['butler','Tradesmen by the kitchen. Do not address the guests. Do not address me.'],['bonnie','Yes, sir. Happy New Year, sir.',{any:true,nelson:'Yeah. Happy New Year. SIR.',st_clair:'Good evening. Happy New Year. I should watch that sauce.'}],['butler','We shall see.']]},
  {type:'collect',keys:['glass_0','glass_1','glass_2'],disarm:true,checkpoint:true,music:'speakeasy',objective:'You are a waiter. Clear three glasses from the ballroom, and listen while you do it',failIf:[{kills:1}],
    spawn:[who('teller',In('dallas_mansion',1,6),{faction:'police',weapon:'revolver',essential:true}),ped('mrs_teller','woman_town','Mrs. Teller',In('dallas_mansion',2,7)),
      pick('glass_0','champagne',In('dallas_mansion',-4,5),'Empty glass'),pick('glass_1','champagne',In('dallas_mansion',4,3),'Empty glass'),pick('glass_2','champagne',In('dallas_mansion',1,8),'Captain Teller\'s glass')],
    say:[['lila','Good evening, Swiss Avenue! This one\'s for everybody whose money is safe. Both of you.'],...L(`Mrs. Teller: Blue silk, Roy, all the way through, not a stitch out of place. And poor Constance goes on wearing that darned old thing.
guests_0: Harlan says that the banks are perfectly sound.
guests_1: Harlan has sold the silver, dear. This fork is bending.
teller: You. With the tray. Have I ever arrested you?
clyde: No, sir.
> any
> dillinger: Not yet, sir. More champagne?
> nelson: Do I LOOK arrested?
teller: Hm. I never forget a face. I'll have it by midnight.`)]},
  {type:'sneak',at:In('dallas_mansion',-3,-5),detectors:['houseguard','teller'],disarm:true,objective:'Slip up the back stairs to the study while Captain Teller is trying to remember you',checkpoint:true,failIf:[{kills:1},{detected:true}],onFail:{flags:{rob_coat_seen:true}}},
  jump('seen','rob_coat_seen'),
  {type:'minigame',game:'safecrack',opts:{difficulty:3,label:'Whitlock\'s study safe',timeLimit:90},timeLimit:105,objective:'Open the study safe while Lila holds the note',onFail:{flags:{sm_robbery_coat_lost_safecrack:true}}},
  jump('caught','sm_robbery_coat_lost_safecrack'),
   {type:'dialogue',objective:'The safe is all but empty',spawn:[ped('constance','woman_town','Constance Whitlock',In('dallas_mansion',-1,-4),{resident:'constance_whitlock'})],lines:[
     ['clyde','Railroad timetable. A list of bond numbers. No pearls. No anything.',{any:true,st_clair:'A railroad timetable. A list of bond numbers. No pearls. He\'s liquidating.'}],['constance','He sold the silver at Thanksgiving. That\'s plate downstairs. I thought you should know before you strained yourselves.'],
     ['bonnie','Mrs. Whitlock. We can explain.',{any:true,dillinger:'Mrs. Whitlock. Well. This looks bad.'}],['constance','Please don\'t. He\'s going to run, and he is not going to tell me. I found the timetable in October.'],
  ]},
  jump('coats'),
  label('caught'),
  {type:'dialogue',with:'constance',spawn:[ped('constance','woman_town','Constance Whitlock',In('dallas_mansion',-1,-4),{resident:'constance_whitlock'})],lines:L(`constance: You are turning it the wrong way. It is his own birthday. He can never remember anybody else's.
constance: There is nothing in it. A railroad timetable. He is going to run, and he is not going to tell me.`)},
  jump('coats'),
  label('seen'),
  {type:'dialogue',with:'constance',spawn:[ped('constance','woman_town','Constance Whitlock',In('dallas_mansion',-1,-4),{resident:'constance_whitlock'}),who('teller',In('dallas_mansion',1,-3),{faction:'police',weapon:'revolver',essential:true}),ped('houseguard','guard','House detective',In('dallas_mansion',-4,-3),{behavior:'guard',weapon:'revolver',faction:'guard'})],lines:L(`teller: There! On the stairs! That waiter is no waiter.
constance: I sent for him, Captain. I want my coat. Do put that away, it is New Year's Eve, and you are standing on my train.
teller: ...Beg pardon, ma'am.
constance: (Low.) Now I have lied to a policeman for you, so you will listen to me. My husband is going to run, and he is not going to tell me. I found the timetable in October.`)},
  label('coats'),
  {type:'dialogue',with:'constance',lines:[
     ['constance','The pearls live in his traveling case, and it does not leave his hand. But I have sewn what I could into a coat. I meant it for myself. I find I would rather he was robbed.'],
     ['constance','The cloakroom. The lining tore in the spring, and I darned it. In blue. I never could match a thread.']]},
   {type:'choice',prompt:'Three fur coats hang by the cloakroom door. Which one?',options:[
     {id:'mink',text:'The mink with a perfect blue silk lining',goto:'wrong'},
     {id:'muskrat',text:'The muskrat with a gray lining, darned in blue thread',goto:'right',effects:{flags:{rob_right_coat:true},money:180}},
     {id:'fox',text:'The fox with its blue lining torn open',goto:'wrong'}]},
   label('wrong'),
   {type:'dialogue',with:'butler',onDone:{heat:1,flags:{rob_coat_blown:true}},lines:[['butler','That is Mrs. Teller\'s coat.'],['clyde','Is it?',{any:true,ma_barker:'Is it? It wants a brush.'}],['butler','Captain Teller is standing behind you.']]},
   jump('run'),
   label('right'),
   {type:'dialogue',lines:[['bonnie','Feel that hem. It rattles.',{any:true}],['clyde','She sewed the last of it in like birdshot. That lady could rob banks.',{any:true,blanche:'She\'s sewn them in with a blanket stitch, every inch and a half. I\'d like to have known her.',if:{party:2}}]]},
  {type:'sneak',at:F('dallas_mansion',2,9),detectors:['teller','houseguard'],disarm:true,timeLimit:60,checkpoint:true,music:'speakeasy',objective:'Midnight. Two hundred people are holding hands and singing. Go out through the middle of them, in the coat',failIf:[{detected:true}],onFail:{flags:{rob_coat_blown:true}},
    say:L(`lila: "Should auld acquaintance be forgot..."
guests_0: Hands, everybody! You too, waiter! It's New Year!
bonnie: Sing. Keep your chin down and sing.
> any
> blanche: I know all the verses. Nobody ever knows all the verses.
> nelson: I don't know the words. NOBODY knows the words!`)},
  jump('run','rob_coat_blown'),
  {type:'enter',vehicle:'any',checkpoint:true,objective:'Stroll to the car',spawn:[parked('getaway','packard','dallas_mansion',22)],say:L(`clyde: There's nobody chasing us.
> any
bonnie: I know. Isn't it awful? Drive slower.
> any
> if party 2`)},
  jump('home'),
  label('run'),
   {weapons:{revolver:12},type:'race',checkpoints:[R('dallas_mansion',90),'dallas_bank','dallas_theatre','dallas_garage'],laps:1,rivals:[],inVehicle:true,timeLimit:110,heat:1,music:'chase',checkpoint:true,objective:'Midnight, and every motor in Dallas is out on Commerce Street with its horn going. Get in among them before Captain Teller finds his hat, and blow yours',onFail:{heat:2},spawn:[who('teller',F('dallas_mansion',7,5),{faction:'police',weapon:'revolver',behavior:'guard',essential:true}),parked('getaway','packard','dallas_mansion',22),parked('teller_car','hudson_police','dallas_mansion',-22)],
     say:[['teller','I know that face! The waiter! Stop that waiter!',{any:true}],['clyde','Happy New Year, Captain!',{any:true,dillinger:'Happy New Year, Captain! Lovely party!',nelson:'HAPPY NEW YEAR!'}]]},
  label('home'),
   {type:'goto',at:'dallas_pawn',radius:8,objective:'See Sol at the pawn shop'},
   ...recall('coat_end','rob_right_coat',
     {with:'sol',spawn:[who('sol',In('dallas_pawn',0,-3))],lines:[['sol','Garnets, two small sapphires, a gentleman\'s ring. She has a neat hand, this Mrs. Whitlock. These I will buy, at a price that will embarrass me.'],['bonnie','He carries the pearls with him, Mr. Adler. He\'s fixing to run.',{any:true,st_clair:'He carries the pearls on him, Mr. Adler. A man only does that when he\'s leaving.'}],['sol','Then he will take a train. Men with good carpets do not drive themselves. I will ask who has bought a ticket.']]},
     {with:'sol',spawn:[who('sol',In('dallas_pawn',0,-3))],lines:[['sol','You brought me nothing, and it is a new year. Sit. Eat an orange.'],['bonnie','He carries the pearls with him, Mr. Adler. He\'s fixing to run.',{any:true}],['sol','So. That is not nothing. I will ask who has bought a ticket.']]})],
  rewards:{money:70,sympathy:2,fame:4,items:{fur_coat:1},opinions:{lila_fontaine:8,marco_bellini:8,roy_teller:-10,harlan_whitlock:-20},places:{dallas_mansion:{guarded:true}},unlock:{flags:{rob_coat_done:true}}},
  medals:[{id:'polite',text:'Kill nobody',test:'noKills'},{id:'whole',text:'Take no damage',test:'noDamage'},{id:'cannoli',text:'Finish with a car over 70%',test:'vehicleHealth>70'}],
  news:{headline:'WAITERS STILL SOUGHT AFTER WHITLOCK BALL',body:'Police wish to speak with a young man and woman who served at Mr. Harlan Whitlock\'s New Year ball and departed without their wages. Captain Teller describes the man as "shifty". Guests describe the cannoli as superb. Miss Lila Fontaine is reported to have held one note for thirty-one seconds.'},
  epilogue:'Marco Bellini took nine catering orders that week, and raised the price of cannoli.' },

// ---------------------------------------------------------------- 6. TRAIN (chain 3)
{ id:'sm_robbery_express', title:'Registered Mail', kind:'side', theme:'robbery', giver:giver('opal','dallas_paper'), requires:{missions:['sm_robbery_coat'],flags:{},heatMax:1,afterDay:360}, date:'5 March 1933',
  blurb:'Tomorrow the new President shuts every bank in America. Tonight Harlan Whitlock has a one-way ticket north and a very heavy trunk in the express car.',
  setup:{hour:19,weather:'rain'},
  stages:[
   {type:'dialogue',with:'opal',objective:'Meet Opal Reeves at the Dispatch',spawn:[who('opal',In('dallas_paper')),who('sol',In('dallas_paper',3,3))],lines:[
     ['opal','Whitlock, Harlan. Banker. One way, one trunk, no wife. Roosevelt locks every bank in the country in the morning, and when Whitlock\'s opens again it\'ll be full of moths. That\'s page one if I can prove it. Can I? No.'],
     ['sol','Miss Reeves talks quickly. I will be short. He has the case with him.'],
     ['opal','Get me his face on that platform, and get that trunk open where somebody can see in. After that I never met you, and I want an interview.'],
     ['clyde','Where\'s the train slow down?',{any:true,nelson:'Where\'s it stop? Trains stop. Where\'s this one stop?'}],['sol','Stringtown. It takes water by the dance platform. My brother-in-law missed a funeral there once.']]},
   {type:'photograph',key:'whitlock',checkpoint:true,objective:'Photograph Whitlock at Union Terminal before he boards',failIf:[{kills:1}],
     spawn:[who('whitlock',B('dallas_station',6,3),{behavior:'idle'}),ped('porter','worker','Porter',B('dallas_station',9,4),{behavior:'work'}),ped('raildick','guard','Railroad detective',B('dallas_station',-9,3),{behavior:'guard',weapon:'revolver',faction:'guard'})],
     say:[['whitlock','Careful with that trunk! It is... books. It is books.'],['porter','Yes, sir. Heavy reading.']]},
   {type:'goto',at:'stringtown_dance',radius:22,inVehicle:true,timeLimit:330,checkpoint:true,objective:'Beat the northbound to Stringtown',music:'tension',say:[['clyde','Train\'s got the straight line and we\'ve got the V8.',{any:true,nelson:'Train\'s got the straight line. I\'ve got a car. The train\'s going to feel stupid.'}],['bonnie','And the rain, and the curves, and you.',{any:'And the rain, and the curves.',if:{party:2}}]]},
   {type:'interact',at:F('stringtown_dance',22,4),prompt:'Swing the red lantern',hold:3,objective:'Flag the train down at the water stop',train:{stop:'stringtown_dance'},say:[['bonnie','What if it doesn\'t stop?',{any:true,kelly:'And if it, ah, chooses not to stop?',if:{party:2}}],['clyde','Then hop.',{any:true,if:{party:2}}]]},
   {type:'cutscene',title:'Stringtown, 9:40 p.m.',shots:[
     {cam:{at:F('stringtown_dance',22,4),from:[-10,1.8,12],look:F('stringtown_dance',22,4),fov:34,move:[2,0,-3]},dur:4,lines:[['bonnie','She\'s stopping. Lord, she\'s big when she\'s stopping.',{any:true,blanche:'She\'s stopping. Oh, she\'s big, when she\'s stopping.'}]]},
     {cam:{at:F('stringtown_dance',25,5),from:[6,2.4,8],look:F('stringtown_dance',25,5),fov:42,move:[-1.5,.2,0]},dur:4,lines:[['teague','Track out? We had the wire clear to... ah. No. I see. It\'s you.']]}],
     spawn:[ped('teague','guard','Ezra Loomis, express messenger',F('stringtown_dance',25,5),{behavior:'idle',faction:'civilian'})]},
   {type:'hold_up',key:'teague',checkpoint:true,objective:'Hold up the express messenger',failIf:[{dead:'teague'}],say:[
     ['teague','Thirty-one years on this run and never lost a parcel. I retire in June.'],['clyde','We want one trunk, old-timer. Whitlock\'s.',{any:true,dillinger:'Just the one trunk, old-timer. Whitlock\'s. You sit easy.'}],
     ['teague','That trunk\'s been sighing at me since Dallas. The safe I can\'t open. But I could be looking at my watch while you do.']]},
   {type:'minigame',game:'safecrack',opts:{difficulty:3,label:'Express car safe'},objective:'Open the express safe'},
   {type:'choice',prompt:'Whitlock\'s bonds are here, and beside them two sacks of registered mail: money orders, rings, other people\'s rent.',options:[
     {id:'trunk',text:'Take only what is Whitlock\'s',effects:{flags:{rob_mail_spared:true},sympathy:6}},
     {id:'mail',text:'Take the mail as well',effects:{places:{stringtown_dance:{guarded:true}},flags:{rob_mail_taken:true},money:240,sympathy:-8,heat:1}}]},
   {type:'chase',key:'getaway',distance:25,checkpoint:true,path:['commerce_mine','drive_diner'],objective:'Whitlock has bought a farmer\'s car and run for it. Catch him',music:'chase',failIf:[{dead:'whitlock2'}],
     spawn:[ped('whitlock2','banker','Harlan Whitlock',R('stringtown_dance',34,6)),parked('getaway','chevrolet_confederate','stringtown_dance',34,{driver:'whitlock2'})],
     say:[['teague','He\'s off the far side with his little case! In his socks!'],['clyde','Hang on.',{any:true,nelson:'In his SOCKS? Hang on!'}]]},
   {type:'hold_up',key:'whitlock2',objective:'Take the traveling case from Whitlock',failIf:[{dead:'whitlock2'}],say:[
     ['whitlock2','You\'re making a mistake, I\'m a respectable man!'],['bonnie','A Mr. Adler sat at your desk once. You told him you were sorry for his trouble.',{any:true,blanche:'A man named Adler sat at your desk. You said that you were sorry for his trouble.',st_clair:'A Mr. Adler sat at your desk once. You told him you were sorry for his trouble.'}],['whitlock2','Who?'],['bonnie','That\'s what I thought.',{any:true,st_clair:'Yes. I thought that would be the answer.'}]]},
   {type:'collect',keys:['pearls'],checkpoint:true,objective:'Take Miriam Adler\'s pearls',spawn:[pick('pearls','necklace',{spawn:'whitlock2'},'Pearls with a dove clasp')],say:[['bonnie','One of the birds has no eye. It\'s them, Clyde.',{any:'One of the birds has no eye. It\'s them.',bonnie:'One of the birds has no eye. It\'s them, {other}.',blanche:'One of the birds has no eye. She said he was winking. It\'s them.'}]]},
   {type:'choice',prompt:'The railroad has wired ahead. There is a deputy across the road with a lantern, a telegram and a very long list: "one necklace, pearls, dove clasp". He is opening every bag in Oklahoma. Where are the pearls?',timeLimit:25,checkpoint:true,options:[
     {id:'neck',text:'Round somebody\'s neck, where a lady wears pearls',goto:'neck',effects:{flags:{rob_pearls_worn:true}}},
     {id:'lunch',text:'In the egg sandwich',goto:'lunch',effects:{flags:{rob_pearls_lunch:true}}},
     {id:'teague',text:'"Officer, I have a list, too." Hand him Whitlock\'s ticket, and tell him who is sitting in the ditch in his socks',goto:'ticket',effects:{flags:{rob_whitlock_named:true},sympathy:3}}]},
   label('neck'),
   {type:'dialogue',spawn:[ped('wire_dep','deputy','Deputy with a telegram',on('stringtown_dance','drive_diner',.5),{essential:true})],lines:L(`wire_dep: Pearls, it says. Dove clasp. Anybody in this car got any pearls? ...Evening, ma'am. I didn't mean you.
bonnie: These? They're paste, Officer. My husband's in cement.
> any: These? They're paste, Officer. Family's in cement.
wire_dep: They look real nice. Go ahead.`)},jump('wire_end'),
   label('lunch'),
   {type:'dialogue',spawn:[ped('wire_dep','deputy','Deputy with a telegram',on('stringtown_dance','drive_diner',.5),{essential:true})],lines:L(`wire_dep: Is that egg?
clyde: It's not a good one.
> any
wire_dep: I haven't eaten since noon. ...No. No, I'm on duty. You go on, and don't drop crumbs in the evidence.
bonnie: The one-eyed bird has mayonnaise on it.
> any`)},jump('wire_end'),
   label('ticket'),
   {type:'dialogue',spawn:[ped('wire_dep','deputy','Deputy with a telegram',on('stringtown_dance','drive_diner',.5),{essential:true})],lines:L(`wire_dep: "H. Whitlock, one way, Chicago." The bank fella? With the bank shut in the morning?
bonnie: He's about a mile back. He hasn't got his shoes on.
> any
wire_dep: My mother's got her burying money in that bank. You'll excuse me. You'll excuse me, folks.`)},
   label('wire_end'),
   {type:'choice',prompt:'Sixty thousand dollars in First Republic bonds, mostly numbered, every cent of it depositors\' money.',options:[
     {id:'opal',text:'Leave them on Opal\'s desk',goto:'opal',effects:{opinions:{opal_reeves:25},flags:{rob_bonds_returned:true},sympathy:12}},
     {id:'fence',text:'Keep the few that can be cashed, burn the rest',goto:'sol',effects:{flags:{rob_bonds_kept:true},money:420,sympathy:-8}}]},
   label('opal'),
   {type:'goto',at:'dallas_paper',radius:8,objective:'Bring Opal her front page'},
   {type:'dialogue',with:'opal',spawn:[who('opal',In('dallas_paper'))],lines:[['opal','Sixty thou... sit down. No, don\'t sit down, get out, there\'s a policeman reading proofs. Wait! How do you spell "Barrow"?',{any:'Sixty thou... sit down. No, don\'t sit down, get out, there\'s a policeman reading proofs. Wait! What do I call you? "Bandits"?',clyde:'Sixty thou... sit down. No, don\'t sit down, get out, there\'s a policeman reading proofs. Wait! How do you spell "Barrow"?',kelly:'Sixty thou... sit down. No, don\'t sit down, get out, there\'s a policeman reading proofs. Wait! Is it "Kelly" with an E?'}],['clyde','The usual way.',{any:'Call us passengers.',clyde:'The usual way.',nelson:'"George". G, E... never mind. "Bandits" is fine.',kelly:'With an E! K, E, double L... and "Machine Gun" is two words!'}],['opal','Is it true about his socks?']]},
   label('sol'),
   {type:'deliver',item:'necklace',at:'dallas_pawn',objective:'Take the pearls to Sol Adler',music:'sorrow',spawn:[who('sol',In('dallas_pawn',0,-3))]},
   {type:'dialogue',with:'sol',lines:[
     ['sol','...'],['sol','She wore them to the opera once. We had seats behind a pillar. She said the pillar had a very good voice.'],
     ['bonnie','Will you sell them, Mr. Adler?',{any:true,st_clair:'I\'d give you a good price for them. You won\'t sell, will you?'}],['sol','I have a card for that. I wrote it two years ago. "Not for sale." You see? It fits the case exactly.'],
     ['sol','From now on, for you, I pay fifty on the dollar. Do not tell anyone. I would have to pay them forty.']]}],
  rewards:{money:120,sympathy:3,fame:8,items:{gold_watch:1},opinions:{sol_adler:40,harlan_whitlock:-40},places:{dallas_pawn:{priceFactor:.8},dallas_station:{guarded:true}},unlock:{flags:{rob_pearls_home:true,rob_teague_met:true}}},
  medals:[{id:'pension',text:'Kill nobody',test:'noKills'},{id:'v8',text:'Finish with the car over 70%',test:'vehicleHealth>70'},{id:'night',text:'Finish inside 15 minutes',test:'time<900'}],
  news:{headline:'BANKER FOUND ON HIGHWAY IN STOCKINGED FEET',body:'As the nation\'s banks closed their doors by order of the President, Mr. Harlan Whitlock of Dallas was discovered walking beside the northern highway without shoes, luggage or explanation. The night express had been stopped at Stringtown. Messenger Ezra Loomis, 31 years in service, says he was looking at his watch.'},
  epilogue:'Whitlock told a grand jury he had been carrying the bonds "for safety", and was believed. By Hallowe\'en he was giving parties again, without a wife at them. In the window of Deep Ellum Pawn there is a string of pearls with a card that has never been turned over.' },

// ---------------------------------------------------------------- 7. CARGO: A WHOLE BOXCAR
{ id:'sm_robbery_house', title:'House Contents', kind:'side', theme:'robbery', giver:giver('clem','boise_store'), requires:{missions:[],flags:{},heatMax:1,afterDay:447}, date:'May 1933',
  blurb:'Leopold Stang, who buys farms for a man in Dallas, has packed nine foreclosed households into one boxcar, to be sold in Kansas City by the pound. Clem Yoder sold those people every stick of it, and he has kept the slips.',
  setup:{hour:15,weather:'heat'},
  stages:[
   ...recall('house_hi','rob_yoder_friend',
     {with:'clem',spawn:[who('clem',In('boise_store',0,-3))],lines:[['clem','It\'s my bandits! Hattie, it\'s our... she\'s out. Good. She says I\'m not to hire anybody again without asking.']]},
     {with:'clem',spawn:[who('clem',In('boise_store',0,-3))],lines:[['clem','I know your faces from somewhere. Was it the seed catalog? No matter. You look like people who lift things.']]}),
   {type:'dialogue',with:'clem',objective:'Look through Clem\'s sales slips',lines:[
     ['clem','One sewing machine, Mrs. Beal, 1921. One sled, red. One upright piano, Wilhelmina Harte, 1919, twelve years to pay and never a day late. I sold every one of those things.'],
     ['clem','Mr. Stang has them in a car at the elevator. The evening freight takes it to Kansas City. They sell it by weight there. By weight! A piano!'],
     ['bonnie','Mr. Yoder, we have a car. We don\'t have nine cars.',{any:'Mr. Yoder, there\'s a car. There aren\'t nine cars.',nelson:'Pops, I got ONE car. That\'s nine houses.'}],['clem','Oh. No. I hadn\'t got that far.'],
     ['clyde','It\'s on a siding? Which way does the siding run?',{any:true,nelson:'It\'s on a siding? Which way\'s it slope?'}],['clem','Why, down. All the way to Stringtown. Everything in this county runs down.'],['clyde','Then we don\'t rob the boxcar. We steal it.',{any:true,dillinger:'Then we won\'t rob the boxcar. We\'ll take it with us. I never got to do that before.'}]]},
   {type:'goto',at:F('kansas_grain',34,16),radius:14,checkpoint:true,objective:'Leave your car near the Santa Fe grain elevator',
     spawn:[ped('watch','guard','Elevator watchman',F('kansas_grain',-6,4),{count:2,spread:12,behavior:'guard',weapon:'shotgun',faction:'guard'})]},
   {type:'interact',key:'watch_1',prompt:'Give him the blanket',hold:1.5,objective:'Two watchmen. One is asleep in a chair, and the other is watching him sleep, and worrying. It has turned cold. There is a blanket in your car',music:'romance',say:[...[['bonnie','One\'s asleep. The other\'s watching him do it.',{any:true,dillinger:'One\'s asleep. The other one\'s watching him do it. That\'s the State for you.'}]],['watch_1','He\'s seventy-one. If they find him like this they\'ll let him go.'],['clyde','Tuck it in at the back.',{any:true}],['watch_1','Thank you. ...You folks want something?'],['bonnie','Only to look at the boxcars.',{any:true}],['watch_1','Look all you like. Don\'t bang anything.']]},
   {type:'goto',at:B('kansas_grain',8,4),radius:6,onFoot:true,objective:'Go round to the boxcar behind the elevator. Do not bang anything'},
   {type:'interact',at:B('kansas_grain',14,4),prompt:'Pull the pin and wind off the brake',hold:4,checkpoint:true,objective:'Uncouple the boxcar, and let off the brake wheel',train:{roll:['kansas_grain','stringtown_dance']},say:[['clyde','Give her a push.',{any:true}],['bonnie','Clyde, it weighs thirty tons.',{any:'It weighs thirty tons.',bonnie:'{other}, it weighs thirty tons.',kelly:'It weighs thirty TONS.',if:{party:2}}],['clyde','A polite push.',{any:true,floyd:'So did the barn, and we moved that. Lean.',if:{party:2}}]]},
   {type:'cutscene',title:'Downhill',shots:[
     {cam:{at:B('kansas_grain',14,4),from:[-9,1.4,7],look:B('kansas_grain',14,4),fov:32,move:[1,0,0]},dur:4,lines:[['bonnie','It moved. It MOVED. Clyde, is somebody meant to be steering?',{any:'It moved. It MOVED. Is somebody meant to be steering?',bonnie:'It moved. It MOVED. {other}, is somebody meant to be steering?',nelson:'It\'s moving! Who\'s driving it? NOBODY\'S DRIVING IT!'}]]},
     {cam:{at:B('kansas_grain',14,4),from:[12,16,24],look:B('kansas_grain',14,4),fov:48,move:[10,3,-4]},dur:4.5,lines:[['clyde','There\'s a switch at Stringtown. If nobody throws it, she goes on to Dallas.',{any:true}],['bonnie','How fast?',{any:true,if:{party:2}}],['clyde','I\'d say all of it.',{any:'All of it, by the look.',dillinger:'Well, I wouldn\'t want to be Dallas.',if:{party:2}}]]}]},
   {type:'goto',at:'stringtown_dance',radius:24,inVehicle:true,timeLimit:270,checkpoint:true,heat:1,objective:'Beat the runaway boxcar to Stringtown',music:'chase',failIf:[{character:'dead'}],say:[['bonnie','I can hear it. Why can I hear music?',{any:'There it goes. Why is there music?',nelson:'I hear it. Why\'s it got MUSIC?'}],['clyde','That\'s the axles.',{any:true,if:{party:2}}],['bonnie','That\'s not the axles. That\'s Chopin.',{any:true,blanche:'That\'s not axles. That\'s Chopin. We had it on a roll.',nelson:'That\'s no axle. I know axles. That\'s a PIANO.',kelly:'That\'s not the axles. That\'s a piano! There\'s a GHOST on it!'}]]},
   {type:'interact',at:F('stringtown_dance',24,8),prompt:'Throw the switch',hold:2,timeLimit:40,objective:'Throw the switch to the old siding'},
   {type:'dialogue',with:'oakes',checkpoint:true,spawn:[ped('oakes','woman_town','Mrs. Wilhelmina Harte',F('stringtown_dance',28,6),{essential:true})],lines:[
     ['oakes','You might have knocked.'],['bonnie','Ma\'am! How long have you been in there?',{any:true,nelson:'LADY! How long you been IN there?',ma_barker:'Good heavens. How long have you been in there, dear?'}],
     ['oakes','Since Tuesday. I informed Mr. Stang that I came with the piano. He did not believe me, and I am seventy-eight and do not repeat myself. I had a ham.'],
     ['oakes','We took the long curve in B flat minor. I have not enjoyed anything so much since the war.'],
     ['oakes','You will want to look behind my piano. Mr. Stang put a box there after dark with his own hands. He told his man it was sheet music. It is a good deal heavier than Brahms.']]},
   {type:'defend',key:'oakes',seconds:55,objective:'Stang\'s collectors have followed the rails. Keep them off Mrs. Harte',music:'shootout',failIf:[{dead:'oakes'}],
     waves:[{delay:3,spawn:[ped('coll_a','gangster','Stang\'s collector',R('stringtown_dance',-45,2),{count:2,spread:4,behavior:'hostile',weapon:'revolver',faction:'criminal'})]},{delay:28,spawn:[ped('coll_b','gangster','Stang\'s collector',R('stringtown_dance',50,2),{count:2,spread:4,behavior:'hostile',weapon:'shotgun',faction:'criminal'})]}],
     say:[['oakes','Mind the soundboard, young man! Shoot AWAY from it!',{any:'Mind the soundboard! Shoot AWAY from it!'}]]},
   {type:'collect',keys:['gold'],objective:'Open the box behind the piano',spawn:[pick('gold','gold_coins',F('stringtown_dance',30,8),'Stang\'s strongbox')]},
   {type:'dialogue',with:'oakes',lines:[
     ['clyde','Double eagles. There must be a thousand dollars here.',{any:true,st_clair:'Double eagles. A thousand dollars, I make it. And he told them that it was sheet music.'}],['bonnie','The President called in all the gold on the first of May. It\'s a crime to have it.',{any:true,st_clair:'The President called in the gold on the first of May. It\'s a crime to own it. I\'ve never been so well placed to sympathise.'}],
     ['oakes','Then Mr. Stang cannot very well report it stolen. He would have to explain what it was doing behind Brahms.'],['clyde','Ma\'am, did you ever think of going into our line?',{any:true,dillinger:'Ma\'am, you ever think of coming into our line?',ma_barker:'You ever think about our line of work, dear? You\'ve the nerves for it.'}],['oakes','I taught piano to boys for fifty years. I am not afraid of anything you do.']]},
   {type:'choice',prompt:'A box of gold that nobody can admit to owning.',options:[
     {id:'camp',text:'It came out of nine houses. It goes back to them',effects:{opinions:{june_hadley:20,clem_yoder:10},flags:{rob_gold_shared:true},sympathy:10}},
     {id:'keep',text:'They get their furniture. We get the gold',effects:{opinions:{june_hadley:-10},flags:{rob_gold_kept:true},money:380,sympathy:-4}}]},
   {type:'enter',vehicle:'any',objective:'Get Mrs. Harte into a car. She will not be hurried'},
   {type:'escort',key:'oakes',at:'relief_camp',checkpoint:true,objective:'Drive Mrs. Harte to her neighbors at the relief camp',failIf:[{dead:'oakes'}],spawn:[who('june','relief_camp',{behavior:'work'}),ped('camp','farmer','Camp family',F('relief_camp',7,6),{count:5,spread:7})],music:'explore',
     say:[['oakes','Clement Yoder is coming behind with every wagon in the county. He has the slips. He will get it all in the wrong tents, and it will be the best night of his life.']]},
   {type:'photograph',key:'oakes',objective:'Mrs. Harte wants a photograph with the piano, for Mr. Stang',say:[['oakes','Chin up, Mr. Barrow. You are in the picture as well. Stand by the bass.',{any:'Chin up, {name}. You are in the picture as well. Stand by the bass.'}]]},
   ...recall('house_end','rob_gold_shared',
     {with:'june',spawn:[who('clem',F('relief_camp',-4,4))],lines:[['june','Nine rolls of coins turned up in nine soup bowls. I\'m a nurse and I saw nothing. A man in Amarillo gives twenty-six on the ounce and has bad eyesight.'],['clem','One sled, red. The Beal boy\'s fourteen now. He sat on it anyway.'],['june','There\'s a piano in my measles tent. Nobody is allowed to complain about it. I\'ve made that a rule.']]},
     {with:'june',spawn:[who('clem',F('relief_camp',-4,4))],lines:[['june','They have their beds back. I had sixty people on the ground last night and tonight I have none.'],['clem','Was there a box? Mrs. Harte said there was a box.'],['bonnie','Sheet music, Mr. Yoder.',{any:true,st_clair:'Sheet music, Mr. Yoder. A very heavy arrangement.'}],['june','I see. Well. Thank you for the beds.']]})],
  rewards:{money:35,sympathy:8,fame:4,items:{pie:1,silverware:1},opinions:{clem_yoder:12},places:{kansas_grain:{guarded:true}},unlock:{flags:{rob_things_home:true}}},
  medals:[{id:'beatit',text:'Finish inside 14 minutes',test:'time<840'},{id:'gentle',text:'Kill nobody',test:'noKills'},{id:'wheels',text:'Finish with the car over 70%',test:'vehicleHealth>70'}],
  news:{headline:'BOXCAR LEAVES BOISE CITY WITHOUT ENGINE',body:'A freight car in the charge of Mr. Leopold Stang departed the Santa Fe elevator Thursday entirely by itself, and was found at Stringtown, empty. Section hands along the line report hearing a piano. Mr. Stang was asked if anything of value was aboard. He considered the question for some time and said no.'},
  epilogue:'The freight still slows on the long curve. The fireman says it is for the grade. The engineer hums.' },

// ---------------------------------------------------------------- 8. ARMOURY: ENID
{ id:'sm_robbery_circus', title:'Twelve Minutes of Wes Tolliver', kind:'side', theme:'robbery', giver:giver('wes','enid_airfield'), requires:{missions:[],flags:{},heatMax:1,afterDay:560}, date:'October 1933',
  blurb:'On Saturday every soldier at the Enid armory will be on the grass with his mouth open, watching Wes Tolliver try to kill himself. It takes him about twelve minutes.',
  setup:{hour:11,weather:'clear'},
  stages:[
   ...recall('circus_hi','rob_wes_met',
     {with:'wes',spawn:[who('wes','enid_airfield')],lines:[['wes','I know you. Love Field, the lady who liked to watch. I dropped a payroll that day on the prettiest wrong cross I ever saw.',{any:'I know you. Love Field, the one who liked to watch. I dropped a payroll that day on the prettiest wrong cross I ever saw.'}],['bonnie','You\'re not sore?',{any:true,kelly:'And you\'re... not sore?'}],['wes','Ma\'am, it was newspaper. I\'ve been hauling a liar\'s mail for five weeks. You did my conscience a favor.',{any:'Friend, it was newspaper. I\'ve been hauling a liar\'s mail for five weeks. You did my conscience a favor.'}]]},
     {with:'wes',spawn:[who('wes','enid_airfield')],lines:[['wes','Tolliver. I dust crops. There\'s no crops, so now I dust dust.'],['wes','I hear you two take things from people who ought not have them. I\'ve got a list with one thing on it.',{any:'I hear you take things from people who ought not have them. I\'ve got a list with one thing on it.'}]]}),
   {type:'dialogue',with:'wes',objective:'Hear Wes\'s plan',lines:[
     ['wes','Guard armory, half a mile that way. Two crates of Brownings, on loan to a mining company in Joplin. The miners there are fixing to strike. You see how those two facts might meet.'],
     ['wes','Saturday I fly for the boys\' family day. Loops, a dead stick, the falling leaf. Twelve minutes, and every eye on that post is pointed at the sky.'],
     ['clyde','And ours are pointed at the door.',{any:true,dillinger:'And ours are on the door. I like it. It\'s how a ball game works.'}],['wes','If I run short, I\'ll hit something.']]},
   {type:'goto',at:F('enid_armory',26,6),radius:14,checkpoint:true,objective:'Get into position by the armory fence',
     spawn:[parked('gun_truck','truck_flatbed','enid_armory',30),ped('sentry','guard','Guardsman',F('enid_armory',4,5),{count:2,spread:10,behavior:'guard',weapon:'rifle',faction:'guard'}),ped('family','woman_town','Visitor',F('enid_armory',-22,10),{count:4,spread:8})]},
   {type:'photograph',at:B('enid_armory',6,2),optional:true,objective:'Photograph the shipping label on the crates by the loading door',onDone:{flags:{rob_label_photo:true},sympathy:2},say:[['bonnie','"Lead & Zinc Company, Joplin. Agricultural tools."',{any:true,st_clair:'"Lead and Zinc Company, Joplin. Agricultural tools."'}],['clyde','I\'ve never seen a plow with a twenty-round magazine.',{any:true,floyd:'I\'ve plowed. Nothing I ever plowed with had a trigger.',kelly:'I went to agricultural college. I never saw one with a twenty-round magazine.'}]]},
   {type:'cutscene',title:'Family Day',shots:[
     {cam:{at:F('enid_armory',-14,10),from:[-8,1.7,14],look:F('enid_armory',-14,10),fov:40,move:[2,0,0]},dur:4,lines:[['Announcer','Ladies and gentlemen, please keep the children back from wherever it looks like he is going!']]},
     {cam:{at:'enid_airfield',from:[0,34,40],look:'enid_armory',fov:50,move:[24,4,-20]},dur:5,lines:[['bonnie','He\'s upside down.',{any:true,blanche:'He\'s upside down. Oh, I can\'t look. Is he still upside down?'}],['clyde','That\'s our bell. Go.',{any:true,dillinger:'That\'s the bell. Go. Walk, don\'t run.'}]]}]},
   {type:'goto',at:B('enid_armory',6,2),radius:5,onFoot:true,timeLimit:100,checkpoint:true,music:'tension',objective:'The whole of Enid is standing in the road with its mouth open, and so are both sentries. Walk through the crowd to the loading door. Look up, like everybody else, or somebody will wonder why not',failIf:[{kills:1}],onFail:{heat:1},say:[['sentry_0','He\'s going to hit the water tower!'],['sentry_1','He\'s going UNDER it!'],['clyde','Excuse me.',{any:true}],['sentry_0','(Moving over, not looking.) Sure. Did you SEE that?']]},
   {type:'minigame',game:'lockpick',opts:{difficulty:3,label:'Armory loading door'},objective:'Pick the loading door'},
   {type:'dialogue',objective:'There is somebody inside',spawn:[ped('coombs','ranger','Sgt. Luke Coombs',In('enid_armory',2,2),{behavior:'sit',faction:'civilian'})],lines:[
     ['coombs','Forty-eight, forty-nine, fifty. Afternoon.'],['clyde','Don\'t reach for anything, Sergeant.',{any:true,dillinger:'Easy, Sergeant. Leave it lie, whatever it is.'}],
     ['coombs','I\'m reaching for my pencil. I had a hundred and sixty acres by Boise City until Silas Crane had it. My brother-in-law muck-shovels in Joplin. I read the label on those crates same as you.'],
     ['coombs','I\'ve counted fifty rifles in this room. When you\'ve gone I\'ll count fifty again. I was never any good at figures.'],['bonnie','You could get in terrible trouble.',{any:true,blanche:'You could be in such trouble for this.'}],['coombs','Miss, I\'m sat in a shed guarding guns from my own kin. Tell me what the trouble looks like.',{any:'Friend, I\'m sat in a shed guarding guns from my own kin. Tell me what the trouble looks like.'}]]},
   {type:'collect',keys:['gc1','gc2'],objective:'Two crates of Brownings, eighty pounds each, and the whole town looking up at an airplane. Get them on the truck before he comes down',timeLimit:60,onFail:{heat:1},spawn:[{key:'gc1',type:'pickup',item:'crate_tools',label:'Crate of Brownings',at:B('enid_armory',3,3),quest:true},{key:'gc2',type:'pickup',item:'crate_tools',label:'Crate of Brownings',at:B('enid_armory',9,4),quest:true}],checkpoint:true,say:[['clyde','That engine just coughed.',{any:true,nelson:'That engine just coughed. That\'s a carburetor. That\'s not a trick, that\'s a CARBURETOR.'}],['bonnie','That\'s not one of the tricks, is it.',{any:true,if:{party:2}}]]},
   {type:'enter',vehicle:'gun_truck',objective:'Get in the truck',spawn:[who('wes',at('enid_airfield',145,-70),{behavior:'cower',health:55,essential:true})],say:[['clyde','He\'s down! Past the end of the runway. I see smoke.',{any:true,nelson:'He\'s down! Past the end of the runway! There\'s smoke!'}]]},
   {type:'rescue',key:'wes',at:'relief_camp',heat:1.5,timeLimit:300,checkpoint:true,music:'chase',objective:'Pull Wes out of the wreck and get him to Nurse Hadley',failIf:[{dead:'wes'}],spawn:[who('june','relief_camp',{behavior:'work'})],
     say:[['wes','How long was I up?'],['bonnie','Ten minutes.',{any:true,dillinger:'Ten minutes, champ. We used all of them.'}],['wes','Damn. I owe you two.',{any:'Damn. I owe you two minutes.'}]]},
   {type:'dialogue',with:'june',lines:[['june','One collarbone, two ribs, fourteen stitches. He asked me if it looked good from the ground.'],['wes','Well, did it?'],['june','It looked like laundry. Hold still.']]},
   {type:'choice',prompt:'Two crates of Browning automatic rifles.',options:[
     {id:'river',text:'Tip them off the Wellington Bridge',goto:'river',effects:{opinions:{wes_tolliver:15,stan_kowalski:15},flags:{rob_guns_drowned:true},sympathy:8}},
     {id:'keep',text:'Sell one crate quietly in West Dallas',goto:'sell',effects:{opinions:{tully_banks:10,wes_tolliver:-20},flags:{rob_guns_sold:true},money:340,sympathy:-5}}]},
   label('river'),
   {type:'interact',at:'red_river_bridge',prompt:'Tip the crates into the Red River',hold:3,objective:'Take the crates to the Wellington Bridge',say:[['clyde','That\'s four thousand dollars sinking.',{any:true,st_clair:'That is four thousand dollars, sinking. At the Dallas price.'}],['bonnie','That\'s a whole hill of miners not.',{any:true,floyd:'That\'s a whole hillside of fellas that ain\'t.'}],['clyde','I know it. I can still say it.',{any:'I know it. It can still be said.',st_clair:'I know it. I\'m only saying goodbye to it.',if:{party:2}}]]},
   jump('close'),
   label('sell'),
   {type:'goto',at:'west_dallas_scrap',radius:12,objective:'Take one crate to Tully Banks at the scrapyard',spawn:[who('tully','west_dallas_scrap')]},
   {type:'dialogue',with:'tully',lines:[['tully','Low mileage. One careful owner. I\'ll put \'em under the Studebaker, nobody\'s looked under her since she threw a rod. Don\'t tell me who they\'re for and I won\'t tell you who I sell \'em to.']]},
   label('close')],
  rewards:{money:90,sympathy:3,fame:5,items:{vest:1},opinions:{wes_tolliver:12,june_hadley:5},places:{enid_armory:{guarded:true}},unlock:{flags:{rob_circus_done:true,rob_coombs_friend:true}}},
  medals:[{id:'sky',text:'Kill nobody',test:'noKills'},{id:'whole',text:'Take no damage',test:'noDamage'},{id:'eleven',text:'Finish inside 11 minutes',test:'time<660'}],
  news:{headline:'STUNT FLIER SURVIVES; ARMORY COUNTS TWICE',body:'Mr. Wes Tolliver, who left the sky abruptly on Saturday at the Enid Guard family day, is mending and says the landing "was free, as advertised". Rumors of missing weapons are denied by Sgt. L. Coombs, who has counted the racks and found fifty rifles on each occasion.'},
  epilogue:'The strike at Joplin was settled in nine days, by men shouting at one another across a table.' },

// ---------------------------------------------------------------- 9. CARGO: RIVER
{ id:'sm_robbery_beer', title:'New Beer\'s Eve', kind:'side', theme:'robbery', giver:giver('remy','bayou_camp'), requires:{missions:[],flags:{},heatMax:1,afterDay:401}, date:'6 April 1933',
  blurb:'At one minute past midnight beer is legal in Missouri. The brewery trucks will not reach Joplin before breakfast. Whoever has a barrel at 12:01 can name his price, and there are thirty on a barge in the fog.',
  setup:{hour:20,weather:'fog'},
  stages:[
   {type:'dialogue',with:'remy',objective:'Sit by Remy\'s fire',spawn:[who('remy','bayou_camp')],lines:[
     ['remy','Thirteen years I run whiskey on this river, me. Now the President says beer is good for you. Pouf! I\'m a man with a boat.'],
     ['remy','But tonight! Thirty barrels, New Orleans lager, tied up at the Red River Docks. In Joplin it\'s legal at one minute past twelve, and nobody there will have a drop until the trucks come. I have a buyer. He pays triple if it\'s there when the clock strike.'],
     ['clyde','Whose beer is it?',{any:true,st_clair:'And whose beer is it, Mr. Thibodeaux?'}],['remy','Ah, cher. In the fog, who can say?'],['bonnie','That means you know and don\'t like it.',{any:true,st_clair:'That means you know, and it\'s somebody I\'d like.'}],['remy','That means get in the truck.']]},
   {type:'goto',at:F('shreveport_docks',-14,10),radius:16,checkpoint:true,objective:'Go to the Red River Docks',music:'tension',
     spawn:[parked('dray','truck_moonshine','shreveport_docks',16),ped('dockman','worker','Dock watchman',F('shreveport_docks',4,3),{count:2,spread:10,behavior:'guard',weapon:'bat',faction:'guard'})]},
   {type:'interact',key:'dockman_0',prompt:'Pour him a coffee',hold:1.5,failIf:[{kills:1}],objective:'Remy sells coffee on this dock every night, out of a bucket. Tonight you are selling it. Two watchmen, one barge, and it is a cold fog',say:[...[['remy','Walk soft. The planks, they gossip.']],['dockman_0','You\'re not Remy.'],['clyde','Remy\'s resting.',{any:true}],['remy','(In the dark.) I am resting.'],['dockman_1','What do we know about that barge?'],['dockman_0','What barge?'],['dockman_1','That\'s right. That\'s just how he told us to say it.']]},
   {type:'dialogue',with:'ruby',objective:'Somebody is sitting on the barrels',spawn:[who('ruby',B('shreveport_docks',4,-6),{weapon:'shotgun',behavior:'guard',essential:true})],lines:[
     ['ruby','That\'s close enough. This gun\'s older than I am and it goes off worse.'],['bonnie','Ruby Lamar? What are you doing in Louisiana?',{any:true}],
     ['ruby','Sitting on my life savings. Every cent I had is in these barrels, and my driver got a better offer an hour ago. Hello, Remy. I see you hiding.'],['remy','I wasn\'t hiding. I was behind.']]},
   ...recall('beer_ruby','rob_miners_paid',
     {with:'ruby',lines:[['ruby','You\'re the two who put real dollars in my miners\' hands. I took money that Friday for the first time in a year. So I\'ll say it nice. Partners, or shoot me.',{any:'You\'re the ones who put real dollars in my miners\' hands. I took money that Friday for the first time in a year. So I\'ll say it nice. Partners, or shoot me.'}]]},
     {with:'ruby',lines:[['ruby','I\'ve heard about you two. I never yet heard you robbed a woman who was sitting on it. Partners, or shoot me.',{any:'I\'ve heard about you. I never yet heard you robbed a woman who was sitting on it. Partners, or shoot me.'}]]}),
   {type:'choice',prompt:'Ruby Lamar, thirty barrels, and a long road to midnight.',options:[
     {id:'partner',text:'Shake on it. Halves with Ruby',goto:'partner',effects:{opinions:{ruby_lamar:25},places:{joplin_saloon:{priceFactor:.7}},flags:{rob_ruby_partner:true},sympathy:4}},
     {id:'take',text:'Take the gun out of her hands, and the beer with it',goto:'take',effects:{opinions:{ruby_lamar:-40,stan_kowalski:-10},places:{joplin_saloon:{priceFactor:1.35,guarded:true}},flags:{rob_ruby_robbed:true},sympathy:-8,money:150}}]},
   label('take'),
   {type:'hold_up',key:'ruby',objective:'Disarm Ruby',failIf:[{dead:'ruby'}],say:[['ruby','Go on, then. I\'ve been robbed by better dressed.'],['bonnie','I don\'t like this one, Clyde.',{any:'This one doesn\'t feel good.',bonnie:'I don\'t like this one, {other}.',blanche:'I don\'t like this. I don\'t like this one bit.',floyd:'I don\'t rob folks that are sitting on it. I\'ll drive, but I don\'t like it.',nelson:'Fine. I took it. Quit LOOKING at me.'}]]},
   jump('load'),
   label('partner'),
   {type:'collect',keys:['bl1','bl2','bl3','bl4'],timeLimit:75,onFail:{flags:{rob_barrel_lost:true}},objective:'The barge has slipped her rope and is going to Shreveport with the beer on her. Roll the barrels off, all hands, before the gap gets too wide',spawn:[{key:'bl1',type:'pickup',item:'keg_beer',label:'A barrel',at:B('shreveport_docks',0,-6),quest:true},{key:'bl2',type:'pickup',item:'keg_beer',label:'A barrel',at:B('shreveport_docks',4,-8),quest:true},{key:'bl3',type:'pickup',item:'keg_beer',label:'The third barrel. It is stuck to Ruby',at:B('shreveport_docks',7,-6),quest:true},{key:'bl4',type:'pickup',item:'keg_beer',label:'The last barrel, rolling by itself',at:B('shreveport_docks',-4,-9),quest:true}],say:[['ruby','Mind the third one. I\'ve been leaning on it all night and we\'re attached.']]},
   label('load'),
   {type:'enter',vehicle:'dray',objective:'Get behind the wheel',checkpoint:true},
   {type:'lose',key:'hijack_car',distance:140,objective:'Hijackers smelled the beer. Lose them, and keep the load in one piece',music:'chase',failIf:[{vehicleDestroyed:'dray'}],
     spawn:[ped('hijack','gangster','Hijacker',R('shreveport_docks',-60,5),{behavior:'drive',weapon:'shotgun',faction:'criminal'}),parked('hijack_car','buick_roadster','shreveport_docks',-60,{driver:'hijack'})],
     say:[['remy','Not so fast on the ruts! You shake it, it\'ll be thirty barrels of bubbles!']]},
   {type:'deliver',vehicle:'dray',at:'joplin_saloon',timeLimit:420,checkpoint:true,objective:'Reach the House of Lords in Joplin before midnight',failIf:[{vehicleDestroyed:'dray'}],spawn:[who('maddox',B('joplin_saloon',2,3),{faction:'civilian',essential:true}),who('stan',F('joplin_saloon',3,3)),ped('thirsty','worker','Thirsty miner',F('joplin_saloon',5,4),{count:5,spread:5})]},
   {type:'dialogue',with:'maddox',lines:[
     ['maddox','Evening, Remy. Folks. That\'s a fine big load of evidence.'],['clyde','Remy. Your buyer is the chief of police?',{any:true,dillinger:'Remy. Old pal. Your buyer\'s the chief of POLICE?'}],['remy','He pays very prompt!'],
     ['maddox','The Benevolent Fund is taking a third share in this bar from midnight. All above board. Trouble is it\'s eleven thirty-eight, and until twelve I\'d be obliged to arrest every one of us. Me included.'],
     ['maddox','And there\'s a federal man walking down Main Street, a Mr. Oates. Thirteen years a dry agent, and he has twenty-two minutes of beer left in him. He means to use them.']]},
   {type:'interact',at:B('joplin_saloon',-3,3),prompt:'Throw a tarpaulin over the barrels',hold:3,timeLimit:45,objective:'Hide the beer before Agent Oates comes round the corner',spawn:[ped('oates','man_town','Agent Percival Oates',B('joplin_saloon',5,4),{essential:true})]},
   {type:'minigame',game:'dice',opts:{opponents:['Agent Oates','Chief Maddox'],stake:1,label:'Stall until midnight'},checkpoint:true,objective:'Keep Agent Oates at the dice until the clock strikes',say:[
     ['oates','I smell hops.'],['maddox','That\'s my hair tonic, Percival. Sit down, you\'ve been on your feet since 1920.'],['oates','One throw. I am still on duty.']]},
   {type:'cutscene',title:'12:01',shots:[
     {cam:{at:F('joplin_saloon',5,4),from:[7,1.8,9],look:F('joplin_saloon',5,4),fov:38,move:[-1,0,-1]},dur:4.5,lines:[['stan','Three! Two! One! Is legal! Everybody, is LEGAL!']]},
     {cam:{at:B('joplin_saloon',5,4),from:[3,1.7,5],look:B('joplin_saloon',5,4),fov:36,move:[-.6,0,-.6]},dur:5.5,lines:[['oates','Well. That\'s that. Thirteen years. Do you know, I\'ve never once tasted it.'],['maddox','Percival. On the house.']]}]},
   ...recall('beer_end','rob_ruby_partner',
     {with:'ruby',spawn:[who('ruby',In('joplin_saloon',0,-4))],lines:[['ruby','Half tonight is more than the whole would have been by breakfast. The Benevolent Fund can have its third of what\'s left in the drip tray.'],['remy','And me?'],['ruby','You can wash glasses, Remy.'],['ruby','You two have a table at the back. It has no window and two doors.',{any:'There\'s a table at the back that\'s yours. It has no window and two doors.'}]]},
     {with:'stan',lines:[['stan','Is good beer. This is Ruby\'s bar. So where is Ruby?'],['remy','She is... delayed.'],['stan','She will come home and find us drunk on her own barrels, and we paid the policeman for them. I think I have finished my glass.'],['remy','It\'s a sad beer, this one. I\'ll drink it anyway.']]})],
  rewards:{money:200,sympathy:1,fame:4,items:{cigar:2},unlock:{flags:{rob_beer_done:true}}},
  medals:[{id:'load',text:'Deliver with the truck over 70%',test:'vehicleHealth>70'},{id:'peace',text:'Kill nobody',test:'noKills'},{id:'clock',text:'Finish inside 13 minutes',test:'time<780'}],
  news:{headline:'JOPLIN HAS BEER AT 12:01; BREWERY TRUCKS FIND IT DRUNK',body:'The first lawful glass of beer in southwest Missouri was served at the House of Lords one minute after midnight Friday. The second went to Mr. Percival Oates, until lately a federal dry agent, who pronounced it "bitter, but one sees the idea". Nobody could say how thirty barrels came to be there.'},
  epilogue:'Percival Oates stayed on to keep the saloon\'s books. They are the only honest ones in Joplin.' },

// ---------------------------------------------------------------- 10. ARMOURY: DALLAS
{ id:'sm_robbery_inventory', title:'Inventory', kind:'side', theme:'robbery', giver:giver('knuckles','dallas_boxing'), requires:{missions:[],flags:{},heatMax:1,afterDay:665}, date:'January 1934',
  blurb:'Knuckles Doyle has a way into the State Guard Armory that no soldier has ever looked at, because it smells. The storm drain runs from the river to the floor of the gun room. It is almost too easy.',
  setup:{hour:21,weather:'rain'},
  stages:[
   {type:'dialogue',with:'knuckles',objective:'Talk to Knuckles at the gym',spawn:[who('knuckles',In('dallas_boxing'))],lines:[
     ['knuckles','Hands up, chin down, listen. The armory\'s got a jaw like a bank and a belly like a baker. You don\'t hit the jaw.'],
     ['knuckles','Storm drain. River to downtown, big enough to stand in. Comes up under the gun room. Tully Banks cut the grate last week.'],
     ['clyde','What\'s your end?',{any:true,st_clair:'And what do you take out of it, Mr. Doyle?'}],['knuckles','Ten percent. Same as any manager. A fella came to me with the fight already made, see. Said ask for you two by name.',{any:'Ten percent. Same as any manager. A fella came to me with the fight already made, see. Said ask for you by name.'}],['bonnie','What fella?',{any:true,nelson:'What fella? No, WHAT fella?',st_clair:'Which fellow?'}],['knuckles','A fella. Seconds out.']]},
   {type:'goto',at:'west_dallas_scrap',radius:12,checkpoint:true,objective:'Pick up a crowbar from Tully at the scrapyard',spawn:[who('tully','west_dallas_scrap'),pick('bar_tool','crowbar',F('west_dallas_scrap',3,3),'Tully\'s crowbar')]},
   {type:'collect',keys:['bar_tool'],objective:'Take the crowbar'},
   ...recall('inv_tully','rob_guns_sold',
     {with:'tully',lines:[['tully','Them Brownings of yours went quick. Too quick, maybe. Listen, about tonight... no. Nothing. She\'s missing on one cylinder, is all. My head, I mean.']]},
     {with:'tully',lines:[['tully','Grate\'s cut. Hinges oiled. Don\'t... don\'t stand about in there, all right? In, out, like changing a tire on a hill.'],['bonnie','You all right, Tully?',{any:true,ma_barker:'You\'re a bad color, Tully. Are you eating?'}],['tully','Running a little hot. It\'s nothing.']]}),
   {type:'interact',at:at('hoover_camp',26,18,'drain'),prompt:'Climb into the storm drain',hold:2,checkpoint:true,objective:'Find the river mouth of the storm drain, by the Hooverville',music:'tension',say:[['bonnie','It rains, and all of Dallas comes down this pipe.',{any:true}],['clyde','Then let\'s not be in it long. It\'s up an inch since we got here.',{any:true,if:{party:2}}]]},
   {type:'sneak',at:In('dallas_armory',0,-6,'drain'),detectors:['trooper_0','trooper_1'],objective:'Come up inside the armory without being heard',
     spawn:[ped('trooper','guard','Guardsman',In('dallas_armory',-6,6),{count:2,spread:8,behavior:'guard',weapon:'rifle',faction:'guard'}),ped('nix','guard','Cpl. Horace Nix, quartermaster',In('dallas_armory',5,-3),{behavior:'work',faction:'civilian'})]},
   {type:'minigame',game:'lockpick',opts:{difficulty:3,label:'Gun cage'},objective:'Open the gun cage',checkpoint:true},
   {type:'interact',at:In('dallas_armory',-3,-6),prompt:'Pry open a crate',hold:3,objective:'See what the State of Texas is keeping',say:[['clyde','Axle. Brake drum. Half a radiator. This isn\'t guns, it\'s a Ford.',{any:true,nelson:'Axle. Brake drum. Half a radiator. That\'s a \'28 Ford! Where\'s the GUNS?'}],['bonnie','That\'s yellow paint. That\'s Tully\'s yard mark.',{any:true,if:{party:2}}]]},
   {type:'hold_up',key:'nix',objective:'Ask the quartermaster where his rifles are',failIf:[{dead:'nix'}],say:[
     ['nix','Oh, no. You\'re early. You were supposed to trip the wire on your way out.'],['clyde','Say that again.',{any:true,dillinger:'Hold on, Corporal. Say that again, slower.',kelly:'A famous one? ...How famous?'}],
     ['nix','Captain Teller\'s been selling them. A year now. The inspector comes tomorrow and there\'s sixty rifles gone, so there had to be a burglary. A famous one. He\'s outside. He\'s got nine men and a photographer.']]},
   {type:'collect',keys:['q_ledger'],objective:'Take the quartermaster\'s ledger. The Corporal would like you to sign for it',checkpoint:true,spawn:[pick('q_ledger','notebook',In('dallas_armory',5,-3),'The stores ledger')],say:[['bonnie','Sign here, Corporal. "Received, one lesson."',{any:true,st_clair:'Sign here, Corporal. "Received, one lesson." And date it.'}],['nix','I\'ve a wife at her mother\'s in Waco. I might go there now.'],['clyde','I\'d run.',{any:true,floyd:'I\'d run, son.'}]]},
  {type:'choice',prompt:'You know where the wire is now. Outside: a captain, nine men and a photographer, waiting for somebody famous.',checkpoint:true,options:[
    {id:'coats',text:'Put on guardsmen\'s greatcoats, and walk out past the camera',goto:'coats',effects:{flags:{rob_inv_portrait:true}}},
    {id:'drain',text:'Go back down the drain. It has been raining for three hours',goto:'drain'},
    {id:'wire',text:'Step on the wire. Give the man his picture',goto:'wire'}]},
  label('coats'),
  {type:'sneak',at:R('dallas_armory',46,4),radius:6,detectors:['teller','tellerman_0','tellerman_1','tellerman_2'],checkpoint:true,music:'tension',objective:'Walk past Captain Teller\'s ambush. Do not run, and do not salute the wrong man',failIf:[{detected:true}],onFail:{flags:{rob_inv_loud:true},heat:2},
    spawn:[who('teller',F('dallas_armory',-6,14),{faction:'police',weapon:'revolver',behavior:'guard',essential:true}),ped('tellerman','deputy','Teller\'s man',F('dallas_armory',6,12),{count:3,spread:9,behavior:'guard',weapon:'shotgun',faction:'police'}),ped('snapper','man_town','Photographer',F('dallas_armory',0,13))],
    say:L(`snapper: Hold it, soldier! One for the morning edition! Chin up!
clyde: Which side do you want?
> any
> kelly: Wait. WAIT. Get the profile.
teller: Never mind him! Watch the drain! They'll come up like rats!
snapper: Lovely. What's the name, son?
bonnie: Corporal Nix.
> any`)},
  jump('wire2','rob_inv_loud'),
  jump('out'),
  label('drain'),
  {type:'goto',at:deep({loc:'dallas_armory',dx:-52,dz:4},'drain'),radius:6,onFoot:true,limp:true,timeLimit:50,checkpoint:true,weather:'storm',music:'chase',objective:'The river is coming up the pipe to meet you. Get past the bend before it does',
    say:L(`bonnie: It was at my ankles when we came in!
> any
clyde: Hold on to the wall. And your hat. No, let the hat go.
> any
Teller's man: Captain! I ain't standing in this! It's got a DOG in it!`)},
  {type:'wait',seconds:4,teleport:at('hoover_camp',22,20),objective:'The water does the rest',checkpoint:true,say:L(`clyde: ...That was all of Dallas's bathwater. In one go.
> any
> st_clair: I shall send Mr. Doyle the bill for this coat.`)},
  {type:'collect',keys:['page'],timeLimit:40,objective:'The ledger has gone in the river. Get it before it floats to Houston',spawn:[pick('page','notebook',at('hoover_camp',34,26),'The stores ledger, wet')],say:L(`bonnie: It's only the margins that ran. His initials are fine. He pressed hard.
> any`)},
  jump('out'),
  label('wire'),
  {type:'interact',at:In('dallas_armory',3,3),prompt:'Step on the wire',hold:1,objective:'Trip the alarm, and be somewhere else when they come in',say:L(`clyde: Everybody ready? Smile.
> any`)},
  label('wire2'),
   {type:'plant',item:'tear_gas',at:F('dallas_armory',0,1),prompt:'Roll it down the front steps',checkpoint:true,heat:1,music:'chase',objective:'Teller\'s men are coming in at the front. The State of Texas has one crate left that nobody thought to sell: tear gas. Give it back to them',spawn:[pick('gas_can','tear_gas',In('dallas_armory',2,4),'Tear gas, property of the State'),who('teller',F('dallas_armory',-6,14),{faction:'police',weapon:'revolver',behavior:'guard',essential:true}),ped('tellerman','deputy','Teller\'s man',F('dallas_armory',6,12),{count:4,spread:8,behavior:'guard',weapon:'shotgun',faction:'police'})],
     say:[['teller','This is the police! Throw out the State\'s property!'],['clyde','You first, Captain!',{any:true,dillinger:'You first, Captain! You know where they go!'}]]},
   {type:'goto',at:R('dallas_armory',70,6),radius:9,timeLimit:45,objective:'Nine policemen are crying on the lawn. Straight through the middle of them, with a handkerchief, while nobody can see who is who',onFail:{heat:2},say:L(`tellerman_0: Captain? Captain, is that you?
clyde: Yes. Go home, son.
> any
teller: That was NOT ME!`)},
  label('out'),
   {type:'goto',at:'west_dallas_scrap',radius:12,checkpoint:true,objective:'Go and see Tully Banks',spawn:[who('tully','west_dallas_scrap')],music:'tension'},
   {type:'dialogue',with:'tully',lines:[
     ['tully','I figured you\'d come. I didn\'t run. Nothing in this yard runs.'],['clyde','Give me one reason, Tully.',{any:true,nelson:'Give me ONE reason, Tully.',ma_barker:'Look at me, Tully. I want the reason, not the cylinders.'}],
     ['tully','My boy Jimmy\'s in the county lockup on Teller\'s say-so. Two years, or I fill some boxes with scrap. I tried to tell you. I just kept talking about cylinders.'],
     ['tully','Last load never got sold. Twenty rifles, under the Studebaker. And you got the book. That\'s every card he holds, and I just gave you mine.']]},
   {type:'choice',prompt:'Twenty State rifles and a ledger with Captain Teller\'s initials on every page.',options:[
     {id:'dunning',text:'Give it all to Sergeant Dunning. He is the only honest one',goto:'dunning',effects:{opinions:{walt_dunning:25,roy_teller:-40,tully_banks:20},flags:{rob_teller_exposed:true},sympathy:10}},
     {id:'teller',text:'Sell Teller his own ledger, for cash and Tully\'s boy',goto:'teller',effects:{opinions:{walt_dunning:-10,roy_teller:-25,tully_banks:15},flags:{rob_teller_paid:true},money:500,sympathy:-3}}]},
   label('dunning'),
   {type:'goto',at:'dallas_court',radius:10,onFoot:true,objective:'Meet Sergeant Dunning on the courthouse steps',spawn:[who('dunning','dallas_court',{faction:'civilian',essential:true})]},
  jump('pose','rob_inv_portrait'),
  jump('report'),
  label('pose'),
  {type:'dialogue',with:'dunning',lines:L(`dunning: I have seen the early edition. "Corporal Nix, who raised the alarm." You make a smart soldier. Your collar is wrong.`)},
  label('report'),
   {type:'dialogue',with:'dunning',lines:[
     ['dunning','If you are here to give yourselves up, it is late, and there is a queue.',{any:true}],['bonnie','We\'re here to report a theft, Sergeant.',{any:true,dillinger:'No, Sergeant, I\'d like to report a theft. I know. I know.'}],
     ['dunning','Sixty rifles. I\'ve been eating lunch across from that man for nine years.'],['dunning','I am obliged to write down who gave me this. ..."Found on the courthouse steps." That is true. I am looking at it.'],['clyde','There\'s a kid in the lockup. Jimmy Banks.',{any:true,ma_barker:'There\'s a boy in the lockup, Sergeant. Banks. His father\'s been making himself ill.'}],['dunning','Not by morning.']]},
   jump('close'),
   label('teller'),
   {type:'goto',at:'dallas_garage',radius:12,objective:'Meet Teller at the Commerce Street Garage',spawn:[who('teller','dallas_garage',{faction:'civilian',essential:true})]},
   {type:'dialogue',with:'teller',lines:[['teller','Five hundred, and the boy walks. You could have asked for more. That\'s the trouble with country people.'],['bonnie','And that\'s the trouble with you, Captain. You never once wondered if we could copy.',{any:true,st_clair:'That is the trouble with you, Captain. You\'ve had the original in your hands for five minutes, and never asked me about the copy.'}],['teller','...You\'re bluffing.'],['bonnie','You\'ll lie awake finding out.',{any:true,st_clair:'You\'ll lie awake finding out. I\'d use the time to count.'}]]},
   {type:'hold_up',key:'teller',music:'tension',checkpoint:true,failIf:[{dead:'teller'}],objective:'He was never going to let you leave: there are four men with shotguns across the road, waiting for him to step out of the way. Do not let him',spawn:[ped('cl_a','gangster','Teller\'s gunman',R('dallas_garage',26,7),{count:2,spread:4,behavior:'guard',weapon:'shotgun'}),ped('cl_b','gangster','Teller\'s gunman',R('dallas_garage',-26,7),{count:2,spread:4,behavior:'guard',weapon:'shotgun'})],say:L(`teller: You can't walk out of here holding on to my arm.
bonnie: Why, Captain. People will think we're friends.
> any`)},
   {type:'escort',key:'teller',at:R('dallas_garage',85,4),objective:'Take the captain for a stroll down Commerce Street, close together, all of you, in step. Smile at the shotguns',failIf:[{dead:'teller'}],say:L(`cl_a_0: Captain? You want us to...
teller: NO. No. Good evening, boys. Fine evening. Go HOME.`)},
   label('close'),
   {type:'goto',at:'dallas_boxing',radius:9,objective:'Settle up with Knuckles'},
   {type:'dialogue',with:'knuckles',spawn:[who('knuckles',In('dallas_boxing'))],lines:[['knuckles','I didn\'t know it was a fix. On my mother. I took a dive myself in \'19 and I never slept right since.'],['clyde','Ten percent of a sack of brake drums, Knuckles. Want it now?',{any:true}],['knuckles','Keep it. And take this off the wall. A real one. Fella left it for a debt, and it\'s bad for the customers.']]}],
  rewards:{money:60,sympathy:2,fame:8,items:{crowbar:1},opinions:{knuckles_doyle:8},places:{dallas_armory:{guarded:true}},unlock:{weapons:['bar'],flags:{rob_inventory_done:true}}},
  medals:[{id:'nokill',text:'Kill nobody',test:'noKills'},{id:'aim',text:'Accuracy over 60%',test:'accuracy>60'},{id:'fast',text:'Finish inside 16 minutes',test:'time<960'}],
  news:{headline:'ARMORY CRATES HELD BRAKE DRUMS',body:'The State inspector opened the racks at Dallas on Thursday and found nine crates of automobile scrap. Captain Roy Teller had already announced the crime solved, with photographs. Asked how he came to have photographs, he referred this newspaper to his attorney.'},
  epilogue:'Jimmy Banks was home by Sunday. Teller\'s attorney found a clerk to blame, and the Captain kept his badge and lost his good temper, such as it was.' },

// ---------------------------------------------------------------- 11. MANSION: BELLE RIVE
{ id:'sm_robbery_ledger', title:'The Second Ledger', kind:'side', theme:'robbery', giver:giver('odessa','gibsland_church'), requires:{missions:[],flags:{},heatMax:1,afterDay:735}, date:'March 1934',
  blurb:'Thirty-one families farm Belle Rive on halves, and every year they owe the big house more. Sister Odessa does not hold with stealing. She would like to discuss who has been doing it.',
  setup:{hour:3,weather:'cloudy'},
  stages:[
   ...recall('led_hi','dr_odessa_drives',
     {with:'odessa',spawn:[who('odessa','gibsland_church')],lines:[['odessa','I drove past your car on the Sailes road last week and I did not hit it. You may be proud.'],['bonnie','We are, ma\'am. We moved it when we saw you coming.',{any:'We are, ma\'am. It got moved when we saw you coming.'}],['odessa','Hm. We emptied one company\'s book, you and I. There is an older one, and I was a coward not to start with it.',{any:'Hm. We emptied one company\'s book, some of us. There is an older one, and I was a coward not to start with it.'}]]},
     {with:'odessa',spawn:[who('odessa','gibsland_church')],lines:[['odessa','Take your hat off in here, young man. I know who you are. So does He. We have both decided to wait and see.',{any:'Take your hat off in here. I know who you are. So does He. We have both decided to wait and see.',blanche:'You were raised in a church, I can tell by how you shut the door. I know who you are. So does He. We have both decided to wait and see.',ma_barker:'Good evening, sister. Wipe your feet. I know who you are. So does He. We have both decided to wait and see.'}]]}),
   {type:'dialogue',with:'odessa',lines:[
     ['odessa','Belle Rive. Mrs. Eugenia Thorne sells our people seed at her price, buys their cotton at her price, and writes down the difference in a book. My own father died owing that book. He was born owing it.'],
     ['odessa','She has our communion silver up there as well. "Security." For a debt nobody in this church remembers making.'],
     ['clyde','You want the silver back.',{any:true}],['odessa','I want the book. Bring the silver so it doesn\'t get lonely.'],['odessa','An auditor comes from Shreveport at breakfast. Once he signs those pages they are the law. It is three o\'clock now, and you may have noticed that I am dressed.']]},
   {type:'goto',at:F('plantation_house',30,20),radius:14,checkpoint:true,objective:'Watch Belle Rive from the trees',music:'tension',
     spawn:[ped('delphine','woman_town','Delphine Archer, housekeeper',F('plantation_house',14,4),{essential:true}),ped('overseer','guard','Overseer',F('plantation_house',-16,6),{behavior:'guard',weapon:'shotgun',faction:'guard'})]},
   {type:'follow',key:'delphine',path:[B('plantation_house',30,-6),B('plantation_house',36,14),B('plantation_house',18,26)],min:7,max:45,objective:'Somebody has left the house with a lantern and a bundle. Follow her',say:[['bonnie','She keeps looking behind her. That\'s not a woman fetching ice.',{any:true}]]},
   {type:'dialogue',with:'delphine',checkpoint:true,lines:[
     ['delphine','You walk like cattle, both of you. Come away from the light.',{any:'You walk like cattle. Come away from the light.'}],['bonnie','What\'s in the bundle?',{any:true,nelson:'What\'s in the bundle? Come on, open it.'}],
     ['delphine','The truth. It weighs about four pounds. Mrs. Thorne\'s eyes went nine years ago. Since then I have read her the accounts every evening, and what I read is not what is written.'],
     ['delphine','There are two books. In hers, everybody owes. In mine, which is the one the store has honored, most of them have been clear since 1929. Nobody knows. If one person sang about it in the wrong place, it would end.'],
     ['delphine','Last fall she let the house to a baron, and I had to hide my book in a flour bin for a month. He was not a baron. He was not even tidy.'],
     ['clyde','And at breakfast a man comes who can see.',{any:true}],['delphine','And her book is in the safe, and I have never had the number. I was on my way to bury mine. Then you two came crashing through my camellias.',{any:'And her book is in the safe, and I have never had the number. I was on my way to bury mine. Then you came crashing through my camellias.'}]]},
   {type:'follow',key:'delphine',path:[In('plantation_house',-10,8,'cellar'),In('plantation_house',-6,2,'cellar'),In('plantation_house',-2,-4,'cellar')],min:1,max:14,objective:'Delphine has kept house here for nine years in the dark, for a woman who listens. Go up by the cellar stairs, and put your feet just where she puts hers',checkpoint:true,failIf:[{kills:1},{dead:'delphine'}],say:[['delphine','Third stair speaks. Step over it.']],spawn:[ped('thorne','woman_town','Mrs. Eugenia Thorne',In('plantation_house',3,2),{behavior:'sit',essential:true}),pick('silver','candlesticks',In('plantation_house',-4,-5),'Mount Zion communion silver'),ped('delphine','woman_town','Delphine Archer, housekeeper',In('plantation_house',-12,10,'cellar'),{essential:true})]},
   {type:'minigame',game:'safecrack',opts:{difficulty:3,label:'Belle Rive safe'},objective:'Open the safe'},
   {type:'collect',keys:['silver'],objective:'Take back Mount Zion\'s silver'},
  {type:'dialogue',with:'thorne',objective:'Stand very still',lines:[['thorne','Who is that? That is not Delphine. Delphine steps over the third stair.'],['bonnie','(whispers) Clyde, don\'t breathe.',{any:'(whispers) Don\'t breathe.',bonnie:'(whispers) {other}, don\'t breathe.'}]]},
  {type:'survive',seconds:22,checkpoint:true,weather:'rain',music:null,objective:'She is listening. Do not leave the room, and do not touch anything',failIf:[{distance:{key:'thorne',m:9}}],onFail:{flags:{rob_thorne_heard:true},heat:1},
    say:L(`thorne: The clock is where it should be. The rain is where it should be.
thorne: You are breathing through your nose. People do that when they are being clever.
thorne: I have sat in this chair for nine years, and I know every sound this house can make. I do not know you. Come closer, or run. I should like to hear which.`)},
  jump('bolted','rob_thorne_heard'),
  {type:'dialogue',with:'thorne',lines:[['thorne','I may be blind, but I am not deaf, and somebody is wearing scent. You are from the auditor. His secretary. You\'re early. What is your firm?',{any:'I may be blind, but I am not deaf, and somebody has walked in smelling of town. You are from the auditor. His secretary. You\'re early. What is your firm?',bonnie:'I may be blind, but I am not deaf, and somebody is wearing scent. You are from the auditor. His secretary. You\'re early. What is your firm?',st_clair:'I may be blind, but I am not deaf, and somebody is wearing very good scent. You are from the auditor. His secretary. You\'re early. What is your firm?'}]]},
   {type:'choice',prompt:'Mrs. Thorne is waiting for an answer.',options:[
     {id:'shreveport',text:'"The Shreveport office, ma\'am. We like to start before breakfast"',goto:'fooled',effects:{flags:{rob_thorne_fooled:true}}},
     {id:'dallas',text:'"Head office in Dallas, ma\'am"',goto:'rumbled'},
     {id:'scent',text:'"There\'s nobody here, ma\'am"',goto:'rumbled'}]},
   label('rumbled'),
   {type:'dialogue',with:'thorne',onDone:{heat:1},lines:[['thorne','He is from Shreveport. And you are a thief, and a poor one. Hobbs! HOBBS! There are people in my house!'],['delphine','I\'ll slow the overseer. Take the book!']]},
  jump('hobbs'),
  label('bolted'),
  {type:'dialogue',lines:L(`thorne: Ah. Run. Hobbs! HOBBS! There are people in my house, and they have dirty boots!
delphine: He'll come by the yard door. Not a shot, please. She'd know which gun it was.`)},
  label('hobbs'),
  {type:'eliminate',keys:['overseer'],checkpoint:true,music:'tension',failIf:[{kills:1}],objective:'Hobbs is at the yard door with his shotgun. Put him to sleep before he wakes the quarters'},
  jump('decide'),
   label('fooled'),
   {type:'dialogue',with:'thorne',lines:[['thorne','Industry. How unusual. You will find everything in order. I have it read to me each night, and I never knew a set of figures so soothing.'],['delphine','(softly) Yes, ma\'am. I do try.']]},
   label('decide'),
   {type:'choice',prompt:'Her ledger is in your hands. Dawn, and the auditor, are coming.',options:[
     {id:'copy',text:'Sit down with Delphine and make the two books agree',goto:'copy',effects:{opinions:{sister_odessa:10},flags:{rob_delphine_safe:true},sympathy:8}},
     {id:'burn',text:'Burn it. No book, no debt, and Delphine leaves tonight',goto:'burn',effects:{places:{plantation_house:{boarded:true}},flags:{rob_delphine_gone:true},sympathy:5}}]},
   label('copy'),
   {type:'minigame',game:'poem',opts:{difficulty:2,label:'Copy the hand',text:'Paid in full, the first of November, and nothing owing.'},checkpoint:true,timeLimit:140,onFail:{flags:{rob_ledger_short:true}},objective:'Help Delphine write nine years over again',say:[
     ['delphine','Her sevens have a bar through them. Mine do too, now.'],['bonnie','How many times do I write "paid in full"?',{any:true,st_clair:'How many times am I to write "paid in full"? I ask with pleasure.'}],['delphine','Thirty-one. Take your time over it. I would.']]},
  {type:'interact',at:{spawn:'audcar'},prompt:'Take the rotor arm out of his distributor',hold:3,timeLimit:90,checkpoint:true,music:'tension',objective:'The auditor is at the gate two hours early, and Delphine has nine names to go. Make sure he walks up that drive',onFail:{flags:{rob_ledger_short:true}},
    spawn:[ped('sills','banker','Mr. Orrin Sills, auditor',F('plantation_house',30,34),{essential:true,behavior:'wander'}),parked('audcar','ford_model_a','plantation_house',44)],
    say:L(`sills: I was told that there would be a man for my bag.
clyde: Yes, sir. That's us. It's a fair step to the house. Your motor's got a cough.
> any
> kelly: Your man for the bag, sir! And may I say, that motor doesn't sound at all well.
sills: It did not have one when I left Shreveport.
> any`)},
  jump('short','rob_ledger_short'),
  {type:'dialogue',with:'delphine',lines:L(`delphine: Thirty-one. The ink on the last one is still wet, so I have put the ham on top of it. He will look at the ham.`)},
  jump('leave'),
  label('short'),
  {type:'dialogue',with:'delphine',lines:L(`delphine: Twenty-six. He walked in on the twenty-seventh, so I dropped the coffee pot on the rest. All nine years, and the pot.
delphine: He was very kind about it. She was not. She has stopped my wages until Christmas.
bonnie: Can you stand that?
> any
delphine: Child, I have been waiting nine years to break something in that house.
> any: My dear, I have been waiting nine years to break something in that house.`),onDone:{flags:{rob_delphine_docked:true},money:-10}},
  jump('leave'),
   label('burn'),
   {type:'interact',at:B('plantation_house',18,26),prompt:'Burn the ledger',hold:3,objective:'Burn the book in the old ice house',checkpoint:true,say:[['delphine','Nine years of my best handwriting.'],['clyde','They\'ll know it was you.',{any:true,blanche:'They\'ll know that it was you.'}],['delphine','I should hope so. I have a sister in Dallas, and I am tired of reading aloud.']]},
   {type:'escort',key:'delphine',at:'shreveport_docks',heat:1,objective:'Get Delphine to Remy\'s boat at the Red River Docks',failIf:[{dead:'delphine'}],spawn:[who('remy',B('shreveport_docks',4,-4))],music:'chase',say:[['delphine','Drive as if you were paid to, Mr. Barrow.',{any:'Drive as if you were paid to, please.'}]]},
   {type:'dialogue',with:'remy',lines:[['remy','Madame. She\'s a small boat, but she never asks a question.'],['delphine','Then we shall get along. Tell Odessa the hymn numbers were always the balances. She\'ll laugh, once she\'s been angry.']]},
   label('leave'),
   {type:'deliver',item:'candlesticks',at:'gibsland_church',checkpoint:true,objective:'Bring the silver home to Mount Zion',spawn:[who('odessa','gibsland_church'),who('kern',F('gibsland_church',5,4),{faction:'civilian'})],music:'sorrow'},
   ...recall('led_end','rob_delphine_safe',
     {with:'odessa',lines:[['odessa','Nine years. She sat in that second pew every Sunday, and I preached at her about working for that house. She let me.'],['bonnie','She says please don\'t change your face when you see her.',{any:true,blanche:'She says please don\'t change your face when you see her.'}],['odessa','I have been keeping my face straight at Sheriff Kern since 1926. I can manage it for Delphine.'],['kern','I heard that, Sister.']]},
     {with:'odessa',lines:[['odessa','Gone? On Remy\'s boat? Before I could apologize?'],['bonnie','She said the hymn numbers were always the balances.',{any:true,blanche:'She said the hymn numbers were always the balances. I\'d wondered why we had ninety-one so often.'}],['odessa','The hymn... ninety-one, seventeen, one hundred and six... oh, that woman. Oh, that WOMAN.'],['kern','I see nothing here that needs a sheriff. Evening, Sister.']]})],
  rewards:{money:75,sympathy:8,fame:3,items:{heirloom:1,pie:1},opinions:{sister_odessa:25,amos_kern:5},unlock:{flags:{rob_belle_rive_free:true}}},
  medals:[{id:'camellia',text:'Never be spotted',test:'stealth'},{id:'gentle',text:'Kill nobody',test:'noKills'},{id:'dawn',text:'Finish inside 15 minutes',test:'time<900'}],
  news:{headline:'BELLE RIVE TENANTS OWE NOTHING, AUDITOR FINDS',body:'Thirty-one families on the Thorne place near Gibsland are clear of all debt, there being no page anywhere to say otherwise. Mrs. Eugenia Thorne is said to be astonished. A set of communion silver has also returned to Mount Zion Church, where Sister Odessa describes it as "back from its travels".'},
  epilogue:'On the first Sunday in April, Mount Zion sang for two hours and forty minutes, and nobody checked the hymn numbers.' },
],{
 sm_robbery_paste:{text:{
  'This part is Bonnie\'s':'This part wants a steady hand'}},
 sm_robbery_coat:{text:{
  'Police wish to speak':'Police wish to speak with some extra waiters who served at Mr. Harlan Whitlock\'s New Year ball and departed at speed. Captain Teller describes them as "shifty". Guests describe the cannoli as superb. Miss Lila Fontaine is reported to have held one note for thirty-one seconds.'}},
 sm_robbery_circus:{limp:true},
 sm_robbery_inventory:{limp:true},
 sm_robbery_ledger:{limp:true},
});
