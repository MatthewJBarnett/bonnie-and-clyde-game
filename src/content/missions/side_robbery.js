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
{ id:'sm_robbery_paste', title:'Paste', kind:'side', theme:'robbery', giver:giver('sol','dallas_pawn'), requires:{missions:[],flags:{},heatMax:1,afterDay:1}, date:'March 1932',
  blurb:'Pawnbroker Sol Adler wants his late wife\'s pearls back. They are in the window of a jeweler in Joplin.',
  setup:{hour:17,weather:'clear'},
  stages:[
   {type:'dialogue',with:'sol',objective:'Hear what Sol Adler wants',spawn:[who('sol',In('dallas_pawn',0,-3))],lines:L(`sol: There is a jeweler in Joplin named Fenn. He has a string of pearls in his case, with two little birds on the clasp. They belonged to my wife, Miriam. I want them back.
     bonnie: How did he get your wife's pearls?
     > any
     > st_clair: So they were yours first, Mr. Adler. How did you lose them?
     sol: I borrowed money from a bank two years ago, and I gave the pearls as security. I could not pay in time, so the bank sold them.
     clyde: Then we'll go in with a gun and take them.
     > any
     > dillinger: I can jump over his counter and have them in one minute.
     > nelson: I'll go in, show him a gun, and take them. That's easy.
     sol: No, please. I don't want anybody hurt. I have a copy made of glass. Ask to try on the real ones, and give him back the copy. He won't notice until you are gone.
     bonnie: I'll say that I'm getting married, and that I want to choose my present.
     > any: Then somebody has to play a rich customer. We'll ask to try them on.
     > blanche: I'll say that my husband is buying me a present. He should have, by now.
     > kelly: I'll play a rich man who is buying a present for his wife.
     > ma_barker: I'll say that they're for my son's wedding.
     > nelson: I'll say that they're for my wife, Helen. She'd like some real ones, too.
     > st_clair: I'll say that I am buying them for my niece. I have no niece, but he won't know that.
     sol: First, take a photograph of the clasp, so that I can be sure they are hers.`)},
   {type:'goto',at:'joplin_jeweler',radius:7,onFoot:true,objective:'Go to Mr. Fenn\'s shop in Joplin, Neosho Milling Jewelers',music:'town',spawn:[ped('fenn','banker','Lucian Fenn',In('joplin_jeweler',0,-3),{behavior:'work',essential:true}),ped('floorman','guard','Store guard',In('joplin_jeweler',3,3),{behavior:'wander',weapon:'revolver',faction:'guard'})],
     say:L(`clyde: You talk to the jeweler. I'll keep the guard busy.
     > any: One of us talks to the jeweler. The others keep the guard busy.
     > if party 2`)},
   {type:'switch',to:'bonnie',objective:'Play as Bonnie'},
   {type:'photograph',key:'fenn',objective:'Photograph Mr. Fenn holding up the pearls',failIf:[{kills:1}],say:L(`fenn: These are our finest pearls, madam. The birds on the clasp are doves. They stand for a faithful marriage.
     > any: These are our finest pearls. The birds on the clasp are doves. They stand for a faithful marriage.
     bonnie: They're lovely. May I take a picture of you holding them up?
     > any
     > as: buyer
     > kelly: Hold them up to the light, my good man. I want a picture for my wife.
     > ma_barker: Hold them up higher, young man. I haven't got my good glasses.`)},
  {type:'interact',key:'fenn',prompt:'Ask to try them on',hold:1.5,checkpoint:true,objective:'Ask Mr. Fenn if you can try on the pearls',failIf:[{kills:1}],say:L(`fenn: Certainly. They cost nine thousand dollars, so our guard will go with you. The mirror is at the far end of the shop.`)},
  {type:'sneak',at:In('joplin_jeweler',-4,2),radius:2.5,timeLimit:50,detectors:['floorman'],objective:'Go to the far mirror and exchange the pearls for Sol\'s copy while the guard is looking away',failIf:[{detected:true}],onFail:{flags:{rob_fenn_leaned:true,rob_fenn_two:true},heat:.5},
    say:L(`clyde: Excuse me, mister. How much is that big clock behind you?
> any
floorman: The price is on the tag, sir.
> any: The price is on the tag.
clyde: I can't read it from here. Would you look for me?
> any`)},
  jump('two','rob_fenn_two'),
  {type:'dialogue',objective:'Something is wrong with the pearls',lines:L(`bonnie: (Quietly.) Clyde, these pearls are fake. A real pearl feels rough if you rub it on your teeth. My mother had one. These are smooth, like glass.
     > any: (Quietly.) These pearls are fake. A real pearl feels rough if you rub it on your teeth. These are smooth, like glass.
     > bonnie: (Quietly.) These pearls are fake. A real pearl feels rough if you rub it on your teeth. My mother had one. These are smooth, like glass.
     > st_clair: (Quietly.) These pearls are fake. I have owned real ones, and they feel rough if you rub them on your teeth. These are smooth, like glass.
     > as: buyer
     clyde: So there are two copies, his and Sol's. Where are the real ones?
     > any
     > if party 2
     > ma_barker: So there are two copies, his and Sol's. Then where are that poor woman's real pearls?
     bonnie: Mr. Fenn must know. He's sweating, and it's cold in here.
     > any`)},
   {type:'choice',prompt:'Mr. Fenn has sold the real pearls and is showing a copy. His account book will say who bought them. How do you get it?',options:[
     {id:'lean',text:'Threaten Mr. Fenn now',goto:'lean',effects:{flags:{rob_fenn_leaned:true}}},
     {id:'cellar',text:'Wait until the shop closes, and break in through the coal cellar',goto:'cellar',effects:{flags:{rob_fenn_cellar:true}}}]},
  label('two'),
  {type:'dialogue',with:'fenn',spawn:[ped('floorman','guard','Store guard',In('joplin_jeweler',-3,1),{weapon:'revolver',faction:'guard'})],lines:L(`floorman: Mr. Fenn! They've got a second necklace! They were going to switch it for yours!
fenn: Give them both to me. Which one is ours?
floorman: I don't know, sir. They look the same.
bonnie: They're both glass, Mr. Fenn. You're selling a fake for nine thousand dollars.
> any
     > st_clair: They are both glass, Mr. Fenn. A jeweler should be able to see that.`)},
  label('lean'),
   {type:'hold_up',key:'fenn',objective:'Make Mr. Fenn tell you where the real pearls are',onDone:{heat:1.5},failIf:[{dead:'fenn'}],say:L(`bonnie: These pearls are glass, Mr. Fenn. Where are the real ones?
     > any
     fenn: I don't know what you mean!
     clyde: Tell us, or we'll tell the whole street that you sell fakes.
     > any
     > nelson: Tell us right now! I don't like to wait!
     fenn: I sold them in January! The buyer's name is in my account book, under the counter!`)},
  {type:'chase',key:'fenn',distance:3.5,timeLimit:28,checkpoint:true,heat:1.5,music:'chase',path:[In('joplin_jeweler',0,-6),B('joplin_jeweler',0,4),B('joplin_jeweler',12,5),In('joplin_jeweler',2,-3,'cellar')],
    objective:'Mr. Fenn has broken his own window, so that he can say he was robbed. Now he is running to the cellar to burn his account book. Catch him',onFail:{flags:{rob_fenn_burned:true}},
    say:L(`fenn: Help! I've been robbed! They took the pearls!
floorman: Mr. Fenn, you broke that window yourself!
fenn: Be quiet, Grady! Call the police!`)},
  jump('burnt','rob_fenn_burned'),
  jump('ledger'),
  label('cellar'),
   {type:'wait',seconds:12,objective:'Wait for the shop to close',say:[['clyde','Six o\'clock. They\'re closing. The guard is staying, but he\'s fallen asleep in his chair.',{dillinger:'Six o\'clock. They\'re closing. The guard is staying, but he\'s asleep in his chair. I always learn a guard\'s habits first.',any:true}]]},
   {type:'sneak',at:In('joplin_jeweler',0,-4,'cellar'),detectors:['floorman'],objective:'Get in through the coal cellar without waking the guard',checkpoint:true,failIf:[{detected:true}],onFail:{flags:{rob_fenn_burned:true},heat:1},say:[['bonnie','Walk slowly. The coal makes a noise under your feet.',{kelly:'Walk slowly, and don\'t touch the walls. This is a camel hair coat.',bonnie:'Walk slowly. The coal makes a noise under your feet, and this is my good dress.',any:true}]]},
  jump('burnt','rob_fenn_burned'),
  {type:'minigame',game:'safecrack',opts:{difficulty:2,label:'Fenn\'s private safe'},timeLimit:90,objective:'Open Mr. Fenn\'s safe before somebody comes down',onFail:{flags:{rob_fenn_burned:true}},
    say:L(`clyde: Somebody is walking around upstairs, and it isn't the guard. Hurry.
> any`)},
  jump('burnt','rob_fenn_burned'),
  {type:'photograph',key:'fenn',optional:true,timeLimit:35,objective:'Mr. Fenn is breaking his own shop window, so that he can say he was robbed. Go up and photograph him doing it',spawn:[ped('fenn','banker','Lucian Fenn',In('joplin_jeweler',1,5),{behavior:'work',essential:true})],
    onDone:{flags:{rob_fenn_photo:true},sympathy:1},onFail:{flags:{rob_fenn_unseen:true}},say:L(`fenn: There. The insurance company will have to believe that somebody broke in.
bonnie: He's going to say that he was robbed, and take the insurance money.
> any
     > dillinger: He's going to blame bandits, and take the insurance money. Bankers have done that to me, too.`)},
  jump('ledger'),
  label('burnt'),
  {type:'interact',at:In('joplin_jeweler',2,-3,'cellar'),prompt:'Pull the account book out of the furnace',hold:2,timeLimit:45,checkpoint:true,failMessage:'The account book has burned.',objective:'Mr. Fenn has thrown the account book into the furnace. Save what is left of it',say:L(`bonnie: "January 9. Pearls with dove clasp, genuine. Sold to H. W." The rest of the name is burned.
> any
clyde: Is there an address?
> any
> if party 2
bonnie: Yes. Swiss Avenue, in Dallas. Sol may know who that is.
> any`)},
  jump('run'),
  label('ledger'),
   {type:'interact',at:In('joplin_jeweler',-2,-4),prompt:'Read the account book',hold:0,checkpoint:true,objective:'Find out who bought the real pearls',say:[
     ...L(`bonnie: "January 9. Pearls with dove clasp, genuine. Sold to Harlan Whitlock, Swiss Avenue, Dallas."
     > any
     > st_clair: "January 9. Pearls with dove clasp, genuine. Sold to Harlan Whitlock, Swiss Avenue, Dallas." At least Mr. Fenn keeps clear accounts.
     clyde: Whitlock owns the bank that lent Sol the money. So the bank sold Sol's pearls, and then the banker bought them for himself.
     > any
     > if party 2
     > st_clair: Whitlock owns the bank that lent Sol the money. So his bank sold Sol's pearls, and then he bought them for himself. I never cheated a customer that way in my own business.
     bonnie: And look here. On Monday Mr. Fenn insured the fake ones for nine thousand dollars. He wanted somebody to rob him.
     > any
     > if party 2`)]},
  label('run'),
   {type:'interact',at:R('joplin_jeweler',10,1),prompt:'Throw the glass jewelry into the road',hold:2,timeLimit:35,music:'chase',checkpoint:true,objective:'A crowd and the police are in front of the shop. Throw a tray of glass jewelry into the road. They will think that it is real and stop to pick it up',
     onFail:{heat:1.5,flags:{rob_tray_kept:true}},spawn:[ped('jop_crowd','man_town','Citizen of Joplin',R('joplin_jeweler',14,3),{count:6,spread:8,behavior:'wander'}),ped('jop_cop','deputy','Joplin policeman',R('joplin_jeweler',20,2),{essential:true,behavior:'idle'})],failIf:[{character:'dead'}],
     say:L(`fenn: Stop those bandits! They've taken nine thousand dollars' worth of jewels!
clyde: Here they are, folks! Take what you like!
> any
     > kelly: Here they are, folks! Take what you like! It's a present from George Kelly!
jop_crowd_0: Diamonds! That one's mine! I saw it first!
jop_cop: Leave those alone! That's evidence!`)},
  jump('tray_kept','rob_tray_kept'),
  {type:'dialogue',lines:L(`bonnie: They're all picking up glass. Even the policeman.
> any
clyde: Then walk to the car. Don't run, or they'll look at us.
> any
> if party 2`)},
  jump('tray_end'),
  label('tray_kept'),
  {type:'goto',at:R('joplin_jeweler',-70,4),radius:9,onFoot:true,objective:'The crowd is looking at you. Go down the hill and around the corner of the depot road'},
  label('tray_end'),
   {type:'goto',at:'dallas_pawn',radius:8,objective:'Go back to Sol Adler and tell him who has the pearls',checkpoint:true},
  jump('page','rob_fenn_burned'),
  jump('snap','rob_fenn_photo'),
  jump('birds'),
  label('page'),
  {type:'dialogue',with:'sol',spawn:[who('sol',In('dallas_pawn',0,-3))],lines:L(`sol: "H. W., Swiss Avenue." I know who that is. Harlan Whitlock. He owns the bank that lent me the money.`)},
  jump('birds'),
  label('snap'),
  {type:'dialogue',with:'sol',spawn:[who('sol',In('dallas_pawn',0,-3))],lines:L(`sol: This picture shows Mr. Fenn breaking his own window. I will mail it to his insurance company.`)},
  label('birds'),
  {type:'dialogue',with:'sol',spawn:[who('sol',In('dallas_pawn',0,-3))],lines:L(`sol: Yes, this is Miriam's clasp. One of the birds has lost its eye.
     bonnie: Harlan Whitlock has the pearls now, Mr. Adler. They're in his house on Swiss Avenue.
     > any
     sol: Whitlock! So he took them for himself.
     clyde: We can break in and get them for you.
     > any
     > nelson: Then let's go and rob him tonight!
     sol: Not yet. The house is guarded. But he gives a big party once a year, and then strangers can walk in. I will send for you when I know the date. Here is money for your trouble.`)}],
  rewards:{money:85,sympathy:2,fame:2,items:{stethoscope:1,brooch:1},opinions:{sol_adler:10},places:{joplin_jeweler:{guarded:true}},unlock:{flags:{rob_paste_done:true}}},
  medals:[{id:'quiet',text:'Kill nobody',test:'noKills'},{id:'whole',text:'Take no damage',test:'noDamage'},{id:'quick',text:'Finish inside 12 minutes',test:'time<720'}],
  news:{headline:'JEWELER CLAIMS $9,000 LOSS; INSURER REFUSES TO PAY',body:'Mr. Lucian Fenn of Joplin told police that bandits took his finest pearls. The insurance company examined a bead that was found on the floor and says it is glass. It has asked Mr. Fenn to explain.'},
  epilogue:'Lucian Fenn sold his shop to a Mr. Clore and left for Tulsa that week.' },

