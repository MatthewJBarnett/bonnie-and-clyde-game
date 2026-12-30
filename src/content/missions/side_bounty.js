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
 requires:{missions:[],flags:{},heatMax:1,afterDay:20},
 blurb:'The bankers pay five thousand dollars for a dead bank robber and not one cent for a live one. Opal Reeves has noticed that the dead ones never seem to own a car.',
 setup:{hour:10},
 stages:[
  talk([['opal_reeves','Three bank robbers shot dead since New Year. Know what they had on them? Nine cents, a harmonica, and a bus schedule.'],['bonnie','That\'s not a gang. That\'s a waiting room.',{any:true,dillinger:'That\'s not a gang. That\'s a bench.',ma_barker:'Nine cents. Somebody\'s mother doesn\'t know yet.',st_clair:'In New York we\'d call that a customer.'}],
   ['opal_reeves','The Bankers Association pays five thousand per corpse. Corpse, singular requirement. Somebody is making robbers to order, and he shops for them at the Riverbank Hooverville.'],
   ['clyde','And you came to us because?',{any:true,nelson:'So? What\'s it to me?',st_clair:'And what brings you to me, Miss Reeves? I read papers. I don\'t work for them.'}],['opal_reeves','Because the police sent flowers. To the shooters. Take my camera. If I\'m wrong I\'ll print a correction, and I\'ve never printed a correction.']],
   {with:'opal_reeves',spawn:[who('opal_reeves','woman_town','Opal Reeves','dallas_paper')]}),
  {type:'goto',at:'hoover_camp',radius:22,onFoot:true,objective:'Walk into the Riverbank Hooverville without scaring anybody',checkpoint:true,
   spawn:[ped('cap_purdy','hobo','Cap Purdy',at('hoover_camp',6,5),'idle',{essential:true,resident:'cap_purdy'}),ped('teddy','drifter','Teddy Wicks',at('hoover_camp',-9,8),'idle',{essential:true}),ped('dunc','hobo','Old Dunc',at('hoover_camp',-12,5),'sit'),
    ped('crisp','man_town','Mr. Crisp',at('hoover_camp',-6,10),'idle',{essential:true}),{...ped('soup','hobo','Man in the soup line',at('hoover_camp',12,-6),'idle'),count:4,spread:4}],
   say:[['bonnie','Hats off, hands loose. We\'re somebody\'s cousins.',{any:'Hats off, hands loose. We\'re nobody.',floyd:'Take your hat off, and go in like you were calling on folks. You are.',ma_barker:'Wipe that look off your faces. These are people\'s homes, whatever they\'re made of.'}],['clyde','I grew up under a wagon, Bonnie. I know how to walk into a camp.',{clyde:'I grew up under a wagon, {other}. I know how to walk into a camp.',blanche:'I\'ve brought a loaf. You don\'t go into anybody\'s house with nothing.',floyd:'I\'ve slept in one of these, {other}. They\'ll find you a can to sit on, if you let them.',nelson:'I\'m not anybody\'s cousin. What are they looking at?',kelly:'Do you suppose any of them take the Sunday papers? No. Just asking.'}]]},
  talk([['cap_purdy','Mayor of this municipality. Elected twice, once sober. State your business.'],['clyde','Man in good shoes. Hiring.',{any:'We\'re after a man in good shoes. Hiring.',dillinger:'Fellow in good shoes. I hear he\'s got work.'}],
   ['cap_purdy','Mister Crisp. Night-watch work, he calls it, two dollars. Eight boys took it. You can tell them by how they don\'t write.'],['bonnie','And nobody said anything?',{any:true,nelson:'And you just LET them go?',ma_barker:'And you let those boys walk off with him?'}],['cap_purdy','Ma\'am, I said it to four policemen. One of them wrote it down. On his hand.',{any:'{Sir|Ma\'am}, I said it to four policemen. One of them wrote it down. On his hand.'}]],{with:'cap_purdy'}),
  {type:'photograph',key:'crisp',objective:'Photograph the man in good shoes while he is hiring',say:[['crisp','Honest work, boys. Stand outside a bank and look capable. You there, with the shoulders. What do they call you?'],['teddy','Teddy Wicks, sir. I can look real capable.']]},
  {type:'follow',key:'crisp_car',path:['west_dallas','grapevine_store'],min:18,max:170,objective:'Tail Crisp\'s Hudson up the Grapevine road. Not too close',checkpoint:true,
   spawn:[car('crisp_car','hudson_police',at('hoover_camp',-24,-20),-.8,{driver:'crisp',locked:true,color:0x1d2a24})],
   say:[['clyde','That\'s a police Hudson with the star painted over. You can still see the points.',{any:true,dillinger:'That\'s a police Hudson with the star painted over. I\'ve ridden in the back of enough of them.',nelson:'That\'s a police Hudson. I\'d know that rear spring in the dark. They painted out the star and left the points.'}],['bonnie','Three in the back seat, laughing. He bought them hamburgers, Clyde.',{any:'Three in the back seat, laughing. He bought them hamburgers.',bonnie:'Three in the back seat, laughing. He bought them hamburgers, {other}.',ma_barker:'He\'s fed them. Three boys laughing in the back with hamburgers. He fed them first.'}]],failIf:[{vehicleDestroyed:'crisp_car'},{dead:'crisp'}]},
  {type:'cutscene',title:'The robbery that was not one',spawn:[
    foe('rent_a','Rented deputy',at('grapevine_bank',-19,14),'shotgun',{preset:'deputy'}),foe('rent_b','Rented deputy',at('grapevine_bank',18,17),'rifle',{preset:'deputy'}),foe('rent_c','Rented deputy',at('grapevine_bank',21,-12),'revolver',{preset:'deputy'}),
    ped('finn','hobo','Finn',at('grapevine_bank',3,17),'idle')],
   shots:[shot('grapevine_bank',[16,3.2,24],'grapevine_bank',4,[['crisp','Hold these. They\'re only for show. When the clock strikes, step up to the door and look fierce.']],{move:[-5,0,-2]}),
    near('rent_a',[2.2,1.5,2.6],3.5,[['rent_a','Wait for the pistols to come up. It has to be from the front or they knock off ten percent.']],{fov:32}),
    near('finn',[-1.6,1.6,2],4,[['finn','Say, Teddy. Mine\'s made of soap.'],['bonnie','Clyde. Soap. He gave them soap.',{any:'Soap. He gave them soap.',bonnie:'{other}. Soap. He gave them soap.',blanche:'It\'s laundry soap. I can see the maker\'s name on it from here.',dillinger:'That\'s soap, {other}. I know what a dummy pistol looks like. Those boys are walking into a wall.'}]],{fov:30})]},
  {type:'choice',prompt:'The clock says four minutes to eleven.',options:[{id:'quiet',text:'Slip round and get the boys away from that door',goto:'quiet'},{id:'loud',text:'Give the deputies somebody worth shooting at',goto:'loud'},{id:'clock',text:'Nobody may shoot before eleven. Climb up to the bank clock and see that eleven never comes',goto:'clock'}]},
  label('quiet'),
  {type:'sneak',at:at('grapevine_bank',3,17),detectors:['rent_a','rent_b','rent_c'],timeLimit:240,objective:'Reach Finn before the clock strikes, without the deputies seeing you',checkpoint:true,failIf:[{detected:true}],failGoto:'strike'},
  {type:'interact',key:'finn',prompt:'Take the soap pistol out of his hand',hold:1.5,say:[['bonnie','Easy, honey. Drop it, yawn, and go home. You were never here.',{any:true,floyd:'Easy, son. Drop it, yawn, and go on home. You were never here.',nelson:'Gimme that. Go home. You smell like a wash day.',ma_barker:'Give me that, before you hurt yourself. Now go home and write to somebody.'}],['finn','He owes me two dollars.'],['bonnie','He owes you a good deal more than that.',{any:true,st_clair:'He owes you a great deal more than that, and I intend to collect.'}]]},
  {type:'hold_up',key:'crisp',objective:'Have a word with Mr. Crisp',say:[['clyde','Morning. We heard you were hiring.',{any:true,nelson:'Hey, shoes. You hiring?'}]]},
  jump('after'),
  label('clock'),
  {type:'sneak',at:at('grapevine_bank',-3,-2,'roof'),radius:4,detectors:['rent_a','rent_b','rent_c'],timeLimit:200,objective:'Get up behind the bank to the clock over the door before it strikes',checkpoint:true,failIf:[{detected:true}],failGoto:'strike'},
  {type:'interact',at:at('grapevine_bank',0,4,'roof'),prompt:'Hang your whole weight on the minute hand',hold:7,objective:'One minute to eleven. Hold it there',music:'tension',say:L(`rent_a: What's your watch say?
    rent_b: It's been in pawn since August. Go by the clock. It's in the contract, "at eleven, by the bank clock".
    rent_a: The clock's going BACK.
    clyde: This thing's got a mule in it.
      > any
      > nelson: Eleven o'clock's trying to get past me! Not today, you son of a gun!
      > ma_barker: Stay where you are. I've held back worse than eleven o'clock.
      > kelly: I'm holding it! Is anybody seeing this? I'm holding back TIME!`)},
  {type:'wait',seconds:9,objective:'Hold on. Let them argue',spawn:[ped('crisp','man_town','Mr. Crisp',at('grapevine_bank',1,9),'idle',{essential:true})],say:L(`teddy: Mister Crisp? Do we still get the two dollars if it don't strike?
    finn: I only got the day off till noon.
    crisp: Nobody move! Stay as you are! It is ALWAYS eleven o'clock! I shall go and see what is the matter with it.
    rent_c: I'm not hanging about till it's dinner. Five thousand dollars, and nobody wound the clock.`)},
  {type:'hold_up',key:'crisp',objective:'Mr. Crisp is standing under the clock, looking up. Come down on him',say:L(`crisp: You stopped a public clock! That is... is that a crime?
    bonnie: Send the boys home, Mr. Crisp. Tell them it's gone eleven.
      > any
      > st_clair: Send the boys home, Mr. Crisp, and pay them for the morning. You are the only one here who has earned nothing.`)},
  jump('after'),
  label('strike'),
  {type:'wait',seconds:4,objective:'The clock is striking',music:'tension',say:L(`finn: That's it, Teddy! That's eleven! Look FIERCE!
    rent_a: Pistols are up. From the front, boys.`)},
  label('loud'),
  {type:'eliminate',keys:['rent_a','rent_b','rent_c'],objective:'Stop the rented deputies',heat:1,music:'shootout',checkpoint:true,failIf:[{dead:'finn'}],say:[['clyde','Hey! Five thousand dollars is standing right here!',{any:true,nelson:'Hey! Five thousand! Right here! Come and GET it!',kelly:'Hey! Machine Gun Kelly, five thousand dollars! Up here! ...Why did I say that?',ma_barker:'You there! Shooting at boys! Turn round and try it on somebody who\'s raised some!'}]]},
  {type:'hold_up',key:'crisp',objective:'Catch Crisp before he reaches the car',say:[['crisp','I\'m an agent! I\'m only the agent!']]},
  label('after'),
  {type:'collect',keys:['soap_gun','blank_warrant'],objective:'Gather the proof: a soap pistol and a signed warrant with no name on it',spawn:[item('soap_gun',at('grapevine_bank',5,18),'Pistol carved from laundry soap, blacked with polish'),item('blank_warrant',at('grapevine_bank',9,20),'Death warrant, signed and sealed. The name is blank')]},
  {type:'goto',at:'grapevine_road',radius:16,objective:'Get off the square by way of Dove Road',checkpoint:true,
   spawn:[car('gentry_hearse','hearse',at('grapevine_road',6,4),1.2,{locked:true}),ped('gentry','banker','Ambrose Gentry',at('grapevine_road',2,7),'idle',{faction:'criminal',essential:true,health:200})],say:[['bonnie','There\'s a hearse parked across the road. Clyde, there\'s nobody dead out here.',{any:'There\'s a hearse parked across the road. There\'s nobody dead out here.',bonnie:'There\'s a hearse parked across the road. {other}, there\'s nobody dead out here.',blanche:'There\'s a hearse across the road. Who for? There\'s nobody dead out here.'}],['clyde','Yet.',{any:true,dillinger:'The day\'s young.',floyd:'Turn the car round, {other}. Easy.',if:{party:2}}]]},
  {type:'cutscene',title:'Mr. Gentry',shots:[
    near('gentry_hearse',[-5,1.4,5],3.5,[['gentry','Good morning. Ambrose Gentry. Recoveries.']],{move:[1.5,0,0]}),
    near('gentry',[1.3,1.65,1.9],8,[['gentry','You have cost me fifteen thousand dollars. I am not angry. Anger is for people who do not keep books.'],['clyde','You keep books on this?',{any:true,st_clair:'You keep books on this? Show me. I\'d like to see how you carry the losses.'}],['gentry','I give a receipt for everything. Here is yours. One morning\'s work, three men, returned unused.']],{fov:32}),
    near('gentry',[-2.4,1.5,2.4],5,[['bonnie','And if we shot you off that running board?',{any:true,nelson:'And if I shot you off that running board right now?'}],['gentry','Then a number of policemen would lose a second income, and would take it up with you. Good day, Miss Parker. You are shorter than your estimate.',{any:'Then a number of policemen would lose a second income, and would take it up with you. Good day, {name}. You are shorter than your estimate.',nelson:'Then a number of policemen would lose a second income, and would take it up with you. Good day, Mr. Nelson. You are precisely as tall as your estimate. I had taken it for a misprint.',st_clair:'Then a number of policemen would lose a second income, and would take it up with you. Good day, Madame St. Clair. I admired your letters to the newspapers. You carry your sevens beautifully.'}]],{fov:36})]},
  {type:'choice',prompt:'The picture on that plate will end somebody\'s career.',options:[
   {id:'opal',text:'Take it to Opal Reeves and let Dallas read it',goto:'print',effects:{flags:{bounty_plate_opal:true},sympathy:6,opinions:{opal_reeves:15}}},
   {id:'teller',text:'Sell it to Captain Teller, whose men are in it',goto:'sell',effects:{flags:{bounty_plate_teller:true},opinions:{opal_reeves:-15}}}]},
  label('print'),
  {type:'deliver',item:'blank_warrant',at:'dallas_paper',objective:'Bring the plate and the warrant to the Dispatch'},
  talk([['opal_reeves','Oh, that\'s a beautiful face. That\'s a front-page face. He\'s even smiling.'],['bonnie','What happens now?',{any:true,kelly:'What happens now? And do I get a credit?'}],['opal_reeves','Now the bankers say they had no idea, twice, in different suits. And you two made an enemy who alphabetises.',{any:'Now the bankers say they had no idea, twice, in different suits. And you have made an enemy who alphabetises.'}]],{with:'opal_reeves'}),
  ending('print','The Dispatch ran the photograph over four columns. The bankers changed the wording on the reward card to "dead or alive", and called it a reform. Finn and Teddy Wicks ate at Marco\'s that Sunday, on the Dispatch.'),
  jump('done'),
  label('sell'),
  {type:'goto',at:'dallas_boxing',radius:12,objective:'Meet Captain Teller behind the boxing gym',spawn:[who('roy_teller','deputy','Captain Roy Teller',at('dallas_boxing',14,10),{faction:'police'})]},
  talk([['roy_teller','Pretty picture. That one is my brother-in-law, he always did photograph heavy.'],['clyde','Four hundred.',{any:true,st_clair:'Six hundred. I know what a captain costs, and I know what one\'s worth.'}],['roy_teller','For four hundred I forget I saw you today. I might remember tomorrow. I\'m a public servant.']],{with:'roy_teller',onDone:{money:400,sympathy:-3}}),
  ending('sell','The plate went into Captain Teller\'s stove. A week later a man was shot outside the bank at Grapevine with a pistol made of soap. Opal Reeves mailed you the clipping without a note.'),
  label('done')],
 rewards:{money:60,sympathy:4,fame:4,items:{camera_film:2}},
 medals:[{id:'unused',text:'Returned unused: nobody dies',test:'noKills'},{id:'soap',text:'Clean hands: finish unhurt',test:'noDamage'},{id:'eleven',text:'Before the clock: under 11 minutes',test:'time<660'}],
 news:{headline:'BANK "BANDITS" CARRIED PISTOLS OF SOAP',body:'Three men found outside the Home Bank of Grapevine were armed with laundry soap and shoe polish. The Bankers Association says its reward for dead robbers is a deterrent. It declined to say to whom.'},
 epilogue:'Gentry mailed the receipt again, in case the first was lost.'};