// ---------------------------------------------------------------- 2. OIL PAYROLL
{ id:'sm_robbery_manna', title:'Manna', kind:'side', theme:'robbery', giver:giver('moses','dallas_barber'), requires:{missions:[],flags:{},heatMax:2,afterDay:153}, date:'August 1932',
  blurb:'An oil company drops its payroll from an airplane, because the roads are full of robbers. Moses Tate\'s nephew works there, and he has not been paid for five weeks.',
  setup:{hour:14.5,weather:'clear'},
  stages:[
   {type:'dialogue',with:'moses',objective:'Sit down in Moses Tate\'s barber chair',spawn:[who('moses',In('dallas_barber',0,-2),{behavior:'work'})],lines:L(`moses: Sit down. My nephew Calvin works on an oil well at Kilgore, for a man named Jack Rusk. Rusk has not paid his men in five weeks.
     clyde: Why not? Has he run out of money?
     > any
     moses: He says not. He says the roads are too dangerous, so the payroll comes by airplane. Every Friday the pilot sees a white cross and two smoke fires, and drops a sack there. But the men never get their money.
     bonnie: So if we make a cross of our own, he'll drop the sack to us.
     > any
     moses: Yes. I want you to open that sack before Rusk gets it. If there is money in it, it belongs to those men.`)},
   {type:'goto',at:'love_field',radius:14,objective:'Go to Love Field and find out from the pilot where he drops the payroll today',spawn:[who('wes','love_field',{behavior:'work'})]},
   {type:'dialogue',with:'wes',lines:L(`wes: Morning! I'm Wes Tolliver. Do you want a ride? It's a dollar.
     bonnie: Not today, thank you. We like watching the planes. Where are you flying to?
     > any
     > nelson: No, thanks. I'm only watching. Where are you flying to?
     wes: To the oil field, southeast of the lake. I drop a sack for the oil company at four o'clock. They lay out a white cross and light two smoke fires, so I can find the place.`)},
   {type:'collect',keys:['sheet_0','sheet_1'],objective:'You need white cloth for a cross. Take two bedsheets from the clothesline at the White Rock boathouse',checkpoint:true,failIf:[{kills:1}],
     spawn:[pick('sheet_0','dress_cloth',at('white_rock',30,20),'Bedsheet'),pick('sheet_1','dress_cloth',at('white_rock',34,20),'Bedsheet')],
     say:[['bonnie','I\'m leaving a dollar on the line, to pay for the sheets.',{ma_barker:'These are good sheets. I\'m leaving her two dollars for them.',blanche:'I don\'t like taking another woman\'s washing. I\'m leaving her a dollar for the sheets.',any:'Leave a dollar on the line, to pay for the sheets.'}]]},
  {type:'goto',at:field(0,-14),radius:16,checkpoint:true,objective:'Take the sheets to the open ground between the lake and the oil field, where the pilot will see your cross first'},
  {type:'interact',timeLimit:45,onFail:{flags:{rob_manna_late:true}},at:field(0,0),prompt:'Lay out the white cross',hold:3,objective:'It is ten to four. Lay out the sheets as a white cross',checkpoint:true,say:[['clyde','Pull that corner straight. It has to look like a cross from up there.',{any:true,if:{party:2}}]]},
  {type:'interact',at:field(34,8),prompt:'Light the smudge fire',hold:2,timeLimit:30,objective:'The airplane is coming. Light the first smoke fire',onFail:{flags:{rob_manna_late:true}}},
  {type:'interact',at:field(-34,10),prompt:'Light the smudge fire',hold:2,timeLimit:26,objective:'Light the second smoke fire on the other side',onFail:{flags:{rob_manna_late:true}}},
  jump('overhead','rob_manna_late'),
   {type:'cutscene',title:'Friday, four o\'clock',shots:[
     {cam:{at:field(0,0),from:[14,2.2,18],look:field(0,0),fov:38,move:[-3,.6,0]},dur:4.5,lines:[['bonnie','There\'s the airplane!',{any:true}]]},
     {cam:{at:field(0,0),from:[-6,28,30],look:field(0,0),fov:46,move:[0,-6,-8]},dur:4.5,lines:[['clyde','He\'s seen our cross. He\'s dropping the sack!',{any:true,if:{party:2}}]]}]},
  {type:'collect',keys:['sack'],timeLimit:40,objective:'The sack has landed a long way off, and men are running for it from the oil field. Get there first',music:'chase',onFail:{flags:{rob_manna_beaten:true}},
    spawn:[pick('sack','satchel',field(88,52),'Payroll sack'),ped('calvin','worker','Calvin Tate',field(170,100),{resident:'calvin_tate',essential:true,behavior:'follow'}),ped('crew','worker','Roughneck',field(178,106),{count:4,spread:5,behavior:'follow'})],
    say:L(`crew_0: Hey! That's our pay! Leave it alone!
clyde: Get to it before they do!
> any`)},
  jump('opened','rob_manna_beaten'),
  {type:'dialogue',objective:'Open the sack',lines:L(`bonnie: There's no money in here! It's full of cut-up newspaper, and there's a note. "Boys, please wait one more Friday. The well will pay. Your friend, Jack Rusk."
     > any
     > kelly: There's no money in here! It's cut-up newspaper, and one of the pieces is about me! And there's a note. "Boys, please wait one more Friday. The well will pay. Your friend, Jack Rusk."
     calvin: Drop that sack! I'm Calvin Tate, and that's our pay you've got there. Who are you?`)},
   {type:'choice',prompt:'Calvin and his crew think that you have robbed them. What do you do?',options:[
     {id:'truth',text:'Give Calvin the note from Rusk',goto:'truth',effects:{sympathy:2}},
     {id:'bluff',text:'Say that you are the company\'s paymasters',goto:'bluff'}]},
   label('bluff'),
   {type:'survive',seconds:25,objective:'The men do not believe you. Stay on your feet, and do not shoot',music:'tension',failIf:[{dead:'calvin'},{kills:1}],say:[['crew_0','You\'re the paymasters? You owe us five weeks\' wages! Get them, boys!']]},
   {type:'dialogue',with:'calvin',lines:L(`calvin: Stop! Stop fighting! Look in the sack. There's only newspaper in it. Rusk has cheated us again.
     clyde: Your uncle Moses sent us. He wanted to know why you weren't getting paid.
     > any
     > floyd: I've worked in the oil fields, so I know what it's like not to be paid. Your uncle Moses sent us to help.`)},
  jump('calvin_tells'),
  label('overhead'),
  {type:'goto',at:'kilgore_field',radius:22,inVehicle:true,timeLimit:220,checkpoint:true,music:'chase',failMessage:'The airplane is out of sight.',objective:'You were too late with the fires, so the pilot has flown on. Follow the airplane to the oil field',
    spawn:[ped('calvin','worker','Calvin Tate',F('kilgore_field',5,6),{resident:'calvin_tate',essential:true}),ped('crew','worker','Roughneck',F('kilgore_field',9,8),{count:4,spread:5,behavior:'sit'})],
    say:L(`bonnie: He's going to the real cross. We have to be there when they open the sack.
> any`)},
  label('opened'),
  {type:'dialogue',with:'calvin',lines:L(`calvin: If you've come to rob us, you're too late. Look in the sack. It's only cut-up newspaper.
crew_0: There's a note, too. "Boys, please wait one more Friday. The well will pay. Your friend, Jack Rusk." We got the same note in July.
bonnie: Are you Calvin? Your uncle Moses sent us. He's worried about you.
> any`)},
  jump('calvin_tells'),
   label('truth'),
   {type:'dialogue',with:'calvin',lines:L(`calvin: "Please wait one more Friday." Rusk sent us the same note in July.
     bonnie: Your uncle Moses sent us, Calvin. He's worried about you. Do you know where the money is?
     > any`)},
   label('calvin_tells'),
   {type:'goto',at:'kilgore_saloon',radius:9,onFoot:true,checkpoint:true,objective:'Find Jack Rusk in the back room of the Boomtown Dance Hall',music:'speakeasy',
     spawn:[who('rusk',In('kilgore_saloon',2,-6),{behavior:'sit',essential:true}),ped('calvin','worker','Calvin Tate',F('kilgore_saloon',3,3),{resident:'calvin_tate',essential:true}),ped('crew','worker','Roughneck',F('kilgore_saloon',6,3),{count:4,spread:4}),ped('rusk_man','gangster','Rusk\'s man',In('kilgore_saloon',-3,-4),{behavior:'guard',weapon:'revolver',faction:'guard'})],
     say:[['calvin','Rusk takes our pay out of the bank every Friday at noon. Then he gambles with it, in the back room of the dance hall. One of the waiters told me.']]},
   {type:'dialogue',with:'rusk',lines:L(`rusk: Sit down, sit down! I'm Jack Rusk. We always have room for another player.
     clyde: Is that your men's pay on the table, Mr. Rusk?
     > any
     > st_clair: Is that your men's pay on the table, Mr. Rusk? You should gamble with your own money.
     rusk: It's only a loan. When I win, I'll have enough to drill a second well, and I'll pay them all double.
     bonnie: And you've been losing for five weeks. Deal us in, Mr. Rusk.
     > any: And you've been losing for five weeks. Deal the cards, Mr. Rusk.
     > dillinger: And you've been losing for five weeks. Deal me in, Mr. Rusk. I like cards.`)},
  {type:'choice',prompt:'The men\'s wages are on the table in front of Jack Rusk. How do you get them back?',checkpoint:true,options:[
    {id:'cards',text:'Play cards with him for the money',goto:'cards'},
    {id:'crew',text:'Open the alley door and let his unpaid men in',goto:'crew',effects:{flags:{rob_rusk_brawl:true}}}]},
  label('cards'),
   {onFail:{flags:{sm_robbery_manna_lost_poker:true}},type:'minigame',game:'poker',opts:{stake:40,opponents:['Jack Rusk','Tool-pusher','Lease man'],target:'bust'},objective:'Win the payroll off Jack Rusk',checkpoint:true},
  jump('busted','sm_robbery_manna_lost_poker'),
  jump('won'),
  label('busted'),
  {type:'dialogue',with:'rusk',lines:L(`rusk: I win again! Better luck next week.
calvin: Mr. Rusk! That's my wages you're gambling with!
rusk: Calvin? Who let you in here? Throw him out, boys!`)},
  label('crew'),
  {type:'eliminate',keys:['rusk_man','floor_0','floor_1','floor_2'],checkpoint:true,music:'speakeasy',objective:'Knock out Rusk\'s men. Use only your fists, because the hall is full of people',failIf:[{kills:1}],
    spawn:[ped('floor','gangster','Dance hall bouncer',In('kilgore_saloon',0,2),{count:3,spread:5,behavior:'hostile',weapon:'fists',faction:'criminal'}),ped('crew','worker','Roughneck',In('kilgore_saloon',-2,-1),{count:4,spread:4,behavior:'follow',faction:'gang'})],
    say:L(`Bandleader: Keep playing, boys! Don't stop, or they'll all start fighting!
crew_1: You've been gambling with our pay for five weeks!`)},
  {type:'collect',keys:['pot'],objective:'Take the money off the table',spawn:[pick('pot','bank_sack',In('kilgore_saloon',2,-5),'Five weeks of wages')],say:L(`rusk: Leave that alone! I need that money for the second well!
calvin: It isn't your money, Mr. Rusk. It's ours.`)},
  label('won'),
   {type:'choice',prompt:'You have the five weeks\' wages. What do you do with them?',options:[
     {id:'pay',text:'Give the money to Calvin and his crew',goto:'pay',effects:{opinions:{moses_tate:20,jack_rusk:-15},flags:{rob_crew_paid:true},sympathy:8,money:40}},
     {id:'keep',text:'Keep the money',goto:'keep',effects:{opinions:{moses_tate:-15,jack_rusk:-25},places:{kilgore_saloon:{guarded:true}},flags:{rob_crew_stiffed:true},money:260,sympathy:-7}}]},
   label('pay'),
   {type:'interact',at:'kilgore_field',prompt:'Pay the crew',hold:0,objective:'Hand out the wages at the Kilgore field',spawn:[ped('line','worker','Roughneck',F('kilgore_field',4,5),{count:5,spread:6})],
     say:L(`line_0: This is real money! It's all here, five weeks of it!
     line_1: Who are you? Who should we thank?
     bonnie: Thank Moses Tate, the barber. He sent us.
     > any
     > floyd: Thank Moses Tate, the barber. And buy your families something to eat.`)},
   jump('close'),
   label('keep'),
   {type:'sneak',at:R('kilgore_saloon',34,4),radius:7,onFoot:true,detectors:['kil_sheriff'],music:'tension',objective:'Rusk has called a constable. Walk out of the dance hall with the money without being seen',failIf:[{detected:true}],onFail:{heat:1.5,flags:{rob_pot_seen:true}},
     spawn:[ped('kil_sheriff','deputy','Oil field constable',F('kilgore_saloon',3,4),{essential:true,behavior:'guard'})],say:L(`rusk: Constable! They've taken my payroll!
     kil_sheriff: Your payroll? What was it doing on a card table, Mr. Rusk?`)},
   label('close'),
   {type:'goto',at:'dallas_barber',radius:8,objective:'Go back to Moses Tate and tell him what happened'},
   ...recall('manna_end','rob_crew_paid',
     {with:'moses',spawn:[who('moses',In('dallas_barber',0,-2))],lines:L(`moses: Calvin telephoned me. He says that you gave the men every cent they were owed. Thank you. You will never pay for a haircut here again.`)},
     {with:'moses',spawn:[who('moses',In('dallas_barber',0,-2))],lines:L(`moses: Calvin telephoned me. He says that you got the money back from Rusk, and that you kept it. I sent you to help those men. Please do not come here for favors again.`)})],
  rewards:{money:60,sympathy:0,fame:3,items:{jerrycan:1},unlock:{flags:{rob_manna_done:true,rob_wes_met:true}}},
  medals:[{id:'clean',text:'Kill nobody',test:'noKills'},{id:'whole',text:'Take no damage',test:'noDamage'},{id:'quick',text:'Finish inside 14 minutes',test:'time<840'}],
  news:{headline:'OIL MAN\'S PAYROLL WAS NEWSPAPER',body:'Laborers at the Kilgore field say that their pay sacks, dropped by airplane for five weeks, held only cut-up copies of this newspaper. Mr. Jack Rusk calls it "a bookkeeping delay".'},
  epilogue:'Jack Rusk did not strike oil until November.' },

// ---------------------------------------------------------------- 3. MINE PAYROLL
{ id:'sm_robbery_payday', title:'Payday, Less Deductions', kind:'side', theme:'robbery', giver:giver('stan','joplin_saloon'), requires:{missions:[],flags:{},heatMax:1,afterDay:184}, date:'September 1932',
  blurb:'The bank sends dollars to the mine every Friday, but the miners are paid in paper that only the company store accepts. Big Stan Kowalski wants to know who takes the dollars.',
  setup:{hour:9,weather:'cloudy',weapons:{dynamite:2}},
  stages:[
   {type:'dialogue',with:'stan',objective:'Talk to Big Stan at the House of Lords',spawn:[who('stan',In('joplin_saloon',0,2)),who('ruby',In('joplin_saloon',2,-5),{behavior:'work'})],lines:L(`stan: Look at this. The mine pays us with company paper, not with money. It says one dollar. At company store it buys sixty cents of beans. No other store takes it.
     bonnie: Doesn't the mine have any real money?
     > any
     stan: Yes! Every Friday the bank sends dollars. The paymaster, Virgil Odom, brings them in a car. When he opens the box at the mine, is only paper inside. Somebody takes our dollars on the way.
     clyde: So we follow the car today and find out who it is.
     > any
     > dillinger: You want me to hold up a payroll, Stan? I'd be glad to. We'll follow the car today and find out who takes the money.
     stan: Yes. And you bring dollars back to us. Take two sticks of dynamite from the powder house. Maybe you need to open a door.`)},
   {type:'goto',at:'joplin_bank',radius:35,inVehicle:true,objective:'Wait in a car near the Miners State Bank until the payroll car leaves',checkpoint:true,
     spawn:[ped('stroud','banker','Virgil Odom',F('joplin_bank',4,3),{essential:true}),parked('paycar','bank_car','joplin_bank',0,{driver:'stroud',locked:true})],
     say:[['bonnie','That\'s Virgil Odom, the paymaster, with the money box on his lap.',{any:true}]]},
   {type:'follow',key:'paycar',path:['joplin_station','commerce_mine'],min:18,max:130,objective:'Follow the payroll car, but not too close',checkpoint:true,onFail:{flags:{rob_payday_loud:true}},
     say:L(`clyde: He's stopped at the depot, and the guard has gotten out. Now he's driving on alone.
     > any
     bonnie: So nobody will see what he does with the money.
     > any
     > if party 2`)},
  jump('barred','rob_payday_loud'),
   {type:'sneak',at:F('commerce_mine',22,6),detectors:['mineguard_0','mineguard_1'],objective:'Get to the pay shack behind the mine tower without being seen',checkpoint:true,failIf:[{detected:true}],onFail:{flags:{rob_payday_loud:true},heat:1},music:'tension',
     spawn:[ped('mineguard','guard','Company guard',F('commerce_mine',0,5),{count:2,spread:9,behavior:'guard',weapon:'shotgun',faction:'guard'})],say:[['clyde','There are two guards with shotguns. Keep behind the tower.',{floyd:'There are two guards with shotguns. The miners haven\'t got a dollar, and the company is still scared of them. I\'ve seen that before.',any:true}]]},
  jump('barred','rob_payday_loud'),
  jump('odom'),
  label('barred'),
  {type:'eliminate',keys:['mineguard_0','mineguard_1'],checkpoint:true,music:'shootout',objective:'Mr. Odom has seen you and locked himself in the pay shack. Deal with his guards',
    spawn:[ped('mineguard','guard','Company guard',F('commerce_mine',14,6),{count:2,spread:7,behavior:'hostile',weapon:'shotgun',faction:'guard'})],say:L(`mineguard_0: That's the car that followed Mr. Odom from the bank! Stop them!`)},
  {type:'destroy',keys:['shack_door'],objective:'Break down the door of the pay shack',spawn:[{key:'shack_door',type:'prop',prop:'crate',at:F('commerce_mine',22,6)}]},
  label('odom'),
  {type:'hold_up',key:'stroud',checkpoint:true,objective:'Make Mr. Odom tell you where the dollars go',failIf:[{dead:'stroud'}],spawn:[ped('stroud','banker','Virgil Odom',F('commerce_mine',22,4),{essential:true})],say:L(`bonnie: Mr. Odom, where are the miners' dollars?
     > any
     > st_clair: Good morning, Mr. Odom. I want to check your accounts. Where are the miners' dollars?
     stroud: Superintendent Kell takes them! He runs this mine! He locks the money in a cage, down in the old Number Four tunnel. At night he takes it out through the quarry.
     clyde: And you never told anybody?
     > any
     > nelson: You knew all that, and you didn't tell anybody?
     stroud: I was afraid of him. But I've written down every dollar. Here's the list. Take it!`)},
   {type:'interact',at:deep(B('commerce_mine',-6,2),'mine'),prompt:'Go down into the Number Four tunnel',hold:0,objective:'Find the entrance to the Number Four tunnel',checkpoint:true,say:[['clyde','I\'ll go first with the lamp. Stay close to me.',{kelly:'I\'ll carry the lamp, but I don\'t want to go first. And I don\'t want to go last.',any:true,if:{party:2}}]]},
   {type:'plant',item:'dynamite',at:deep(B('commerce_mine',-10,4),'mine'),fuse:9,objective:'Blow the lock off Kell\'s cage with dynamite, and stand well back'},
   {type:'dialogue',with:'leo',objective:'A man was sitting beside the cage. Talk to him',spawn:[ped('leo','worker','Leo Marsh',deep(B('commerce_mine',-16,6),'mine'),{behavior:'surrender',essential:true}),
       ...[0,1,2].map(i=>pick('cash_'+i,'silver_coins',deep(B('commerce_mine',-9-i*2,5),'mine'),'Sack of wages'))],lines:[
     ...L(`leo: Don't shoot! I haven't got a gun!
     clyde: I saw you with Stan this morning. You were collecting money for the strike.
     > any
     leo: I'm Leo Marsh. I'm the treasurer of Stan's union. Kell pays me eighteen dollars a week to guard this cage, and to tell him what Stan is planning.
     bonnie: You're spying on your own friends? Why?
     > any
     leo: My little girl has tuberculosis. The hospital costs eighteen dollars a week, and I couldn't get it anywhere else.`)]},
  {type:'collect',keys:['cash_0','cash_1'],checkpoint:true,music:'shootout',heat:1,objective:'The guards heard the explosion and are coming down. Pick up two of the money sacks and fight them off',
    spawn:[ped('drift','guard','Company guard',deep(B('commerce_mine',-2,1),'mine'),{count:3,spread:3,behavior:'hostile',weapon:'revolver',faction:'guard'})],
    say:L(`Company guard: They're down by the cage! Put the lamps out, so they can't find the way back!
leo: I know another way out! I'll show you!`)},
   {type:'choice',prompt:'Leo has been spying on Stan to pay for his daughter\'s hospital. Stan will ask who was guarding the cage. What will you tell him?',options:[
     {id:'cover',text:'Nothing. Leo carries the third sack and shows you the other way out',goto:'cover',effects:{opinions:{stan_kowalski:10},flags:{rob_leo_covered:true},sympathy:4}},
     {id:'name',text:'The truth: it was Leo',goto:'named',effects:{flags:{rob_leo_named:true}}}]},
   label('named'),
   {type:'chase',key:'leo',distance:5,path:[F('commerce_mine',30,14),F('commerce_mine',60,40)],objective:'Leo is running away with the third sack. Catch him',failIf:[{dead:'leo'}],say:[['leo','I can\'t face Stan! Let me go!']]},
  jump('sack3'),
  label('cover'),
  {type:'collect',keys:['cash_2'],objective:'Take the third sack'},
  {type:'follow',key:'leo',path:[deep(B('commerce_mine',-26,10),'mine'),deep(B('commerce_mine',-44,18),'mine'),deep(B('commerce_mine',-66,24),'mine')],min:2,max:28,checkpoint:true,music:'tension',objective:'Follow Leo through the old tunnels to the quarry',
    say:L(`leo: Keep to the right-hand wall. There's a deep shaft on the left.
clyde: How can you find the way in the dark?
> any
leo: I've sat down here every day for a year, so I've walked it many times.
leo: The quarry is around this bend. I'm staying here, because my friends are out there. Thank you for not telling Stan.`)},
  {type:'hold_up',key:'kell',teleport:F('joplin_quarry',-18,10),checkpoint:true,objective:'Superintendent Kell is waiting in the quarry with a truck, to pick up the money. Hold him up',failIf:[{dead:'kell'}],
    spawn:[ped('kell','banker','Superintendent Amory Kell',F('joplin_quarry',-12,8),{essential:true}),parked('kelltruck','truck_flatbed','joplin_quarry',14),who('stan','joplin_quarry'),ped('miners','worker','Miner',F('joplin_quarry',8,8),{count:7,spread:7})],
    say:L(`kell: You're late, Leo. Put the money in the trunk. Wait, who are you?
bonnie: We've brought the miners their pay, Mr. Kell. All of it.
> any
     > dillinger: I've brought the miners their pay, Mr. Kell. I usually take money away, so this is new for me.
kell: I'll give you half of it if you let me go!
clyde: Tell that to your men. They're standing behind you.
> any`)},
  {type:'interact',key:'kell',prompt:'Give Kell the money and Odom\'s list',hold:0,checkpoint:true,objective:'The miners have come to the quarry with their company paper. Make Kell pay them in dollars',
    say:L(`stan: Stand in line, men! Today the superintendent pays you himself, in dollars!
kell: Dolan. Nineteen dollars. Hruska. Twenty-two dollars.
miners_0: First dollars I get from this mine in a year.`)},
  jump('paid'),
  label('sack3'),
  {type:'collect',keys:['cash_2'],objective:'Take the third sack'},
   {type:'lose',key:'goon_car',distance:190,heat:1,music:'chase',objective:'Company guards are chasing you. Lose their car on the hill',checkpoint:true,
     spawn:[ped('goon','guard','Company guard',F('commerce_mine',-14,12),{count:2,spread:6,behavior:'hostile',weapon:'shotgun',faction:'guard'}),ped('goon_drv','guard','Company guard at the wheel',R('commerce_mine',30,4),{behavior:'drive',faction:'guard'}),parked('goon_car','ford_model_a','commerce_mine',30,{driver:'goon_drv'})],
     say:[['clyde','They\'re only company guards. They can\'t call the police, or they\'d have to explain where the money came from.',{nelson:'They\'re not real cops! They can\'t call the police, or they\'d have to explain where the money came from.',any:true}]]},
   {type:'deliver',item:'silver_coins',at:'joplin_quarry',objective:'Take the wages to Stan at the Reddings Mill quarry',checkpoint:true,spawn:[who('stan','joplin_quarry'),ped('miners','worker','Miner',F('joplin_quarry',8,8),{count:5,spread:7})]},
  label('paid'),
   ...recall('payday_end','rob_leo_covered',
     {with:'stan',lines:L(`stan: All three sacks! Now every man gets his pay. Who was guarding the cage?
     clyde: We didn't see anybody.
     > any
     stan: You lie to be kind. I saw Leo's boot marks beside yours. I know his boots, because I mended them.
     bonnie: He did it to pay for his daughter's hospital, Stan.
     > any
     stan: He should have asked us. On Sunday he comes to my house for supper, and I will let him tell me himself.`)},
     {with:'stan',lines:L(`stan: So it was Leo. He was best man at my wedding.
     bonnie: Kell paid him for it, and he needed the money. His little girl is in the hospital, Mr. Kowalski.
     > any
     > blanche: Please don't be too hard on him, Mr. Kowalski. Kell paid him for it, and his little girl is in the hospital.
     stan: I know. We collect money for her every month. He never told us that it was not enough. Here is your share. The men thank you.`)})],
  rewards:{money:110,sympathy:4,fame:4,items:{flashlight:1},opinions:{stan_kowalski:15,ruby_lamar:5},places:{commerce_mine:{guarded:true},joplin_saloon:{priceFactor:.85}},unlock:{flags:{rob_miners_paid:true}}},
  medals:[{id:'nokill',text:'Kill nobody',test:'noKills'},{id:'whole',text:'Take no damage',test:'noDamage'},{id:'car',text:'Bring the car home over 70%',test:'vehicleHealth>70'}],
  news:{headline:'MINE PAID MEN IN PAPER; DOLLARS FOUND IN DISUSED TUNNEL',body:'An explosion at the lead and zinc mine near Joplin has uncovered an iron cage in the Number Four tunnel. Paymaster V. Odom has given the county a list of every dollar that was hidden in it. Superintendent Amory Kell has left town.'},
  epilogue:'Superintendent Kell did not come back. The mine now pays its men in dollars.' },

// ---------------------------------------------------------------- 4. STORE
{ id:'sm_robbery_yoder', title:'Please Rob Us Quietly', kind:'side', theme:'robbery', giver:giver('hattie','boise_church'), requires:{missions:[],flags:{},heatMax:1,afterDay:189}, date:'September 1932',
  blurb:'Hattie Yoder wants her own store robbed this afternoon, before the bank can take the money in the safe.',
  setup:{hour:14,weather:'cloudy'},
  stages:[
   {type:'dialogue',with:'hattie',objective:'Hear what Hattie Yoder wants',spawn:[who('hattie','boise_church')],lines:L(`hattie: I know you from the newspaper. I'm Hattie Yoder. My husband Clem and I own the Cimarron Mercantile. I want you to rob it.
     bonnie: You want us to rob your own store? Why?
     > any
     > floyd: You want me to rob you, ma'am? I only rob banks. Why would you want that?
     hattie: Silas Crane has found another paper, and he says that we still owe the bank money. Tomorrow he is coming to take the two hundred and twelve dollars from our safe, and Clem will just hand it to him. If it's been stolen, he can't take it.
     clyde: And then we bring it back to you.
     > any
     hattie: Yes. You may keep fifty dollars. Please be gentle with Clem. He has a weak heart, and he doesn't know that I've asked you.`)},
   {type:'goto',at:'boise_store',radius:7,onFoot:true,weather:'duststorm',objective:'Go to the Cimarron Mercantile before the dust storm arrives',music:'tension',spawn:[who('clem',In('boise_store',0,-3),{behavior:'work',health:60})],
     say:[['bonnie','Look at that cloud in the north. It\'s a dust storm, and it\'s coming this way.',{any:true}]]},
   {type:'hold_up',key:'clem',checkpoint:true,objective:'Rob Clem Yoder without frightening him',failIf:[{dead:'clem'}],say:L(`clyde: Good afternoon, sir. This is a robbery, but nobody is going to hurt you.
     > any
     > nelson: This is a robbery. Sit down, take it easy. Nobody's going to hurt you.
     > ma_barker: Good afternoon, dear. This is a robbery. Sit down, and nobody will hurt you.
     > dillinger: Good afternoon, sir. This is a robbery. I've done a lot of them, and I'll be careful. Nobody is going to hurt you.
     > kelly: Good afternoon, sir. You may have heard of me. This is a robbery, but take all the time you need.
     clem: Oh, good! You're early. He told me four o'clock.
     bonnie: Who told you that?
     > any`)},
   {type:'dialogue',with:'clem',lines:L(`clem: Mr. Rooker, from the fairground. The bank wants to take our money tomorrow, so I paid him ten dollars to rob us today. Please don't tell my wife.
     bonnie: Your wife asked us to do the same thing. We don't work for Mr. Rooker.
     > any
     clem: Then he's still coming! He has four men with him. He asked me where we sleep.
     clyde: He's not going to give your money back, Mr. Yoder. Open the safe, and we'll take it to your wife.
     > any
     clem: The number is Hattie's birthday. I'm so nervous that I can't remember it!`)},
   {type:'minigame',game:'safecrack',opts:{difficulty:1,label:'Mercantile safe'},objective:'Open the safe yourself. Clem cannot remember the number',say:[['clem','I know that it\'s in the spring. It might be April.']]},
   {type:'dialogue',weather:'duststorm',checkpoint:true,music:'tension',objective:'The dust storm has reached the store, and it is as dark as night in here',spawn:[ped('rooker','gangster','Dell Rooker',F('boise_store',4,7),{behavior:'guard',weapon:'shotgun',faction:'criminal',health:140}),ped('rook_a','drifter','Fairground tough',F('boise_store',9,5),{count:2,spread:3,behavior:'guard',weapon:'bat',faction:'criminal'})],lines:L(`clem: (Whispers.) That's Mr. Rooker at the door! But the dust has put out my lamp, so he can't see us.
     rooker: Yoder! Where are you, you old fool? Light a lamp! Boys, can anybody see anything?
     clem: (Whispers.) I've swept this floor every night for twenty years. I know where everything is, and they don't.`)},
   {type:'choice',timeLimit:16,prompt:'It is completely dark. One of the men calls: "Boss? Which way is the safe?" What do you do?',options:[
     {id:'voice',text:'Answer in Rooker\'s voice: "On the left! Down the cellar steps!"',goto:'rook_stairs'},
     {id:'shoot',text:'Shoot at the voice',goto:'rook_fight'}]},
   label('rook_stairs'),
   {type:'dialogue',lines:L(`rook_a_0: On the left. All right, bo-- (There is a long crash.)
     rook_a_1: Shorty? Shorty! There aren't any steps, boss!
     clem: (Whispers.) There were, until March. I've been meaning to mend them.
     rooker: I never said anything about steps! Who said that?`)},
   {type:'choice',timeLimit:16,prompt:'Rooker is feeling his way along the counter toward you. "Who\'s there? Is that you, Shorty?"',options:[
     {id:'sheriff',text:'"Boss, the sheriff\'s at the front door! Get out at the back!"',goto:'rook_flour'},
     {id:'hands',text:'"Put your hands up, Rooker!"',goto:'rook_fight'}]},
   label('rook_flour'),
   {type:'dialogue',lines:L(`rooker: The sheriff? Which way is the back?
     clem: (Loudly.) Straight on, boss, and pull the big handle!
     rooker: I've got the handle. It's-- (Two hundred pounds of flour come down.)
     clem: That's the flour bin, Mr. Rooker. And I'd like my ten dollars back.`)},
   {type:'hold_up',key:'rooker',objective:'Rooker is sitting in the flour and cannot see. Take his shotgun, and send him and his men out into the storm'},
   jump('rook_gone'),
   label('rook_fight'),
   {type:'defend',key:'clem',seconds:45,checkpoint:true,music:'shootout',objective:'Now Rooker\'s men know where you are. Protect Clem',failIf:[{dead:'clem'}],
     waves:[{delay:2,spawn:[ped('rook_b','gangster','Fairground tough',F('boise_store',-12,4),{count:3,spread:4,behavior:'hostile',weapon:'revolver',faction:'criminal'})]}],
     say:L(`clem: That's Mr. Rooker! He's got a gun!
     clyde: Get down behind the flour sacks, Mr. Yoder!
     > any
     > ma_barker: Get down behind the flour sacks, Mr. Yoder, and stay there until I tell you!`)},
   label('rook_gone'),
   {type:'enter',vehicle:'any',objective:'Clem is having heart trouble. Get him to a car',say:L(`clem: My chest hurts. I have to sit down.
     bonnie: It's his heart. There's a nurse at the relief camp. We have to take him there right now!
     > any
     > blanche: It's his heart. Loosen his collar and sit him up. There's a nurse at the relief camp. We have to take him there right now!`),
     spawn:[parked('yoder_truck','truck_flatbed','boise_store',12)]},
   {type:'escort',key:'clem',at:'relief_camp',timeLimit:240,checkpoint:true,failMessage:'Clem needed help sooner.',objective:'Drive Clem through the storm to Nurse June Hadley at the relief camp',failIf:[{dead:'clem'}],spawn:[who('june','relief_camp',{behavior:'work'})],
     say:L(`clyde: I can't see the road!
     > any
     > nelson: I can't even see the hood! Where's the road?
     > if party 2
     bonnie: Follow the fence. It goes all the way to the camp.
     > any
     > floyd: I grew up on a farm, and we had dust like this. Follow the fence. It goes all the way to the camp.
     clem: April the ninth! That's Hattie's birthday!`)},
   {type:'dialogue',with:'june',spawn:[who('hattie',F('relief_camp',4,3))],lines:[
     ...L(`june: It's his heart, but you got him here in time. He'll be all right if he rests.
     hattie: Clem! They tell me that you paid a man from the fairground to rob us!
     clem: You asked these people to rob us, Hattie!
     hattie: Mine brought you to a nurse. Yours shot at you.`)]},
   {type:'choice',prompt:'You have the Yoders\' two hundred and twelve dollars. What do you do with it?',options:[
     {id:'all',text:'Give it all back',effects:{opinions:{hattie_yoder:18,clem_yoder:18},places:{boise_store:{priceFactor:.75}},flags:{rob_yoder_friend:true},sympathy:8}},
     {id:'fee',text:'Keep the fifty dollars that Hattie promised you',effects:{opinions:{hattie_yoder:18,clem_yoder:18},places:{boise_store:{priceFactor:.75}},flags:{rob_yoder_friend:true},sympathy:4,money:50}},
     {id:'keep',text:'Keep it all',effects:{opinions:{hattie_yoder:-35,clem_yoder:-10},places:{boise_store:{priceFactor:1.3,guarded:true}},flags:{rob_yoder_cheated:true},sympathy:-12,money:212}}]},
   ...recall('yoder_end','rob_yoder_friend',
     {with:'hattie',lines:L(`hattie: Thank you. I'll tell Mr. Crane that it was stolen. If you ever need food or coffee, come to our back door.`)},
     {with:'hattie',lines:L(`hattie: You promised to bring that money back. Now we've lost it, just as if the bank had taken it.
     clem: Let them go, Hattie. They did save my life.`)})],
  rewards:{money:20,sympathy:2,fame:1,items:{coffee:2,groceries:1},unlock:{flags:{rob_yoder_done:true}}},
  medals:[{id:'fast',text:'Finish inside 9 minutes',test:'time<540'},{id:'whole',text:'Take no damage',test:'noDamage'},{id:'aim',text:'Accuracy over 60%',test:'accuracy>60'}],
  news:{headline:'MERCANTILE ROBBED TWICE IN ONE HOUR',body:'The Cimarron Mercantile at Boise City was held up twice yesterday during the dust storm. Mr. and Mrs. Yoder say that the first robbers were very polite, and that the second came from the fairground. Mr. Silas Crane of the Cimarron State Bank says that the money was owed to him.'},
  epilogue:'The Yoders kept their store that winter. Clem has written Hattie\'s birthday on the inside of the safe door.' },