const receipts={
 id:'sm_bounty_receipts',title:'The Receipt Book',kind:'side',theme:'bounty',date:'Dallas, November 1932',
 giver:{name:'Sgt. Walt Dunning',preset:'deputy',location:'dallas_boxing',resident:'walt_dunning'},
 requires:{missions:['sm_bounty_dead_only'],flags:{},heatMax:1,afterDay:240},
 blurb:'An honest policeman wants a burglary done. He has the form filled out already and he hates every line of it.',
 setup:{hour:20,weather:'rain'},
 stages:[
  talk([['walt_dunning','For the record, I am not here. For the record, I tried to arrest you in June and I will try again on Monday.',{any:'For the record, I am not here. For the record, I would arrest you if I were, and I will try it on Monday.'}],['clyde','What about the weekend?',{any:true,dillinger:'I\'m free Sunday. Would Sunday suit?'}],
   ['walt_dunning','Gentry writes down every body he sells and who signs for it. Badge numbers. I took it to my captain. My captain asked how my wife was. I am not married. He was letting me know he would find somebody to ask about.',{any:true}],
   ['bonnie','So get a warrant.',{any:true,st_clair:'Get a warrant, Sergeant. I collected those once. They don\'t bounce as often as you\'d think.'}],['walt_dunning','From which judge? I would have to read the book to know which one not to ask. It is in the safe in his room at the Adolphus Annex. I cannot break in. I took an oath. You seem to have taken a different one.']],
   {with:'walt_dunning',spawn:[who('walt_dunning','deputy','Sgt. Walt Dunning','dallas_boxing',{faction:'civilian'})]}),
  ...recall('plate','bounty_plate_opal',[['walt_dunning','Your picture in the Dispatch cost four men their badges. It should have been nine. The other five are careful now. That is worse.',{any:'That picture in the Dispatch cost four men their badges. It should have been nine. The other five are careful now. That is worse.'}]],[['walt_dunning','There was a photograph once. I hear it got warm.'],['clyde','I heard that too.',{any:true,st_clair:'A pity. I\'d have framed it.'}],['walt_dunning','A fellow named Harris got killed on the strength of it. I am not scolding. I am keeping a list, same as Gentry.']]),
  {type:'goto',at:'dallas_barber',radius:9,objective:'Ask Moses Tate how a person leaves the Annex without using a door',checkpoint:true,spawn:[who('moses_tate','man_town','Moses Tate','dallas_barber')]},
  talk([['moses_tate','Sit down, you look like a man about to do something. Take a little off the top, so you have a reason to be here.',{any:'Sit down, you look like somebody about to do something. I\'ll put a towel round you, so you have a reason to be here.'}],['clyde','The Annex. If the front was watched.',{any:true,dillinger:'The Annex. Say a fellow had to leave, and didn\'t care for the front door.'}],
   ['moses_tate','I shave the man who shovels out that boiler room. There is a grate in the wash cellar. Storm drain, tall enough to walk, all the way under Commerce and out by the Hooverville. Do not go when it rains.'],['bonnie','It\'s raining.',{any:true,blanche:'It\'s raining, Mr. Tate. It\'s been raining since breakfast.'}],['moses_tate','Then I would walk quickly.']],{with:'moses_tate'}),
  {type:'goto',at:'dallas_hotel',radius:9,objective:'Meet at the Hotel Adolphus Annex',checkpoint:true,
   spawn:[ped('gentry','banker','Ambrose Gentry',at('dallas_hotel',3,2),'sit',{faction:'criminal',essential:true,health:200}),ped('desk','worker','Night clerk',at('dallas_hotel',-3,-2),'work'),
    foe('floor_a','Gentry\'s floor man',at('dallas_hotel',-4,5),'revolver'),foe('floor_b','Gentry\'s floor man',at('dallas_hotel',5,-5),'sawed_off')],
   say:[['bonnie','He plays cards in the lobby every night. Same chair, facing the lift. I\'ll keep him there.',{any:'He plays cards in the lobby every night. Same chair, facing the lift. Somebody can keep him there.',dillinger:'He plays cards in the lobby every night. Same chair, facing the lift. I could keep him in it. I like a man with a routine.',as:'cards'}],['clyde','He knows your face.',{any:'He\'s got a picture of every face he\'s ever priced.',st_clair:'He\'ll know who you are.',if:{party:2}}],['bonnie','That\'s what I\'ll keep him with.',{any:'That\'s what\'ll keep him there.',kelly:'He\'d better!',st_clair:'I should hope so. I\'ll wear the good hat.',as:'cards',if:{party:2}}]]},
  {type:'switch',to:'bonnie',objective:'Sit down across from Ambrose Gentry'},
  talk([['gentry','Miss Parker. Do sit. I assume Mr. Barrow is on his way up my fire escape.',{any:'{name}. Do sit. I assume that somebody is on the way up my fire escape.'}],['bonnie','I assume you have two men waiting for him.',{any:'I assume you have two men waiting.',dillinger:'If there is, I hope you left a light on for him.',as:'cards'}],['gentry','One. Times are hard. Shall we play for how long I leave him there?']],{with:'gentry'}),
  {type:'minigame',game:'poker',opts:{opponents:1,stake:5,hands:3,opponent:'Ambrose Gentry'},objective:'Play cards with Gentry. Win, and he calls off the man on the stairs',music:'speakeasy',onFail:{flags:{bounty_lost_cards:true}}},
  {type:'switch',to:'clyde',objective:'Go up the back of the hotel'},
  jump('stairs','bounty_lost_cards'),jump('climb'),
  label('stairs'),
  {type:'eliminate',keys:['stair_man'],timeLimit:70,onFail:{heat:1.5},objective:'Gentry won, so his man is still on the fire escape. Put him to sleep with your fists before he calls down',checkpoint:true,music:'tension',
   spawn:[foe('stair_man','Gentry\'s man on the stairs',at('dallas_hotel',-3,-17,'back'),'bat')],say:L(`stair_man: He said there'd be one. He said to put down what time.`)},
  label('climb'),
  {type:'interact',at:at('dallas_hotel',0,-16,'roof'),prompt:'Force the service window off the fire escape',hold:2.5,objective:'Climb the fire escape behind the Annex and force the window',checkpoint:true},
  {type:'minigame',game:'safecrack',opts:{difficulty:3,time:75},objective:'Open Gentry\'s wall safe',say:[['clyde','Shoes under the bed in order of size. Lord, what a lonely man.',{any:true,blanche:'He\'s lined his shoes up by size and put paper in the toes. I do that. I don\'t like that I do that.',ma_barker:'Shoes in order, paper in the toes. Somebody brought this man up nicely, and look.',as:'climber'}]]},
  {type:'collect',keys:['receipt_book'],objective:'Take the receipt book',spawn:[item('receipt_book',at('dallas_hotel',2,-4),'Ambrose Gentry, Recoveries. Receipts, 1929 to date')]},
  {type:'cutscene',title:'Entered in advance',shots:[shot('dallas_hotel',[9,5,15],'dallas_hotel',4,[['clyde','"One hobo, Waco. One hobo, Waco. One brakeman." He priced the brakeman higher.',{any:true,ma_barker:'"One hobo, Waco. One hobo, Waco. One brakeman." He\'s put the brakeman higher. Those are somebody\'s children, with a price on like hams.',as:'climber'}]],{fov:38}),
    shot('dallas_hotel',[5,2.2,12],'dallas_hotel',7,[['clyde','Here\'s us. "C. Barrow, B. Parker. Received in good order." Dated Thursday.',{any:'Here\'s us. {crew}. "Received in good order." Dated Thursday.',kelly:'Here I am! "G. Kelly." Second line. SECOND line. And it says I\'ve been received. Dated Thursday.'}],['bonnie','Clyde, it\'s Tuesday.',{any:'It\'s Tuesday.',bonnie:'{other}, it\'s Tuesday.',if:{party:2}}],['clyde','Signed for by R. Teller, Captain. And under us, "W. Dunning, Sergeant. Accident." Thursday too. He wants it all on one page.',{any:true,st_clair:'Signed for by R. Teller, Captain. And under us, "W. Dunning, Sergeant. Accident." Thursday too. He likes to close out a page. It\'s sound practice, God forgive him.'}]],{fov:30,move:[0,0,-2]})]},
  {type:'goto',at:at('dallas_hotel',6,-14,'cellar'),radius:6,objective:'Get down to the wash cellar grate',heat:2,music:'chase',say:[['gentry','Miss Parker, I have just noticed that you are losing on purpose. Gentlemen!',{any:'{name}, I have just noticed that you are losing on purpose. Gentlemen!'}]],
   spawn:[foe('cellar_a','Gentry\'s man',at('dallas_hotel',14,-17),'revolver')]},
  {type:'race',checkpoints:[at('dallas_hotel',-40,18,'drain'),at('dallas_hotel',-190,66,'drain'),at('dallas_hotel',-350,122,'drain'),at('dallas_hotel',-520,182,'drain'),at('hoover_camp',34,-20,'drain')],laps:1,rivals:[],onFoot:true,timeLimit:300,failGoto:'washed',music:'chase',objective:'Gentry has had the boiler room sluice opened. Run for the outfall ahead of the water',checkpoint:true,
   say:[['gentry','(Up the pipe, a long way behind.) Pull it right out, please. I should like them delivered.'],['bonnie','It\'s at my knees.',{any:true,nelson:'It\'s over my knees. Don\'t say it.',ma_barker:'This is my good skirt.'}],['clyde','It\'s at my knees. It\'s at your business entirely.',{any:'It\'s at everybody\'s knees. Keep running.',dillinger:'I\'ve been in worse. It had a warden in it.',if:{party:2}}],['bonnie','There\'s a light. Keep left. Moses said left.',{any:true,floyd:'There\'s a light. Keep left, neighbors. Moses said left.'}]]},
  {type:'eliminate',keys:['bank_a','bank_b','bank_c'],objective:'Clear Gentry\'s men away from the outfall',spawn:[foe('bank_a','Gentry\'s man',at('hoover_camp',50,-34),'shotgun',{behavior:'hostile'}),foe('bank_b','Gentry\'s man',at('hoover_camp',56,-14),'revolver',{behavior:'hostile'}),foe('bank_c','Gentry\'s man',at('hoover_camp',30,-44),'revolver',{behavior:'hostile'})]},
  jump('names'),
  label('washed'),
  say('cap_purdy',`cap_purdy: Good evening. You came out of the pipe feet first. Your book came out ahead of you. The Municipality has hung it up to dry, on the bean line.
    bonnie: That's evidence.
      > any
      > st_clair: Those are accounts. One does not peg out accounts.
    cap_purdy: It is Little Swede. We have been reading it out as it dries. "One hobo, Waco." He left here with my other shirt. It appears that somebody got forty dollars for him.
    clyde: There's men coming along the levee, Cap.
      > any: There are men coming along the levee.
      > floyd: There's men on the levee, friend. They've come for that book, not for you folks.
    cap_purdy: Then they may wait until we have finished the page.`,{checkpoint:true,music:'sorrow',spawn:[who('cap_purdy','hobo','Cap Purdy',at('hoover_camp',6,5)),{...ped('reader','hobo','Man at the bean line',at('hoover_camp',2,9),'idle'),count:5,spread:5},prop('drying','campfire',at('hoover_camp',4,8))]}),
  {type:'defend',at:'hoover_camp',seconds:60,objective:'Gentry\'s men want the book. Hold the Hooverville until every name has been read',music:'shootout',onDone:{flags:{bounty_book_read:true},sympathy:3},
   waves:[{delay:4,spawn:[foe('bank_a','Gentry\'s man',at('hoover_camp',50,-34),'shotgun',{behavior:'hostile'}),foe('bank_b','Gentry\'s man',at('hoover_camp',56,-14),'revolver',{behavior:'hostile'})]},{delay:28,spawn:[foe('bank_c','Gentry\'s man',at('hoover_camp',-40,34),'revolver',{behavior:'hostile'})]}],
   say:L(`cap_purdy: Page thirty-one! "One man, gray coat." Anybody?
    reader_0: That's Dutch. That was MY coat.
    cap_purdy: Page thirty-two! And keep your heads down, this is a long one!`)},
  label('names'),
  {type:'choice',prompt:'Nine years of names. Every one signed for.',options:[
   {id:'judge',text:'Give Dunning the book. It is his to carry',goto:'judge',effects:{flags:{bounty_book_judge:true},sympathy:7,opinions:{walt_dunning:25,roy_teller:-40},places:{dallas_police:{guarded:true}}}},
   {id:'leash',text:'Keep it, and let Captain Teller know you can read',goto:'leash',effects:{flags:{bounty_book_leash:true},money:350,sympathy:-4,opinions:{walt_dunning:-25,roy_teller:-20}}}]},
  label('judge'),
  {type:'deliver',item:'receipt_book',at:'dallas_court',objective:'Meet Dunning on the courthouse steps'},
  ...recall('wet','bounty_book_read',[['walt_dunning','It has been wet. And there are a good many thumb marks on page thirty-one. ...Then somebody has already read it to the people it belongs to. I would have liked to be there.']],null),
  talk([['walt_dunning','Page nine will resign. Page fourteen will shoot himself or run for office.'],['bonnie','And Thursday?',{any:true,floyd:'And Thursday? You were down for Thursday, same as us.'}],['walt_dunning','I moved it. I told Gentry\'s office there had been a death in the family. I would like you to know I looked up whether I could thank you, and I cannot. So. Monday.']],{with:'walt_dunning'}),
  ending('judge','Six indictments, two convictions. Dunning was passed over for lieutenant and seemed relieved. Ambrose Gentry walked out of a side door of the Annex with one suitcase and has not been seen in a chair since.'),
  jump('done'),
  label('leash'),
  {type:'goto',at:at('dallas_police',22,20),radius:9,objective:'Let Captain Teller see the cover of the book',spawn:[who('roy_teller','deputy','Captain Roy Teller',at('dallas_police',24,22),{faction:'police'})]},
  talk([['clyde','Page twelve, Captain. You dot your i with a little circle.',{any:true,st_clair:'Page twelve, Captain. You dot your i with a little circle. My girls at school grew out of that.'}],['roy_teller','What do you want?'],['bonnie','Slow telephones. Whenever we ask.',{any:true,nelson:'You hear I\'m in town, you don\'t. That\'s what.',ma_barker:'You\'ll be slow to the telephone. A man your age shouldn\'t run for things.'}],['roy_teller','And Dunning?'],['bonnie','If he so much as catches cold, we\'ll read to the newspapers out loud.',{any:true,st_clair:'If he so much as catches cold, I\'ll write to the newspapers. I\'ve done it before. Ask Harlem who\'s still a captain.'}]],{with:'roy_teller'}),
  ending('leash','For a while the Dallas police were remarkably slow to answer the telephone. Sergeant Dunning worked it out in a day. He did not come after you. He just stopped keeping your name off things.'),
  label('done')],
 rewards:{money:120,sympathy:3,fame:5,items:{gold_watch:1}},
 medals:[{id:'thursday',text:'Ahead of schedule: under 15 minutes',test:'time<900'},{id:'dry',text:'Dry powder: accuracy over 60%',test:'accuracy>60'},{id:'unmarked',text:'Not a scratch',test:'noDamage'}],
 news:{headline:'BURGLARS TAKE NOTHING BUT A BOOK',body:'The room of a Mr. Gentry at the Adolphus Annex was entered on Tuesday night. Nine hundred dollars in the safe was left untouched. Mr. Gentry describes the missing volume as "of purely commercial interest".'},
 epilogue:'There were a hundred and six men in the book. Some thirty of them were only a height and a coat.'};

const paidInFull={
 id:'sm_bounty_paid_in_full',title:'Paid in Full',kind:'side',theme:'bounty',date:'Old Calico, May 1933',
 giver:{name:'Pastor Eli Greer',preset:'preacher',location:'west_dallas_church',resident:'eli_greer'},
 requires:{missions:['sm_bounty_receipts'],flags:{},heatMax:2,afterDay:430},
 blurb:'A receipt was nailed to the chapel door. It says that Bonnie and Clyde have been delivered dead. It wants only the date.',
 setup:{hour:16,weather:'heat'},
 stages:[
  talk([['eli_greer','I took it down before the ladies\' circle came. It is made out to you. I have buried two of Mr. Gentry\'s receipts, and I would as soon not make it four.',{any:'I took it down before the ladies\' circle came. It is made out to Bonnie Parker and Clyde Barrow, paid. I have buried two of Mr. Gentry\'s receipts, and I would as soon not make it four.'}],
   ['bonnie','"Two outlaws, received at Old Calico. Bodies to be shown Saturday, admission ten cents."',{any:true,kelly:'"Two outlaws, received at Old Calico. Bodies to be shown Saturday, admission ten cents." Ten cents! They\'d get a quarter for me.'}],['clyde','He\'s bluffing. We\'re standing here.',{any:'He\'s bluffing.',bonnie:'He\'s bluffing. I\'m standing here. I\'d have noticed.',dillinger:'They were alive at breakfast. I read it, so it must be so.',st_clair:'Then he has written a receipt for goods he hasn\'t got. I\'ve ruined men for less.'}],
   ['eli_greer','Teddy Wicks is not. He has been sweeping my chapel since last spring. Thursday a man offered him a new suit. The girl from the lunch counter too, Mae Dobbs, five feet nothing with yellow hair. He is about your height, son. I had never noticed until I could not find him.',{any:'Teddy Wicks is not. He has been sweeping my chapel since last spring. Thursday a man offered him a new suit. The girl from the lunch counter too, Mae Dobbs, five feet nothing with yellow hair. He is about Clyde Barrow\'s height. I had never noticed until I could not find him.'}]],
   {with:'eli_greer',spawn:[who('eli_greer','preacher','Pastor Eli Greer','west_dallas_church')]}),
  {type:'goto',at:'cattle_ranch',radius:25,inVehicle:true,objective:'Drive west past the Double R Ranch',checkpoint:true,say:[['bonnie','He dressed them up as us.',{any:'He dressed them up as Bonnie and Clyde.'}],['clyde','He couldn\'t get the real article, so he\'s selling a copy.',{any:true,dillinger:'I had a fellow in Ohio who looked like me. He got arrested so often he sent me the bill.',if:{party:2}}],['bonnie','That boy could look real capable, Clyde.',{any:'That boy told somebody once that he could look real capable.',bonnie:'That boy could look real capable, {other}.',floyd:'He\'s just a farm boy who can use a broom. He never even got to rob nothing.'}]]},
  {type:'photograph',at:at('ghost_town',10,30),objective:'Look the town over through the camera from the south rise',spawn:[
    ped('teddy','drifter','Teddy Wicks',at('ghost_town',2,3),'scripted',{essential:true}),ped('mae','waitress','Mae Dobbs',at('ghost_town',4,2),'scripted',{essential:true}),ped('gentry','banker','Ambrose Gentry',at('ghost_town',-6,1),'idle',{weapon:'colt45',faction:'criminal',health:220}),
    foe('gun_a','Hired gun',at('ghost_town',18,12),'rifle'),foe('gun_b','Hired gun',at('ghost_town',-20,10),'shotgun'),foe('gun_c','Hired gun',at('ghost_town',-14,-18),'revolver',{behavior:'wander'}),foe('gun_d','Hired gun',at('ghost_town',16,-16),'thompson'),
    car('gentry_hearse','hearse',at('ghost_town',-22,-6),0,{locked:true}),car('display_ford','ford_v8_sedan',at('ghost_town',12,-3),1.57,{locked:true,color:0x9a8f74})],
   say:[['clyde','Four guns, a hearse, and a Ford the same colour as ours. He even found the dent.',{any:'Four guns, a hearse, and a Ford the same colour as Clyde Barrow\'s. He even found the dent.',clyde:'Four guns, a hearse, and a Ford the same colour as mine. He even found the dent.'}]]},
  {type:'cutscene',title:'Bodies to be shown Saturday',shots:[
    near('teddy',[2.2,1.5,2.6],5,[['teddy','Mister, this suit has holes in it already.'],['gentry','Yes. That saves a step.']],{fov:33}),
    near('gentry',[-1.8,1.6,2.2],7,[['gentry','I had an office, Mr. Wicks. I had a girl who typed. All I ever did was keep a true account of what this country pays for. They ruined me for the arithmetic.'],['mae','You going to talk the whole time? Because I\'d just as soon be shot.']],{fov:30,move:[.6,0,0]})]},
  {type:'choice',prompt:'Four guns, one hearse, and two people standing on chalk marks. Gentry is waiting for the sun to get off the camera.',options:[
   {id:'hearse',text:'Round behind the livery, and leave something under that hearse',goto:'hearse'},
   {id:'swap',text:'Those two go in for a coat of powder first. Take their places, and be delivered in person',goto:'swap'}]},
  label('swap'),
  {type:'sneak',at:at('ghost_town',8,-7,'back'),radius:4,detectors:['gun_a','gun_b','gun_c','gun_d'],objective:'Get in at the back of the assay office, where he keeps the paint and the hats',checkpoint:true,music:'tension',failIf:[{detected:true}],failGoto:'street',
   spawn:[ped('teddy','drifter','Teddy Wicks',at('ghost_town',9,-4),'sit',{essential:true}),ped('mae','waitress','Mae Dobbs',at('ghost_town',11,-4),'sit',{essential:true})]},
  {type:'interact',key:'teddy',prompt:'Change coats with Teddy Wicks',hold:3,objective:'Send Teddy and Mae out of the window, and put on what they were wearing',say:L(`teddy: You want to be ME?
    clyde: I want to be me. For about a minute.
      > any: Somebody has to stand on that mark. It isn't going to be you.
      > clyde: I want to be me. For about a minute.
      > kelly: I've always been told I could play it.
      > ma_barker: I've stood up in worse hats than that. Go on, out of the window. Mind your sleeve.
    mae: The holes are already in it. Try not to stand where they are.`)},
  {type:'interact',at:at('ghost_town',2,3),prompt:'Stand on the chalk mark',hold:2,objective:'Walk out into the street with your hat down, and stand where the doubles stood',checkpoint:true,say:L(`gentry: Chin up, Mr. Wicks. A quarter turn. You have improved.
    gun_b: That's them to the life, that is.
    gentry: To the life is precisely what it will not be. Rifles, please. On three. One.
    gentry: ...Mr. Wicks. When you arrived on Thursday you had a kind face.`)},
  {type:'choice',timeLimit:8,prompt:'He has seen it. He has his mouth open to say "two".',options:[
   {id:'tie',text:'Take him by the tie. He is the only man here who pays them',goto:'tie'},
   {id:'dive',text:'Dive through the window of the hearse',goto:'street'}]},
  label('tie'),
  {type:'hold_up',key:'gentry',objective:'Get a gun under Mr. Gentry\'s chin before anybody counts any further',failIf:[{dead:'gentry'}],say:L(`gun_a: Who pays us, if he's dead?
    clyde: Go on. Ask him.
      > any
      > st_clair: An excellent question. I should ask to see it in writing.
    gentry: Payment is on delivery. It says so. It is quite clear.
    gun_d: Boys, I believe I'm going home.`),onDone:{flags:{bounty_guns_quit:true}}},
  {type:'wait',seconds:4,objective:'Watch four hired guns walk away down the only street in Calico',remove:['gun_a','gun_b','gun_c','gun_d'],say:L(`mae: You held your stomach in. I never do that.
    bonnie: I was nervous. I've never been me in front of people.
      > any: That's what it takes, being them.
      > bonnie: I was nervous. I've never been me in front of people.`)},
  jump('cornered'),
  label('hearse'),
  {type:'sneak',at:at('ghost_town',-17,-24),detectors:['gun_a','gun_b','gun_c','gun_d'],objective:'Circle behind the old livery without being seen',checkpoint:true,failIf:[{dead:'teddy'},{dead:'mae'}]},
  {type:'plant',item:'dynamite',at:at('ghost_town',-24,-10),fuse:12,objective:'Leave something under Gentry\'s hearse',spawn:[item('dynamite',at('ghost_town',-18,-25),'Stick of blasting powder, left by the miners')]},
  {type:'rescue',key:'mae',at:at('ghost_town',22,28),objective:'When it blows, get Mae clear of the street',music:'shootout',say:[['mae','Took you long enough. Do I really stand like that?'],['bonnie','You stand better than that. Run!',{any:true,nelson:'You were great. Now shut up and run!',ma_barker:'You stood up straight, and that\'s what counts. Now run, honey!'}]],failIf:[{dead:'mae'}]},
  label('street'),
  {type:'eliminate',keys:['gun_a','gun_b','gun_c','gun_d'],objective:'Finish it with Gentry\'s hired guns. Gentry himself you want alive',checkpoint:true,failIf:[{dead:'teddy'},{dead:'gentry'}]},
  {type:'hold_up',key:'gentry',objective:'Corner Ambrose Gentry',failIf:[{dead:'gentry'}],say:[['gentry','Put it down as a loss, then. I should like the time noted.']]},
  label('cornered'),
  ...recall('book','bounty_book_judge',[['gentry','The sergeant had his picture made with my book. He held it upside down. That hurt, rather.']],[['gentry','You kept my book. I was flattered. Did you go on filling it in?'],['clyde','We stopped at your page.',{any:'Somebody stopped at your page.',st_clair:'I\'d have kept it going. I\'d have found your errors, too.'}]]),
  {type:'interact',at:at('ghost_town',14,10),prompt:'Ring Frank Hamer on the assay office telephone',hold:2,objective:'The old assay office still has a live line. Decide who should know about this',spawn:[prop('phone','telephone_booth',at('ghost_town',14,11))]},
  talk([['Frank Hamer','Hamer.'],['bonnie','Captain, this is Bonnie Parker. We have caught a man for you.',{any:'Captain, this is {me}. We have caught a man for you.',dillinger:'Captain, John Dillinger. No, I\'m well, thanks. I\'ve got a fellow here you\'ve been asking after.',kelly:'Captain! Kelly speaking. MACHINE GUN Kelly. K, E... I have a man for you.'}],['Frank Hamer','I have been telling the newspapers about that murder machine since twenty-eight. Gentry?'],['clyde','In person. Sitting on a bucket.',{any:true,nelson:'In person. He\'s sitting on a bucket. I put him on the bucket.'}],
   ['Frank Hamer','I will be there in twenty minutes. If he is alive I will hang him properly. If you are there I will do the same by you. That is not a threat. I am giving you the timetable.']]),
  {type:'choice',prompt:'Gentry has straightened his tie.',options:[
   {id:'hamer',text:'Leave him handcuffed for Hamer, alive',goto:'hamer',effects:{flags:{bounty_gentry_jailed:true},sympathy:8,opinions:{frank_hamer:10,walt_dunning:10}}},
   {id:'camp',text:'Turn him over to Teddy and the men of the Hooverville',goto:'camp',effects:{flags:{bounty_gentry_worked:true},sympathy:5}},
   {id:'shoot',text:'A hundred and six names. Close the account',goto:'shoot',effects:{flags:{bounty_gentry_dead:true},sympathy:-5}}]},
  label('hamer'),
  {type:'interact',key:'gentry',prompt:'Chain him to the hearse axle and pin the receipt on him',hold:2.5,say:[['clyde','"Received, one. In good order."',{any:true,st_clair:'"Received, one. In good order." I\'ve signed it. I don\'t mind who sees.'}],['gentry','You have left off the date.'],['bonnie','He really can\'t help it.',{any:true,blanche:'He can\'t help it. Poor soul. He really can\'t.'}]]},
  jump('leave'),
  label('camp'),
  talk([['teddy','Cap Purdy needs somebody to dig the new latrine.'],['gentry','For how long?'],['teddy','What did you say it was? A hundred and six?'],['mae','He can do one for each. By hand. And we\'ll give him a receipt.']],{with:'teddy',onDone:{places:{hoover_camp:{guarded:true}}}}),
  jump('leave'),
  label('shoot'),
  {type:'eliminate',keys:['gentry'],objective:'Shoot Ambrose Gentry',music:'sorrow'},
  talk([['bonnie','Say something, Clyde.',{any:'Say something, somebody.',bonnie:'Say something, {other}.',blanche:'Somebody say something. Somebody ought to say a word over him.',if:{party:2}}],['clyde','He was right about one thing. It didn\'t cost anybody a cent.',{any:true,floyd:'He never had to look at one of them. That\'s all it was. If he\'d ever had to dig one.'}]]),
  label('leave'),
  {type:'enter',vehicle:'any',objective:'Hamer keeps his timetables. Get in a car'},
  {type:'sneak',at:on('ghost_town','cattle_ranch',.55),inVehicle:true,radius:16,detectors:['hamer_road'],objective:'There is one road out of Old Calico, and a gray Ford is coming up it. Put your lamps on. Drive on your own side. Lift one finger off the wheel as you pass, the way farmers do',music:'tension',checkpoint:true,failIf:[{detected:true}],onFail:{heat:3},spawn:[ped('hamer_road','hamer','Frank Hamer',on('ghost_town','cattle_ranch',.42),'drive',{faction:'civilian',essential:true}),car('hamer_gray','ford_v8_sedan',on('ghost_town','cattle_ranch',.43),0,{driver:'hamer_road',color:0x6d7072})],say:[['bonnie','Eighteen minutes.',{any:true,ma_barker:'Eighteen minutes. Has everybody got a coat?'}],['clyde','He said twenty!',{any:'Twenty, the man said!',dillinger:'He told us twenty! I\'d have packed a lunch!',if:{party:2}}],['bonnie','He\'s a Ranger, honey. He lied.',{any:'He\'s a Ranger. He lied.',nelson:'He\'s a cop! He lied! What did you THINK he\'d do?',ma_barker:'He\'s a policeman, honey. He lied.'}]]},
  {type:'goto',at:'west_dallas_church',radius:14,objective:'Bring the news to Pastor Greer'},
  talk([['eli_greer','Teddy is ringing the bell for no reason at all. I have decided not to stop him.'],['bonnie','What did it feel like, Pastor? Reading that we were dead?',{any:'What did it feel like, Pastor? Reading that they were dead?',bonnie:'What did it feel like, Pastor? Reading that I was dead?'}],['eli_greer','Like something I had read before, and would again. Come Sunday, if you are passing. I will leave the side door.']],{with:'eli_greer'})],
 rewards:{money:200,sympathy:6,fame:8,items:{vest:1}},
 medals:[{id:'whole',text:'Good order: finish unhurt',test:'noDamage'},{id:'sharp',text:'True account: accuracy over 60%',test:'accuracy>60'},{id:'ghost',text:'Twenty minutes: under 15, in fact',test:'time<900'}],
 news:{headline:'"BARROW AND PARKER BODIES" STAND UP, WALK HOME',body:'A ten-cent exhibition of the bandits\' remains, billed for Saturday at Old Calico, was cancelled when the remains declined to appear. Captain Hamer found the promoter\'s hearse in several places.'},
 epilogue:'Mae Dobbs kept the dress. She says it is the only thing Bonnie Parker ever gave her, and it was not even hers.'};