// ---------------------------------------------------------------- 5. MANSION (chain 2)
{ id:'sm_robbery_coat', title:'The Wrong Coat', kind:'side', theme:'robbery', giver:giver('lila','dallas_jazz'), requires:{missions:['sm_robbery_paste'],flags:{},heatMax:1,afterDay:304,beforeDay:305}, date:'New Year\'s Eve, 1932',
  blurb:'Banker Harlan Whitlock has Sol Adler\'s pearls. He is giving a New Year\'s party tonight, and Lila Fontaine is singing there.',
  setup:{hour:20,weather:'clear'},
  stages:[
   {type:'dialogue',with:'lila',objective:'Talk to Lila Fontaine at the Jazz Hall',spawn:[who('lila',In('dallas_jazz',0,-6))],lines:L(`lila: Sol Adler sent you, didn't he? Harlan Whitlock is giving his New Year's party tonight, and I'm singing there. Sol's pearls are in the safe in his study.
     bonnie: How do we get into the house?
     > any
     lila: As waiters. Marco Bellini from the cafe is bringing the food, and he needs people to carry it. Nobody looks at a waiter. The study is by the back stairs.
     clyde: When is the best time to open the safe?
     > any
     > st_clair: I like to know how much time I have. When is the best time to open the safe?
     lila: At midnight, when I sing "Auld Lang Syne". Everybody will be in the ballroom. I'll hold the last note as long as I can, so nobody hears you.`)},
   {type:'goto',at:'dallas_cafe',radius:9,objective:'Meet Marco at the cafe',spawn:[who('marco',F('dallas_cafe',2,2)),parked('catering','truck_flatbed','dallas_cafe',14)]},
   {type:'dialogue',with:'marco',checkpoint:true,lines:[
     ...L(`marco: Two hundred cannoli for Mr. Whitlock's party! It took me four days to make them. Have you ever carried food before?
     bonnie: I waited tables for you, Marco. You know I can.
     > any: Yes, Mr. Bellini. We can carry a tray.
     > bonnie: I waited tables for you, Marco. You know I can.
     > blanche: I can carry a tray, Mr. Bellini. I've served at a lot of church suppers.
     > floyd: I've carried bricks for a living, mister, and I never dropped one.
     marco: Good. Then drive slowly, because they break easily. When you get there, take them to Mr. Pym, the butler.`)]},
   {type:'enter',vehicle:'catering',objective:'Take Marco\'s catering truck'},
   {type:'deliver',vehicle:'catering',at:'dallas_mansion',checkpoint:true,objective:'Drive the food to Whitlock\'s house on Swiss Avenue. Drive gently',failIf:[{fragile:'catering'},{vehicleDestroyed:'catering'},{heatAbove:1}],
     spawn:[ped('butler','man_town','Mr. Pym, butler',In('dallas_mansion',3,2),{behavior:'work'}),ped('houseguard','guard','House detective',In('dallas_mansion',-4,-3),{behavior:'guard',weapon:'revolver',faction:'guard'}),
       ped('guests','man_town','Guest',In('dallas_mansion',2,5),{count:3,spread:3}),who('lila',In('dallas_mansion',-2,4))],
     say:[['clyde','I\'ve driven with the police shooting at me, and that was easier than this. How are the cannoli?',{kelly:'I used to drive whiskey out of Memphis, and I never had to be as careful as this. How are the cannoli?',nelson:'I\'m doing nine miles an hour! I never drove this slowly in my life! How are the cannoli?',any:'I\'m going as slowly as I can. How are the cannoli?',if:{party:2}}],['bonnie','None broken so far. Watch that bump.',{any:true,if:{party:2}}]]},
   {type:'interact',key:'butler',prompt:'Hand over the cannoli',hold:1.5,objective:'Carry the trays to the butler',disarm:true,failIf:[{kills:1}],say:L(`butler: Are you the waiters from Bellini's? Put those down there. Then go into the ballroom and collect the empty glasses. Don't speak to the guests.
     bonnie: Yes, sir.
     > any
     > st_clair: Yes, sir. I employ people myself, so I know how it is done.`)},
  {type:'collect',keys:['glass_0','glass_1','glass_2'],disarm:true,checkpoint:true,music:'speakeasy',objective:'Clear away three glasses in the ballroom, like a real waiter, and listen to the guests',failIf:[{kills:1}],
    spawn:[who('teller',In('dallas_mansion',1,6),{faction:'police',weapon:'revolver',essential:true}),ped('mrs_teller','woman_town','Mrs. Teller',In('dallas_mansion',2,7)),
      pick('glass_0','champagne',In('dallas_mansion',-4,5),'Empty glass'),pick('glass_1','champagne',In('dallas_mansion',4,3),'Empty glass'),pick('glass_2','champagne',In('dallas_mansion',1,8),'Captain Teller\'s glass')],
    say:L(`lila: Good evening, everybody! My name is Lila Fontaine, and I'll be singing for you until midnight.
Mrs. Teller: I have the best coat here, Roy. The lining is blue silk, and it's perfect. Mrs. Whitlock's lining is torn, and she's only darned it.
guests_0: Harlan told me that the bank is perfectly safe.
guests_1: Then why has he sold his silver? These forks are only plated.
teller: You, with the tray. I'm Captain Teller of the police. Have I arrested you before?
clyde: No, sir.
> any
     > dillinger: Not yet, sir. Would you like some more champagne?
     > nelson: No! Do I look arrested to you?
teller: I know your face from somewhere. It'll come to me.`)},
  {type:'sneak',at:In('dallas_mansion',-3,-5),detectors:['houseguard','teller'],disarm:true,objective:'Get up the back stairs to the study before Captain Teller remembers your face',checkpoint:true,failIf:[{kills:1},{detected:true}],onFail:{flags:{rob_coat_seen:true}}},
  jump('seen','rob_coat_seen'),
  {type:'minigame',game:'safecrack',opts:{difficulty:3,label:'Whitlock\'s study safe',timeLimit:90},timeLimit:105,objective:'Open the study safe while Lila is singing',onFail:{flags:{sm_robbery_coat_lost_safecrack:true}}},
  jump('caught','sm_robbery_coat_lost_safecrack'),
   {type:'dialogue',objective:'The pearls are not in the safe',spawn:[ped('constance','woman_town','Constance Whitlock',In('dallas_mansion',-1,-4),{resident:'constance_whitlock'})],lines:[
     ...L(`clyde: There are no pearls in here. There's only a railroad timetable and a list of bonds.
     > any
     > st_clair: There are no pearls in here. There is only a railroad timetable and a list of bonds. I think that he is getting ready to run.
     constance: You won't find any jewelry in that safe. I'm Constance Whitlock. This is my husband's study.
     bonnie: Mrs. Whitlock, please don't call the police.
     > any
     constance: I won't. My husband is planning to run away with the bank's money. He hasn't told me, but I found that timetable in October.`),
  ]},
  jump('coats'),
  label('caught'),
  {type:'dialogue',with:'constance',spawn:[ped('constance','woman_town','Constance Whitlock',In('dallas_mansion',-1,-4),{resident:'constance_whitlock'})],lines:L(`constance: Stop, you'll break the lock. I'm Constance Whitlock. There's no jewelry in that safe, only a railroad timetable. My husband is planning to run away with the bank's money, and he hasn't told me.`)},
  jump('coats'),
  label('seen'),
  {type:'dialogue',with:'constance',spawn:[ped('constance','woman_town','Constance Whitlock',In('dallas_mansion',-1,-4),{resident:'constance_whitlock'}),who('teller',In('dallas_mansion',1,-3),{faction:'police',weapon:'revolver',essential:true}),ped('houseguard','guard','House detective',In('dallas_mansion',-4,-3),{behavior:'guard',weapon:'revolver',faction:'guard'})],lines:L(`teller: Stop! What's a waiter doing up here?
constance: I sent him to fetch my coat, Captain Teller. Please put your gun away.
teller: I beg your pardon, Mrs. Whitlock.
constance: (Quietly.) I know that you came to rob the safe. The pearls aren't in it. My husband is planning to run away with the bank's money, and he hasn't told me. I found his railroad timetable in October.`)},
  label('coats'),
  {type:'dialogue',with:'constance',lines:[
     ...L(`constance: He keeps the pearls in his traveling case, and he never lets go of it. But I've hidden my other jewels in the lining of my fur coat. Take them. I'd rather you had them than he did.
     bonnie: Which coat is yours?
     > any
     constance: It's by the cloakroom door. The lining was torn, and I darned it with blue thread, because I couldn't find any that matched.`)]},
   {type:'choice',prompt:'There are three fur coats by the cloakroom door. Which one is Mrs. Whitlock\'s?',options:[
     {id:'mink',text:'The mink with a perfect blue silk lining',goto:'wrong'},
     {id:'muskrat',text:'The muskrat with a gray lining, darned in blue thread',goto:'right',effects:{flags:{rob_right_coat:true},money:180}},
     {id:'fox',text:'The fox with a torn blue lining',goto:'wrong'}]},
   label('wrong'),
   {type:'dialogue',with:'butler',onDone:{heat:1,flags:{rob_coat_blown:true}},lines:L(`butler: Put that down! That coat belongs to one of the guests! Captain Teller! The waiters are stealing the coats!`)},
   jump('run'),
   label('right'),
   {type:'dialogue',lines:L(`bonnie: This is the right coat. I can feel the jewels in the hem.
     > any
     > blanche: This is the right coat. I can feel the jewels. She has sewn them into the hem very neatly.
     clyde: Then put it on, and we'll walk out with the guests.
     > any
     > if party 2`)},
  {type:'sneak',at:F('dallas_mansion',2,9),detectors:['teller','houseguard'],disarm:true,timeLimit:60,checkpoint:true,music:'speakeasy',objective:'It is midnight, and all the guests are singing. Walk out through the ballroom in the coat',failIf:[{detected:true}],onFail:{flags:{rob_coat_blown:true}},
    say:L(`lila: "Should auld acquaintance be forgot..."
guests_0: Join hands, everybody! You too, waiter!
bonnie: Sing, and keep your head down.
> any
     > blanche: Sing, and keep your head down. I know all the verses, so follow me.
     > nelson: I don't know the words! Just move your mouth and keep walking!`)},
  jump('run','rob_coat_blown'),
  {type:'enter',vehicle:'any',checkpoint:true,objective:'Walk to the car',spawn:[parked('getaway','packard','dallas_mansion',22)],say:L(`clyde: Nobody's following us. Let's take these jewels to Sol.
> any`)},
  jump('home'),
  label('run'),
   {weapons:{revolver:12},type:'race',checkpoints:[R('dallas_mansion',90),'dallas_bank','dallas_theatre','dallas_garage'],laps:1,rivals:[],inVehicle:true,timeLimit:110,heat:1,music:'chase',checkpoint:true,objective:'Captain Teller is after you. Lose him in the New Year\'s traffic on Commerce Street',onFail:{heat:2},spawn:[who('teller',F('dallas_mansion',7,5),{faction:'police',weapon:'revolver',behavior:'guard',essential:true}),parked('getaway','packard','dallas_mansion',22),parked('teller_car','hudson_police','dallas_mansion',-22)],
     say:L(`teller: I know that waiter now! That's a wanted man! Stop that car!
     > any: I know that waiter now! That's one of the people we're looking for! Stop that car!
     clyde: He's remembered. Drive!
     > any
     > dillinger: He's remembered. Happy New Year, Captain! Drive!`)},
  label('home'),
   {type:'goto',at:'dallas_pawn',radius:8,objective:'Go to Sol Adler at the pawn shop'},
   ...recall('coat_end','rob_right_coat',
     {with:'sol',spawn:[who('sol',In('dallas_pawn',0,-3))],lines:L(`sol: Garnets, two sapphires and a gold ring. I will pay you well for these. But where are Miriam's pearls?
     bonnie: Whitlock carries them with him, Mr. Adler. His wife says that he's going to run away by train.
     > any
     sol: Then I will ask my friends at the station to tell me when he buys a ticket.`)},
     {with:'sol',spawn:[who('sol',In('dallas_pawn',0,-3))],lines:L(`sol: You did not find the pearls?
     bonnie: No. Whitlock carries them with him, Mr. Adler. His wife says that he's going to run away by train.
     > any
     sol: That is good to know. I will ask my friends at the station to tell me when he buys a ticket.`)})],
  rewards:{money:70,sympathy:2,fame:4,items:{fur_coat:1},opinions:{lila_fontaine:8,marco_bellini:8,roy_teller:-10,harlan_whitlock:-20},places:{dallas_mansion:{guarded:true}},unlock:{flags:{rob_coat_done:true}}},
  medals:[{id:'polite',text:'Kill nobody',test:'noKills'},{id:'whole',text:'Take no damage',test:'noDamage'},{id:'cannoli',text:'Finish with a car over 70%',test:'vehicleHealth>70'}],
  news:{headline:'WAITERS STILL SOUGHT AFTER WHITLOCK BALL',body:'Police wish to speak with a young man and woman who served as waiters at Mr. Harlan Whitlock\'s New Year ball and left without their wages. Captain Teller says that he recognized the man too late. Guests praised the cannoli and Miss Lila Fontaine\'s singing.'},
  epilogue:'Marco Bellini got nine new catering orders that week.' },

// ---------------------------------------------------------------- 6. TRAIN (chain 3)
{ id:'sm_robbery_express', title:'Registered Mail', kind:'side', theme:'robbery', giver:giver('opal','dallas_paper'), requires:{missions:['sm_robbery_coat'],flags:{},heatMax:1,afterDay:368,beforeDay:369}, date:'5 March 1933',
  blurb:'The new President will close every bank in America tomorrow. Tonight Harlan Whitlock is leaving Dallas by train, with his customers\' money and Sol Adler\'s pearls.',
  setup:{hour:19,weather:'rain'},
  stages:[
   {type:'dialogue',with:'opal',objective:'Meet Opal Reeves at the Dispatch',spawn:[who('opal',In('dallas_paper')),who('sol',In('dallas_paper',3,3))],lines:[
     ...L(`opal: I'm Opal Reeves, from the Dispatch. Harlan Whitlock is taking the night train north, one way. I think he has his customers' money in his trunk. Tomorrow the President closes all the banks, and by the time they open again, Whitlock will be gone.
     sol: And he has my wife's pearls in his traveling case.
     bonnie: What do you need from us?
     > any
     opal: Proof. Take a photograph of him at the station. Then stop the train, and find out what's in that trunk.
     clyde: Where does the train slow down?
     > any
     sol: At Stringtown. It stops there for water, by the dance platform.`)]},
   {type:'photograph',key:'whitlock',checkpoint:true,objective:'Photograph Whitlock at Union Terminal before he boards',failIf:[{kills:1}],
     spawn:[who('whitlock',B('dallas_station',6,3),{behavior:'idle'}),ped('porter','worker','Porter',B('dallas_station',9,4),{behavior:'work'}),ped('raildick','guard','Railroad detective',B('dallas_station',-9,3),{behavior:'guard',weapon:'revolver',faction:'guard'})],
     say:L(`whitlock: Be careful with that trunk! It has books in it.
     porter: Yes, sir. It's very heavy for books.`)},
   {type:'goto',at:'stringtown_dance',radius:22,inVehicle:true,timeLimit:330,checkpoint:true,failMessage:'The train has gone through Stringtown.',objective:'Drive to Stringtown and get there before the train',music:'tension',say:[['clyde','The train goes in a straight line, and we have to take the road. We\'ll need to drive fast.',{nelson:'The train goes in a straight line, and we have to take the road. I can still beat it.',any:true}]]},
   {type:'interact',at:F('stringtown_dance',22,4),prompt:'Swing the red lantern',hold:2,timeLimit:25,failMessage:'The train has gone through without stopping.',objective:'Signal the train to stop with the red lantern',train:{stop:'stringtown_dance'},say:[['bonnie','Swing it slowly, so the engineer thinks the track is broken.',{any:true,if:{party:2}}]]},
   {type:'cutscene',title:'Stringtown, 9:40 p.m.',shots:[
     {cam:{at:F('stringtown_dance',22,4),from:[-10,1.8,12],look:F('stringtown_dance',22,4),fov:34,move:[2,0,-3]},dur:4,lines:[['bonnie','It\'s stopping!',{any:true}]]},
     {cam:{at:F('stringtown_dance',25,5),from:[6,2.4,8],look:F('stringtown_dance',25,5),fov:42,move:[-1.5,.2,0]},dur:4,lines:[['teague','What\'s wrong with the track? Oh. This is a robbery.']]}],
     spawn:[ped('teague','guard','Ezra Loomis, express messenger',F('stringtown_dance',25,5),{behavior:'idle',faction:'civilian'})]},
   {type:'hold_up',key:'teague',checkpoint:true,objective:'Hold up the express messenger',failIf:[{dead:'teague'}],say:[
     ...L(`teague: Please don't shoot. I'm Ezra Loomis, the express messenger. I retire in June.
     clyde: We don't want to hurt you, Mr. Loomis. We only want Harlan Whitlock's trunk.
     > any
     > dillinger: Sit down, Mr. Loomis. Nobody will hurt you. We only want Harlan Whitlock's trunk.
     teague: He made me lock it in the safe, and I don't have the key. You'll have to open it yourselves. I won't stop you.`)]},
   {type:'minigame',game:'safecrack',opts:{difficulty:3,label:'Express car safe'},objective:'Open the express safe'},
   {type:'choice',prompt:'Whitlock\'s trunk is full of bonds that belong to his customers. There are also two sacks of mail in the safe, with other people\'s money in them. What do you take?',options:[
     {id:'trunk',text:'Only Whitlock\'s bonds',effects:{flags:{rob_mail_spared:true},sympathy:6}},
     {id:'mail',text:'The bonds and the mail',effects:{places:{stringtown_dance:{guarded:true}},flags:{rob_mail_taken:true},money:240,sympathy:-8,heat:1}}]},
   {type:'chase',key:'getaway',distance:25,checkpoint:true,path:['commerce_mine','drive_diner'],objective:'Whitlock has jumped off the train and is driving away. Catch him',music:'chase',failIf:[{dead:'whitlock2'}],
     spawn:[ped('whitlock2','banker','Harlan Whitlock',R('stringtown_dance',34,6)),parked('getaway','chevrolet_confederate','stringtown_dance',34,{driver:'whitlock2'})],
     say:L(`teague: Mr. Whitlock's getting off on the other side! He's got his traveling case with him, and no shoes on!
     clyde: The pearls are in that case. After him!
     > any`)},
   {type:'hold_up',key:'whitlock2',objective:'Take the traveling case from Whitlock',failIf:[{dead:'whitlock2'}],say:[
     ...L(`whitlock2: Don't shoot! What do you want?
     bonnie: Sol Adler's pearls. He gave them to your bank for a loan, and you kept them for yourself.
     > any
     > blanche: Sol Adler's pearls. They belonged to his wife, and she's dead. You ought to be ashamed.
     > st_clair: Sol Adler's pearls. He gave them to your bank for a loan, and you kept them for yourself. I have lent money, too, and I never did that.
     whitlock2: Adler? I don't remember any Adler. Take the case!`)]},
   {type:'collect',keys:['pearls'],checkpoint:true,objective:'Take Miriam Adler\'s pearls',spawn:[pick('pearls','necklace',{spawn:'whitlock2'},'Pearls with a dove clasp')],say:[['bonnie','These are the right ones. One of the birds on the clasp has lost its eye.',{any:true}]]},
   {type:'choice',prompt:'A deputy has stopped you on the road. He has a telegram about the robbery and is searching every bag for a pearl necklace. Where do you hide the pearls?',timeLimit:25,checkpoint:true,options:[
     {id:'neck',text:'Wear them, as if they were yours',goto:'neck',effects:{flags:{rob_pearls_worn:true}}},
     {id:'lunch',text:'Hide them in a sandwich',goto:'lunch',effects:{flags:{rob_pearls_lunch:true}}},
     {id:'teague',text:'Do not hide them. Give the deputy Whitlock\'s ticket and tell him where Whitlock is',goto:'ticket',effects:{flags:{rob_whitlock_named:true},sympathy:3}}]},
   label('neck'),
   {type:'dialogue',spawn:[ped('wire_dep','deputy','Deputy with a telegram',on('stringtown_dance','drive_diner',.5),{essential:true})],lines:L(`wire_dep: Good evening. I'm looking for a stolen pearl necklace. Where did you get that one?
bonnie: This? It's only glass, Officer. It cost two dollars.
> any
wire_dep: It looks real. All right, go ahead.`)},jump('wire_end'),
   label('lunch'),
   {type:'dialogue',spawn:[ped('wire_dep','deputy','Deputy with a telegram',on('stringtown_dance','drive_diner',.5),{essential:true})],lines:L(`wire_dep: I have to search your bags. What's in the paper?
clyde: Only my lunch. It's an egg sandwich. Do you want it?
> any
wire_dep: No, thanks. I'm on duty. There's nothing here. Drive on.`)},jump('wire_end'),
   label('ticket'),
   {type:'dialogue',spawn:[ped('wire_dep','deputy','Deputy with a telegram',on('stringtown_dance','drive_diner',.5),{essential:true})],lines:L(`wire_dep: "Harlan Whitlock, one way, Chicago." Isn't he the banker from Dallas?
bonnie: Yes. He was running away with his customers' money. He's about a mile back, by the road, with no shoes on.
> any
wire_dep: My mother has all her savings in that bank! Thank you. You can go.`)},
   label('wire_end'),
   {type:'choice',prompt:'The bonds are worth sixty thousand dollars. All of it belongs to the bank\'s customers. What do you do with them?',options:[
     {id:'opal',text:'Give them to Opal Reeves as proof',goto:'opal',effects:{opinions:{opal_reeves:25},flags:{rob_bonds_returned:true},sympathy:12}},
     {id:'fence',text:'Sell the few that can be sold, and burn the rest',goto:'sol',effects:{flags:{rob_bonds_kept:true},money:420,sympathy:-8}}]},
   label('opal'),
   {type:'goto',at:'dallas_paper',radius:8,objective:'Take the bonds to Opal Reeves'},
   {type:'dialogue',with:'opal',spawn:[who('opal',In('dallas_paper'))],lines:L(`opal: Sixty thousand dollars! This proves everything. It'll be on the front page tomorrow, and the bank's customers can ask for their money back.
     clyde: Don't print our names.
     > any
     > kelly: You can print my name. It's Kelly, with an E. And say that I had my machine gun.
     > nelson: Don't call me "Baby Face" in the paper.
     opal: I'll write that some passengers found it. Now go. There's a policeman downstairs.`)},
   label('sol'),
   {type:'deliver',item:'necklace',at:'dallas_pawn',objective:'Take the pearls to Sol Adler',music:'sorrow',spawn:[who('sol',In('dallas_pawn',0,-3))]},
   {type:'dialogue',with:'sol',lines:[
     ...L(`sol: Yes. These are Miriam's. She wore them to the opera, and we could only afford seats behind a pillar.
     bonnie: Will you sell them, Mr. Adler?
     > any
     > st_clair: I would give you a good price for them, Mr. Adler. Will you sell them?
     sol: No. I will keep them in my window with a card that says "Not for sale". And from now on, I will pay you a better price than anybody else gets.`)]}],
  rewards:{money:120,sympathy:3,fame:8,items:{gold_watch:1},opinions:{sol_adler:40,harlan_whitlock:-40},places:{dallas_pawn:{priceFactor:.8},dallas_station:{guarded:true}},unlock:{flags:{rob_pearls_home:true,rob_teague_met:true}}},
  medals:[{id:'pension',text:'Kill nobody',test:'noKills'},{id:'v8',text:'Finish with the car over 70%',test:'vehicleHealth>70'},{id:'night',text:'Finish inside 15 minutes',test:'time<900'}],
  news:{headline:'BANKER FOUND ON HIGHWAY IN STOCKINGED FEET',body:'As the nation\'s banks closed by order of the President, Mr. Harlan Whitlock of Dallas was found walking beside the northern highway without shoes or luggage. The night express had been held up at Stringtown. Messenger Ezra Loomis says that he did not get a good look at the robbers.'},
  epilogue:'Whitlock told a grand jury that he had been taking the bonds to a safe place, and he was not charged. Sol Adler keeps the pearls in his window with a card that says "Not for sale".' },

// ---------------------------------------------------------------- 7. CARGO: A WHOLE BOXCAR
{ id:'sm_robbery_house', title:'House Contents', kind:'side', theme:'robbery', giver:giver('clem','boise_store'), requires:{missions:[],flags:{},heatMax:1,afterDay:447}, date:'May 1933',
  blurb:'Leopold Stang has taken the furniture of nine families who lost their farms, and is sending it to Kansas City to be sold. Clem Yoder wants it back for them.',
  setup:{hour:15,weather:'heat'},
  stages:[
   ...recall('house_hi','rob_yoder_friend',
     {with:'clem',spawn:[who('clem',In('boise_store',0,-3))],lines:L(`clem: It's you! I'm so glad you've come. I need somebody who can steal something, and I didn't want to hire a stranger again.`)},
     {with:'clem',spawn:[who('clem',In('boise_store',0,-3))],lines:L(`clem: I'm Clem Yoder. I know your faces from the newspaper. I need somebody who can steal something.`)}),
   {type:'dialogue',with:'clem',objective:'Look through Clem\'s sales slips',lines:[
     ...L(`clem: Nine families here lost their farms to the bank. A man named Leopold Stang has taken all their furniture as well. I sold them those things, and they paid for every one of them. Here are the receipts.
     bonnie: Where is the furniture now?
     > any
     clem: In a boxcar behind the grain elevator. The evening freight takes it to Kansas City. There's even a piano in there. It belongs to Mrs. Harte, the piano teacher.
     clyde: It won't all fit into a car. Which way does the track run from there?
     > any
     > nelson: I've only got one car, and that's nine houses! Which way does the track run from there?
     clem: Downhill, all the way to Stringtown.
     clyde: Then we'll let the boxcar roll down to Stringtown by itself, and unload it there.
     > any
     > dillinger: Then we'll let the boxcar roll down to Stringtown by itself, and unload it there. I never stole a whole boxcar before.`)]},
   {type:'goto',at:F('kansas_grain',34,16),radius:14,checkpoint:true,objective:'Leave your car near the Santa Fe grain elevator',
     spawn:[ped('watch','guard','Elevator watchman',F('kansas_grain',-6,4),{count:2,spread:12,behavior:'guard',weapon:'shotgun',faction:'guard'})]},
   {type:'interact',key:'watch_1',prompt:'Give him the blanket',hold:0,objective:'One of the two watchmen is asleep, and the other is worried about him. Bring them the blanket from your car',music:'romance',say:L(`watch_1: Keep your voices down. He's seventy-one, and he's sick. If the company finds out that he sleeps on duty, he'll lose his job.
     bonnie: It's cold out here. Put this blanket over him.
     > any
     watch_1: Thank you. That's kind. What are you folks doing here?
     bonnie: We only want to look at the boxcars.
     > any
     watch_1: Go ahead. But don't make any noise.`)},
   {type:'goto',at:B('kansas_grain',8,4),radius:6,onFoot:true,objective:'Go quietly to the boxcar behind the elevator'},
   {type:'interact',at:B('kansas_grain',14,4),prompt:'Release the brake',hold:0,checkpoint:true,objective:'Uncouple the boxcar and release the brake',train:{roll:['kansas_grain','stringtown_dance']},say:[['clyde','The brake\'s off. Now push. It only has to start rolling.',{floyd:'The brake\'s off. Now lean on it and push. We moved a barn that way once, back home.',any:true}]]},
   {type:'cutscene',title:'Downhill',shots:[
     {cam:{at:B('kansas_grain',14,4),from:[-9,1.4,7],look:B('kansas_grain',14,4),fov:32,move:[1,0,0]},dur:4,lines:[['bonnie','It\'s moving! We have to get to Stringtown before it does.',{any:true}]]},
     {cam:{at:B('kansas_grain',14,4),from:[12,16,24],look:B('kansas_grain',14,4),fov:48,move:[10,3,-4]},dur:4.5,lines:[['clyde','There\'s a switch there. If we don\'t throw it, the boxcar will roll all the way to Dallas.',{any:true,if:{party:2}}]]}]},
   {type:'goto',at:'stringtown_dance',radius:24,inVehicle:true,timeLimit:270,checkpoint:true,heat:1,failMessage:'The boxcar has rolled through Stringtown.',objective:'Get to Stringtown before the boxcar',music:'chase',failIf:[{character:'dead'}],say:[['bonnie','Can you hear that? Somebody is playing the piano inside the boxcar!',{kelly:'Can you hear that? There\'s a ghost in the boxcar, and it\'s playing the piano!',blanche:'Can you hear that? Somebody is playing the piano inside the boxcar! That\'s Chopin.',any:true}]]},
   {type:'interact',at:F('stringtown_dance',24,8),prompt:'Throw the switch',hold:2,timeLimit:40,failMessage:'The boxcar has rolled past the switch.',objective:'Throw the switch, so that the boxcar rolls onto the old siding'},
   {type:'dialogue',with:'oakes',checkpoint:true,spawn:[ped('oakes','woman_town','Mrs. Wilhelmina Harte',F('stringtown_dance',28,6),{essential:true})],lines:[
     ...L(`bonnie: Ma'am! How long have you been in there?
     > any
     > ma_barker: You poor dear! How long have you been in there?
     > nelson: Lady! How long have you been in there? You could have been killed!
     oakes: Since Tuesday. I am Wilhelmina Harte. That is my piano, and I paid for it for twelve years. I told Mr. Stang that he could not have it without me, and he did not believe me.
     oakes: Look behind the piano. Mr. Stang hid a heavy box there. He told his man that it was sheet music, but it is not.`)]},
   {type:'sneak',at:R('stringtown_dance',-28,6),radius:4,onFoot:true,detectors:['coll_a','coll_b'],noise:{loud:10,quiet:5},checkpoint:true,music:null,objective:'Stang\'s men have followed the boxcar. Mrs. Harte is playing the piano as loudly as she can. Get behind them while she plays, and stand still whenever she turns a page',failIf:[{detected:true}],failGoto:'house_fight',
     spawn:[ped('coll_a','gangster','Stang\'s collector',R('stringtown_dance',-20,3),{behavior:'guard',weapon:'revolver',faction:'criminal'}),ped('coll_b','gangster','Stang\'s collector',R('stringtown_dance',-15,8),{behavior:'guard',weapon:'shotgun',faction:'criminal'})],
     say:L(`oakes: I will play Sousa. It is loud. When I turn the page, do not move a foot!
     coll_a: Who is playing a piano in a boxcar?
     coll_b: It's the old lady. Stang said that she'd get off at Guymon.`)},
   {type:'hold_up',key:'coll_a',objective:'Hold up Stang\'s collectors from behind',say:L(`coll_a: Don't shoot! We only came for the sheet music!
     oakes: Young man, you have never read a note in your life. Put down those guns and go home.`)},
   jump('house_box'),
   label('house_fight'),
   {type:'defend',key:'oakes',seconds:45,objective:'Stang\'s men have heard you. Protect Mrs. Harte',music:'shootout',checkpoint:true,failIf:[{dead:'oakes'}],
     waves:[{delay:3,spawn:[ped('coll_c','gangster','Stang\'s collector',R('stringtown_dance',50,2),{count:3,spread:4,behavior:'hostile',weapon:'revolver',faction:'criminal'})]}],
     say:[['oakes','Do not shoot toward the piano!']]},
   label('house_box'),
   {type:'collect',keys:['gold'],objective:'Open the box behind the piano',spawn:[pick('gold','gold_coins',F('stringtown_dance',30,8),'Stang\'s strongbox')]},
   {type:'dialogue',with:'oakes',lines:[
     ...L(`clyde: These are gold coins. There must be a thousand dollars here.
     > any
     > st_clair: These are gold coins. I count a thousand dollars. And he told his man that it was sheet music.
     oakes: Gold? Why would he hide it behind my piano?
     bonnie: It's been against the law to own gold since the first of May. That's why he was hiding it.
     > any
     oakes: Then he can't tell the police that you took it. That money belongs to the people whose farms he sold.
     clyde: You're not scared of us at all, are you, ma'am?
     > any
     > ma_barker: You've got good nerves, dear. Aren't you scared of us?
     oakes: No. I taught piano to boys for fifty years.`)]},
   {type:'choice',prompt:'Stang cannot report the gold as stolen. What do you do with it?',options:[
     {id:'camp',text:'Give it to the nine families',effects:{opinions:{june_hadley:20,clem_yoder:10},flags:{rob_gold_shared:true},sympathy:10}},
     {id:'keep',text:'Keep the gold. The families get their furniture',effects:{opinions:{june_hadley:-10},flags:{rob_gold_kept:true},money:380,sympathy:-4}}]},
   {type:'enter',vehicle:'any',objective:'Get Mrs. Harte into a car'},
   {type:'escort',key:'oakes',at:'relief_camp',checkpoint:true,objective:'Drive Mrs. Harte to her neighbors at the relief camp',failIf:[{dead:'oakes'}],spawn:[who('june','relief_camp',{behavior:'work'}),ped('camp','farmer','Camp family',F('relief_camp',7,6),{count:5,spread:7})],music:'explore',
     say:[['oakes','Mr. Yoder is coming behind us with wagons, to bring the furniture. The families are living in tents at the relief camp, so we will meet him there.']]},
   {type:'photograph',key:'oakes',objective:'Mrs. Harte wants a photograph of herself with her piano',say:[['oakes','I am going to mail this picture to Mr. Stang. Tell me when you are ready.']]},
   ...recall('house_end','rob_gold_shared',
     {with:'june',spawn:[who('clem',F('relief_camp',-4,4))],lines:L(`june: All nine families have their beds back. And each of them has found gold coins in a soup bowl. I didn't see who put them there. I've told them about a man in Amarillo who buys gold at twenty-six dollars an ounce.
     clem: I've checked everything against the receipts. Nothing is missing. Thank you.`)},
     {with:'june',spawn:[who('clem',F('relief_camp',-4,4))],lines:L(`june: Last night I had sixty people sleeping on the ground. Tonight they all have beds. Thank you.
     clem: Mrs. Harte says that there was a box behind the piano. What was in it?
     bonnie: Only sheet music, Mr. Yoder.
     > any`)})],
  rewards:{money:35,sympathy:8,fame:4,items:{pie:1,silverware:1},opinions:{clem_yoder:12},places:{kansas_grain:{guarded:true}},unlock:{flags:{rob_things_home:true}}},
  medals:[{id:'beatit',text:'Finish inside 14 minutes',test:'time<840'},{id:'gentle',text:'Kill nobody',test:'noKills'},{id:'wheels',text:'Finish with the car over 70%',test:'vehicleHealth>70'}],
  news:{headline:'BOXCAR LEAVES BOISE CITY WITHOUT ENGINE',body:'A freight car in the charge of Mr. Leopold Stang rolled away from the Santa Fe elevator yesterday without an engine, and was found empty at Stringtown. Section hands along the line say that they heard a piano. Mr. Stang was asked if anything valuable was aboard. He said no.'},
  epilogue:'Mrs. Harte gives piano lessons at the relief camp now.' },