const theCount={
 id:'sm_bounty_the_count',title:'Back Before the Count',kind:'side',theme:'bounty',date:'Eastham Prison Farm, February 1933',
 giver:{name:'Moses Tate',preset:'man_town',location:'dallas_barber',resident:'moses_tate'},
 requires:{missions:['st_09_cotton_rows'],flags:{},heatMax:1,afterDay:345},
 blurb:'Everybody asks Clyde to break a man out of Eastham. Moses Tate wants one put back.',
 setup:{hour:22,weather:'clear'},
 stages:[
  talk([['moses_tate','My brother Reuben is doing nine years at Eastham for a mule he did not steal. Tonight he is at our mother\'s house, sitting up with her. She passed Tuesday.'],['clyde','He ran? Good for him.',{any:true,dillinger:'He walked out? Good for him. I\'ve done it. It\'s a lovely feeling.'}],
   ['moses_tate','He walked. Laundry truck. And he means to walk back. Warden Sutter\'s rule is one runs, all pay. There are nineteen men in Reuben\'s squad, and the count is at four.'],
   ['clyde','You know what that place is? You know what I did to get out of it?',{any:'You know what they say about that place?',clyde:'You know what that place is? You know what I did to get out of it?',buck:'I walked out of a Texas farm once myself, Moses. My wife walked me back in. So I know it\'s been done. I never said it was sensible.',dillinger:'I did nine years up north, Mr. Tate. We used to scare each other to sleep with Eastham.',floyd:'You know what that place is? I\'ve heard grown men cry just reading it off a road sign.'}],['moses_tate','I cut your hair the week you came home, son. I have seen the back of your neck. That is why I am asking you and not a man who has only heard.',{any:'You know somebody who came home from it, I think. I cut his hair that week. I have seen the back of his neck. I am asking anybody who has seen it too.',clyde:'I cut your hair the week you came home, son. I have seen the back of your neck. That is why I am asking you and not a man who has only heard.'}]],
   {with:'moses_tate',spawn:[who('moses_tate','man_town','Moses Tate','dallas_barber')]}),
  {type:'goto',at:'sharecropper_row',radius:18,objective:'Fetch Reuben Tate from his mother\'s house on Sharecropper Row',checkpoint:true,timeLimit:600,
   spawn:[ped('reuben','man_town','Reuben Tate',at('sharecropper_row',9,17),'idle',{essential:true}),ped('aunt_vesta','woman_town','Aunt Vesta',at('sharecropper_row',5,19),'idle',{essential:true}),{...ped('mourner','farmer','Mourner',at('sharecropper_row',13,22),'idle'),count:4,spread:4}],say:[['bonnie','You don\'t have to go back near there. I can take him. I lay in that ditch and counted the riders.',{if:{cast:'clyde'}}],['clyde','You\'ve seen that ditch from one end. I\'ve seen it from the other.',{clyde:'I know that ditch from the inside. It doesn\'t get shorter.'}]]},
  talk([['aunt_vesta','He has had two plates and he is taking a third in a cloth. Do not you argue with me, you are both thin.',{any:'He has had two plates and he is taking a third in a cloth. Do not you argue with me, you are thin.'}],['reuben','Mr. Barrow. It is one thousand and sixty steps from the culvert to the laundry. I counted them coming. Lights cross every fifty seconds.',{any:'{name}. It is one thousand and sixty steps from the culvert to the laundry. I counted them coming. Lights cross every fifty seconds.'}],
   ['clyde','You could be in Joplin by breakfast.',{any:true,nelson:'You could be in Chicago Thursday. I could get you a CAR.'}],['reuben','Yes sir. And at four o\'clock Boss Toomey would start on Willie Pratt, because he is first in the line, and Willie is sixty-one.',{any:'Yes, {sir|ma\'am}. And at four o\'clock Boss Toomey would start on Willie Pratt, because he is first in the line, and Willie is sixty-one.'}]],{with:'reuben'}),
  {type:'deliver',ped:'reuben',at:'eastham_culvert',timeLimit:420,objective:'Drive Reuben to the Eastham drainage culvert before the four o\'clock count',checkpoint:true,failIf:[{dead:'reuben'},{heatAbove:2}],
   say:[['reuben','She used to sing while she ironed. I got there and could not remember what. Aunt Vesta remembered.'],['bonnie','Sing it.',{any:true,floyd:'Would you sing it? My mother had one for ironing.',ma_barker:'Go on and sing it, honey. Nobody\'ll mind if it wobbles.'}],['reuben','No ma\'am. I am saving it for the field tomorrow.',{any:'No, {sir|ma\'am}. I am saving it for the field tomorrow.'}]]},
  {type:'switch',to:'clyde',objective:'Clyde knows the ditch'},
  {type:'sneak',at:at('eastham_farm',-40,-62),detectors:['picket_a','picket_b','picket_c'],objective:'Take Reuben up the drainage ditch to the laundry. Do not be seen',checkpoint:true,weather:'fog',failIf:[{detected:true}],failGoto:'light',
   spawn:[ped('picket_a','guard','Picket',at('eastham_farm',-58,-96),'wander',{weapon:'shotgun',faction:'guard'}),ped('picket_b','guard','Picket',at('eastham_farm',-14,-84),'guard',{weapon:'lever_rifle',faction:'guard'}),ped('picket_c','guard','Picket',at('eastham_farm',-72,-58),'wander',{weapon:'shotgun',faction:'guard'})],
   say:[['clyde','Smells the same. I thought I had made that up.',{any:'You can smell the place from here.',clyde:'Smells the same. I thought I had made that up.',dillinger:'Lye soap and wet wool. Michigan City smelled the same. I\'d half thought I made it up.'}],['reuben','Fifty seconds. Now.']]},
  {type:'interact',at:at('eastham_farm',-36,-58),prompt:'Lift the loose boards under the laundry',hold:3,objective:'Open the crawl space under the laundry'},
  {type:'wait',seconds:10,objective:'Keep still. Somebody is standing on the boards',spawn:[ped('grady','guard','Boss Toomey',at('eastham_farm',-31,-54),'scripted',{weapon:'revolver',faction:'guard',essential:true})],
   say:[['grady','That you, Tate? I made it eighteen in your bunk row at midnight. I made it eighteen twice.'],['reuben','...'],['grady','I am a slow counter. I had a mother. It will be nineteen at four, or I will be a fast one.']]},
  {type:'cutscene',title:'What he carried out',shots:[near('reuben',[1.5,1.2,1.9],8,[['reuben','I did not only go for the funeral. This was in my shoe. Nine names. They are under the levee past the gin, and the book says they were released.'],['clyde','Released.',{any:true,blanche:'Released. They wrote that down. Somebody sat at a desk and wrote that down.'}],['reuben','One of them is twenty-two years old. I dug it. I counted the steps to that, too.']],{fov:30}),
    near('reuben',[-2,1.5,1.4],5,[['bonnie','Reuben, you could carry that to a newspaper on your own two feet. Come with us.',{any:true,floyd:'Reuben, there\'s hills in Oklahoma where nobody\'d ask your name till spring. Come on with me.'}],['reuben','Do not ask me that, miss. I have been asking it myself since the truck.',{any:'Do not ask me that. I have been asking it myself since the truck.'}]],{fov:34})]},
  {type:'choice',prompt:'Fourteen minutes to four.',options:[
   {id:'inside',text:'It is his choice. Help him in, and take the list',goto:'inside',effects:{flags:{bounty_reuben_inside:true},sympathy:6,opinions:{moses_tate:20}}},
   {id:'free',text:'Not one more man goes back in there. Take him with you',goto:'free',effects:{flags:{bounty_reuben_free:true},sympathy:-3,opinions:{moses_tate:-5}}}]},
  label('inside'),
  {type:'interact',at:at('eastham_farm',-36,-58),prompt:'Set the boards back over him',hold:3,objective:'Close the boards',music:'sorrow',say:[['reuben','Tell Moses the third plate was for Willie.'],['clyde','One thousand and sixty.',{any:true,floyd:'One thousand and sixty. I\'ll think of it every one, going back.'}],['reuben','One thousand and fifty-eight. You have long legs.',{any:'One thousand and fifty-eight. You take long steps.',clyde:'One thousand and fifty-eight. You have long legs.',nelson:'One thousand and sixty-four, for you. I do not mean anything by it.',ma_barker:'One thousand and seventy, for you, ma\'am. Take them slowly.'}]]},
  {type:'collect',keys:['punish_book'],optional:true,objective:'Optional: Sutter\'s punishment ledger is in the tool shed',spawn:[item('punish_book',at('eastham_farm',-66,-34),'Punishment ledger. The handwriting is very neat')]},
  {type:'sneak',at:'eastham_culvert',detectors:['picket_a','picket_b','picket_c'],objective:'Back down the ditch before the whistle',checkpoint:true},
  {type:'wait',seconds:9,objective:'Listen to the count',music:'sorrow',say:[['grady','...seventeen. Eighteen.'],['grady','Nineteen. Squad\'s right.'],['bonnie','Clyde. You can breathe.',{any:'All right. You can breathe.',bonnie:'{other}. You can breathe.'}]]},
  {type:'goto',at:'dallas_paper',radius:12,objective:'Take the nine names to Opal Reeves',spawn:[who('opal_reeves','woman_town','Opal Reeves','dallas_paper')]},
  talk([['opal_reeves','Who gave you this?'],['bonnie','Nobody you can thank.',{any:true,st_clair:'Nobody you can thank. And you\'ll print that you asked.'}],['opal_reeves','I\'ll need shovels, a photographer, and an editor who has already eaten. Nine. Spell them for me, slowly. I want every letter right.']],{with:'opal_reeves'}),
  ending('inside','They dug past the cotton gin in March and found seven. The other two are still listed as released. In the fields that week, men heard Reuben Tate singing something about an iron.'),
  jump('done'),
  label('free'),
  {type:'goto',at:'eastham_culvert',radius:12,onFoot:true,heat:3,music:'chase',checkpoint:true,objective:'Get Reuben back down the ditch. They have seen you',failIf:[{dead:'reuben'}],say:[['grady','Eighteen! Sound it! EIGHTEEN!'],['reuben','God forgive me. God forgive me. Go!']]},
  {type:'escape',heatBelow:1,objective:'Lose the prison posse',failIf:[{dead:'reuben'}]},
  {type:'escort',key:'reuben',at:'dallas_barber',objective:'Take Reuben to his brother'},
  talk([['moses_tate','Look at you. Look at you, standing there.'],['reuben','They will have got to Willie by now, Mo.'],['moses_tate','I know it. I am glad and I am ashamed, and I am going to cut your hair, because it is the thing I know how to do.']],{with:'moses_tate',onDone:{places:{eastham_farm:{guarded:true}}}}),
  ending('free','Reuben Tate went north under the name of William Pratt. The squad lost a month\'s rations and two men went to the hospital. The nine names reached the Dispatch by post. The first Willie Pratt sent word that he would have done the same, which nobody who knew him believed.'),
  jump('done'),
  label('light'),
  {type:'wait',seconds:12,objective:'The light has stopped on the ditch. Lie flat',music:null,checkpoint:true,spawn:[ped('grady','guard','Boss Toomey',at('eastham_farm',-34,-58),'scripted',{weapon:'revolver',faction:'guard',essential:true}),ped('reuben','man_town','Reuben Tate',at('eastham_farm',-42,-66),'surrender',{essential:true})],
   say:L(`Picket: Who's that in the ditch? I got two barrels here!
    reuben: Let go my sleeve. Stay down. It is only me they lost.
    reuben: DON'T SHOOT, BOSS! It is Reuben Tate! I went to see my mother!
    grady: You walked OUT of here? And then you walked BACK?
    reuben: Yes, Boss. So nobody ran.
    grady: ...No. I guess nobody ran. That's nineteen. God damn it, Tate. That's nineteen.
    grady: Put him in the box. Leave the others lie.`)},
  say(null,`clyde: He put something in my hand. When he pulled loose.
      > any: There's something in this glove. He did that when he pulled loose.
      > clyde: He put something in my hand. When he pulled loose.
    bonnie: Nine names. "Under the levee, past the gin. The book says released."
      > any
      > blanche: It's a list. Nine names. "Under the levee, past the gin. The book says released." Oh, dear Lord.
    clyde: He had it in his shoe the whole way. He was going to ask us. He never got to ask us.
      > any
      > dillinger: He had that in his shoe all the way from his mother's. He was working up to it.`,{music:'sorrow',onDone:{flags:{bounty_reuben_box:true,bounty_reuben_inside:true},opinions:{moses_tate:10}}}),
  {type:'sneak',at:'eastham_culvert',detectors:['picket_a','picket_b','picket_c'],objective:'They are all looking at Reuben. Crawl back down the ditch with his list'},
  {type:'goto',at:'dallas_paper',radius:12,objective:'Take the nine names to Opal Reeves',checkpoint:true,spawn:[who('opal_reeves','woman_town','Opal Reeves','dallas_paper')]},
  say('opal_reeves',`opal_reeves: And the man who carried this?
    bonnie: He's in a tin box, in a field. He's six foot, and it isn't.
      > any
    opal_reeves: Then he can read it when he gets out. Page one. Spell them for me, slowly. I want every letter right.`),
  ending('light','Reuben Tate did thirty days in the box, and came out of it bent. Not one of the other eighteen lost a meal. They dug past the gin in March and found seven. When he was told, he asked which seven.'),
  label('done')],
 rewards:{money:40,sympathy:4,fame:3,items:{red_beans:2}},
 medals:[{id:'unseen',text:'Fifty seconds: never detected',test:'stealth'},{id:'nobody',text:'Nobody else pays: no kills',test:'noKills'},{id:'early',text:'Early for the count: under 16 minutes',test:'time<960'}],
 news:{headline:'EASTHAM FARM DENIES IRREGULARITY IN ITS COUNT',body:'Warden Cole Sutter states that the prison farm\'s records are exact and are open to nobody. Relatives of nine men listed as released have written to this newspaper asking where they were released to.'},
 epilogue:'Moses Tate has never charged Clyde Barrow for a haircut since.'};