// ---------------------------------------------------------------- 8. ARMOURY: ENID
{ id:'sm_robbery_circus', title:'Twelve Minutes of Wes Tolliver', kind:'side', theme:'robbery', giver:giver('wes','enid_airfield'), requires:{missions:[],flags:{},heatMax:1,afterDay:560}, date:'October 1933',
  blurb:'Pilot Wes Tolliver wants two crates of machine rifles taken out of the Enid armory. While he does stunts for the soldiers, nobody will be watching the door.',
  setup:{hour:11,weather:'clear'},
  stages:[
   ...recall('circus_hi','rob_wes_met',
     {with:'wes',spawn:[who('wes','enid_airfield')],lines:L(`wes: I remember you from Love Field! You asked me where I was dropping that payroll, and I ended up dropping it on your cross.
     bonnie: Are you angry about that?
     > any
     wes: No. There was only newspaper in the sack. Rusk was cheating his men, and I'd been helping him without knowing it. Now I need your help.`)},
     {with:'wes',spawn:[who('wes','enid_airfield')],lines:L(`wes: I'm Wes Tolliver. I'm a pilot. I need two crates stolen, and I hear that you know how to do that.`)}),
   {type:'dialogue',with:'wes',objective:'Hear Wes\'s plan',lines:[
     ...L(`wes: There are two crates of machine rifles in the armory here. The army is lending them to a mining company in Joplin, to use against the miners if they strike. I don't want anybody shot, so I want those guns gone.
     clyde: How do we get past the soldiers?
     > any
     > dillinger: I like to know when everybody is looking the other way. How do we get past the soldiers?
     wes: Today is family day, and I'm flying stunts for them. For twelve minutes all of them will be looking up at me. That's when you go in at the back.`)]},
   {type:'goto',at:F('enid_armory',26,6),radius:14,checkpoint:true,objective:'Go to the armory fence and wait for the air show',
     spawn:[parked('gun_truck','truck_flatbed','enid_armory',30),ped('sentry','guard','Guardsman',F('enid_armory',4,5),{count:2,spread:10,behavior:'guard',weapon:'rifle',faction:'guard'}),ped('family','woman_town','Visitor',F('enid_armory',-22,10),{count:4,spread:8})]},
   {type:'photograph',at:B('enid_armory',6,2),optional:true,objective:'Photograph the shipping label on the crates by the loading door',onDone:{flags:{rob_label_photo:true},sympathy:2},say:[['bonnie','"Lead and Zinc Company, Joplin. Farm tools." So they\'re hiding what\'s in there.',{kelly:'"Lead and Zinc Company, Joplin. Farm tools." I went to agricultural college, and those aren\'t farm tools.',floyd:'"Lead and Zinc Company, Joplin. Farm tools." I grew up on a farm, and those aren\'t farm tools.',any:true}]]},
   {type:'cutscene',title:'Family Day',shots:[
     {cam:{at:F('enid_armory',-14,10),from:[-8,1.7,14],look:F('enid_armory',-14,10),fov:40,move:[2,0,0]},dur:4,lines:[['Announcer','Ladies and gentlemen, Mr. Wes Tolliver! Please keep your children behind the rope!']]},
     {cam:{at:'enid_airfield',from:[0,34,40],look:'enid_armory',fov:50,move:[24,4,-20]},dur:5,lines:[['bonnie','He\'s flying upside down!',{blanche:'He\'s flying upside down! I can\'t look!',any:true}],['clyde','And they\'re all watching him. Let\'s go.',{any:true,if:{party:2}}]]}]},
   {type:'sneak',at:B('enid_armory',6,2),radius:5,onFoot:true,detectors:['sentry_0','sentry_1'],noise:{loud:9,quiet:6},checkpoint:true,music:'tension',objective:'The sentries are watching the airplane, but they can still hear you on the gravel. Walk to the loading door only while the engine is loud, and stand still when Wes is gliding',failIf:[{detected:true},{kills:1}],failMessage:'The sentries have heard you.',say:L(`sentry_0: He's going to hit the water tower!
     sentry_1: No, he's flying under it!`)},
   {type:'minigame',game:'lockpick',opts:{difficulty:3,label:'Armory loading door'},objective:'Pick the loading door'},
   {type:'dialogue',objective:'There is a soldier inside',spawn:[ped('coombs','ranger','Sgt. Luke Coombs',In('enid_armory',2,2),{behavior:'sit',faction:'civilian'})],lines:[
     ...L(`coombs: Afternoon. I'm Sergeant Coombs. I suppose you've come for the two crates.
     clyde: Keep your hands where we can see them, Sergeant.
     > any
     > dillinger: Take it easy, Sergeant, and keep your hands on the table. Nobody needs to get hurt.
     coombs: I'm not going to stop you. My brother-in-law is a miner in Joplin, and I read the label on those crates. They'd be used on him.
     bonnie: Won't you get into trouble when they find out?
     > any
     > blanche: You could go to prison for helping us. Aren't you afraid?
     coombs: I do the counting here. If anybody asks, I'll say that nothing is missing. Take them out at the back, quickly.`)]},
   {type:'collect',keys:['gc1','gc2'],objective:'Load the two crates onto the truck before Wes lands',timeLimit:60,onFail:{heat:1},spawn:[{key:'gc1',type:'pickup',item:'crate_tools',label:'Crate of Brownings',at:B('enid_armory',3,3),quest:true},{key:'gc2',type:'pickup',item:'crate_tools',label:'Crate of Brownings',at:B('enid_armory',9,4),quest:true}],checkpoint:true,say:[['clyde','Listen to his engine. Something\'s wrong with it.',{nelson:'Listen to his engine. That\'s the carburetor. I know engines, and that isn\'t part of the show.',any:true,nelson:'Listen to his engine. Something\'s wrong with it.'}],['bonnie','He\'s coming down too fast!',{any:true,if:{party:2}}]]},
   {type:'enter',vehicle:'gun_truck',objective:'Get in the truck',spawn:[who('wes',at('enid_airfield',145,-70),{behavior:'cower',health:55,essential:true})],say:[['clyde','He\'s crashed, past the end of the runway! We have to get him out!',{any:true,nelson:'He\'s crashed, past the end of the runway! We have to get him out!'}]]},
   {type:'rescue',key:'wes',at:'relief_camp',heat:1.5,timeLimit:300,checkpoint:true,music:'chase',failMessage:'Wes needed help sooner.',objective:'Pull Wes out of the wreck and take him to Nurse June Hadley at the relief camp',failIf:[{dead:'wes'}],spawn:[who('june','relief_camp',{behavior:'work'})],
     say:L(`wes: Did you get the crates?
     bonnie: Yes, both of them. Lie still, we're taking you to a nurse.
     > any`)},
   {type:'dialogue',with:'june',lines:L(`june: He has a broken collarbone and two broken ribs. He'll be all right, but he can't fly for two months.
     wes: Please get rid of those rifles for me, so nobody can use them.`)},
   {type:'choice',prompt:'What do you do with the two crates of machine rifles?',options:[
     {id:'river',text:'Sink them in the Red River, as Wes asked',goto:'river',effects:{opinions:{wes_tolliver:15,stan_kowalski:15},flags:{rob_guns_drowned:true},sympathy:8}},
     {id:'tools',text:'The label says "Farm tools". So send the company farm tools',goto:'tools',effects:{opinions:{wes_tolliver:20,stan_kowalski:20},flags:{rob_guns_drowned:true},sympathy:10}},
     {id:'keep',text:'Sell one crate to Tully Banks in West Dallas',goto:'sell',effects:{opinions:{tully_banks:10,wes_tolliver:-20},flags:{rob_guns_sold:true},money:340,sympathy:-5}}]},
   label('river'),
   {type:'interact',at:'red_river_bridge',prompt:'Push the crates into the Red River',hold:0,objective:'Take the crates to the Wellington Bridge',say:[['clyde','We could have sold those for four thousand dollars.',{st_clair:'At the Dallas price, those would have sold for four thousand dollars.',any:true}],['bonnie','And then somebody would have shot the miners with them.',{floyd:'And then somebody would have shot the miners with them. I\'ve worked with men like that.',any:true,if:{party:2}}]]},
   jump('close'),
   label('tools'),
   {type:'goto',at:'boise_store',radius:8,checkpoint:true,objective:'Ask Clem Yoder at the Cimarron Mercantile for old farm tools',spawn:[who('clem',In('boise_store',0,2))]},
   {type:'dialogue',with:'clem',lines:L(`clem: You want every broken hoe I have? What for?
     clyde: For a mining company, Mr. Yoder. They told the railroad that these crates are full of farm tools, and we don't want them to be liars.
     > any
     clem: And what do I do with the things that are in the crates now?
     bonnie: Your old well is dry, isn't it? Drop them in, and fill it up.
     > any`)},
   {type:'deliver',vehicle:'gun_truck',at:'joplin_station',objective:'Take the two crates to Joplin Depot, where the company is waiting for them',spawn:[ped('mine_agent','gangster','The company\'s man',F('joplin_station',6,6),{faction:'civilian',essential:true}),who('stan',F('joplin_station',-8,9)),ped('dep_folk','worker','Miner',F('joplin_station',-12,11),{count:4,spread:5})]},
   {type:'dialogue',with:'mine_agent',lines:L(`mine_agent: At last! Put them down there. Gentlemen, now you will see what happens to strikers. Open the first one!
     mine_agent: Hoes? These are hoes! And this one hasn't even got a handle!
     stan: It says "Farm tools" on the crate, mister. What did you think was in there?
     mine_agent: Nothing. Farm tools. Of course.
     stan: Then you can leave them here. We have a garden behind the soup kitchen, and thirty men with nothing to do.`)},
   jump('close'),
   label('sell'),
   {type:'goto',at:'west_dallas_scrap',radius:12,objective:'Take one crate to Tully Banks at the scrapyard',spawn:[who('tully','west_dallas_scrap')]},
   {type:'dialogue',with:'tully',lines:L(`tully: Browning automatic rifles! I'll hide them under the old Studebaker until I find a buyer. Here's your money. Don't tell me where they came from.`)},
   label('close')],
  rewards:{money:90,sympathy:3,fame:5,items:{vest:1},opinions:{wes_tolliver:12,june_hadley:5},places:{enid_armory:{guarded:true}},unlock:{flags:{rob_circus_done:true,rob_coombs_friend:true}}},
  medals:[{id:'sky',text:'Kill nobody',test:'noKills'},{id:'whole',text:'Take no damage',test:'noDamage'},{id:'eleven',text:'Finish inside 11 minutes',test:'time<660'}],
  news:{headline:'STUNT FLIER SURVIVES; ARMORY COUNTS TWICE',body:'Mr. Wes Tolliver, who crashed yesterday at the Enid Guard family day, has a broken collarbone and is recovering. Sgt. L. Coombs denies that any weapons are missing from the armory. He says that he has counted them twice.'},
  epilogue:'The miners and the company at Joplin settled the strike after nine days. Nobody was shot.' },

// ---------------------------------------------------------------- 9. CARGO: RIVER
{ id:'sm_robbery_beer', title:'New Beer\'s Eve', kind:'side', theme:'robbery', giver:giver('remy','bayou_camp'), requires:{missions:[],flags:{},heatMax:1,afterDay:401,beforeDay:401}, date:'6 April 1933',
  blurb:'Beer becomes legal in Missouri at midnight, and Joplin has none yet. Remy Thibodeaux knows where there are thirty barrels.',
  setup:{hour:20,weather:'fog'},
  stages:[
   {type:'dialogue',with:'remy',objective:'Talk to Remy at his camp',spawn:[who('remy','bayou_camp')],lines:L(`remy: For thirteen years, beer is against the law. Tonight at midnight, it is legal again in Missouri! But the brewery trucks do not get to Joplin until the morning.
     bonnie: So nobody in Joplin will have any beer to sell tonight.
     > any
     remy: Nobody but us. There are thirty barrels on a barge at the Red River Docks. I have a buyer in Joplin, and he pays triple if they are there by midnight.
     clyde: Whose beer is it?
     > any
     > st_clair: Somebody always owns it, Mr. Thibodeaux. Whose beer is it?
     remy: That, I do not know. They told me that nobody guards it but two watchmen. I come with you.`)},
   {type:'goto',at:F('shreveport_docks',-14,10),radius:16,checkpoint:true,objective:'Go to the Red River Docks with Remy',music:'tension',
     spawn:[parked('dray','truck_moonshine','shreveport_docks',16),ped('dockman','worker','Dock watchman',F('shreveport_docks',4,3),{count:2,spread:10,behavior:'guard',weapon:'bat',faction:'guard'})]},
   {type:'interact',key:'dockman_0',prompt:'Pour him a coffee',hold:1.5,failIf:[{kills:1}],objective:'Remy sells coffee here at night, and the watchmen know him. Bring them coffee, so that they let you pass',say:L(`dockman_0: Who are you? Where's Remy?
     clyde: Remy's sick tonight. We're selling his coffee for him. This one's free.
     > any
     dockman_0: Thanks. It's cold out here. We're supposed to watch that barge, but I guess it can wait while we drink this.`)},
   {type:'dialogue',with:'ruby',objective:'Somebody is guarding the barrels',spawn:[who('ruby',B('shreveport_docks',4,-6),{weapon:'shotgun',behavior:'guard',essential:true})],lines:[
     ...L(`ruby: Stop there, or I'll shoot!
     bonnie: Ruby Lamar? You own the saloon in Joplin! What are you doing here?
     > any
     ruby: I bought this beer with all my savings, so I could sell it at midnight. An hour ago my driver ran off, and now I can't get it home. And Remy Thibodeaux has brought you here to steal it.
     remy: I did not know that it was yours, Ruby! I swear it!`)]},
   ...recall('beer_ruby','rob_miners_paid',
     {with:'ruby',lines:L(`ruby: I know who you are. You got my miners paid in real dollars, so I'll make you an offer. Drive the beer to Joplin for me, and you get half of what it earns.`)},
     {with:'ruby',lines:L(`ruby: I need a driver. Take the beer to Joplin for me, and you get half of what it earns. If you want all of it, you'll have to take this gun off me first.`)}),
   {type:'choice',prompt:'Ruby offers you half the money if you drive her beer to Joplin. What do you say?',options:[
     {id:'partner',text:'Accept. Share the money with Ruby',goto:'partner',effects:{opinions:{ruby_lamar:25},places:{joplin_saloon:{priceFactor:.7}},flags:{rob_ruby_partner:true},sympathy:4}},
     {id:'take',text:'Take her gun, and steal the beer',goto:'take',effects:{opinions:{ruby_lamar:-40,stan_kowalski:-10},places:{joplin_saloon:{priceFactor:1.35,guarded:true}},flags:{rob_ruby_robbed:true},sympathy:-8,money:150}}]},
   label('take'),
   {type:'hold_up',key:'ruby',objective:'Take Ruby\'s gun',failIf:[{dead:'ruby'}],say:L(`ruby: That's every cent I have! You're going to ruin me!
     bonnie: I don't like doing this.
     > any
     > blanche: This is wrong. She worked for that money.
     > floyd: I rob banks. I never robbed somebody who worked for the money. I don't like doing this.
     > nelson: All right, I've got the gun. Stop looking at me like that!`)},
   jump('load'),
   label('partner'),
   {type:'collect',keys:['bl1','bl2','bl3','bl4'],timeLimit:75,onFail:{flags:{rob_barrel_lost:true}},objective:'The barge has come loose and is drifting away. Roll the barrels onto the dock before it is too far out',spawn:[{key:'bl1',type:'pickup',item:'keg_beer',label:'A barrel',at:B('shreveport_docks',0,-6),quest:true},{key:'bl2',type:'pickup',item:'keg_beer',label:'A barrel',at:B('shreveport_docks',4,-8),quest:true},{key:'bl3',type:'pickup',item:'keg_beer',label:'A barrel',at:B('shreveport_docks',7,-6),quest:true},{key:'bl4',type:'pickup',item:'keg_beer',label:'A barrel',at:B('shreveport_docks',-4,-9),quest:true}],say:[['ruby','The rope\'s broken! Get the barrels off, or the river will take them!']]},
   label('load'),
   {type:'enter',vehicle:'dray',objective:'Get behind the wheel',checkpoint:true},
   {type:'lose',key:'hijack_car',distance:140,objective:'Hijackers want the beer. Lose them, and do not wreck the truck',music:'chase',failIf:[{vehicleDestroyed:'dray'}],
     spawn:[ped('hijack','gangster','Hijacker',R('shreveport_docks',-60,5),{behavior:'drive',weapon:'shotgun',faction:'criminal'}),parked('hijack_car','buick_roadster','shreveport_docks',-60,{driver:'hijack'})],
     say:[['remy','There is a car behind us! They want the beer! Faster!']]},
   {type:'deliver',vehicle:'dray',at:'joplin_saloon',timeLimit:420,checkpoint:true,failMessage:'It is past midnight, and the bar has opened without beer.',objective:'Bring the beer to the House of Lords in Joplin before midnight',failIf:[{vehicleDestroyed:'dray'}],spawn:[who('maddox',B('joplin_saloon',2,3),{faction:'civilian',essential:true}),who('stan',F('joplin_saloon',3,3)),ped('thirsty','worker','Thirsty miner',F('joplin_saloon',5,4),{count:5,spread:5})]},
   {type:'dialogue',with:'maddox',lines:[
     ...L(`maddox: Good evening, Remy. I see that you've brought my beer.
     clyde: Your buyer is the chief of police, Remy?
     > any
     > dillinger: Your buyer is the chief of police, Remy? You could have told me that before we left!
     remy: Yes! He pays very well!
     maddox: The police charity owns a third of the beer sales here from midnight on, and that's legal. But it's only eleven thirty-eight. Until midnight, this beer is still against the law.
     maddox: And there's a federal agent coming down the street, Mr. Oates. If he sees those barrels before twelve, he'll have to arrest all of us. Hide them!`)]},
   {type:'interact',at:B('joplin_saloon',-3,3),prompt:'Cover the barrels',hold:3,timeLimit:45,failMessage:'Agent Oates has seen the beer.',objective:'Hide the beer before Agent Oates comes around the corner',spawn:[ped('oates','man_town','Agent Percival Oates',B('joplin_saloon',5,4),{essential:true})]},
   {type:'minigame',game:'dice',opts:{opponents:['Agent Oates','Chief Maddox'],stake:1,label:'Stall until midnight'},checkpoint:true,objective:'Play dice with Agent Oates until midnight, so that he does not look for the beer',say:[
     ...L(`oates: I smell beer, Chief.
     maddox: It isn't midnight yet, Percival, so there can't be any. Sit down and play a game with us.
     oates: One game. I'm on duty until twelve.`)]},
   {type:'cutscene',title:'12:01',shots:[
     {cam:{at:F('joplin_saloon',5,4),from:[7,1.8,9],look:F('joplin_saloon',5,4),fov:38,move:[-1,0,-1]},dur:4.5,lines:[['stan','Three! Two! One! It\'s midnight! Beer is legal!']]},
     {cam:{at:B('joplin_saloon',5,4),from:[3,1.7,5],look:B('joplin_saloon',5,4),fov:36,move:[-.6,0,-.6]},dur:5.5,lines:L(`oates: So my job is over. I hunted beer for thirteen years, and I've never tasted it.
     maddox: Then have one now, Percival. I'm paying.`)}]},
   ...recall('beer_end','rob_ruby_partner',
     {with:'ruby',spawn:[who('ruby',In('joplin_saloon',0,-4))],lines:L(`ruby: We've sold every barrel! Here's your half. Without you I'd have lost everything.
     remy: And what do I get, Ruby?
     ruby: You came to steal it, Remy. You can wash the glasses.`)},
     {with:'stan',lines:L(`stan: Is good beer. But this is Ruby's bar. Where is Ruby?
     remy: She is still in Louisiana. It was her beer. We took it from her.
     stan: You robbed Ruby? Then I don't drink any more of it.`)})],
  rewards:{money:200,sympathy:1,fame:4,items:{cigar:2},unlock:{flags:{rob_beer_done:true}}},
  medals:[{id:'load',text:'Deliver with the truck over 70%',test:'vehicleHealth>70'},{id:'peace',text:'Kill nobody',test:'noKills'},{id:'clock',text:'Finish inside 13 minutes',test:'time<780'}],
  news:{headline:'JOPLIN HAS BEER AT 12:01; BREWERY TRUCKS ARRIVE AT BREAKFAST',body:'The first lawful glass of beer in southwest Missouri was served at the House of Lords one minute after midnight on Friday. The second went to Mr. Percival Oates, until midnight a federal dry agent, who said that it was bitter. Nobody could say where the barrels came from.'},
  epilogue:'Percival Oates needed a new job, and now he keeps the saloon\'s books.' },

// ---------------------------------------------------------------- 10. ARMOURY: DALLAS
{ id:'sm_robbery_inventory', title:'Inventory', kind:'side', theme:'robbery', giver:giver('knuckles','dallas_boxing'), requires:{missions:[],flags:{},heatMax:1,afterDay:665}, date:'January 1934',
  blurb:'Boxing manager Knuckles Doyle knows a way into the State Guard Armory, through a storm drain. Somebody told him to offer the job to you.',
  setup:{hour:21,weather:'rain'},
  stages:[
   {type:'dialogue',with:'knuckles',objective:'Talk to Knuckles at the gym',spawn:[who('knuckles',In('dallas_boxing'))],lines:[
     ...L(`knuckles: There are rifles in the State Guard Armory, and I know a way in. A storm drain runs from the river to right underneath the gun room. Tully Banks has already cut through the grate.
     clyde: What do you get out of it?
     > any
     > st_clair: Everybody takes a share, Mr. Doyle. How much is yours?
     knuckles: Ten percent. A man came to me with the whole plan, and he said that I should offer it to you and nobody else.
     bonnie: What man? How does he know us?
     > any
     > nelson: What man? I don't work for anybody who won't give his name!
     knuckles: He didn't say. He paid me fifty dollars just to ask you.`)]},
   {type:'goto',at:'west_dallas_scrap',radius:12,checkpoint:true,objective:'Get a crowbar from Tully Banks at the scrapyard',spawn:[who('tully','west_dallas_scrap'),pick('bar_tool','crowbar',F('west_dallas_scrap',3,3),'Tully\'s crowbar')]},
   {type:'collect',keys:['bar_tool'],objective:'Take the crowbar'},
   ...recall('inv_tully','rob_guns_sold',
     {with:'tully',lines:L(`tully: I sold those Browning rifles you brought me. Here's the crowbar for tonight. The grate's open. Don't stay in there long, all right? Go in and come straight out.`)},
     {with:'tully',lines:L(`tully: Here's your crowbar. The grate's open. Don't stay in there long, all right? Go in and come straight out.
     bonnie: You're sweating, Tully. Is something wrong?
     > any
     > ma_barker: You look sick, Tully. When did you last eat? Is something wrong?
     tully: No. I'm a little sick, that's all.`)}),
   {type:'interact',at:at('hoover_camp',26,18,'drain'),prompt:'Climb into the storm drain',hold:0,checkpoint:true,objective:'Find the mouth of the storm drain by the river, near the Hooverville',music:'tension',say:[['clyde','We\'ll have to be quick. The rain is running into the drain, and the water\'s rising.',{any:true}]]},
   {type:'sneak',at:In('dallas_armory',0,-6,'drain'),detectors:['trooper_0','trooper_1'],checkpoint:true,failIf:[{detected:true}],failMessage:'The guards have heard you.',objective:'Climb up into the armory without being heard',
     spawn:[ped('trooper','guard','Guardsman',In('dallas_armory',-6,6),{count:2,spread:8,behavior:'guard',weapon:'rifle',faction:'guard'}),ped('nix','guard','Cpl. Horace Nix, quartermaster',In('dallas_armory',5,-3),{behavior:'work',faction:'civilian'})]},
   {type:'minigame',game:'lockpick',opts:{difficulty:3,label:'Gun cage'},objective:'Open the gun cage',checkpoint:true},
   {type:'interact',at:In('dallas_armory',-3,-6),prompt:'Pry open a crate',hold:0,objective:'Look inside the rifle crates',say:[['clyde','There are no rifles in here. It\'s full of old car parts, and that yellow paint is Tully\'s mark. They came from his scrapyard.',{nelson:'Where are the guns? This is an old Ford in pieces! And that yellow paint is Tully\'s mark. It came from his scrapyard.',any:true}]]},
   {type:'hold_up',key:'nix',objective:'Make the quartermaster tell you where the rifles are',failIf:[{dead:'nix'}],say:[
     ...L(`nix: You're too early! You were supposed to step on the alarm wire on your way out!
     clyde: What do you mean, supposed to? Who told you that we were coming?
     > any
     > dillinger: Slow down, Corporal. Who told you that we were coming?
     nix: Captain Teller of the police. He owes a banker so much that he's been selling our rifles for a year, and sixty are gone. The inspector is coming at midnight, so he needs a burglary to blame it on. He's outside with nine men and a photographer, waiting to catch you.`)]},
   {type:'collect',keys:['q_ledger'],objective:'Take the quartermaster\'s account book. It shows who sold the rifles',checkpoint:true,spawn:[pick('q_ledger','notebook',In('dallas_armory',5,-3),'The quartermaster\'s account book')],say:L(`bonnie: Is it written down anywhere, Corporal?
     > any
     > st_clair: Somebody always writes it down, Corporal. Is it in that book?
     nix: Yes, in that book. Captain Teller signed for every rifle he took. Please let me go. If he finds out that I told you, he'll kill me.
     clyde: Then run.
     > any
     > floyd: Then go home to your family, son, and don't stop on the way.`)},
  {type:'choice',prompt:'Captain Teller is waiting outside with nine men and a photographer. How do you get out?',checkpoint:true,options:[
    {id:'coats',text:'Put on soldiers\' coats and walk past them',goto:'coats',effects:{flags:{rob_inv_portrait:true}}},
    {id:'drain',text:'Go back through the storm drain. The water has been rising for hours',goto:'drain'},
    {id:'wire',text:'Set off the alarm yourselves, and fight your way out when they come in',goto:'wire'}]},
  label('coats'),
  {type:'sneak',at:R('dallas_armory',46,4),radius:6,detectors:['teller','tellerman_0','tellerman_1','tellerman_2'],checkpoint:true,music:'tension',objective:'Walk past Captain Teller and his men in your soldiers\' coats. Do not run',amongPeople:true,failIf:[{detected:true}],onFail:{flags:{rob_inv_loud:true},heat:2},
    spawn:[who('teller',F('dallas_armory',-6,14),{faction:'police',weapon:'revolver',behavior:'guard',essential:true}),ped('tellerman','deputy','Teller\'s man',F('dallas_armory',6,12),{count:3,spread:9,behavior:'guard',weapon:'shotgun',faction:'police'}),ped('snapper','man_town','Photographer',F('dallas_armory',0,13))],
    say:L(`snapper: Hold still, soldier! I need a picture for the morning paper!
teller: Never mind that soldier! Watch the drain! The Barrow gang will come out there!
> any: Never mind that soldier! Watch the drain! The gang will come out there!
snapper: Got it. What's your name, soldier?
bonnie: Corporal Nix.
> any
     > kelly: Corporal Nix. Take another picture, from the left. That's my better side.`)},
  jump('wire2','rob_inv_loud'),
  jump('out'),
  label('drain'),
  {type:'goto',at:deep({loc:'dallas_armory',dx:-52,dz:4},'drain'),radius:6,onFoot:true,limp:true,timeLimit:50,checkpoint:true,weather:'storm',music:'chase',failMessage:'The water has filled the drain.',objective:'Water is rushing into the drain. Get past the bend before it fills up',
    say:L(`bonnie: The water's up to my waist!
> any
clyde: Hold on to the wall, and keep going!
> any
> if party 2`)},
  {type:'wait',seconds:4,teleport:at('hoover_camp',22,20),objective:'The water has carried you out to the river',checkpoint:true,say:[['clyde','We\'re out. Where\'s the account book?',{st_clair:'We\'re out, and this coat is ruined. Mr. Doyle will pay for it. Where\'s the account book?',any:true}]]},
  {type:'collect',keys:['page'],timeLimit:40,failMessage:'The river has taken the account book.',objective:'The account book has fallen into the river. Get it before it floats away',spawn:[pick('page','notebook',at('hoover_camp',34,26),'The quartermaster\'s account book, wet')],say:[['bonnie','I\'ve got to have that book! It\'s our only proof against Teller!',{any:'We\'ve got to have that book! It\'s our only proof against Teller!'}]]},
  jump('out'),
  label('wire'),
  {type:'interact',at:In('dallas_armory',3,3),prompt:'Step on the wire',hold:0,objective:'Set off the alarm, and get away from the wire before they come in',say:[['clyde','I\'m setting it off. When they come in, we go out past them.',{any:true}]]},
  label('wire2'),
   {type:'plant',item:'tear_gas',at:F('dallas_armory',0,1),prompt:'Roll the tear gas down the front steps',checkpoint:true,heat:1,music:'chase',objective:'Teller\'s men are coming in at the front. Find the tear gas in the armory and use it on them',spawn:[pick('gas_can','tear_gas',In('dallas_armory',2,4),'Tear gas, property of the State'),who('teller',F('dallas_armory',-6,14),{faction:'police',weapon:'revolver',behavior:'guard',essential:true}),ped('tellerman','deputy','Teller\'s man',F('dallas_armory',6,12),{count:4,spread:8,behavior:'guard',weapon:'shotgun',faction:'police'})],
     say:[['teller','This is the police! Come out with your hands up!'],['clyde','Cover your face. I\'m going to use the gas.',{any:true}]]},
   {type:'goto',at:R('dallas_armory',70,6),radius:9,timeLimit:45,objective:'The policemen cannot see because of the gas. Run out past them',onFail:{heat:2},say:L(`tellerman_0: Captain! I can't see! Which way did they go?
teller: Stop them! Shut the gate!`)},
  label('out'),
   {type:'goto',at:'west_dallas_scrap',radius:12,checkpoint:true,objective:'Tully helped to set the trap. Go to the scrapyard and talk to him',spawn:[who('tully','west_dallas_scrap')],music:'tension'},
   {type:'dialogue',with:'tully',lines:[
     ...L(`clyde: You knew that Teller was waiting for us, Tully. Why did you do it?
     > any
     > ma_barker: Look at me, Tully. You knew that Teller was waiting for us. Why did you do it?
     > nelson: You sold us out, Tully! Tell me why, right now!
     tully: He's got my boy Jimmy locked up in the county jail. He said that Jimmy would get two years unless I filled those crates with scrap and helped him catch you. I'm sorry.
     bonnie: You should have told us.
     > any
     tully: I was scared to. But I can help you now. Twenty of the rifles haven't been sold yet. They're here, under the Studebaker. With those and the book, you can prove what he did.`)]},
   {type:'choice',prompt:'You have twenty stolen rifles, and the book with Captain Teller\'s signature in it. What do you do with them?',options:[
     {id:'dunning',text:'Send the rifles back, and put the book on the inspector\'s table before he has finished counting',goto:'dunning',effects:{opinions:{walt_dunning:25,roy_teller:-40,tully_banks:20},flags:{rob_teller_exposed:true},sympathy:10}},
     {id:'teller',text:'Sell them back to Captain Teller for five hundred dollars and Tully\'s son',goto:'teller',effects:{opinions:{walt_dunning:-10,roy_teller:-25,tully_banks:15},flags:{rob_teller_paid:true},money:500,sympathy:-3}}]},
   label('dunning'),
   {type:'sneak',at:In('dallas_armory',5,-3),radius:3,onFoot:true,detectors:['inv_teller','inv_insp'],noise:{loud:7,quiet:6},checkpoint:true,music:'tension',failIf:[{detected:true}],failMessage:'Captain Teller has turned round and recognized you.',
    objective:'Go back to the armory. The inspector\'s men are breaking open the crates with hammers. Walk to his table behind Captain Teller\'s back while they hammer, and stand still when they stop',
    spawn:[ped('inv_teller','banker','Capt. Roy Teller',In('dallas_armory',-2,2),{behavior:'guard',faction:'civilian',essential:true,resident:'roy_teller'}),ped('inv_insp','ranger','The State inspector',In('dallas_armory',-4,3),{behavior:'guard',faction:'civilian',essential:true}),who('dunning',In('dallas_armory',3,-1),{essential:true})],
    say:L(`inv_insp: There are brake drums in this one, Captain, and in that one too.
     inv_teller: The Barrow gang did that, sir. They took sixty rifles tonight. I saw them myself.`)},
   {type:'interact',at:In('dallas_armory',5,-3),prompt:'Lay the open book on the inspector\'s papers',hold:0,objective:'Put the account book on top of the inspector\'s papers'},
   jump('pose','rob_inv_portrait'),jump('report'),label('pose'),
   {type:'dialogue',with:'dunning',lines:L(`dunning: (Quietly.) They are printing your picture as Corporal Nix. The real Nix has a mustache.`)},
   label('report'),
   {type:'dialogue',with:'inv_insp',lines:L(`inv_insp: A man called Banks has just brought back twenty rifles in a scrap truck. How many did you say were taken tonight?
     inv_teller: Sixty, sir.
     inv_insp: I have not finished counting yet. How did you know that number, Captain? And what is this book? "Thirty rifles, May. Thirty rifles, October. R. Teller." Is that your signature?
     dunning: It is his signature, sir. I have worked with him for nine years.
     inv_teller: Somebody put that book there!
     inv_insp: Yes, and I would like to thank him.
     dunning: (Quietly.) Soldier, those are not army shoes. Go home. The Banks boy will be out of jail tonight.`)},
   jump('close'),
   label('teller'),
   {type:'goto',at:'dallas_garage',radius:12,objective:'Meet Captain Teller at the Commerce Street Garage',spawn:[who('teller','dallas_garage',{faction:'civilian',essential:true})]},
   {type:'dialogue',with:'teller',lines:L(`teller: Here's five hundred dollars, and I've let the Banks boy go. Now give me the book.
     bonnie: Here it is, Captain. We've copied every page of it, so you'd better leave Tully and his son alone.
     > any
     > st_clair: Here it is, Captain. I have kept accounts all my life, so I copied every page of it. You had better leave Tully and his son alone.
     teller: You won't live long enough to show it to anybody. My men are outside.`)},
   {type:'hold_up',key:'teller',music:'tension',checkpoint:true,failIf:[{dead:'teller'}],objective:'Four of Captain Teller\'s men are waiting outside with shotguns. Hold him at gunpoint, so that they cannot shoot',spawn:[ped('cl_a','gangster','Teller\'s gunman',R('dallas_garage',26,7),{count:2,spread:4,behavior:'guard',weapon:'shotgun'}),ped('cl_b','gangster','Teller\'s gunman',R('dallas_garage',-26,7),{count:2,spread:4,behavior:'guard',weapon:'shotgun'})],say:L(`bonnie: You're coming with us, Captain. If they shoot, they'll hit you.
> any`)},
   {type:'escort',key:'teller',at:R('dallas_garage',85,4),objective:'Walk down Commerce Street with Captain Teller beside you, past his men',failIf:[{dead:'teller'}],say:L(`cl_a_0: Captain? Should we shoot?
teller: No! Put those guns down and go home!`)},
   label('close'),
   {type:'goto',at:'dallas_boxing',radius:9,objective:'Go back to Knuckles Doyle at the gym'},
   {type:'dialogue',with:'knuckles',spawn:[who('knuckles',In('dallas_boxing'))],lines:L(`knuckles: I didn't know that it was a trap. I swear it on my mother.
     clyde: You took fifty dollars from a stranger to send us there. Next time, ask him his name.
     > any
     knuckles: I will. Here, take this rifle, to make up for it. It's a Browning automatic. Somebody left it with me instead of paying a debt.`)}],
  rewards:{money:60,sympathy:2,fame:8,items:{crowbar:1},opinions:{knuckles_doyle:8},places:{dallas_armory:{guarded:true}},unlock:{weapons:['bar'],flags:{rob_inventory_done:true}}},
  medals:[{id:'nokill',text:'Kill nobody',test:'noKills'},{id:'aim',text:'Accuracy over 60%',test:'accuracy>60'},{id:'fast',text:'Finish inside 16 minutes',test:'time<960'}],
  news:{headline:'ARMORY CRATES HELD BRAKE DRUMS',body:'The State inspector opened the rifle crates at the Dallas armory yesterday and found nine of them full of automobile scrap. Captain Roy Teller had already announced that he had solved the case. He refused to explain how he knew about it.'},
  epilogue:'Jimmy Banks is home again. Captain Teller blamed a clerk for the missing rifles, and he kept his job.' },