const dollarPosse={
 id:'sm_bounty_dollar_posse',title:'The Dollar Posse',kind:'side',theme:'bounty',date:'Boise City, February 1933',
 giver:{name:'Hattie Yoder',preset:'woman_town',location:'boise_store',resident:'hattie_yoder'},
 requires:{missions:[],flags:{},heatMax:2,afterDay:330},
 blurb:'Clem Yoder sent a dollar to the radio, got a tin badge in the post, and has gone out in the cold to arrest Bonnie and Clyde. Hattie would like him back by supper.',
 setup:{hour:14,weather:'cloudy'},
 stages:[
  talk([['hattie_yoder','You\'re them. Good. Stand there. My husband has gone to arrest you.',{any:'You\'re the ones off the radio. Good. Stand there. My husband has gone to arrest somebody, and I expect you\'ll do.'}],['clyde','Ma\'am?',{any:true,nelson:'He\'s WHAT?',kelly:'You recognised me! Ma\'am, what gave it away?'}],
   ['hattie_yoder','Colonel Tarrant\'s Manhunt Hour. Every night at six. Send one dollar, you get a badge, a whistle and a map. Clem has taken the whistle and Ab Henderson and a gun that hasn\'t fired since his father, and gone to the grain elevator, because the Colonel said that\'s where you sleep.'],
   ['bonnie','We don\'t sleep at the grain elevator.',{any:'Nobody sleeps at the grain elevator.',bonnie:'We don\'t sleep at the grain elevator.',ma_barker:'I wouldn\'t let a dog of mine sleep in a grain elevator.'}],['hattie_yoder','I know that. He\'s fifty-six and he has a chest. I\'m not asking you to do anything. I\'m only asking you to go and be arrested.']],
   {with:'hattie_yoder',spawn:[who('hattie_yoder','woman_town','Hattie Yoder','boise_store')]}),
  ...recall('knows','rob_yoder_friend',[['hattie_yoder','And I know you for polite people, whatever it says on the map. I haven\'t forgotten November.']],null),
  {type:'goto',at:'kansas_grain',radius:24,objective:'Go to the Santa Fe Grain Elevator and be careful with Clem',checkpoint:true,
   spawn:[who('clem_yoder','farmer','Clem Yoder',at('kansas_grain',13,16),{weapon:'shotgun'}),ped('henderson','farmer','Ab Henderson',at('kansas_grain',17,18),'idle',{essential:true}),{...ped('member','farmer','Posse member No. 212',at('kansas_grain',21,13),'idle'),count:3,spread:4}]},
  {type:'cutscene',title:'You are under arrest',shots:[near('clem_yoder',[2.4,1.6,3],7,[['clem_yoder','(A whistle, faintly.) Halt. In the name of the, uh. Ab, what is it in the name of?'],['henderson','It\'s on the back of the badge.']],{fov:38}),
    near('clem_yoder',[-1.6,1.6,2.1],7,[['bonnie','Mr. Yoder, Hattie says supper is at six.',{any:true,ma_barker:'Mr. Yoder, take your finger out of that whistle. Your wife has supper at six.'}],['clem_yoder','Well, now I feel foolish. You\'re the third pair today. The first was the Lutheran minister and his sister.'],['clyde','Sir, that gun has a wasp nest in it.',{any:true,blanche:'Sir, I don\'t like to say so, but there\'s a wasp nest in that gun.',nelson:'Hey, grandpa. There\'s a wasp nest in your gun.'}]],{fov:31})]},
  {type:'choice',prompt:'Clem has got the whistle the right way round. He looks like a man who has waited fifty-six years for the next part.',options:[
   {id:'hands',text:'Put your hands up. He came a long way for it',goto:'hands',effects:{flags:{bounty_clem_arrest:true},opinions:{clem_yoder:10}}},
   {id:'supper',text:'Tell him that his supper is getting cold',goto:'ambush'}]},
  label('hands'),
  {type:'follow',key:'clem_yoder',path:[at('kansas_grain',24,26),at('kansas_grain',38,34)],min:1,max:25,objective:'You are under arrest. Walk where Clem tells you',
   say:L(`clem_yoder: Left. No. MY left.
    henderson: Shouldn't one of us be behind them, Clem?
    clem_yoder: They know the way, Ab. It's the only truck.
    bonnie: Mr. Yoder, you're doing beautifully.
      > any
      > nelson: This is the worst arrest I ever had. I had one in Joliet with a marching band.
      > dillinger: Best treatment I ever had, and I've been arrested by professionals.
    member_0: Is that all there is to it?`)},
  label('ambush'),
  {type:'defend',key:'clem_yoder',seconds:55,objective:'Somebody else followed the Colonel\'s map, and they are not farmers. Protect the Dollar Posse',music:'shootout',checkpoint:true,failIf:[{dead:'clem_yoder'},{dead:'henderson'}],
   say:[['Bounty man','Hold your fire till the hayseeds have them surrounded! They\'re only there to stand in the way!'],['henderson','Did he say hayseeds?']],
   waves:[{delay:2,spawn:[foe('pro_a','Tarrant\'s professional',at('kansas_grain',56,40),'rifle',{behavior:'hostile'}),foe('pro_b','Tarrant\'s professional',at('kansas_grain',62,32),'shotgun',{behavior:'hostile'})]},
    {delay:25,spawn:[foe('pro_c','Tarrant\'s professional',at('kansas_grain',-46,38),'thompson',{behavior:'hostile'}),foe('pro_d','Tarrant\'s professional',at('kansas_grain',-52,28),'revolver',{behavior:'hostile'})]}]},
  {type:'collect',keys:['posse_list'],objective:'Search the professionals',spawn:[item('posse_list',at('kansas_grain',40,30),'Typed list: every posse member\'s address, and the hours he will be away from it')]},
  talk([['bonnie','"Yoder, Mercantile. Till, radio set, silver tea service. Wife deaf in the afternoon."',{any:true,blanche:'"Yoder, Mercantile. Till, radio set, silver tea service. Wife deaf in the afternoon." Well! That\'s a wicked thing to write about a person.'}],['clem_yoder','She\'s not deaf. She just doesn\'t care for salesmen.'],
   ['clyde','He sells you a badge, sends you out in the cold to look for us, and robs your house while you\'re looking.',{any:'He sells you a badge, sends you out in the cold to look for bandits, and robs your house while you\'re looking.',st_clair:'He sells you a badge, sends you out in the cold, and robs your house while you\'re gone. I ran numbers for ten years, Mr. Yoder, and I always left people their teapots.'}],['clem_yoder','I sent him my address. He asked so nicely. There are four hundred of us, Mr. Barrow.',{any:'I sent him my address. He asked so nicely. There are four hundred of us, {sir|ma\'am}.'}],['clem_yoder','...Hattie is at home.']],{with:'clem_yoder'}),
  {type:'goto',at:'boise_store',radius:24,timeLimit:170,objective:'Get back to the Mercantile before Tarrant\'s burglars do',music:'chase',checkpoint:true,
   spawn:[ped('burglar','gangster','Mr. Smalls',at('boise_store',19,18),'idle',{faction:'criminal',essential:true}),ped('burglar_b','gangster','Burglar',at('boise_store',23,21),'idle',{faction:'criminal'})]},
  {type:'chase',key:'swag_truck',distance:15,path:['kansas_racetrack'],objective:'They have the tea service. Stop that truck',spawn:[car('swag_truck','truck_flatbed',at('boise_store',26,24),1.57,{driver:'burglar',color:0x4b5a48})],failIf:[{dead:'burglar'}],
   say:[['hattie_yoder','THAT IS MY MOTHER\'S TEAPOT!'],['bonnie','He has a black eye, Clyde. She\'s blacked his eye.',{any:'He has a black eye. She\'s blacked his eye.',bonnie:'He has a black eye, {other}. She\'s blacked his eye.'}]]},
  {type:'hold_up',key:'burglar',objective:'Ask Mr. Smalls about his employer',say:[['burglar','He\'s in the studio. Live, six to seven. There\'s a tin trunk with the dollars in it under his chair. Just keep that woman away from me.']]},
  {type:'goto',at:'radio_mast',radius:28,objective:'Drive to the Border Radio Station while the Manhunt Hour is on the air',checkpoint:true,
   spawn:[ped('tarrant','banker','Colonel Beau Tarrant',at('radio_mast',2,1),'sit',{faction:'criminal',essential:true}),foe('mast_a','Station guard',at('radio_mast',19,17),'revolver'),foe('mast_b','Station guard',at('radio_mast',-20,14),'shotgun',{behavior:'wander'})],
   say:[['Colonel Tarrant','(Radio.) ...and I say to you, possemen, the net is closing! At this hour the Barrow gang is cowering in a grain elevator!',{any:'(Radio.) ...and I say to you, possemen, the net is closing! At this hour the worst outlaws in America are cowering in a grain elevator!'}],['clyde','Turn it up. I like this part.',{any:true,bonnie:'Turn it up. Mama says I should hear how I\'m spoken of.',nelson:'Cowering? Who\'s cowering? Drive faster.',kelly:'Turn it up! Does he say who? He didn\'t say who.'}]]},
  {type:'dialogue',with:'mast_a',checkpoint:true,objective:'Clem has lent you his badge, and his whistle. Walk up to the guard on the front door',lines:[['mast_a','Studio\'s closed. Members only.'],['clyde','Number two hundred and eleven.',{any:true}],['mast_a','...That\'s one of ours. You come to be in the audience? He likes an audience. Blow the whistle when he says "net".'],['bonnie','Do we get a chair?',{any:true,kelly:'Is there a seat near the microphone?'}]]},
  {type:'interact',at:at('radio_mast',-3,-3),prompt:'Open the studio door, softly',hold:1.5,objective:'The red light is on. Go in'},
  {type:'choice',prompt:'Colonel Tarrant has seen you through the glass. He is still talking, because he is on the air. His voice has gone up an octave.',options:[
   {id:'air',text:'Bonnie takes the microphone and reads out the list',goto:'air',effects:{flags:{bounty_colonel_exposed:true},sympathy:7,opinions:{hattie_yoder:15,clem_yoder:15}}},
   {id:'trunk',text:'Let him finish the show. Take the trunk, and a share from now on',goto:'trunk',effects:{flags:{bounty_colonel_squeezed:true},money:380,sympathy:-6}}]},
  label('air'),
  {type:'switch',to:'bonnie',objective:'Bonnie has always wanted to be on the radio'},
  talk([['bonnie','Good evening, possemen. This is Bonnie Parker. I\'m not in a grain elevator. I\'m sitting on the Colonel\'s lap-rug, and I have here a list of your houses.',{any:'Good evening, possemen. This is {me}. I\'m not in a grain elevator. I\'m sitting on the Colonel\'s lap-rug, and I have here a list of your houses.',dillinger:'Good evening, sports fans. John Dillinger, in for the Colonel. I\'m not in a grain elevator. He\'s got a nice rug here, and a list of where you all live.',nelson:'Is this thing on? This is George Nelson. George. I\'m not cowering in any grain elevator. I\'ve got the Colonel\'s list here, and it\'s got your houses on it.',kelly:'Good evening, possemen! This is Machine Gun Kelly, coming to you LIVE! I\'m not cowering in a grain elevator. I have a very nice chair, and a list of your houses.',ma_barker:'Good evening, boys. This is Kate Barker. I\'m not in a grain elevator. I\'m sitting on the Colonel\'s rug, and I have a list here of where every one of you lives.',as:'air'}],
   ['bonnie','Abbott, Dalhart: two shotguns, a good clock. Adair, Guymon: mother-in-law, sleeps heavily. Go home, boys. Not you, Colonel.',{any:true,as:'air'}],['tarrant','Friends, a, a dramatic interlude, brought to you by, by...'],['bonnie','By your own dollar, honey. He\'s got it in a trunk.',{any:'By your own dollar, friends. He\'s got it in a trunk.',st_clair:'By your own dollar. I ran a lottery ten years. Mine paid out.',as:'air'}]],{with:'tarrant'}),
  {type:'photograph',at:at('radio_mast',30,60),checkpoint:true,music:'tension',objective:'She has got to the letter H. The guards are at the studio door with an axe. Look out of the window. There is something wrong with the prairie',spawn:[ped('arrivals','farmer','Posse member, with a whistle',at('radio_mast',30,56),'idle',{count:6,spread:12}),car('posse_truck','truck_flatbed',at('radio_mast',24,62),0),who('clem_yoder','farmer','Clem Yoder',at('radio_mast',22,34),{weapon:'shotgun'}),foe('mast_c','Station guard',at('radio_mast',6,8),'shotgun'),foe('mast_d','Station guard',at('radio_mast',-5,8),'revolver')],
   say:L(`bonnie: Those aren't stars. They're coming up the road.
      > any
    clyde: That's every truck in three counties. That's... are they blowing WHISTLES?
      > any`)},
  {type:'escort',key:'clem_yoder',at:at('radio_mast',2,6),failIf:[{dead:'clem_yoder'},{kills:1}],objective:'Four hundred people paid a dollar to arrest somebody. Clem has a tin badge, a wasp nest, and two men with real guns in front of him. Do not do it for him. Walk beside him',
   say:[['mast_c','That\'s near enough, old man.'],['clem_yoder','Is it? I\'m number two hundred and eleven. That\'s two hundred and ten, there, and that\'s his mother. I expect you could shoot me. Then I expect you\'d have to talk to Hattie.'],['mast_c','...How many of you ARE there?'],['clem_yoder','He never would tell us. We\'ve been counting on the way.'],['bonnie','(On the air.) "Yoder, Boise City. Wife, NOT deaf." I\'ve corrected that one.',{any:'(On the air.) "Yoder, Boise City. Wife, NOT deaf." There, that one\'s been corrected.',as:'air'}]]},
  {type:'goto',at:'boise_store',radius:12,objective:'Return the teapot',heat:1},
  jump('photo'),
  label('trunk'),
  talk([['tarrant','A partnership! I have always said the Barrow gang were misunderstood. Shall we say thirty per cent?',{any:'A partnership! I have always said that your sort were misunderstood. Shall we say thirty per cent?'}],['clyde','We\'ll say we have the trunk. And you\'ll leave Boise City off your maps.',{any:'We\'ll say the trunk\'s gone. And you\'ll leave Boise City off your maps.',st_clair:'We shall say that I have the trunk. Thirty per cent is what I offer people. And you\'ll leave Boise City off your maps.'}],['tarrant','And the other towns?'],['bonnie','...'],['clyde','Just keep talking, Colonel. You\'re on the air.',{any:true}]],{with:'tarrant'}),
  {type:'goto',at:'boise_store',radius:12,objective:'Return the teapot, and do not mention the rest',heat:1},
  label('photo'),
  {type:'photograph',at:at('boise_store',15,15),objective:'Clem has one request. Take the picture',spawn:[who('clem_yoder','farmer','Clem Yoder',at('boise_store',15,14)),who('hattie_yoder','woman_town','Hattie Yoder',at('boise_store',17,15))],
   say:[['clem_yoder','If you\'d just put your hands up, Mr. Barrow. Only while she counts three.',{any:'If you\'d just put your hands up, {name}. Only while she counts three.'}],['hattie_yoder','Clem, hold your stomach in. You\'re apprehending somebody.'],['clyde','If Buck ever sees this, I\'ll have to be shot.',{any:'If this gets in a newspaper, I\'m moving to Canada.',clyde:'If Buck ever sees this, I\'ll have to be shot.',dillinger:'Get the hat in, would you? My father keeps a book.',nelson:'If anybody I know ever sees this, I\'m coming back for the camera.',kelly:'Is it the left side? Tell me it\'s the left side.',ma_barker:'Hold it straight, Hattie. And don\'t get my feet in.'}]],onDone:{flags:{bounty_clem_photo:true},places:{boise_store:{priceFactor:.75}},opinions:{clem_yoder:25,hattie_yoder:15}}},
  ...recall('twice','bounty_clem_arrest',[['hattie_yoder','That\'s twice today you\'ve arrested them, Clem. Leave some for the county.']],null),
  talk([['clem_yoder','I won\'t show it to the sheriff. I\'ll only show it to everybody else.'],['hattie_yoder','He was gone four hours and he came home with a bandit. In thirty-one years that\'s the first time he\'s got what he went for.']],{with:'hattie_yoder'})],
 rewards:{money:60,sympathy:4,fame:6,items:{pie:2,coffee:2}},
 medals:[{id:'six',text:'Home for supper: under 15 minutes',test:'time<900'},{id:'badge',text:'Badge of honour: finish unhurt',test:'noDamage'},{id:'teapot',text:'Mind the teapot: car above 70%',test:'vehicleHealth>70'}],
 news:{headline:'FOUR HUNDRED DEPUTISED BY RADIO; NONE BY LAW',body:'The sheriff of Cimarron County wishes it known that a tin badge from the Manhunt Hour confers no powers. Several members were burgled on Tuesday while guarding a grain elevator.'},
 epilogue:'The photograph hangs by the till at the Cimarron Mercantile. Clyde is smiling in it. Clem has written underneath: "Resisted."'};

const nobodyDown={
 id:'sm_bounty_nobody_down_there',title:'Nobody Down There',kind:'side',theme:'bounty',date:'Joplin, March 1933',
 giver:{name:'Big Stan Kowalski',preset:'worker',location:'joplin_saloon',resident:'stan_kowalski'},
 requires:{missions:[],flags:{},heatMax:2,afterDay:365},
 blurb:'The Harbin brothers have the union\'s bookkeeper and want the whole strike fund for him. They say he is four hundred feet from daylight. The police say the mine is empty.',
 setup:{hour:19,weather:'rain',weapons:{dynamite:3}},
 stages:[
  talk([['stan_kowalski','They take Joe Wendt. Little man. Glasses. He cannot lift a sack, he can add up a column like lightning. Six years he keeps union book.'],['clyde','Who has him?',{any:true,nelson:'Who\'s got him? Names.'}],
   ['stan_kowalski','Harbin brothers. Cobb and Jonah. Last year they break strikes for company. This year company does not pay, so they break us for themselves. They want two thousand. Is what we have. Is children\'s milk until May.'],
   ['bonnie','What does the chief say?',{any:true,st_clair:'And your chief of police? What does he say, for his money?'}],['stan_kowalski','Chief Maddox looks down a hole, says "nobody down there". I say, did you go down? He says, "I shouted."']],
   {with:'stan_kowalski',spawn:[who('stan_kowalski','worker','Big Stan Kowalski','joplin_saloon'),who('ruby_lamar','woman_town','Ruby Lamar',at('joplin_saloon',2,-2))]}),
  ...recall('paid','rob_miners_paid',[['stan_kowalski','You put real dollars in men\'s hands before. So I ask you. Is not many people I ask twice.']],null),
  talk([['ruby_lamar','Come in the back, sugar, and shut the door on that accordion. Jonah Harbin drinks here. Nice boy, for a kidnapper. He bought two suppers tonight.'],['bonnie','Two brothers.',{any:true,ma_barker:'Two brothers. And who\'s the other plate for?'}],['ruby_lamar','He bought two for the brothers, and then a third, with the crusts cut off. You ever heard of a hostage who sent back his crusts?']],{with:'ruby_lamar',objective:'Ruby wants you in the back room'}),
  {type:'goto',at:'commerce_mine',radius:25,objective:'Drive out to the Lead and Zinc Mine',checkpoint:true,spawn:[foe('watch_a','Harbin lookout',at('commerce_mine',24,20),'rifle'),foe('watch_b','Harbin lookout',at('commerce_mine',-22,18),'shotgun',{behavior:'wander'}),car('harker_truck','truck_flatbed',at('commerce_mine',30,27),0,{color:0x5a3a2a})]},
  {type:'choice',prompt:'Two Harbins with guns, one hill, and you with a wooden box in your arms that has DANGER painted on it. One of them has begun to walk over.',timeLimit:20,checkpoint:true,options:[
   {id:'powder',text:'"Powder crew. The company\'s closing the old adit. Would you hold the end of this wire?"',goto:'powder'},
   {id:'maddox',text:'"The chief of police is at your front door. I\'d go and look, if I were you"',goto:'maddox'},
   {id:'plain',text:'Say nothing. Put the box down very, very gently, and walk backwards',goto:'powder'}]},
  label('powder'),
  talk([['watch_a','How far back do I stand?'],['clyde','Can you see the road?',{any:true}],['watch_a','Yes.'],['clyde','Then further than that.',{any:true,nelson:'Then what are you still doing HERE?'}]]),
  jump('adit'),
  label('maddox'),
  talk([['watch_b','Maddox? He\'s been out there shouting since noon. ...Is he coming IN?'],['bonnie','He\'s taken his coat off.',{any:true}],['watch_b','Cobb! COBB! He\'s taken his COAT off!']]),
  label('adit'),
  {type:'goto',at:at('commerce_mine',-16,-20),radius:6,onFoot:true,objective:'Carry the box round to the old ventilation adit, like people who do it for a living',say:[['clyde','Maddox shouted down the front. There\'s always a back. Same with banks.',{any:true,dillinger:'He shouted down the front. There\'s always a back. I\'ve made a living off the back.'}]]},
  {type:'plant',item:'dynamite',at:at('commerce_mine',-20,-25),fuse:10,objective:'The adit is boarded and bricked. Open it',say:[['clyde','One stick. Two would bring the hill down.',{any:true,nelson:'Use four. Fine. FINE. One.'}],['bonnie','You\'ve never once used one stick.',{any:'Has anybody here ever used just one?',ma_barker:'One, he says. I raised four boys. I know what "just one" means.',if:{party:2}}]]},
  {type:'survive',seconds:35,objective:'The roof is working. Stay out from under the falling rock',weather:'storm',say:[['bonnie','What\'s that noise?',{any:true,kelly:'What was that? I\'m not asking for me.'}],['clyde','That\'s the hill thinking it over.',{any:true,floyd:'That\'s only the hill, turning over in bed. Walk soft.',if:{party:2}}]]},
  {type:'goto',at:at('commerce_mine',-27,-36,'mine'),radius:7,onFoot:true,objective:'Follow the mine tunnel toward the lantern light',checkpoint:true,
   spawn:[ped('wendt','man_town','Joe Wendt',at('commerce_mine',-30,-42),'sit',{essential:true}),foe('cobb','Cobb Harbin',at('commerce_mine',-24,-45),'sawed_off',{health:170,behavior:'idle'}),foe('jonah','Jonah Harbin',at('commerce_mine',-34,-39),'revolver',{behavior:'idle',essential:true})]},
  {type:'cutscene',title:'The hostage',shots:[near('wendt',[2.3,1.3,2.5],7,[['wendt','No, no. If you ask for two thousand they will scrape. Ask nineteen hundred and fifty. It is exactly what is there, and it will look as if you were merciful.'],['cobb','He\'s good. I\'d have just asked for the two.']],{fov:36}),
    near('wendt',[-1.5,1.5,1.8],5,[['bonnie','Clyde. His hands aren\'t tied.',{any:'His hands aren\'t tied.',bonnie:'{other}. His hands aren\'t tied.',ma_barker:'That boy\'s not tied up. That boy\'s been given a napkin.'}],['clyde','He\'s having pie.',{any:true,floyd:'He\'s got pie. I\'d have stayed, too.',if:{party:2}}]],{fov:30})]},
  {type:'choice',prompt:'One lamp. Two brothers. A hostage who has just asked for the salt.',options:[
   {id:'sack',text:'There are forty pounds of washers by the old hoist. Put them in a sack, and pay the ransom',goto:'sack'},
   {id:'lamp',text:'Shoot out the lamp and go in',goto:'lamp'}]},
  label('sack'),
  {type:'collect',keys:['washers'],objective:'Fill a sack from the bin beside the old hoist. Quietly, they are six yards away',music:'tension',checkpoint:true,spawn:[{...item('washers',at('commerce_mine',-24,-33,'mine'),'Canvas sack. Forty pounds of washers'),item:'bank_sack',quest:true}]},
  say('cobb',`cobb: That's quick. We ain't even sent the letter yet.
    clyde: Nineteen hundred and fifty. All small.
      > any
      > kelly: Nineteen hundred and fifty! Small bills! Don't... don't count it in here, it's drafty.
    cobb: Joe counts it. Joe counts everything.
    wendt: (He puts his hand in the sack. He looks at what is in his hand. He looks at you.)
    wendt: ...Nineteen hundred and fifty. Exactly.
    jonah: It clinks, Cobb.
    wendt: Nickels. They are poor people.
    cobb: Pleasure doing business. Bring the lamp, Jonah. Leave Joe his pie.`),
  say('wendt',`bonnie: You lied to him. You never even blinked.
      > any
      > dillinger: Mister, that's the best cold face I ever saw, and I've played cards in Indiana.
    wendt: Six years, and that is the first wrong total I ever called. I feel quite unwell.
    clyde: How long before they look in it?
      > any
    wendt: Cobb will wait until he is outside, to be polite. I should say four minutes.`,{remove:['cobb','jonah'],onDone:{flags:{bounty_harbins_fooled:true},sympathy:2}}),
  jump('tunnel'),
  label('lamp'),
  {type:'eliminate',keys:['cobb'],objective:'Deal with Cobb Harbin',music:'shootout',checkpoint:true,failIf:[{dead:'wendt'}],say:[['cobb','Jonah! Put the lamp out!'],['jonah','Cobb, let us just go. Cobb!']]},
  {type:'hold_up',key:'jonah',objective:'Take Jonah Harbin alive',say:[['jonah','Is he dead? Is Cobb dead? You tell me. I\'m the one who has to write to Ma.']]},
  {type:'choice',prompt:'Jonah Harbin is twenty-three and crying in the dark.',options:[
   {id:'spare',text:'Let him carry his brother out',effects:{flags:{bounty_jonah_spared:true},sympathy:3}},
   {id:'rob',text:'Turn out his pockets and leave him the lamp',effects:{flags:{bounty_jonah_robbed:true},money:85,sympathy:-1}}]},
  label('tunnel'),
  {type:'rescue',key:'wendt',at:'commerce_mine',objective:'Bring Wendt out before the tunnel goes',timeLimit:200,checkpoint:true,failIf:[{dead:'wendt'}],say:[['wendt','Is it four hundred feet? I told them to say four hundred. It is about ninety.']]},
  jump('washers','bounty_harbins_fooled'),jump('road'),
  label('washers'),
  {type:'wait',seconds:4,objective:'Listen',say:L(`Cobb Harbin: (From the top of the hill.) WASHERS!
    wendt: He has found the washers.`)},
  label('road'),
  {type:'escort',key:'wendt',at:'joplin_station',objective:'Get Wendt into a car and down the mine road. The whole Harbin crew wants its money',music:'chase',checkpoint:true,failIf:[{dead:'wendt'}],
   spawn:[foe('crew_a','Harbin man',at('commerce_mine',52,34),'revolver',{behavior:'hostile'}),car('crew_car','ford_model_a',at('commerce_mine',54,36),0,{driver:'crew_a'}),foe('crew_b','Harbin man',at('commerce_mine',46,24),'shotgun',{behavior:'hostile'}),foe('crew_c','Harbin man',at('commerce_mine',-60,40),'rifle',{behavior:'hostile'}),car('crew_truck','truck_flatbed',at('commerce_mine',-62,42),0,{driver:'crew_c',color:0x5a3a2a})],
   say:L(`wendt: I expect that you have questions.
    clyde: Just the one! Get DOWN!
      > any
    wendt: Six years I have kept that book, and the union has never once paid me for it. I put it in the minutes every January. Nobody reads the minutes. Six and a quarter a week is what they give the man who sweeps the hall.
    wendt: Six years of that is nineteen hundred and fifty dollars. Mind the cart.
    bonnie: That's the milk money, Mr. Wendt!
      > any
      > floyd: That's the milk money, mister. There's little ones up there.
      > ma_barker: That's the children's milk, Mr. Wendt. You look at me when I'm talking to you.
      > st_clair: I've been owed money, Mr. Wendt. I never sent the bill to the children.
    wendt: I know what it is. I wrote the milk column. I asked the Harbins to steal me because it seemed less rude than sending a bill.`)},
  {type:'choice',prompt:'The night train is standing in the depot with its lamps lit. Two streets away Stan Kowalski has poured a pint for his friend.',options:[
   {id:'truth',text:'Bring Wendt to Stan, and make him say it himself',goto:'truth',effects:{flags:{bounty_wendt_exposed:true},opinions:{stan_kowalski:15}}},
   {id:'lie',text:'Put Wendt on the night train and tell Stan he died well',goto:'lie',effects:{flags:{bounty_wendt_gone:true},opinions:{stan_kowalski:10}}}]},
  label('truth'),
  {type:'escort',key:'wendt',at:'joplin_saloon',objective:'Walk Joe Wendt into the House of Lords'},
  talk([['wendt','Stan. Before you hug me.'],['wendt','It was me. I set the price.'],['stan_kowalski','...'],['stan_kowalski','How much do we owe you?'],['wendt','Nineteen hundred and fifty. It is in the minutes.'],
   ['stan_kowalski','We march in street for a man who loses one finger. And our own clerk works six years for nothing, and we do not see it, because he is quiet. You stupid little man! You SHOUT! That is what is a union FOR!'],['ruby_lamar','I\'ll start the hat. Everybody dig.']],{with:'stan_kowalski',onDone:{sympathy:4,places:{joplin_saloon:{priceFactor:.7}}}}),
  ending('truth','The local voted Joe Wendt six and a quarter a week, and a padlock he does not have the key to. The back pay is coming in nickels. He writes himself a receipt for every one.'),
  jump('done'),
  label('lie'),
  {type:'wait',seconds:8,objective:'See him onto the train',music:'sorrow',say:L(`wendt: You will tell him that I... No. You will think of something. I should only get it right.
    wendt: The pie was cherry. If anybody asks. I would not like it said that they starved me.`)},
  {type:'goto',at:'joplin_saloon',radius:10,objective:'Tell Stan something he can live with'},
  talk([['clyde','He wouldn\'t give them the number, Stan. Right to the end.',{any:true,blanche:'He wouldn\'t tell them the number, Mr. Kowalski. Not to the very end. (God forgive me.)'}],['stan_kowalski','I knew. I told everybody. That is Joe.'],['ruby_lamar','(Sugar, you\'re a terrible liar. Come and have one anyway.)',{any:'(You\'re a terrible liar, sugar. Come and have one anyway.)'}]],{with:'stan_kowalski',onDone:{sympathy:1}}),
  ending('lie','Local 17 named its reading room after Joe Wendt. Each Christmas an unsigned money order comes from Kansas City for a year\'s dues, to the penny. Stan has one framed. He thinks it is from an admirer.'),
  label('done')],
 rewards:{money:110,sympathy:4,fame:4,items:{whiskey:1},unlock:{weapons:['dynamite']}},
 medals:[{id:'shift',text:'Off shift: under 14 minutes',test:'time<840'},{id:'hardhat',text:'Hard hat: finish unhurt',test:'noDamage'},{id:'steady',text:'Lamp light: accuracy over 60%',test:'accuracy>60'}],
 news:{headline:'EXPLOSION AT "EMPTY" MINE; CHIEF MADDOX SURPRISED',body:'A disused air tunnel at the Lead and Zinc Mine blew out on Thursday night. Chief Orrin Maddox, who had certified the workings deserted, says he had shouted down them only that morning.'},
 epilogue:'The Harbins\' mother got a letter. It said that her boys had been working in a mine, and that there had been an accident. Some of that was true.'};

const blueCypress={
 id:'sm_bounty_blue_cypress',title:'Blue Cypress',kind:'side',theme:'bounty',date:'Deep Ellum, October 1932',
 giver:{name:'Lila Fontaine',preset:'woman_town',location:'dallas_jazz',resident:'lila_fontaine'},
 requires:{missions:[],flags:{},heatMax:1,afterDay:205},
 blurb:'Every Friday somebody pays five dollars to hear a song that was never played for anyone. The man who wrote it was in the river by morning.',
 setup:{hour:21},
 stages:[
  talk([['lila_fontaine','My husband finished a song on a Thursday. He called it Blue Cypress. He hummed it to me through the bathroom door, and he went out for cigarettes, and on Friday they took him off a snag by the levee.'],['bonnie','When was this?',{any:true,blanche:'Oh, honey. When was this?'}],
   ['lila_fontaine','Three years. It\'s not written down. It\'s not on a record. I\'ve never sung it. And for five Fridays now there has been an envelope on my piano. Five dollars, and two words.'],['clyde','Then he heard it from your husband.',{any:true,st_clair:'Then he had it from your husband. There\'s no other bank it could have come out of.'}],
   ['lila_fontaine','He heard it between nine at night and the river. Yes. I should like to look at him. I sing better when I know who\'s listening.']],{with:'lila_fontaine',spawn:[who('lila_fontaine','woman_town','Lila Fontaine','dallas_jazz')]}),
  {type:'switch',to:'clyde',objective:'Lila needs a horn on the stand, and her own eyes free for the room'},
  {type:'minigame',game:'sax',opts:{song:'blue_cypress',tempo:72},objective:'Play Blue Cypress so that Lila can watch the room',music:'romance',checkpoint:true,say:[['lila_fontaine','He hummed it slow. Slower than you want to. Leave the holes in it.']]},
  {type:'cutscene',title:'Table nine',spawn:[ped('linus','drifter','Linus Ott',at('dallas_jazz',4,5),'sit',{essential:true})],
   shots:[near('lila_fontaine',[1.8,1.6,2.4],5,[['lila_fontaine','(Under the music.) Table nine. The old one. He\'s got his hat over his face. He knows the bridge.']],{fov:32,move:[-.5,0,0]}),near('linus',[-1.8,1.4,2.2],4,[['linus','Lord. Lord, she\'s got it note for note.'],['bonnie','He\'s up. He\'s going for the alley.',{any:true,nelson:'He\'s up. He\'s making for the alley. I like him for it.'}]],{fov:32})]},
  {type:'follow',key:'linus',path:['dallas_pawn','dallas_garage'],min:8,max:70,objective:'Follow the man from table nine through Deep Ellum on foot',checkpoint:true,failIf:[{dead:'linus'}],say:[['bonnie','He stops at every lamp to cough.',{any:true,blanche:'He stops at every lamp to cough. That\'s not a cold, that\'s his lungs.'}],['clyde','That\'s not a man running from anything. That\'s a man being passed.',{any:true,floyd:'He ain\'t running. My grandpa walked to the barn like that, the last winter.',if:{party:2}}]]},
  {type:'hold_up',key:'linus',objective:'Stop him',say:[['linus','You need not point it, son. I\'ve been trying to get somebody to do this for five weeks.',{any:'You need not point it. I\'ve been trying to get somebody to do this for five weeks.'}]]},
  talk([['linus','I drove the car. That\'s all I did, and I have said "that is all I did" every night for three years, and it hasn\'t worked yet.'],['bonnie','Who was in it?',{any:true,nelson:'Who was in the car? Come on. Who?'}],
   ['linus','Nails Rafferty. Mr. Fontaine had seen him pass money to a police captain in the alley here. They let him smoke one. He hummed that tune the whole way to the levee. He wasn\'t scared. He was fixing the ending.'],
   ['clyde','Why not tell her?',{any:true,blanche:'Why didn\'t you tell her? She\'s fifty feet from you, singing.'}],['linus','I\'ve got about a month of lung. I couldn\'t walk up to her with it. I thought, if she sang it, somebody would come and ask.']],{with:'linus'}),
  {type:'interact',at:'dallas_pawn',prompt:'Ask Sol Adler for the cigarette case',hold:1.5,objective:'Linus pawned what Rafferty gave him to keep quiet. See Sol Adler',spawn:[who('sol_adler','man_town','Sol Adler','dallas_pawn')],
   say:[['sol_adler','Silver, engraved "C.F., from L." Three years I have had this in the window. She walks past every day. She never looked and I never asked, and I think now we were both being polite.'],['sol_adler','Take it. For once in my life, no ticket.']]},
  {type:'goto',at:'dallas_jazz',radius:9,objective:'Take the case, and the name, back to Lila',checkpoint:true},
  talk([['lila_fontaine','Rafferty. He sends me flowers. Every opening night, white ones. I put them on the piano.'],['bonnie','What do you want done?',{any:true,nelson:'Where\'s he live? I\'m not doing anything. I\'m asking where he lives.'}],['lila_fontaine','He runs his liquor up the Red River tonight. I have an evening dress and no engagement. I\'m coming with you.']],{with:'lila_fontaine'}),
  {type:'deliver',ped:'lila_fontaine',at:'shreveport_docks',objective:'Drive Lila to the Red River Docks',checkpoint:true,failIf:[{dead:'lila_fontaine'}],weather:'fog',
   spawn:[foe('rafferty','Nails Rafferty',at('shreveport_docks',-10,8),'colt45',{health:150}),foe('dock_a','Rafferty\'s loader',at('shreveport_docks',-20,14),'shotgun'),foe('dock_b','Rafferty\'s loader',at('shreveport_docks',-14,-15),'revolver'),foe('dock_c','Rafferty\'s loader',at('shreveport_docks',-26,-4),'thompson'),
    car('rum_truck','truck_moonshine',at('shreveport_docks',-24,6),0),car('raff_buick','buick_roadster',at('shreveport_docks',-32,16),0,{color:0x6b1420})],
   say:[['lila_fontaine','Do you know what\'s strange? The bridge wasn\'t finished. All these years I thought there was a note missing. He fixed it in that car. The old man heard it.']]},
  {type:'choice',prompt:'Fog on the river, three guns on the dock, and Rafferty counting barrels. Lila has taken off her shoes.',options:[
   {id:'sing',text:'"Give me the levee," says Lila, "and don\'t clap." Let her sing, and go in behind it',goto:'sing'},
   {id:'burn',text:'Burn the liquor, and shoot whoever comes to put it out',goto:'burn'}]},
  label('sing'),
  {type:'wait',seconds:9,objective:'Listen to the fog',music:'romance',checkpoint:true,spawn:[foe('dock_a','Rafferty\'s loader',at('shreveport_docks',-44,34),'shotgun'),foe('dock_b','Rafferty\'s loader',at('shreveport_docks',-48,28),'revolver'),foe('dock_c','Rafferty\'s loader',at('shreveport_docks',-26,-4),'thompson',{behavior:'wander'}),who('lila_fontaine','woman_town','Lila Fontaine',at('shreveport_docks',-70,58))],
   say:L(`lila_fontaine: (Out of the fog, very slow, with the holes left in it.) "Blue cypress, standing where the water's been..."
    dock_a: You hear that?
    dock_b: That's a radio.
    dock_a: There's no radio out there. There's no OUT there.
    dock_b: ...Let's just go and look.`)},
  {type:'sneak',at:at('shreveport_docks',-12,5),radius:5,detectors:['dock_c','rafferty'],objective:'Two of them have walked off to find the voice. Get to Rafferty behind the barrels',failIf:[{detected:true}],failGoto:'clear',onDone:{flags:{bounty_cypress_fog:true}}},
  {type:'wait',seconds:5,objective:'He has heard it too',say:L(`rafferty: Who's singing that? That never got written down. Boys? WHO IS SINGING THAT?`)},
  jump('run'),
  label('burn'),
  {type:'destroy',keys:['rum_truck'],objective:'Burn Rafferty\'s liquor. That will bring him out',heat:1,music:'shootout'},
  label('clear'),
  {type:'eliminate',keys:['dock_a','dock_b','dock_c'],objective:'Clear the loaders off the dock',checkpoint:true,failIf:[{dead:'lila_fontaine'},{dead:'rafferty'}]},
  label('run'),
  {type:'chase',key:'rafferty',distance:9,path:[at('shreveport_docks',-32,16),'kilgore_field'],objective:'Run Rafferty down, alive',failIf:[{dead:'rafferty'}],music:'chase',say:[['clyde','He\'s making for the oil field!',{any:true,nelson:'He\'s going for the oil field! In THAT? I\'ll be there before he is!'}],['lila_fontaine','Don\'t shoot him, Mr. Barrow. I haven\'t decided.',{any:'Don\'t shoot him, please. I haven\'t decided.'}]]},
  {type:'choice',prompt:'Rafferty is on his knees in the headlights. Lila Fontaine is holding your pistol very correctly.',options:[
   {id:'song',text:'Say nothing. Let her sing it to him first',goto:'song',effects:{flags:{bounty_cypress_song:true},sympathy:6}},
   {id:'law',text:'"Sergeant Dunning would give a year\'s pay for him, Lila"',goto:'law',effects:{flags:{bounty_cypress_law:true},sympathy:5,opinions:{walt_dunning:15,roy_teller:-25}}},
   {id:'blood',text:'Take the pistol and do it for her',goto:'blood',effects:{flags:{bounty_cypress_blood:true},sympathy:-3}}]},
  label('song'),
  {type:'wait',seconds:8,objective:'Listen',music:'romance',say:[['lila_fontaine','You held the door for him. You said, take your time. So I\'m going to take mine.'],['rafferty','Lady, please. Please. Stop. Stop singing.'],['lila_fontaine','That\'s the ending. He was right, it goes up. Now walk to Texas, Mr. Rafferty. In those shoes. You\'ll hear it the whole way.']]},
  ending('song','Nails Rafferty reached Kilgore on foot, signed a confession for the first deputy he saw, and asked for a cell with no window. Lila sings Blue Cypress on Fridays now. Table nine is kept empty, with a hat on it.'),
  jump('done'),
  label('law'),
  {type:'deliver',ped:'rafferty',at:'dallas_boxing',failIf:[{dead:'rafferty'}],objective:'Take Rafferty to the gym, where Dunning buys no tickets',spawn:[who('walt_dunning','deputy','Sgt. Walt Dunning','dallas_boxing')]},
  talk([['walt_dunning','He fell into my car?'],['bonnie','He was very tired.',{any:true,dillinger:'He was tired, Sergeant. He\'d been running all over Texas.'}],['walt_dunning','A captain passing money in an alley. He would have to say which captain.'],['rafferty','I\'ll say it. I\'ll say it in any key you like.']],{with:'walt_dunning'}),
  ending('law','Rafferty talked for two days and got thirty years. He would not name the captain in court, but he looked at him. Everybody saw where he looked.'),
  jump('done'),
  label('blood'),
  {type:'eliminate',keys:['rafferty'],objective:'Finish Nails Rafferty',music:'sorrow'},
  talk([['lila_fontaine','I wanted to know if I could. Now I won\'t know.'],['clyde','It\'s not worth knowing.',{any:true,nelson:'You\'re not missing anything.',kelly:'I\'ve never known, either. Nobody asks. I\'d leave it like that.',ma_barker:'It\'s not worth knowing, honey. Go and wash your hands.'}],['lila_fontaine','You say that very quickly, for someone who had it ready.',{any:'You say that very quickly, for somebody who had it ready.'}]],{with:'lila_fontaine'}),
  ending('blood','There were no flowers on the next opening night. Lila Fontaine sang Blue Cypress once, for the band, after closing, and has not sung it since.'),
  label('done')],
 rewards:{money:90,sympathy:3,fame:4,items:{gold_watch:1,cigarettes:3}},
 medals:[{id:'tempo',text:'In time: under 15 minutes',test:'time<900'},{id:'tone',text:'Good tone: accuracy over 60%',test:'accuracy>60'},{id:'ride',text:'Easy on the car, she is in an evening dress',test:'vehicleHealth>70'}],
 news:{headline:'LIQUOR CARGO LOST AT RED RIVER DOCKS',body:'A quantity of unlabelled spirits was lost on Friday, by fire or by neglect. Fishermen report that a woman in an evening dress was heard singing on the levee road. The fire chief declines to put that in his report.'},
 epilogue:'Linus Ott died in November. Lila paid for the stone. It says that he drove, and that he told.'};