// ---------------------------------------------------------------- 11. MANSION: BELLE RIVE
{ id:'sm_robbery_ledger', title:'The Second Ledger', kind:'side', theme:'robbery', giver:giver('odessa','gibsland_church'), requires:{missions:[],flags:{},heatMax:1,afterDay:735}, date:'March 1934',
  blurb:'Thirty-one families farm the Belle Rive plantation, and the owner\'s account book says that they all owe her money. Sister Odessa wants you to steal the book.',
  setup:{hour:3,weather:'cloudy'},
  stages:[
   ...recall('led_hi','dr_odessa_drives',
     {with:'odessa',spawn:[who('odessa','gibsland_church')],lines:L(`odessa: Thank you for coming back. You helped me bring two families away from the lumber mill. Now I need your help again.
     > any: Thank you for coming. Some of you helped me bring two families away from the lumber mill. Now I need your help again.`)},
     {with:'odessa',spawn:[who('odessa','gibsland_church')],lines:L(`odessa: Come in. I am Sister Odessa. I know who you are, and I do not approve of robbery. But I need somebody who can open a safe.`)}),
   {type:'dialogue',with:'odessa',lines:[
     ...L(`odessa: Thirty-one families from this church farm Mrs. Thorne's land at Belle Rive. She sells them their seed, buys their cotton, and sets both prices herself. Then she writes in her account book that they still owe her money.
     bonnie: Is it true that they do?
     > any
     odessa: No. My father worked for her all his life, and he died in debt. An auditor is coming at breakfast time. When he signs that book, the debts will be legal, so I need it before then.
     clyde: Is there anything else you want from the house?
     > any
     odessa: Our communion silver. She took that from the church, too. It is three o'clock now, so please hurry.`)]},
   {type:'goto',at:F('plantation_house',30,20),radius:14,checkpoint:true,objective:'Watch the Belle Rive house from the trees',music:'tension',
     spawn:[ped('delphine','woman_town','Delphine Archer, housekeeper',F('plantation_house',14,4),{essential:true}),ped('overseer','guard','Overseer',F('plantation_house',-16,6),{behavior:'guard',weapon:'shotgun',faction:'guard'})]},
   {type:'follow',key:'delphine',path:[B('plantation_house',30,-6),B('plantation_house',36,14),B('plantation_house',18,26)],min:7,max:45,objective:'Somebody has left the house with a lantern and a bundle. Follow her',say:[['bonnie','She keeps looking behind her. She doesn\'t want anybody to see that bundle.',{any:true}]]},
   {type:'dialogue',with:'delphine',checkpoint:true,lines:[
     ...L(`delphine: I can hear you behind me. Who are you?
     bonnie: Sister Odessa sent us to get Mrs. Thorne's account book. What have you got there?
     > any
     > nelson: Sister Odessa sent us to get Mrs. Thorne's account book. What's in the bundle? Open it.
     delphine: The other account book. I am Delphine Archer, the housekeeper. Mrs. Thorne has been blind for nine years, so I read the accounts to her every evening. I tell her that the families still owe her money. It is not true.
     delphine: This book has the real numbers. Most of the families paid their debts by 1929. I told the store to use my book, and I told nobody else.
     clyde: But the auditor can see. He'll look in her book, and he'll find out.
     > any
     delphine: Yes. Her book is locked in the safe, and I do not know the number. If you can open it, I will take you in.`)]},
   {type:'follow',key:'delphine',path:[In('plantation_house',-10,8,'cellar'),In('plantation_house',-6,2,'cellar'),In('plantation_house',-2,-4,'cellar')],min:1,max:14,objective:'Follow Delphine up the cellar stairs. Mrs. Thorne is blind, but she hears everything, so step only where Delphine steps',checkpoint:true,failIf:[{kills:1},{dead:'delphine'}],say:[['delphine','The third stair creaks. Step over it.']],spawn:[ped('thorne','woman_town','Mrs. Eugenia Thorne',In('plantation_house',3,2),{behavior:'sit',essential:true}),pick('silver','candlesticks',In('plantation_house',-4,-5),'Mount Zion communion silver'),ped('delphine','woman_town','Delphine Archer, housekeeper',In('plantation_house',-12,10,'cellar'),{essential:true})]},
   {type:'minigame',game:'safecrack',opts:{difficulty:3,label:'Belle Rive safe'},objective:'Open the safe and get Mrs. Thorne\'s account book'},
   {type:'collect',keys:['silver'],objective:'Take back the church\'s silver'},
  {type:'dialogue',with:'thorne',objective:'Mrs. Thorne has heard you. Stand still',lines:L(`thorne: Who is there? That is not Delphine. She always steps over the third stair.
    bonnie: (Whispers.) Don't move, Clyde. She can't see us.
    > any: (Whispers.) Don't move. She can't see us.
    > bonnie: (Whispers.) Don't move, {other}. She can't see us.`)},
  {type:'survive',seconds:22,checkpoint:true,weather:'rain',music:null,objective:'Mrs. Thorne is listening. Stay in the room and do not touch anything',failIf:[{distance:{key:'thorne',m:9}}],onFail:{flags:{rob_thorne_heard:true},heat:1},
    say:L(`thorne: I can hear somebody breathing.
thorne: I have been blind for nine years, and I know every sound in this house. You do not belong here. Tell me who you are, or I will call the overseer.`)},
  jump('bolted','rob_thorne_heard'),
  {type:'dialogue',with:'thorne',lines:L(`thorne: I can smell your perfume, so I know that you are standing by the safe. Are you the auditor's secretary? He is not due until breakfast. Which office are you from?
    > any: I can hear that you are standing by the safe. Are you from the auditor? He is not due until breakfast. Which office are you from?
    > bonnie: I can smell your perfume, so I know that you are standing by the safe. Are you the auditor's secretary? He is not due until breakfast. Which office are you from?`)},
   {type:'choice',prompt:'Mrs. Thorne thinks that you work for the auditor. Which office do you say you are from?',options:[
     {id:'shreveport',text:'"The Shreveport office, ma\'am. We wanted to start early."',goto:'fooled',effects:{flags:{rob_thorne_fooled:true}}},
     {id:'dallas',text:'"The head office in Dallas, ma\'am."',goto:'rumbled'},
     {id:'scent',text:'Say nothing',goto:'rumbled'}]},
   label('rumbled'),
   {type:'dialogue',with:'thorne',onDone:{heat:1},lines:L(`thorne: The auditor is from Shreveport. You are thieves! Hobbs! There are thieves in my house!
    delphine: Hobbs is the overseer. He has a shotgun. Take the book and go out by the yard door!`)},
  jump('hobbs'),
  label('bolted'),
  {type:'dialogue',lines:L(`thorne: Stop! Hobbs! There are thieves in my house!
delphine: Hobbs is the overseer. He's coming to the yard door. Please don't shoot him, or everybody will wake up.`)},
  label('hobbs'),
  {type:'eliminate',keys:['overseer'],checkpoint:true,music:'tension',failIf:[{kills:1}],objective:'Hobbs is at the yard door with a shotgun. Knock him out without killing him'},
  jump('decide'),
   label('fooled'),
   {type:'dialogue',with:'thorne',lines:L(`thorne: Good. You will find everything in order. My housekeeper reads the accounts to me every evening.
    delphine: Yes, ma'am. I will help them with the books now.`)},
   label('decide'),
   {type:'choice',prompt:'You have Mrs. Thorne\'s account book. The auditor will be here soon. What do you do with it?',options:[
     {id:'copy',text:'Help Delphine change it, so that it says the families owe nothing',goto:'copy',effects:{opinions:{sister_odessa:10},flags:{rob_delphine_safe:true},sympathy:8}},
     {id:'burn',text:'Burn it, and take Delphine away before Mrs. Thorne finds out',goto:'burn',effects:{places:{plantation_house:{boarded:true}},flags:{rob_delphine_gone:true},sympathy:5}}]},
   label('copy'),
   {type:'minigame',game:'poem',opts:{difficulty:2,label:'Copy the hand',text:'Paid in full, the first of November, and nothing owing.'},checkpoint:true,timeLimit:140,onFail:{flags:{rob_ledger_short:true}},objective:'Copy Mrs. Thorne\'s handwriting and help Delphine change the book',say:[
     ...L(`delphine: There are thirty-one families. For each one, write "Paid in full" and the date. Make it look like the writing on the other pages.
     bonnie: I'll do the first ten, and you do the next.
     > any
     > st_clair: I have written a great many account books. I'll do the first twenty, and you do the rest.`)]},
  {type:'interact',at:{spawn:'audcar'},prompt:'Damage the engine of his car',hold:3,timeLimit:90,checkpoint:true,music:'tension',objective:'The auditor has come early, and Delphine is not finished. Damage his car at the gate, so that he has to walk to the house',onFail:{flags:{rob_ledger_short:true}},
    spawn:[ped('sills','banker','Mr. Orrin Sills, auditor',F('plantation_house',30,34),{essential:true,behavior:'wander'}),parked('audcar','ford_model_a','plantation_house',44)],
    say:L(`sills: I am Mr. Sills, the auditor. Are you here to carry my bag?
clyde: Yes, sir. I'll bring it up. There's something wrong with your motor, so you'd better walk from here.
> any
     > kelly: Yes, sir! What a fine bag! I'll bring it up. There's something wrong with your motor, so you'd better walk from here.`)},
  jump('short','rob_ledger_short'),
  {type:'dialogue',with:'delphine',lines:L(`delphine: We finished all thirty-one. Mr. Sills has signed the book, so now nobody owes Mrs. Thorne anything. She still doesn't know.`)},
  jump('leave'),
  label('short'),
  {type:'dialogue',with:'delphine',lines:L(`delphine: I had finished only twenty-six when he walked in. So I spilled the coffee over the book, and he couldn't read the last pages. He signed that nobody owes anything.
bonnie: Was Mrs. Thorne angry?
> any
delphine: Yes. She has stopped my wages until Christmas. I can live with that.`),onDone:{flags:{rob_delphine_docked:true},money:-10}},
  jump('leave'),
   label('burn'),
   {type:'interact',at:B('plantation_house',18,26),prompt:'Burn the account book',hold:0,objective:'Burn the account book in the old ice house',checkpoint:true,say:L(`clyde: When she finds out that the book is gone, she'll know that you helped us.
     > any
     > blanche: When she finds out that the book is gone, she'll know that you helped us. Have you got family you can go to?
     delphine: Yes. I can't stay here. I have a sister in Dallas. Can you take me to the docks at Shreveport?`)},
   {type:'escort',key:'delphine',at:'shreveport_docks',heat:1,objective:'Take Delphine to Remy\'s boat at the Red River Docks',failIf:[{dead:'delphine'}],spawn:[who('remy',B('shreveport_docks',4,-4))],music:'chase',say:[['delphine','Please drive fast. Hobbs will be looking for me.',{any:'Please drive fast. Hobbs will be looking for me.'}]]},
   {type:'dialogue',with:'remy',lines:L(`remy: Get in, madame. By noon we will be a long way from here.
     delphine: Thank you. Please tell Sister Odessa that nobody owes Mrs. Thorne anything. Every Sunday I gave her a hymn number, and it was always the amount that was still unpaid. She will understand.`)},
   label('leave'),
   {type:'deliver',item:'candlesticks',at:'gibsland_church',checkpoint:true,objective:'Take the silver back to Mount Zion Church',spawn:[who('odessa','gibsland_church'),who('kern',F('gibsland_church',5,4),{faction:'civilian'})],music:'sorrow'},
   ...recall('led_end','rob_delphine_safe',
     {with:'odessa',lines:L(`odessa: So Delphine has protected us for nine years, and I scolded her in front of everybody for working in that house.
     bonnie: She wants you to go on as before. If you treat her differently, Mrs. Thorne may find out.
     > any
     odessa: Then I will say nothing. But I will pray for her. And thank you for the silver.`)},
     {with:'odessa',lines:L(`odessa: Delphine has gone? I wanted to thank her.
     bonnie: She asked me to tell you about the hymn numbers she gave you every Sunday. They were the amounts that the families still owed.
     > any: She asked us to tell you about the hymn numbers she gave you every Sunday. They were the amounts that the families still owed.
     > blanche: She asked us to tell you about the hymn numbers she gave you every Sunday. They were the amounts that the families still owed. I look at the hymn board every Sunday, and I'd never have guessed it.
     odessa: The last one she gave me was number one. I thought that it was an odd choice. She was telling me that it was nearly finished.
     kern: I'm Sheriff Kern. Mrs. Thorne says that somebody robbed her, Sister. I see your silver is back. I don't see any robbers.`)})],
  rewards:{money:75,sympathy:8,fame:3,items:{heirloom:1,pie:1},opinions:{sister_odessa:25,amos_kern:5},unlock:{flags:{rob_belle_rive_free:true}}},
  medals:[{id:'camellia',text:'Never be spotted',test:'stealth'},{id:'gentle',text:'Kill nobody',test:'noKills'},{id:'dawn',text:'Finish inside 15 minutes',test:'time<900'}],
  news:{headline:'BELLE RIVE TENANTS OWE NOTHING, AUDITOR FINDS',body:'Thirty-one families on the Thorne place near Gibsland owe nothing, the auditor reports. Mrs. Eugenia Thorne is said to be astonished. A set of communion silver has been returned to Mount Zion Church. Sister Odessa would not say who brought it.'},
  epilogue:'Mount Zion Church held a service of thanks on Sunday. It lasted for two hours and forty minutes.' },
],{
 sm_robbery_paste:{text:{
  'Play as Bonnie':'One of you deals with the jeweler'}},
 sm_robbery_coat:{text:{
  'Police wish to speak':'Police wish to speak with some waiters who served at Mr. Harlan Whitlock\'s New Year ball and left without their wages. Captain Teller says that he recognized one of them too late. Guests praised the cannoli and Miss Lila Fontaine\'s singing.'}},
 sm_robbery_circus:{limp:true},
 sm_robbery_inventory:{limp:true},
 sm_robbery_ledger:{limp:true},
});