const bayouKeeps={
 id:'sm_bounty_bayou_keeps',title:'What the Bayou Keeps',kind:'side',theme:'bounty',date:'Gibsland, September 1932',
 giver:{name:'Remy Thibodeaux',preset:'moonshiner',location:'bayou_camp',resident:'remy_thibodeaux'},
 requires:{missions:[],flags:{},heatMax:2,afterDay:185},
 blurb:'A trapper has been paid to find a man in the swamp. He would like to pay you, out of the same money, to see that he does not.',
 setup:{hour:17,weather:'fog'},
 stages:[
  talk([['remy_thibodeaux','So. The Tolbert cousins, they hire me and my dogs. Thirty dollar, find the soldier. I take the thirty. A man who doesn\'t take thirty dollar, people look at him.'],['clyde','And?',{any:true,nelson:'So what\'s your problem?'}],
   ['remy_thibodeaux','And I know where he is since Tuesday! He\'s under the church. I been walking those boys in a circle three days. But my dogs, they\'re honest dogs. They got no idea of politics. Tonight they going to find him.'],['bonnie','What did he do?',{any:true,blanche:'The poor man. What\'s he meant to have done?'}],
   ['remy_thibodeaux','He went to Washington with the others, to ask for his war bonus. The army burned their tents. He came home with a cough and somebody say, where\'s that machine gun that\'s missing. I give you fifteen. Is half. Is fair.']],{with:'remy_thibodeaux',spawn:[who('remy_thibodeaux','moonshiner','Remy Thibodeaux','bayou_camp')]}),
  {type:'goto',at:'gibsland_church',radius:12,objective:'Go to Mount Zion Church',checkpoint:true,spawn:[who('sister_odessa','woman_town','Sister Odessa','gibsland_church')]},
  talk([['sister_odessa','Services are Sunday. The cellar is storage.'],['bonnie','Remy sent us, ma\'am.',{any:true,nelson:'Remy sent us. The guy with the dogs.'}],['sister_odessa','Remy Thibodeaux has not sent this church one thing in nine years except possums. Wipe your feet.'],
   ['sister_odessa','He is down there. He has polished all my candlesticks. I have told him the Lord does not need them that bright, but he says it is that or think.']],{with:'sister_odessa'}),
  {type:'interact',at:at('gibsland_church',2,-3,'cellar'),prompt:'Go down to the church cellar',hold:1.5,objective:'Find the soldier in the cellar',spawn:[ped('nate','worker','Corporal Nate Broussard',at('gibsland_church',3,-4),'cower',{essential:true})]},
  talk([['nate','Corporal Broussard, second division. I didn\'t take any machine gun, sir. Where would I put it?',{any:'Corporal Broussard, second division. I didn\'t take any machine gun, {sir|ma\'am}. Where would I put it?'}],['clyde','What did you take?',{any:true,kelly:'Well, I\'ve got mine right here. So it isn\'t this one.',st_clair:'So what did you take, Corporal? They never come this far over nothing.'}],['nate','This blanket. It has the eagle on it. I expect that\'s a crime. They set fire to the rest.'],
   ['bonnie','Give me your coat, Corporal. And the blanket.',{any:true,ma_barker:'Take off that coat, Corporal, and give it here. And the blanket. You\'ll have it back.'}],['nate','What for?'],['bonnie','You\'re going for a run. You\'re just not going to be there.',{any:true}]],{with:'nate'}),
  {type:'choice',prompt:'Four dogs, very honest, a mile off and closing. Remy has told you one thing more: the men who are paying for them keep a yard at Bayou Salvage, and never let anybody look in the shed.',options:[
   {id:'yard',text:'Drag the coat across the bayou, and in at the Tolberts\' own gate',goto:'yard'},
   {id:'loop',text:'Lead them round in a circle, and look at the shed yourselves afterwards',goto:'loop'}]},
  label('yard'),
  {type:'race',checkpoints:[at('gibsland_church',-60,20),at('gibsland_church',-120,64),at('gibsland_church',-190,104),at('shreveport_fence',34,-16),at('shreveport_fence',13,13)],laps:1,rivals:[],timeLimit:150,onFoot:true,failGoto:'treed',objective:'Cross country to Bayou Salvage, wet to the waist, with the dogs behind you',checkpoint:true,music:'chase',
   say:L(`bonnie: They can't smell us through water!
      > any
    clyde: Then they'll be cross when we come out. Keep that coat dragging!
      > any
      > floyd: Water only makes 'em think. Keep it dragging!
      > nelson: I'm being chased by DOGS. Through SOUP. Drag it yourself!`)},
  {type:'interact',at:at('shreveport_fence',13,14),prompt:'Hang the coat on what is in the shed',hold:2,objective:'Hang the coat up in the Tolberts\' shed, and get behind something',spawn:[prop('army_crate','crate',at('shreveport_fence',13,15))],
   say:L(`clyde: "Property U.S. Army." Well, look at that. The machine gun is right here. With a price tag.
      > any
      > st_clair: "Property U.S. Army." And there is the machine gun, with a price on it. They haven't even marked it up properly.
    bonnie: Then they can explain it to four dogs.
      > any`),onDone:{flags:{bounty_dogs_yard:true}}},
  {type:'wait',seconds:12,objective:'Lie still and watch who the dogs have found',music:'tension',spawn:[who('amos_kern','deputy','Sheriff Amos Kern',at('shreveport_fence',22,24),{faction:'police'}),who('remy_thibodeaux','moonshiner','Remy Thibodeaux',at('shreveport_fence',18,22)),foe('earl','Earl Tolbert',at('shreveport_fence',10,20),'sawed_off',{behavior:'idle',health:150,essential:true})],
   say:L(`remy_thibodeaux: They found him, Sheriff! Look how they sit! They never been so sure in their life!
    amos_kern: That's a coat, Remy. That's a coat, on a machine gun. Earl? Whose shed is this?
    earl: ...That's not mine.
    amos_kern: It's got your name on the ticket, son. It's signed. It's signed twice.
    earl: I got to see a man about a truck.`)},
  {type:'chase',key:'earl',distance:12,path:[at('shreveport_fence',30,26),'shreveport_docks','kilgore_field'],objective:'Earl Tolbert is leaving with the gun under a tarpaulin. The sheriff is sixty-four and on foot',music:'chase',checkpoint:true,failIf:[{dead:'earl'}],spawn:[foe('earl','Earl Tolbert',at('shreveport_fence',28,25),'sawed_off',{behavior:'drive',health:150,essential:true}),car('earl_truck','truck_flatbed',at('shreveport_fence',28,25),0,{driver:'earl'})]},
  {type:'hold_up',key:'earl',objective:'Explain to Earl that the sheriff would like a word',say:L(`earl: Those dogs were supposed to find the SOLDIER!
    clyde: They're honest dogs, Earl. They found the thief.
      > any`)},
  {type:'goto',at:'gibsland_church',radius:12,objective:'Go back to Mount Zion. There is a county car outside already',checkpoint:true,spawn:[who('amos_kern','deputy','Sheriff Amos Kern',at('gibsland_church',12,22),{faction:'police'})]},
  say('amos_kern',`amos_kern: I have a federal paper with that boy's name on it. I also have a shed full of the federal government, and four dogs that won't get off it.
    sister_odessa: He is in my cellar, Amos. He has polished the candlesticks.
    amos_kern: I expect that he's cold.`,{onDone:{flags:{bounty_nate_cleared:true},sympathy:7,opinions:{amos_kern:12,sister_odessa:20,remy_thibodeaux:15}}}),
  jump('proof'),
  label('treed'),
  say(null,`clyde: Don't move. He's got me by the coat.
      > any
      > ma_barker: Down. DOWN, sir. There. He only wanted telling.
    bonnie: He's licking you, Clyde.
      > any: He's licking you.
      > bonnie: He's licking you, {other}.
      > if party 2
    clyde: They can hear that baying in Shreveport. The Tolberts will know what it isn't, and they'll go straight to the church.
      > any`,{checkpoint:true,onDone:{flags:{bounty_dogs_treed:true}}}),
  jump('bells'),
  label('loop'),
  {type:'race',checkpoints:[at('gibsland_church',-62,-34),at('gibsland_church',-20,-112),at('gibsland_church',72,-124),at('gibsland_church',140,-66),'gibsland_store'],laps:1,rivals:[],timeLimit:260,onFoot:true,objective:'Drag the coat in a wide loop through the pines, ahead of the dogs',checkpoint:true,
   say:[['bonnie','I can hear them.',{any:true,kelly:'I can hear them. Are they big? They sound big.'}],['clyde','Honest dogs. Run!',{any:true,floyd:'Good dogs, too. I hate to do it to them. Run!'}]]},
  {type:'photograph',at:'shreveport_fence',objective:'Remy says to look at what the Tolberts have for sale at Bayou Salvage. Get a picture',checkpoint:true,
   spawn:[prop('army_crate','crate',at('shreveport_fence',13,15)),foe('yard_hand','Salvage hand',at('shreveport_fence',18,20),'bat',{behavior:'work'})],say:[['clyde','"Property U.S. Army." Well, look at that. The machine gun is right here. With a price tag.',{any:true,kelly:'"Property U.S. Army." Well, look at that. A Lewis gun, with a price tag! They want how much? Kathryn paid less for mine.',st_clair:'"Property U.S. Army." And there is the machine gun, with a price on it. They haven\'t even marked it up properly.'}],['bonnie','They stole it, sold it, and then got hired to look for who stole it. I almost admire them.',{any:'They stole it, sold it, and then got hired to look for who stole it. You could almost admire them.',st_clair:'They stole it, sold it, and hired out to look for the thief. Paid three times on the one article. I could almost admire them.'}]]},
  {type:'collect',keys:['bill_of_sale'],objective:'Take the bill of sale from the salvage yard',spawn:[item('bill_of_sale',at('shreveport_fence',14,18),'One Browning gun, sold by E. Tolbert. Signed twice, he was proud of it')]},
  label('bells'),
  {type:'goto',at:'gibsland_church',radius:14,objective:'The bells are ringing at Mount Zion, and it is not Sunday. Get back',checkpoint:true,music:'tension'},
  {type:'interact',at:at('gibsland_church',2,3),prompt:'Haul on the rope',hold:9,timeLimit:45,objective:'Four Tolberts with guns in the churchyard, and it is a small parish. Ring the bell, and do not stop until every lamp in Gibsland is standing behind them',music:'tension',heat:0,checkpoint:true,failIf:[{dead:'nate'},{dead:'sister_odessa'}],onFail:{flags:{bounty_bell_late:true}},
   spawn:[foe('tolbert_a','Purl Tolbert',at('gibsland_church',38,34),'shotgun',{behavior:'guard'}),foe('tolbert_b','Cousin Royce',at('gibsland_church',30,42),'revolver',{behavior:'guard'}),foe('earl','Earl Tolbert',at('gibsland_church',26,30),'sawed_off',{behavior:'guard',health:150}),ped('parish','woman_town','Neighbor with a lamp',at('gibsland_church',40,54),'idle',{count:8,spread:12})],
   say:[['Earl Tolbert','Send out the soldier and nobody\'s hymn books get hurt!'],['sister_odessa','Earl Tolbert, I taught you to read!'],['Earl Tolbert','...Yes ma\'am. Send him out anyway!']]},
  jump('bell_late','bounty_bell_late'),
  talk([['sister_odessa','Turn round, Earl.'],['Earl Tolbert','There\'s... that\'s everybody. That\'s Miss Coe. Evening, Miss Coe.'],['sister_odessa','I can see your grandmother from here. She has walked two miles in her slippers. Do you want to tell her what the shotgun is for?'],['Earl Tolbert','...No, ma\'am.']]),
  jump('bell_end'),
  label('bell_late'),
  {type:'defend',at:'gibsland_church',seconds:40,objective:'The rope has come off its wheel, and the Tolberts have come over the wall. Hold the door until the lamps get here',music:'shootout',failIf:[{dead:'nate'},{dead:'sister_odessa'}],
   waves:[{delay:3,spawn:[foe('tolbert_c','Cousin Lum',at('gibsland_church',-40,28),'rifle',{behavior:'hostile'}),foe('tolbert_d','Cousin Virge',at('gibsland_church',-34,36),'revolver',{behavior:'hostile'})]}]},
  label('bell_end'),
  {type:'cutscene',title:'Sheriff Kern',spawn:[who('amos_kern','deputy','Sheriff Amos Kern',at('gibsland_church',12,22),{faction:'police'}),car('kern_car','ford_police',at('gibsland_church',24,32),0,{locked:true})],
   shots:[near('amos_kern',[2.2,1.6,2.8],6,[['amos_kern','That\'s a deal of noise for a Thursday. Sister. Strangers. Corporal, you can come up from there, I can see your boots.']],{fov:36}),
    near('amos_kern',[-1.6,1.6,1.9],7,[['amos_kern','I have a federal paper with your name on it, son. And I have a peculiar feeling I\'m looking at two more names I ought to recognise. I\'m sixty-four. I\'d like somebody to make this simple.',{any:'I have a federal paper with your name on it, son. And I have a peculiar feeling I\'m looking at more names I ought to recognise. I\'m sixty-four. I\'d like somebody to make this simple.'}]],{fov:30})]},
  jump('river','bounty_dogs_treed'),
  {type:'choice',prompt:'The sheriff has taken his hat off. He is waiting.',options:[
   {id:'proof',text:'Give him the picture and the bill of sale, and stand there while he reads',goto:'proof',effects:{flags:{bounty_nate_cleared:true},sympathy:7,opinions:{amos_kern:12,sister_odessa:20}}},
   {id:'river',text:'Keep him talking while Remy poles Nate out through the reeds',goto:'river',effects:{flags:{bounty_nate_river:true},sympathy:4,opinions:{amos_kern:-12,sister_odessa:10,remy_thibodeaux:20}}}]},
  label('proof'),
  talk([['amos_kern','"Signed, E. Tolbert." Twice.'],['amos_kern','I was at Belleau Wood. The bonus was four hundred and nine dollars. I had plans for mine, too. Miss Coe, sit down on this step with me, and read it out from the top. All of it. Corporal, you stay. You\'re a witness. You other two are standing in my light.',{any:'I was at Belleau Wood. The bonus was four hundred and nine dollars. I had plans for mine, too. Miss Coe, sit down on this step with me, and read it out from the top. All of it. Corporal, you stay. You\'re a witness. The rest of you are standing in my light.'}],['sister_odessa','He is a deacon, you know. You would not think it to hear him sing.']],{with:'amos_kern',onDone:{places:{shreveport_fence:{open:false},gibsland_church:{guarded:false}}}}),
  {type:'goto',at:at('gibsland_church',62,40),radius:9,onFoot:true,music:'romance',objective:'Eight neighbors with lamps are going home, and seem to have decided to go home on every side of you. Walk with them',spawn:[ped('parish','woman_town','Neighbor with a lamp',at('gibsland_church',16,14),'idle',{count:8,spread:6})],say:[['parish_0','Mind the step, honey. It isn\'t there.'],['parish_1','I have not seen a soul.'],['parish_2','It\'s this lamp. It only shines the one way.']]},
  ending('proof','Nate Broussard testified in his good blanket. He tends the Mount Zion boiler now, and on foggy nights he leaves the cellar unlocked. He does not ask who for.'),
  jump('done'),
  label('river'),
  {type:'escort',key:'nate',at:'bayou_camp',objective:'You have nothing to show the sheriff. Get Nate out by the coal hole, and through the pines to Remy\'s boat',onDone:{flags:{bounty_nate_river:true}},checkpoint:true,heat:2,music:'chase',failIf:[{dead:'nate'}],say:[['amos_kern','Now that wasn\'t simple. That wasn\'t simple at all.']]},
  talk([['remy_thibodeaux','In the boat, soldier, lie down, you\'re a muskrat. The dogs! Look at them. They\'re so proud. They found you!'],['nate','They told us in Washington to wait for the next Congress.'],['remy_thibodeaux','You wait on the water. Is the same, but there\'s fish.']],{with:'remy_thibodeaux'}),
  ending('river','Nobody named Broussard was ever found in Bienville Parish. Somebody runs a trap line on the far side now, very straight, with the boots lined up outside at night. The sheriff has stopped counting Remy\'s lanterns.'),
  label('done')],
 rewards:{money:15,sympathy:4,fame:3,items:{jerky:4,moonshine:2}},
 medals:[{id:'scent',text:'Ahead of the pack: under 14 minutes',test:'time<840'},{id:'deacon',text:'Deacon: finish unhurt',test:'noDamage'},{id:'windows',text:'Mind the windows: accuracy over 60%',test:'accuracy>60'}],
 news:{headline:'BLOODHOUNDS FOLLOW COAT NINE MILES, FIND COAT',body:'A party hunting a bonus marcher near Gibsland was led through every wet place in the parish. Mr. R. Thibodeaux, owner of the dogs, says that they performed exactly as he had hoped.'},
 epilogue:'Remy did give you half. It was in quarters, and it smelled of muskrat.'};

const wrongMan={
 id:'sm_bounty_wrong_man_out',title:'The Wrong Man Out',kind:'side',theme:'bounty',date:'Stringtown, May 1933',
 giver:{name:'Granny Fitch',preset:'moonshiner',location:'ozark_still',resident:'granny_fitch'},
 requires:{missions:[],flags:{},heatMax:1,afterDay:425},
 blurb:'Granny Fitch\'s grandson is in the Atoka County Jail, and will be handed to killers at dawn. She has baked a pie. It is a very heavy pie.',
 setup:{hour:23,weather:'cloudy'},
 stages:[
  talk([['granny_fitch','Quit gawping, you long drink of nothing, and sit. Not you, missy, you\'re company. My grandson Hob is in the stone jail at Stringtown, for being a fool with a truck.',{any:'Quit gawping and sit. If you\'re company, the chair with the back. If you\'re not, the other one. My grandson Hob is in the stone jail at Stringtown, for being a fool with a truck.',nelson:'Quit gawping, you short drink of nothing, and sit. My grandson Hob is in the stone jail at Stringtown, for being a fool with a truck.',ma_barker:'You sit by the stove, dear, you\'ve had children, I can tell by the feet. My grandson Hob is in the stone jail at Stringtown, for being a fool with a truck.'}],['clyde','That\'s ten days and a fine.',{any:true,buck:'Shoot, that\'s ten days and a fine. I\'ve had worse for less.'}],
   ['granny_fitch','It was. Then some no-neck told the jailer to hold him for "friends". Hob drove for the Dace outfit and he saw a thing. They\'re fetching him at dawn, and I don\'t believe it\'s for his birthday.'],
   ['bonnie','What\'s in the pie?',{any:true,dillinger:'I carved a gun out of a washboard once, ma\'am. What\'s in the pie?',ma_barker:'What have you got in that crust? It\'s sitting wrong.'}],['granny_fitch','A file, a hacksaw, and blackberries. I\'m not a savage.']],{with:'granny_fitch',spawn:[who('granny_fitch','woman_town','Granny Fitch','ozark_still')]}),
  ...recall('granny','ms_granny_friend',[['granny_fitch','I wouldn\'t ask, but you were civil about my barrels. I have a short list of folk who are civil. It is you two and a mule.',{any:'I wouldn\'t ask, but you were civil about my barrels. I have a short list of folk who are civil. It is you and a mule.'}]],null),
  {type:'goto',at:'stringtown_dance',radius:22,objective:'Drive to the Stringtown dance platform and look the jail over',checkpoint:true,spawn:[ped('jailer','deputy','Jailer Orval Stubbs',at('stringtown_jail',-2,1),'sit',{weapon:'revolver',faction:'police',essential:true,resident:'orval_stubbs'}),ped('night_dep','deputy','Night deputy',at('stringtown_jail',18,15),'wander',{weapon:'shotgun',faction:'police'}),
    ped('crade','drifter','The prisoner',at('stringtown_jail',2,-3),'sit',{health:180})]},
  {type:'interact',at:at('stringtown_jail',-19,-14),prompt:'Cut the jail\'s telephone line',hold:2.5,objective:'Cut the telephone line behind the jail'},
  {type:'interact',key:'night_dep',prompt:'Hold his ladder',hold:3,checkpoint:true,failIf:[{kills:1}],objective:'The night deputy has come out to see what is wrong with his telephone. He has a ladder, a lantern, and nobody to steady it. Offer',
   say:[['night_dep','That\'s neighborly. It\'s the insulators. They get birds.'],['clyde','You all right up there?',{any:true}],['night_dep','I can see the whole of Atoka County from... Say. Where\'d the ladder go?'],['bonnie','We\'re only borrowing it.',{any:true,ma_barker:'You stay up there and get some air, dear.'}]]},
  {type:'minigame',game:'lockpick',opts:{difficulty:3,time:70},objective:'Pick the cell-block lock',say:[['jailer','(Snoring.)'],['bonnie','He\'s eaten the pie, Clyde. He\'s eaten round the file.',{any:'He\'s eaten the pie. He\'s eaten round the file.',bonnie:'He\'s eaten the pie, {other}. He\'s eaten round the file.',ma_barker:'He\'s eaten the pie. He\'s eaten round the file, and he\'s left the crust.'}]]},
  {type:'rescue',key:'crade',at:at('stringtown_dance',10,14),objective:'Walk the prisoner out to the dance platform, quietly',say:[['clyde','Hob Fitch?',{any:true}],['crade','I was in prison, and ye came unto me. Yes. Fitch. Bless you both.']],failIf:[{dead:'crade'}]},
  {type:'enter',vehicle:'any',objective:'Get in the car',checkpoint:true,heat:1},
  {type:'lose',key:'night_car',distance:260,objective:'Lose the deputy\'s car',music:'chase',spawn:[ped('night_dep2','deputy','Second deputy',at('stringtown_jail',24,24),'drive',{weapon:'revolver',faction:'police'}),car('night_car','ford_police',at('stringtown_jail',26,20),0,{driver:'night_dep2'})],
   say:[['bonnie','Your grandmother sent a pie.',{any:true,ma_barker:'Your grandmother\'s sent a pie. There was a pie. The jailer\'s had the pie.'}],['crade','The righteous eateth to the satisfying of his soul. Did she, now? What is she like, my grandmother?'],['clyde','...Bonnie.',{any:'...That\'s not Hob.',clyde:'...{other}.',blanche:'...I was told a boy with a truck.',floyd:'...{other}. Look at that fella\'s hands.',nelson:'...Pull over.'}],['bonnie','I heard it.',{any:true,if:{party:2}}]]},
  {type:'goto',at:'state_line_store',radius:16,inVehicle:true,objective:'Pull in at the State Line Filling Station',checkpoint:true},
  {type:'cutscene',title:'Not Hob',shots:[near('crade',[2,1.6,2.5],8,[['clyde','What did you drive for the Daces?',{any:true,nelson:'What\'d you drive? For the Daces. What kind of truck? You don\'t know. You don\'t KNOW, do you?'}],['crade','I never drove. I am what they send for afterwards. Eulis Crade. Some call me Preacher, though I was never ordained, only asked to leave.'],['bonnie','Where\'s Hob?',{any:true,blanche:'Where is that boy?'}]],{fov:34}),
    near('crade',[-1.5,1.6,1.7],8,[['crade','Released, Tuesday, in my name. I am wanted in four states for killing, and the boy for a tail light. He was glad to trade. He thought it was a kindness. So now the Daces have a paper that says Eulis Crade walked out, and their own man is a boy who thinks he is clever.']],{fov:29,move:[.3,0,-.3]})]},
  ...recall('remember','bounty_reuben_inside',[['clyde','I once helped a man back into prison because it was right. I didn\'t think I\'d be wanting to do it twice.',{any:true}]],[['clyde','I\'ve broken men out of places. I never wanted to put one back before.',{any:'I\'ve heard of breaking men out of places. I never heard of wanting to put one back.',clyde:'I\'ve broken men out of places. I never wanted to put one back before.',dillinger:'I\'ve got fellows out of places. I never wanted to put one back before.'}]]),
  {type:'choice',prompt:'Crade says that he can find Hob. Crade says a good many things.',options:[
   {id:'use',text:'Keep him close. He knows where the Daces take people',goto:'use',effects:{flags:{bounty_crade_tied:false}}},
   {id:'tie',text:'Tie him to the gas pump and work it out yourselves',goto:'tie'}]},
  label('use'),
  {type:'escort',key:'crade',at:'joplin_quarry',objective:'Drive Crade to the Reddings Mill quarry',checkpoint:true,failIf:[{dead:'crade'}],say:[['crade','Vengeance is mine, saith the Lord. But He has a great deal of ground to cover, and I was always willing.'],['bonnie','That\'s not how it goes on.',{any:true,blanche:'That\'s not how it goes on. Romans twelve. I can say you the rest.',ma_barker:'That isn\'t how it goes on, mister. I went every Sunday.'}],['crade','It is how it went on for me.']]},
  jump('quarry'),
  label('tie'),
  {type:'interact',key:'crade',prompt:'Tie Crade to the fuel pump',hold:2.5,say:[['crade','I am not offended. Even now. I only want you to remember, when you think of me, that you did not ask how many.']]},
  {type:'interact',at:at('state_line_store',4,3),prompt:'Ask the counter man who bought blasting caps',hold:1.5,objective:'Somebody at the State Line store must have seen the Daces',spawn:[ped('pump_man','worker','Counter man',at('state_line_store',4,1),'work')],
   say:[['pump_man','Three fellows and a kid in a cardigan. The kid was doing all the talking. Said that he was a famous killer. They bought rope. They asked the way to Reddings Mill quarry.'],['clyde','Oh, Hob.',{any:true,nelson:'"Famous killer." Him? In a CARDIGAN?',ma_barker:'Oh, that boy.'}]],onDone:{flags:{bounty_crade_tied:true}}},
  {type:'goto',at:'joplin_quarry',radius:26,objective:'Get to the Reddings Mill quarry before dawn',timeLimit:420,checkpoint:true},
  label('quarry'),
  {type:'cutscene',title:'A famous killer',spawn:[ped('hob','farmer','Hob Fitch',at('joplin_quarry',-8,5),'surrender',{essential:true,resident:'hob_fitch'}),foe('dace_a','Orrie Dace',at('joplin_quarry',-3,9),'shotgun',{health:140}),foe('dace_b','Dace man',at('joplin_quarry',-15,8),'revolver'),foe('dace_c','Dace man',at('joplin_quarry',6,-4),'rifle'),foe('dace_d','Dace man',at('joplin_quarry',-12,-9),'revolver')],
   shots:[near('hob',[2.4,1.6,2.8],8,[['hob','You don\'t want to rile me. I\'ve killed, uh. Twelve. Twelve men. With a hammer.'],['dace_a','Crade has a scar down his neck and quotes the Bible. Quote me something.'],['hob','...Jesus wept?']],{fov:36,move:[-.6,0,0]})]},
  jump('fire','bounty_crade_tied'),
  {type:'choice',prompt:'Four guns round one boy in a cardigan. In the car behind you Eulis Crade has taken off his hat, and is combing his hair.',options:[
   {id:'fire',text:'Go and get Hob yourselves',goto:'fire'},
   {id:'give',text:'They sent for Eulis Crade. Open the car door',goto:'give'}]},
  label('give'),
  {type:'interact',key:'crade',prompt:'Open the door for him',hold:1.5,objective:'Let Mr. Crade out of the car',checkpoint:true,music:'tension',say:L(`crade: They sent for me. It would be rude to hide.
    bonnie: You haven't got a gun.
      > any
    crade: No, miss. They have four.
      > any: No. They have four.`)},
  {type:'rescue',key:'hob',at:at('joplin_quarry',30,34),timeLimit:110,failGoto:'fire',objective:'Somebody has put the lantern out. Find Hob in the dark and get him away from there',music:null,weather:'fog',
   say:L(`Orrie Dace: Who's that? Who let the lamp go out?
    crade: "And the light shineth in darkness."
    Orrie Dace: ...Boys? That's the... boys, that's HIM.
    hob: I'm not him! I'm not anybody! I haul CORN!
    Dace man: Orrie? Orrie, where'd you go?
    crade: "And the darkness comprehended it not."`)},
  say('hob',`hob: I couldn't see. I could only hear it get less.
    clyde: Don't look round, Hob.
      > any
      > ma_barker: You look at me, Hob. You look right here at me, and nowhere else.`,{remove:['dace_a','dace_b','dace_c','dace_d'],spawn:[ped('crade','drifter','The prisoner',at('joplin_quarry',26,30),'idle',{health:180})],onDone:{flags:{bounty_crade_did_it:true}}}),
  say('crade',`crade: Four. Every one of them asked me to wait. I have never understood what for.
    crade: Now, there is one seat too few in that car, by my reckoning.`),
  jump('gun'),
  label('fire'),
  {type:'eliminate',keys:['dace_a','dace_b','dace_c','dace_d'],objective:'Get Hob away from the Daces',music:'shootout',checkpoint:true,failIf:[{dead:'hob'}],say:[['hob','Oh, thank the Lord! I mean, uh. Stand back, or I won\'t answer for myself!']]},
  jump('tied_end','bounty_crade_tied'),
  talk([['crade','Four. I make that four. You are quick. I would have taken longer over it.'],['hob','Mr. Crade! They let you out!'],['crade','These good people did. Now, there is one seat too few in that car, by my reckoning.',{any:true}]],{with:'crade'}),
  label('gun'),
  {type:'choice',prompt:'Crade has picked up a dead man\'s shotgun. He is not pointing it. Yet.',options:[
   {id:'fight',text:'Shoot first',goto:'fight',effects:{sympathy:3}},
   {id:'let',text:'Let him walk off into the trees',goto:'let',effects:{flags:{bounty_crade_loose:true},sympathy:-6}}]},
  label('fight'),
  {type:'eliminate',keys:['crade'],objective:'Stop Eulis Crade',music:'finale',failIf:[{dead:'hob'}],say:[['crade','And he said, Let there be light!'],['clyde','That\'s the only one he got right.',{any:true}]]},
  jump('home'),
  label('let'),
  talk([['crade','I will do you a kindness one day. You will not care for it.'],['bonnie','How many, Mr. Crade?',{any:true,blanche:'How many, Mr. Crade? I\'m only asking so I can pray for them.'}],['crade','There. You asked. I always tell people they will.']],{with:'crade'}),
  jump('home'),
  label('tied_end'),
  talk([['hob','Where\'s Mr. Crade?'],['bonnie','Tied to a gas pump with a card round his neck.',{any:true,buck:'We tied him to a gas pump, Hob. I put a bow on him.'}],['hob','He was real nice to me.'],['clyde','Hob, get in the car.',{any:true,nelson:'Get in the car, killer.',ma_barker:'Hob, get in the car, and don\'t touch the pie dish.'}]],{with:'hob',onDone:{flags:{bounty_crade_jailed:true},sympathy:5}}),
  label('home'),
  {type:'escort',key:'hob',at:'ozark_still',objective:'Take Hob home to his grandmother',checkpoint:true,failIf:[{dead:'hob'}]},
  talk([['granny_fitch','There he is. There\'s my precious lamb. Come here so I can hit you.'],['hob','Ow! Granny!'],['granny_fitch','A TAIL LIGHT, Hobart!'],['granny_fitch','You two. There\'s a jar on the step, and it\'s the good one. Don\'t drink it near a stove.',{any:'You. There\'s a jar on the step, and it\'s the good one. Don\'t drink it near a stove.'}]],{with:'granny_fitch',onDone:{opinions:{granny_fitch:25},places:{ozark_still:{priceFactor:.6},stringtown_jail:{guarded:true}}}})],
 rewards:{money:80,sympathy:2,fame:5,items:{moonshine:6,pie:1}},
 medals:[{id:'pie',text:'Before it cools: under 16 minutes',test:'time<960'},{id:'shape',text:'Blackberries intact: finish unhurt',test:'noDamage'},{id:'tail',text:'Both tail lights working',test:'vehicleHealth>70'}],
 news:{headline:'ATOKA JAIL LOSES SAME PRISONER TWICE',body:'The county released Eulis Crade by mistake on Tuesday, only to find that he had been there all along, until Thursday, when he was not. Jailer Orval Stubbs was treated for a chipped tooth.'},
 epilogue:'Hob Fitch tells the hammer story in Joplin saloons. It is fourteen men now.'};

const belleRive={
 id:'sm_bounty_last_supper',title:'Last Supper at Belle Rive',kind:'side',theme:'bounty',date:'Belle Rive, November 1933',
 giver:{name:'Sol Adler',preset:'man_town',location:'dallas_pawn',resident:'sol_adler'},
 requires:{missions:[],flags:{},heatMax:1,afterDay:610},
 blurb:'Six wanted people are invited to supper in a dead planter\'s house. One of them is not wanted. Sol Adler rented them the silver and would like it back.',
 setup:{hour:19,weather:'storm'},
 stages:[
  talk([['sol_adler','A man hires my silver for twelve covers. Baron Ansel Rook. He is as much a baron as I am a ballerina. He is fencing half the South and wants to sit down with the big names and carve it up like a goose.'],['clyde','We\'re invited?',{any:true,kelly:'I\'m invited? By name? Was it on a card?',ma_barker:'Well, that\'s kind. What does one bring?'}],
   ['sol_adler','You are invited. I read the envelopes, I am a curious man. But somebody else reads them too, because I have had a visit from a very polite detective, who knew the menu. One of the guests is a ringer. And if there is shooting, my forks!'],['bonnie','You want us to save the forks.',{any:'You want your forks saved.',dillinger:'So the job is, get the forks out alive.'}],['sol_adler','I want you to walk out. The forks, I would also like.',{any:'I want you should walk out. The forks, I would also like.'}]],
   {with:'sol_adler',spawn:[who('sol_adler','man_town','Sol Adler','dallas_pawn')]}),
  ...recall('pearls','rob_pearls_home',[['sol_adler','My wife wears her pearls to do the dishes now. So for you two, I worry. For free.',{any:'My wife wears her pearls to do the dishes now. So for you, I worry. For free.'}]],null),
  {type:'goto',at:'plantation_house',radius:18,objective:'Drive to Belle Rive for supper',checkpoint:true,spawn:[
    ped('rook','banker','Baron Ansel Rook',at('plantation_house',1,2),'idle',{faction:'criminal',essential:true,health:180,weapon:'colt45'}),ped('agnes','waitress','Agnes, the maid',at('plantation_house',-4,-2),'work',{essential:true}),
    ped('dutch_annie','woman_town','Dutch Annie Kehoe',at('plantation_house',4,0),'sit',{faction:'criminal',essential:true}),ped('sweet','gangster','Sweet Lou Marchetti',at('plantation_house',3,4),'sit',{faction:'criminal',essential:true}),ped('doc_quarles','doctor','Doc Quarles',at('plantation_house',-1,5),'sit',{faction:'criminal',essential:true}),
    foe('house_a','Rook\'s footman',at('plantation_house',18,20),'shotgun'),foe('house_b','Rook\'s footman',at('plantation_house',-19,17),'revolver'),
    car('guest_a','packard',at('plantation_house',26,26),0),car('guest_b','buick_roadster',at('plantation_house',32,28),0)]},
  {type:'cutscene',title:'Be seated',shots:[shot('plantation_house',[20,7,28],'plantation_house',4,[['rook','Friends! No pistols at table. The last one marked the walnut.']],{move:[-6,-1,-4]}),
    near('dutch_annie',[2,1.4,2.2],5,[['dutch_annie','Annie Kehoe. I blow safes. I\'m deaf in this ear, so if it\'s a compliment, come round.']],{fov:33}),near('doc_quarles',[-1.8,1.4,2],5,[['doc_quarles','Quarles. I alter faces. You two would be a pleasure. The chin, sir. We could lose the chin.',{any:'Quarles. I alter faces. Yours would be a pleasure. The chin. We could lose the chin.',dillinger:'Quarles. I alter faces. Yours would be a pleasure, Mr. Dillinger. I would start with the dimple.',nelson:'Quarles. I alter faces. I could put ten years on you, Mr. Nelson. You would be amazed how people\'s manners change.',kelly:'Quarles. I alter faces. The jaw, Mr. Kelly, I would leave. It is doing all the work.',st_clair:'Quarles. I alter faces. Madame, I would not presume.'}]],{fov:33}),
    near('sweet',[1.8,1.4,2.1],5,[['sweet','Lou Marchetti, Kansas City. I got nothing to say. That\'s why I still got a mouth.']],{fov:33})]},
  ...recall('colonel','bounty_colonel_exposed',[['rook','I had asked Colonel Tarrant to say grace. He is unavailable. I understand that a lady read out his mailing list.'],['bonnie','She got as far as Z.',{any:true,ma_barker:'She got as far as Z. I like a thorough girl.'}]],null),
  ...recall('preacher','bounty_crade_loose',[['rook','There is an empty chair. Eulis Crade was to join us. He sent a card: "I was bidden to the feast, but I had work." He asks to be remembered to you.'],['bonnie','I remember him. I\'d rather not.',{any:true,blanche:'I remember him. I\'ve had him on my list, Sundays.'}]],null),
  {type:'collect',keys:['clue_glass','clue_case','clue_book'],objective:'You have until the goose is carved. Excuse yourselves, one by one, and find out which guest is a detective',timeLimit:200,failGoto:'toast',checkpoint:true,spawn:[item('clue_glass',at('plantation_house',-4,-3),'Six wine glasses in the pantry, each dusted with grey powder and labelled'),item('clue_case',at('plantation_house',4,3),'Lou Marchetti\'s cigarette case. Inside: a photograph of his three daughters, and a bus ticket home'),item('clue_book',at('plantation_house',-3,3),'Guest book. "Doc Quarles" is signed in the hand of a man who has never held a pen in his left')],
   say:[['bonnie','Somebody\'s been collecting fingerprints off the wine glasses.',{any:true,st_clair:'Somebody has been dusting the wine glasses, and not for the housekeeping. There\'s powder on the stems.'}],['clyde','I didn\'t have wine.',{any:true,kelly:'I only had the one! ...I had three.',if:{party:2}}],['bonnie','You had two.',{any:'Your glass did.',ma_barker:'You had two, and you put your elbow in the butter.',if:{party:2}}]]},
  {type:'interact',at:at('plantation_house',-6,-5,'cellar'),prompt:'Look in the wine cellar',hold:2,objective:'There is a light under the cellar door',say:[['clyde','A camera. A telephone. And a photograph of a girl, with a black ribbon on it.',{any:true}],['bonnie','"Louisa Varner. Last seen in the service of A. Rook, Natchez, 1930." Clyde, that\'s not a detective\'s file. That\'s a sister\'s.',{any:'"Louisa Varner. Last seen in the service of A. Rook, Natchez, 1930." That\'s not a detective\'s file. That\'s a sister\'s.',bonnie:'"Louisa Varner. Last seen in the service of A. Rook, Natchez, 1930." {other}, that\'s not a detective\'s file. That\'s a sister\'s.',blanche:'"Louisa Varner. Last seen in the service of A. Rook, Natchez, 1930." A policeman wouldn\'t have ironed the ribbon. That\'s her sister.'}]]},
  label('toast'),
  {type:'choice',prompt:'Rook taps his glass. "One of you has been telephoning from my cellar. I will have a name, or I will have all of you."',options:[
   {id:'pell',text:'"Doc Quarles. He signs with the wrong hand"',goto:'pell'},
   {id:'lou',text:'"Marchetti. He\'s carrying a ticket home"',goto:'lou'},
   {id:'agnes',text:'"Ask the maid who washes the glasses"',goto:'agnes',effects:{flags:{bounty_agnes_exposed:true},money:300,sympathy:-8}},
   {id:'rook',text:'"Ask him what became of Louisa Varner"',goto:'rook',effects:{flags:{bounty_agnes_ally:true},sympathy:6}}]},
  label('pell'),
  talk([['doc_quarles','I had a stroke, you young idiot. I sign with my left because the right one died. It is why I do chins and not eyes.'],['dutch_annie','That\'s true. He did my cousin. Her chin is lovely.'],['rook','Wrong. How disappointing. Footman!']]),
  jump('blown'),
  label('lou'),
  talk([['sweet','I was going to quit, all right? I got three girls. I was going to have the soup, say no thank you, and get on a bus.'],['rook','And now I must think about whether you will be allowed to. Wrong name, Mr. Barrow. Footman!',{any:'And now I must think about whether you will be allowed to. Wrong name, {name}. Footman!'}]]),
  label('blown'),
  {type:'survive',seconds:30,objective:'The lights are out. Stay alive until your eyes adjust',music:'shootout',say:[['agnes','Miss Parker! Get down! Behind the sideboard!',{any:'Get down! All of you! Behind the sideboard!',nelson:'Mr. Nelson! Get down! Behind the... oh. You are.',kelly:'Mr. Kelly! Get down! Further! You are still showing!'}],['bonnie','Since when does the maid carry a .38?',{any:true,dillinger:'Say, that\'s some maid. Is that a .38?',kelly:'The maid\'s got a gun! Why has the MAID got a gun?'}],['agnes','Since Natchez. Agnes Varner. He killed my sister.']]},
  jump('together'),
  label('rook'),
  talk([['rook','I do not recall the name.'],['agnes','She had a blue coat, Mr. Rook. You had it altered for the next girl. I have worn it all week and you never noticed.'],['dutch_annie','I heard that. I heard that with the bad ear.'],['sweet','I got three girls, Baron. Pass me that carving knife.']]),
  label('together'),
  {type:'eliminate',keys:['house_a','house_b','house_c','house_d'],objective:'Fight Rook\'s footmen',music:'shootout',checkpoint:true,failIf:[{dead:'agnes'}],spawn:[foe('house_c','Rook\'s footman',at('plantation_house',-20,-15),'thompson',{behavior:'hostile'}),foe('house_d','Rook\'s footman',at('plantation_house',20,-17),'revolver',{behavior:'hostile'})]},
  {type:'chase',key:'rook',distance:8,path:[at('plantation_house',-30,-28),'cole_house'],objective:'Rook has gone out through the garden. Catch him',say:[['agnes','Alive! I have to have him alive!']],failIf:[{dead:'rook'}]},
  talk([['agnes','He is worth nine thousand to my office. I would like to tell you I will spend it on her stone, but I am going to buy the house she wanted and sit in it.'],['clyde','And us?',{any:true,dillinger:'And what about the rest of the table?'}],['agnes','Two people were here. I got four good prints off a gravy boat. It seems to have been dropped.',{any:'I counted nobody but the staff. I did have some good prints off a gravy boat. It seems to have been dropped.'}]],{with:'agnes',onDone:{places:{plantation_house:{boarded:true}},sympathy:2}}),
  jump('silver'),
  label('agnes'),
  talk([['agnes','I hope he paid you well. He paid Louisa in kind, too.'],['rook','Take her down to the cellar. Three hundred, Mr. Barrow, as advertised.',{any:'Take her down to the cellar. Three hundred, {name}, as advertised.'}],['sweet','That ain\'t right. That ain\'t right at all.'],['bonnie','Clyde, I want to go. I want to go now.',{any:'I want to go. I want to go now.',bonnie:'{other}, I want to go. I want to go now.',floyd:'She was a hired girl. That\'s all the crime she done. Let\'s get out of here, or let\'s go back.',nelson:'I don\'t feel good about it. All right? I said it. I don\'t feel good.',kelly:'I\'d like to go home, please.'}]]),
  {type:'choice',prompt:'There is a door between the dining room and the cellar stairs. It is not locked.',options:[{id:'back',text:'Go back for her',goto:'blown',effects:{flags:{bounty_agnes_exposed:false,bounty_agnes_ally:true},money:-300,sympathy:9}},{id:'leave',text:'Take the money and get your coats',goto:'silver'}]},
  label('silver'),
  {type:'collect',keys:['adler_silver'],objective:'Do not forget the forks',spawn:[item('adler_silver',at('plantation_house',5,-4),'Sol Adler\'s table silver, twelve covers. Eleven forks')],timeLimit:120,heat:3},
  {type:'steal',vehicle:'sher_car',objective:'Somebody telephoned every sheriff on the river, and they have come, from six parishes, and are arresting one another on the lawn. Take the car with its motor still running, and mind the baron\'s roses',music:'chase',checkpoint:true,spawn:[car('sher_car','ford_police',at('plantation_house',30,34),0,{locked:false}),ped('sheriffs','deputy','Sheriff of somewhere',at('plantation_house',22,30),'idle',{count:6,spread:9,faction:'civilian'})],say:[['sheriffs_0','Drop it! I\'m the sheriff!'],['sheriffs_1','YOU drop it! I\'M the sheriff!'],['clyde','Evening, Sheriff.',{any:true}],['sheriffs_2','Evening.']]},
  jump('boat','bounty_nate_river'),
  jump('sol'),
  label('boat'),
  {type:'goto',at:'shreveport_docks',radius:18,objective:'A lantern is swinging at the Red River Docks. Remy Thibodeaux\'s, by the look of it',spawn:[who('remy_thibodeaux','moonshiner','Remy Thibodeaux',at('shreveport_docks',-9,7))]},
  talk([['remy_thibodeaux','The soldier, he see the police go by, he say, that\'s for our friends. So I put a log on the road. Big log. Terrible thing, how it got there. Drive slow, nobody behind you.']],{with:'remy_thibodeaux'}),
  label('sol'),
  {type:'goto',at:'dallas_pawn',radius:9,objective:'Take Sol his silver'},
  talk([['sol_adler','...nine, ten, eleven. Eleven.'],['clyde','There was some trouble.',{any:true,blanche:'There was some trouble, Mr. Adler. I wiped them as best I could.'}],['sol_adler','Somebody I should send a card to?'],['bonnie','It\'s in Marchetti\'s shoulder, or one of the footmen.',{any:true,floyd:'Last I saw of it, a footman was wearing it.'}],['sol_adler','A fork. You brought me home twelve knives and two live customers, and I complain about a fork. Sit. Eat. Use a spoon.',{any:'A fork. You brought me home twelve knives and one live customer at the least, and I complain about a fork. Sit. Eat. Use a spoon.'}]],{with:'sol_adler',onDone:{opinions:{sol_adler:20},places:{dallas_pawn:{priceFactor:.85}}}})],
 rewards:{money:160,sympathy:1,fame:7,items:{silverware:1,necklace:1}},
 medals:[{id:'manners',text:'Table manners: finish unhurt',test:'noDamage'},{id:'courses',text:'Five courses: under 16 minutes',test:'time<960'},{id:'knives',text:'Fish knife: accuracy over 60%',test:'accuracy>60'}],
 news:{headline:'"BARON" OF NATCHEZ HAD NO TITLE, FEWER FRIENDS',body:'Supper guests left Belle Rive House through the windows on Saturday night. Officers found nine courses laid and one eaten, a quantity of grey powder, and a cellar that will keep the county busy.'},
 epilogue:'Doc Quarles sent a note, written left-handed. He still says he could do something about the chin.'};

const blackBlizzard={
 id:'sm_bounty_black_blizzard',title:'The Patient in the Dust',kind:'side',theme:'bounty',date:'Cimarron County, March 1934',
 giver:{name:'Wes Tolliver',preset:'man_town',location:'enid_airfield',resident:'wes_tolliver'},
 requires:{missions:[],flags:{},heatMax:2,afterDay:730},
 blurb:'Nurse June Hadley was taken out of the relief camp at gunpoint to save somebody\'s life. The people who want her back do not all want him saved.',
 setup:{hour:13,weather:'cloudy'},
 stages:[
  talk([['wes_tolliver','I saw it from eight hundred feet. Two fellows, a truck, and June Hadley telling them how to drive. They were headed for the old dust farm.'],['bonnie','She was kidnapped?',{any:true,blanche:'Somebody\'s taken her? A nurse?'}],
   ['wes_tolliver','Well. She had her bag. You ever try to kidnap June? She\'d want it done properly. Point is, I counted three more cars behind them. Fellows with rifles and a lot of rope.'],
   ['clyde','Why not land and fetch her?',{any:true,nelson:'So land the thing and get her. What\'s a plane for?'}],['wes_tolliver','See that brown line? That\'s not a hill. It was two miles further off when I sat down. I can fly in front of it or not at all. Get to her, and light something I can see, and I\'ll set down.']],{with:'wes_tolliver',spawn:[who('wes_tolliver','man_town','Wes Tolliver','enid_airfield')]}),
  {type:'goto',at:'relief_camp',radius:20,objective:'Ask at the Migrant Relief Camp what June took with her',checkpoint:true,spawn:[ped('camp_ma','woman_town','Mrs. Adah Binns',at('relief_camp',7,8),'idle',{essential:true}),{...ped('migrant','farmer','Camp man',at('relief_camp',-8,7),'idle'),count:4,spread:5}]},
  talk([['camp_ma','She left a list. "Laudanum, gauze, whatever they have got. Do not send the sheriff, send somebody with sense." We have been arguing which of us that is.'],['bonnie','We\'ll go.',{any:true,blanche:'I\'ll go. I\'ve done some nursing. I didn\'t ask to learn it, but I\'ve learned it.'}],['camp_ma','You are the ones off the poster. Well. She did not say whose sense. Here is what we had in the coffee can.',{any:'You are off one of those posters. Well. She did not say whose sense. Here is what we had in the coffee can.'}]],{with:'camp_ma',onDone:{money:8}}),
  {type:'buy',item:'laudanum',objective:'Buy laudanum. The Mercantile in Boise City keeps some, and so does any druggist',checkpoint:true},
  ...recall('store','bounty_clem_photo',[['Hattie Yoder','For June? Put your money away, and take the good scissors. Clem, give them your dust goggles.'],['Clem Yoder','I let them off with a warning, you know. There\'s a photograph.',{any:'I let some bandits off with a warning, you know. There\'s a photograph.'}]],[['Hattie Yoder','Laudanum is two-twenty. If it\'s for June, tell her the hem is done on that uniform.']]),
  {type:'goto',at:'dust_farm',radius:20,inVehicle:true,timeLimit:480,objective:'Reach the abandoned dust farm ahead of the storm',weather:'duststorm',checkpoint:true,
   spawn:[who('june_hadley','woman_town','June Hadley',at('dust_farm',2,1)),ped('patient','man_town','The patient',at('dust_farm',-1,-1),'sit',{essential:true,health:60}),ped('kid','drifter','The brother',at('dust_farm',5,4),'guard',{weapon:'rifle',faction:'criminal',essential:true})],
   say:[['clyde','I can\'t see the hood.',{any:true,nelson:'I can\'t see the hood. I can\'t see the HOOD!'}],['bonnie','Follow the fence.',{any:true}],['clyde','What fence?',{any:true,kelly:'What fence? There\'s no fence!',if:{party:2}}],['bonnie','The tops of it.',{any:true,floyd:'Them little posts. That\'s the tops. There\'s five foot of somebody\'s farm under us.',if:{party:2}}]]},
  {type:'deliver',item:'laudanum',at:'dust_farm',objective:'Take the laudanum to June'},
  talk([['june_hadley','Laudanum, good. Boil that. You, hold this. Not like a gun, like a lamp. Who are you? Never mind, wash.',{any:true,blanche:'Laudanum, good. You\'ve done this before, I can see by the sleeves. Boil that, and stand by me. Everybody else, wash and keep quiet.'}],['bonnie','We came to rescue you.',{any:true,dillinger:'We\'re the rescue, miss.'}],['june_hadley','I\'m in the middle of something.',{any:true}],
   ['june_hadley','He has a bullet against the bowel. If I move him, he dies. If I leave him, he dies. So I\'m staying forty minutes, and so is the roof, I hope.']],{with:'june_hadley'}),
  ...recall('serum','dust_serum',[['june_hadley','I know you, you brought the serum through the last one of these. Good. You can take instruction.']],null),
  jump('jonah_talk','bounty_jonah_spared'),
  jump('jonah_robbed','bounty_jonah_robbed'),
  jump('jonah_fooled','bounty_harbins_fooled'),
  talk([['clyde','Who\'s he?',{any:true,nelson:'Who\'s the stiff? ...Okay, he\'s not a stiff. Who is he?'}],['patient','Jonah Harbin. Five hundred dollars, it says on the card. My brother Cobb was worth more. I shot a payroll man in January. I didn\'t know he\'d turn round.'],['june_hadley','No talking. You\'re leaking.']]),
  jump('jonah_done'),
  label('jonah_fooled'),
  say('patient',`patient: I know you. You paid us in washers.
    clyde: Jonah Harbin.
      > any
    patient: Cobb laughed for about a mile. Then he went to get it back from the next fella, and the next fella had a shotgun. Five hundred they want for me. I shot a payroll man in January. I didn't know he'd turn round.
    june_hadley: No talking. You're leaking.`),
  jump('jonah_done'),
  label('jonah_robbed'),
  talk([['patient','I know you. The mine. You left us in the dark with one lamp.'],['clyde','Jonah Harbin.',{any:true}],['patient','I came home and told Ma it was an accident. She said, whose? Five hundred they want for me. I shot a payroll man in January. I didn\'t know he\'d turn round.'],['june_hadley','No talking. You\'re leaking.']]),
  jump('jonah_done'),
  label('jonah_talk'),
  talk([['patient','You let me carry Cobb out.'],['clyde','Jonah Harbin. I thought you were going home.',{any:true}],['patient','I went. There wasn\'t one. I shot a payroll man in January. I didn\'t know he\'d turn round. I think about that lamp you left on for me. I should have stayed by it.'],['june_hadley','No talking. You\'re leaking.']]),
  label('jonah_done'),
  {type:'collect',keys:['fs1','fs2','fs3','fs4'],timeLimit:50,onFail:{flags:{bounty_porch_open:true}},objective:'Headlights in the dust, a mile off and coming. Four sacks of feed out of the barn, and up on to the porch',spawn:[{key:'fs1',type:'pickup',item:'sandbag',label:'Sack of feed',at:at('dust_farm',22,-8),quest:true},{key:'fs2',type:'pickup',item:'sandbag',label:'Sack of feed',at:at('dust_farm',28,4),quest:true},{key:'fs3',type:'pickup',item:'sandbag',label:'Sack of feed',at:at('dust_farm',-22,6),quest:true},{key:'fs4',type:'pickup',item:'sandbag',label:'Sack of feed',at:at('dust_farm',-26,-10),quest:true},prop('sacks_a','sandbags',at('dust_farm',14,15)),prop('sacks_b','sandbags',at('dust_farm',-12,15))]},
  {type:'wait',seconds:8,objective:'Hear them out',say:[['Coy Latham','You in the house! Coy Latham, licensed recovery! There\'s one dying man in there, worth five hundred. We only want him to do it out here!'],['bonnie','How much for the nurse?',{any:true,floyd:'And what would you give for the lady? I just want to hear you say it.',st_clair:'You\'ve priced him. What have you got down for the nurse?'}],['Coy Latham','Lady, she can go home! She can have a ride! Send out Harbin, and I\'ll split it with you, two-fifty. He hasn\'t got the week in him anyhow!',{any:'She can go home! She can have a ride! Send out Harbin, and I\'ll split it with you, two-fifty. He hasn\'t got the week in him anyhow!'}]]},
  {type:'choice',prompt:'June Hadley does not look up from the wound. "If you are going to do it," she says, "do it before I thread this."',options:[
   {id:'hold',text:'Hold the house until she is finished',goto:'hold',effects:{flags:{bounty_june_kept:true},sympathy:6,opinions:{june_hadley:25}}},
   {id:'trade',text:'He killed a man. Hand him over, take June home',goto:'trade',effects:{flags:{bounty_june_sold:true},money:250,sympathy:-9,opinions:{june_hadley:-50,wes_tolliver:-20}}}]},
  label('hold'),
  {type:'defend',at:'dust_farm',seconds:55,objective:'Hold the farmhouse while June operates',music:'shootout',checkpoint:true,failIf:[{dead:'june_hadley'},{dead:'patient'}],
   say:[['june_hadley','Clamp. Clamp! If anybody shoots my lamp I\'ll be extremely cross.']],
   waves:[{delay:2,spawn:[foe('latham_a','Latham\'s man',at('dust_farm',46,34),'rifle',{behavior:'hostile'}),foe('latham_b','Latham\'s man',at('dust_farm',40,42),'shotgun',{behavior:'hostile'})]},
    {delay:30,spawn:[foe('latham_c','Latham\'s man',at('dust_farm',-44,30),'revolver',{behavior:'hostile'}),foe('latham_d','Latham\'s man',at('dust_farm',-48,20),'rifle',{behavior:'hostile'}),foe('latham_e','Latham\'s man',at('dust_farm',-40,-36),'shotgun',{behavior:'hostile'})]}]},
  {type:'interact',at:at('dust_farm',1,0),prompt:'Hold the lantern over the table, and do not flinch',hold:9,timeLimit:50,onFail:{flags:{bounty_june_dark:true}},objective:'They have shot out the lamp. One of you hold a light for June. Whoever is left, keep Coy Latham off the porch',checkpoint:true,music:'shootout',
   spawn:[prop('spare_lamp','lantern',at('dust_farm',1,1)),foe('latham','Coy Latham',at('dust_farm',38,-40),'thompson',{behavior:'hostile',health:170}),foe('latham_f','Latham\'s man',at('dust_farm',46,-32),'revolver',{behavior:'hostile'})],
   say:L(`june_hadley: Higher. Don't look at him, look at my hands. If that shakes I shall sew you to him.
    clyde: They're shooting at the LIGHT, lady!
      > any
      > ma_barker: I've held a lamp for worse than this. You get on, dear.
    june_hadley: Naturally. It's the only thing out here worth having.`)},
  {type:'eliminate',keys:['latham','latham_f'],objective:'Finish it with Coy Latham',failIf:[{dead:'june_hadley'},{dead:'patient'}]},
  ...recall('dark','bounty_june_dark',[['june_hadley','I had to do the last of it by feel. He\'ll live. He won\'t thank me on the stairs. It\'s nobody\'s fault but the lamp\'s.']],null),
  talk([['june_hadley','Done. It\'s ugly, but it\'s shut. That was forty-one minutes. I apologise.'],['kid','Is he going to live, miss?'],['june_hadley','Long enough to be sorry. It\'s what I can offer anybody.'],['june_hadley','He goes to a hospital, and then he goes to a judge. I sew them. I don\'t excuse them.']],{with:'june_hadley'}),
  {type:'plant',item:'molotov',at:at('dust_farm',-52,-30),fuse:4,objective:'Light something Wes can see. The old hay barn will do',weather:'cloudy',checkpoint:true,spawn:[item('molotov',at('dust_farm',-12,-15),'Lamp oil and a rag'),prop('hay','haystack',at('dust_farm',-52,-31))]},
  {type:'rescue',key:'patient',at:'enid_airfield',objective:'Wes cannot land in these drifts. Follow him: drive the patient and June to Enid Airfield, gently',timeLimit:540,checkpoint:true,failIf:[{dead:'patient'}],say:[['june_hadley','Every bump you hit, I have to look at.'],['Wes Tolliver','(Overhead, shouting.) Follow me! I can see the road! You\'re not on it!']]},
  talk([['wes_tolliver','One lying down, one sitting up, and me on top of the mail. She\'ll fly. She\'ll complain, but she\'ll fly.'],['june_hadley','You two. I have a rule that I don\'t ask names. So whoever you are, come by the camp when you\'re shot. When, I said. I have seen your sort of hands.',{any:'You. I have a rule that I don\'t ask names. So whoever you are, come by the camp when you\'re shot. When, I said. I have seen your sort of hands.'}]],{with:'wes_tolliver',onDone:{places:{relief_camp:{guarded:false}}}}),
  ending('hold','Jonah Harbin stood trial in a wheelchair and got twenty years, and wrote to the payroll man\'s widow every month until she wrote back. June Hadley was docked a day\'s pay for being kidnapped.'),
  jump('done'),
  label('trade'),
  {type:'wait',seconds:8,objective:'Let them come in for him',music:'sorrow',say:[['kid','You said you were friends of hers! You SAID!'],['patient','It\'s all right, Abe. Tell Ma it was an accident.'],['june_hadley','You may put down my lamp now.']]},
  {type:'escort',key:'june_hadley',at:'relief_camp',objective:'Take June Hadley back to the relief camp',checkpoint:true,failIf:[{dead:'june_hadley'}]},
  talk([['june_hadley','I\'m going to go in there and wash, and then see to sixty people, and at some point today I shall be civil again. It won\'t be to you.'],['bonnie','He killed somebody, Miss Hadley.',{any:true,nelson:'He killed a guy, lady. That\'s all I know about it.'}],['june_hadley','So I was told. Who have you brought him to be weighed by?']],{with:'june_hadley'}),
  ending('trade','Coy Latham collected his five hundred. The paper said that Harbin died resisting. June Hadley wrote to the editor that he had been unconscious at the time, and signed her full name.'),
  label('done')],
 rewards:{money:75,sympathy:3,fame:4,items:{doctor_bag:1,bandage:3}},
 medals:[{id:'gentle',text:'Every bump: car above 70%',test:'vehicleHealth>70'},{id:'forty',text:'Forty minutes, in eighteen',test:'time<1080'},{id:'sterile',text:'Sterile field: finish unhurt',test:'noDamage'}],
 news:{headline:'NURSE "KIDNAPPED" IN BLACK BLIZZARD RETURNS TO SHIFT',body:'Miss June Hadley of the Migrant Relief Camp was missing for most of a day, in the worst dust of the year. Asked if she had been frightened, she said that she had been interrupted.'},
 epilogue:'There is still a clean square on the farmhouse floor, where the table stood.'};

// Which crews may play, Bonnie's limp after the burn, and what other crews read. See "Any crew" in docs/ARCHITECTURE.md.
export default withCrew([deadOnly,receipts,paidInFull,theCount,dollarPosse,nobodyDown,blueCypress,bayouKeeps,wrongMan,belleRive,blackBlizzard],{
 sm_bounty_the_count:{text:{
  'Everybody asks':'Everybody else asks to have a man broken out of Eastham. Moses Tate wants one put back.',
  'Clyde knows the ditch':'Somebody has to know the ditch'}},
 sm_bounty_dollar_posse:{text:{
  'Clem Yoder sent a dollar':'Clem Yoder sent a dollar to the radio, got a tin badge in the post, and has gone out in the cold to arrest Bonnie and Clyde, or anybody else who will hold still. Hattie would like him back by supper.',
  'Bonnie takes the microphone':'Take the microphone and read out the list',
  'Bonnie has always wanted':'Somebody has always wanted to be on the radio',
  'The photograph hangs':'The photograph hangs by the till at the Cimarron Mercantile. The bandit is smiling in it. Clem has written underneath: "Resisted."'}},
 sm_bounty_blue_cypress:{text:{
  'Lila needs a horn on the stand':'Lila needs somebody to hold a horn on the stand, and her own eyes free for the room'}},
 sm_bounty_paid_in_full:{limp:true},
 sm_bounty_last_supper:{limp:true},
 sm_bounty_black_blizzard:{limp:true},
});
