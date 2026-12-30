// Side missions: music, pictures, radio, the ring and the road show, and what it costs to be looked at. Eleven stories, September 1932 to March 1934.
// One chain of three about a singer and her name: Five Dollars a Side -> Nine Thousand Labels -> The Other Side of the Record. The other eight stand alone.
//
// Written for any crew of the ten playable characters. The lines of clyde and bonnie are shared out among whoever is playing; some of the ten have words of their own.
//
// Flags written here
//  show_ruth_contract | show_ruth_wax                       (Five Dollars a Side)
//  show_deacon_named | show_ruth_all                        (Nine Thousand Labels)
//  show_ruth_stays | show_ruth_goes | show_ruth_terms       (The Other Side of the Record)
//  show_picture_stopped | show_picture_filmed | show_picture_stolen   (It's Only a Picture)
//  show_under_died | show_under_fought                      (The Understudies)
//  show_box_equal | show_box_hers | show_box_gone           (The Woman in the Box)
//  show_river_plate | show_river_printed                    (Nobody's River)
//  show_hour_true | show_hour_lost                          (The Outlaw Hour)
//  show_auto_names | show_auto_refused | show_auto_signed   (Yours Truly)
//  show_hat_one | show_hat_all                              (The Same Hat)
//  show_carnival_paid | show_carnival_bannerman             (One Night Only)
import {LOC} from '../../data/locations.js';
import {IDS} from '../residents/_ids.js';
import {F,I,B as BK,R,RH,L as lines} from './_story_kit.js';

/*KIT*/
// ---- positions: measured by the story kit, written relative to the place, and saying what they mean (see side_law.js)
const r1=v=>Math.round(v*10)/10;
const rel=(id,p,x)=>({loc:id,dx:r1(p.x-LOC[id].x),dz:r1(p.z-LOC[id].z),...x});
const front=(id,right=0,out=3,x)=>rel(id,F(id,right,out),{side:'front',...x});
const inn=(id,right=0,out=0,x)=>rel(id,I(id,right,out),{side:'in',indoor:true,...x});
const back=(id,right=0,out=4,x)=>rel(id,BK(id,right,out),{side:'back',...x});
const road=(id,d=0,side=0)=>rel(id,R(id,d,side),{side:'road',snap:'road'});
const open=(loc,dx=0,dz=0,x)=>({loc,dx,dz,...x});
const roof=(id,r=0,o=0)=>rel(id,I(id,r,o),{layer:'roof'}),cellar=(id,r=0,o=0)=>rel(id,I(id,r,o),{layer:'cellar',indoor:true});
const drain=(id,dx=0,dz=0)=>open(id,dx,dz,{layer:'drain'});
// ---- people and things
const ped=(key,preset,name,at,behavior='idle',x={})=>({key,type:'ped',preset,name,at,behavior,faction:'civilian',...x});
const soul=(key,preset,name,at,behavior='idle',x={})=>ped(key,preset,name,at,behavior,{essential:true,...x});
const who=(id,at,x={})=>({key:id,type:'ped',resident:id,preset:IDS[id][1],name:IDS[id][0],at,behavior:'idle',faction:'civilian',essential:true,...x});
const foe=(key,name,at,weapon,x={})=>({key,type:'ped',preset:'gangster',name,at,behavior:'hostile',weapon,faction:'criminal',health:90,...x});
const cop=(key,name,at,x={})=>({key,type:'ped',preset:'deputy',name,at,behavior:'guard',weapon:'revolver',faction:'police',...x});
const car=(key,model,id,d=0,x={})=>({key,type:'vehicle',model,at:road(id,d,3),heading:RH(id,d),...x});
const thing=(key,at,label,item='registered_mail')=>({key,type:'pickup',item,at,label,quest:true});
const prop=(key,p,at)=>({key,type:'prop',prop:p,at});
// ---- words: the story kit's lines ("speaker: text", then "> nelson: other words" and so on). A line of clyde or bonnie may be said by anyone in the party,
// so every such line without words for "any" is marked as fit for all of them (docs/ARCHITECTURE.md, "Any crew").
const CREW=new Set(['clyde','bonnie']);
const L=s=>lines(s).map(l=>CREW.has(l[0])?[l[0],l[1],{any:true,...l[2]}]:l);
// ---- stages
const st=(type,objective,x={})=>{const s={type,...(objective?{objective}:{}),...x};if(typeof s.say==='string')s.say=L(s.say);return s};
const talk=(w,text,x={})=>({type:'dialogue',with:w,lines:L(text),...x});
const go=(at,radius,objective,x)=>st('goto',objective,{at,radius,...x});
const use=(at,prompt,objective,x)=>st('interact',objective,{...(typeof at==='string'&&at[0]==='@'?{key:at.slice(1)}:{at}),prompt,hold:2.5,...x});
const pick=(prompt,options,x)=>({type:'choice',prompt,options:options.map(([id,text,to,flags,rest])=>({id,text,...(to?{goto:to}:{}),effects:{...(flags?{flags:f(flags)}:{}),...rest}})),...x});
const f=s=>Object.fromEntries(s.split(' ').map(k=>[k,true]));
const lab=name=>({type:'label',name}),jump=(to,flag)=>({type:'jump',to,...(flag?{if:{flag}}:{})});
const end=(id,text,x)=>({type:'ending',id,text,...x});
// either: play one list when a flag is set, the other when it is not
let n=0;const either=(flag,yes,no=[])=>{const k='_e'+(++n);return[jump(k+'y',flag),...no,jump(k+'z'),lab(k+'y'),...yes,lab(k+'z')]};
const day=(y,m,d)=>Math.round((Date.UTC(y,m-1,d)-Date.UTC(1932,2,1))/864e5);
const MONTHS='January February March April May June July August September October November December'.split(' ');
const cp={checkpoint:true};
const cut=(title,shots,x={})=>({type:'cutscene',title,shots,...x});
/*KIT END*/
const mission=(key,title,[y,m,d],giver,at,blurb,{after,heatMax=2,flags,setup,...x},stages)=>({id:'sm_showbiz_'+key,title,kind:'side',theme:'showbiz',date:`${d} ${MONTHS[m-1]} ${y}`,
 giver:{name:IDS[giver][0],preset:IDS[giver][1],location:at,resident:giver},blurb,requires:{missions:after?['sm_showbiz_'+after]:[],flags:{},heatMax,afterDay:day(y,m,d)},
 setup:{...setup,...(day(y,m,d)>466?{limp:['bonnie']}:{})},...x,stages:stages.flat()});

// ============================================================ the blues singer, part one
const five=mission('five_dollars','Five Dollars a Side',[1932,9,12],'lila_fontaine','dallas_jazz',
 'There is a record in the window of every furniture store in Texas. The woman who made it washes sheets at the Adolphus Annex. She found out this morning, from the window.',{
 setup:{hour:18,weather:'clear'},
 rewards:{money:40,sympathy:5,fame:2,items:{phonograph_record:1,sheet_music:1},unlock:{flags:{show_five_done:true}}},
 medals:[{id:'tone',text:'Play it the way she wrote it: accuracy over 60%',test:'accuracy>60'},{id:'unseen',text:'The Annex never knew you were there',test:'stealth'}],
 news:{headline:'RECORDING MAN MISLAYS HIS LUGGAGE',body:'Mr. Carlisle Stroop of Regent Records, in Dallas to discover new talent, reports the loss of certain papers and materials from the Adolphus Annex. He describes them as worthless, and has offered a hundred dollars for them.'}},[
 talk('lila_fontaine',`lila_fontaine: Sit. Don't talk. Listen.
  Phonograph: (A woman's voice, low, and in no hurry.) "I hung out the sheets, and the sky came down..."
  bonnie: Who IS that?
  > any
  > st_clair: Who is that? I have heard it in Harlem. I have heard it through a wall, at four in the morning.
  > ma_barker: Well, I'll be. I've ironed to that.
  lila_fontaine: The label says "Miss Dolly Vane, the Trinity Weeper". There is no Dolly Vane. That is Ruthanne Poole. She's downstairs, with her sleeves up, folding our tablecloths. She walked past Levy's Furniture this morning, and she heard herself coming out of a cabinet.
  ruthanne: I made six of them. Two years ago, in a hotel room with mattresses up against the wall. Five dollars a side. The man said they never came out good.
  clyde: How many did it sell?
  > any
  > dillinger: How many did it sell? I like to know the size of a thing before I'm angry about it.
  ruthanne: The boy in the store said ninety thousand. I washed that boy's collar.`,{...cp,music:'speakeasy',spawn:[who('lila_fontaine',inn('dallas_jazz',1,1)),soul('ruthanne','woman_town','Ruthanne Poole',inn('dallas_jazz',-2,1))]}),
 go(front('dallas_pawn',3,3),7,'Upstairs over the pawn shop there is a lawyer. Take Ruthanne to see him',{...cp,spawn:[soul('baines','man_town','J. Whitfield Baines, attorney',front('dallas_pawn',2,2)),soul('ruthanne','woman_town','Ruthanne Poole',front('dallas_pawn',4,3))]}),
 talk('baines',`baines: J. Whitfield Baines. I practice law up those stairs, and I am not permitted to use the front stairs at the courthouse. So I have learned to be there early.
  baines: Miss Poole, did you sign a paper?
  ruthanne: He held it out. I read it. It said "all rights, for ever", so I gave it back to him, and I took the thirty dollars. I needed the thirty dollars.
  baines: You did not sign it. Mr. Stroop's office has written to me that you did, with a cross, "being unable to write".
  ruthanne: I taught SCHOOL.
  bonnie: Then he forged an X.
  > any
  > kelly: He forged an X? How do you get caught forging an X?
  > nelson: Guy can't even steal right. Where is he?
  baines: It is the laziest crime that I have ever seen, and it will stand up in any court in Texas, unless I have the thing itself in my hand. He is at the Annex tonight, in 610, recording. I did not say that. I was looking out of the window.`),
 use(back('dallas_jazz',2,4),'Ask Deacon Shaw about the music','Deacon Shaw writes out music for half of Deep Ellum. Ask if he wrote hers',{hold:2,spawn:[who('deacon_shaw',back('dallas_jazz',2,4))],
  say:`deacon_shaw: Sister Poole sang it, and I put it on the page. April, 1930. I wrote the date on. I have dated everything since 1922.
  clyde: What happened in 1922?
  > any
  deacon_shaw: I sold one. Nine dollars. You would know it. You have very likely danced to it. ...Take the page, brother, sister. I will go on with my reed.`,onDone:{flags:f('show_ruth_page')}}),
 pick('Room 610 has mattresses against the walls, a man with a machine, and a guard on the stairs who likes music.',[
  ['band','Go in by the front of the act. He is short of a saxophone.','band'],
  ['laundry','Go in with the laundry. Ruthanne has the keys to every linen closet in the building.','laundry']],cp),
 lab('band'),
 st('minigame','Play for Mr. Stroop\'s machine while the others look around',{game:'sax',opts:{song:'sheets_and_sky',tempo:66},hour:21,music:null,spawn:[soul('stroop','banker','Mr. Carlisle Stroop',inn('dallas_hotel',2,-2,{level:'top'}),'work')],
  say:`stroop: Marvelous. So RAW. Do you read? No, of course you don't. It's five dollars a side, and you sign here.
  bonnie: Can we hear it back?
  > any
  stroop: Oh, they never come out good.`}),
 jump('room'),
 lab('laundry'),
 st('sneak','Up the back stairs, behind a cart of sheets',{at:inn('dallas_hotel',3,-3,{level:'top'}),radius:4,detectors:['stair_a','stair_b'],hour:21,music:'tension',
  spawn:[soul('stroop','banker','Mr. Carlisle Stroop',inn('dallas_hotel',2,-2,{level:'top'}),'work'),cop('stair_a','Stroop\'s man',inn('dallas_hotel',0,1,{level:'top'}),{preset:'gangster',faction:'guard'}),cop('stair_b','Hotel detective',inn('dallas_hotel',-3,2),{preset:'guard',faction:'guard'})],
  say:`ruthanne: Push it like you're tired. Nobody ever looked at a tired woman with a cart.
  > any: Push it like you're tired. Nobody in this building ever looked at anybody who was tired.`}),
 lab('room'),
 st('minigame','Open the trunk under the bed',{game:'lockpick',opts:{difficulty:2,label:'Regent Records, sample trunk'},...cp}),
 pick('Two things in the trunk, and boots on the stairs. The contract, with its lazy X. And six wax masters in a felt box, heavy as a child. There is time to carry one.',[
  ['paper','The contract. It proves that he lied.','paper','show_ruth_contract',{sympathy:2}],
  ['wax','The wax. That is her voice in there, and no more can be pressed without it.','wax','show_ruth_wax',{sympathy:2}]],{timeLimit:25}),
 lab('paper'),
 st('escape','Get the contract out of the Annex, and lose whoever follows',{heatBelow:1,heat:1.5,music:'chase'}),
 jump('home'),
 lab('wax'),
 st('deliver','Six records made of wax, on a warm night. Drive to the Jazz Hall as if they were eggs',{item:'wax_box',at:'dallas_jazz',timeLimit:240,music:'chase',spawn:[thing('wax_box',inn('dallas_hotel',2,-3,{level:'top'}),'Six wax masters')],
  say:`clyde: What happens if they get hot?
  > any
  bonnie: Then she never made them.
  > any
  > if party 2`}),
 lab('home'),
 talk('ruthanne',`stroop: (By telephone.) Whoever has my property. I am a reasonable man. Five hundred dollars. To the girl. Cash.
  lila_fontaine: It's for you, Ruthanne.
  ruthanne: Mr. Stroop? This is Dolly Vane. ...No, sir. You never did hear me. You had the machine on. Good night.
  ruthanne: Five hundred dollars. I believe I'm going to be sick. Did I say it right?
  bonnie: You said it beautifully.
  > any: You said it just right.
  > nelson: You hung up on five hundred bucks. I'd like you to meet some people.
  > floyd: Ma'am, I've heard sermons that weren't said that well.`,{...cp,spawn:[who('lila_fontaine',inn('dallas_jazz',1,1)),soul('ruthanne','woman_town','Ruthanne Poole',inn('dallas_jazz',-2,1)),soul('stroop','banker','Mr. Carlisle Stroop',inn('dallas_hotel',2,-2,{level:'top'}))]}),
 ...either('show_ruth_contract',[end('paper','Attorney Baines has the contract in a tin box, beside a page of music with a date on it. He goes and looks at the X most mornings. He says that it improves his coffee.')],
  [end('wax','The masters are in the ice house behind the Jazz Hall, between the butter and the beer. Regent can sell the records it has. It can never make another one.')])]);

// ============================================================ part two
const labels=mission('labels','Nine Thousand Labels',[1932,12,19],'deacon_shaw','dallas_jazz',
 'Regent Records has nine thousand copies of Dolly Vane in a warehouse, waiting for the Christmas train. Deep Ellum has until morning, a printing press, and four gallons of paste.',{after:'five_dollars',
 setup:{hour:20,weather:'cloudy'},
 rewards:{money:60,sympathy:7,fame:3,items:{phonograph_record:2},unlock:{flags:{show_labels_done:true}}},
 medals:[{id:'dawn',text:'Beat the milk: under 15 minutes',test:'time<900'},{id:'truck',text:'Shellac breaks. Truck above 70%',test:'vehicleHealth>70'}],
 news:{headline:'WHO IS RUTHANNE POOLE?',body:'Purchasers of a popular phonograph record were surprised on Christmas morning to find that it is not by Miss Dolly Vane, whose name was on the poster, but by Miss Ruthanne Poole, whose name is on the record. Regent Records blames a printer. No printer has come forward. Several have bragged.'}},[
 talk('deacon_shaw',`deacon_shaw: Peace, everybody. Wipe your feet, this is a print shop until six in the morning.
  baines: The judge will hear Miss Poole's case in June. The records go out tonight. By June nobody will care who she is.
  sylvester: Poole Printing. I'm her brother. I print church fans. I've got nine thousand labels, gold on blue, and I spelled her name right, because I've had practice.
  clyde: And you want to paste them on. All nine thousand. By morning.
  > any
  > ma_barker: Nine thousand. By morning. Well, who's cooking?
  > kelly: Nine THOUSAND? I thought this was a robbery.
  deacon_shaw: There are sixty people in this street with their sleeves rolled up. What we do not have is the records. Those are in the Regent warehouse behind the market, with a watchman and a truck.
  ruthanne: Then you put them BACK. That's the part I like.`,{...cp,music:'speakeasy',spawn:[who('deacon_shaw',inn('dallas_jazz',1,1)),soul('ruthanne','woman_town','Ruthanne Poole',inn('dallas_jazz',-2,1)),soul('baines','man_town','J. Whitfield Baines, attorney',inn('dallas_jazz',3,0)),soul('sylvester','worker','Sylvester Poole',inn('dallas_jazz',-4,0))]}),
 st('sneak','Get to the Regent truck behind the Farmers Market',{at:open('dallas_market',22,10),radius:5,detectors:['wm_a','wm_b'],...cp,music:'tension',spawn:[cop('wm_a','Regent watchman',open('dallas_market',14,-6),{preset:'guard',faction:'guard',weapon:'bat'}),cop('wm_b','Regent watchman',open('dallas_market',30,18),{preset:'guard',faction:'guard',weapon:'bat'}),car('regent','truck_flatbed','dallas_market',22,{color:0x6b1f2a})]}),
 st('steal','Borrow nine thousand records',{vehicle:'regent',say:`bonnie: "Fragile." It says it on every side.
  > any
  clyde: So's the axle.
  > any
  > if party 2`}),
 st('deliver','Bring the truck to the back of the Jazz Hall. It is shellac. It hates a pothole',{vehicle:'regent',at:back('dallas_jazz',0,8),...cp,failIf:[{vehicleDestroyed:'regent'}]}),
 use(back('dallas_jazz',3,5),'Take a crate to the barbershop chairs','Share out the crates: some to the barbershop, some to the bandstand, some to the kitchen',{hold:5,hour:23,music:'speakeasy',spawn:[ped('pasters','woman_town','Neighbor with a brush',inn('dallas_jazz',0,2),'work',{count:7,spread:5}),who('moses_tate',inn('dallas_jazz',4,2)),who('bessie_tate',inn('dallas_jazz',-4,3))],
  say:`bessie_tate: Brush, slap, smooth, pass! Lonnie Tate, that one's upside down!
  moses_tate: I have shaved faster than this.
  ruthanne: I keep reading it. I've read it four hundred times. It's still me.`}),
 st('minigame','Keep the whole room pasting in time',{game:'sax',opts:{song:'sheets_and_sky',tempo:120,label:'Sheets and Sky, at double time'}}),
 talk('deacon_shaw',`sylvester: This last crate's a different number. "Magnolia Rag. Words and music by Carlisle Stroop."
  deacon_shaw: ...Let me see that.
  deacon_shaw: Bar nine. There is a mistake in bar nine. I put my finger down wrong in 1922, and I liked it, and I left it in.
  moses_tate: Deacon. You never told me that it was THAT one.
  deacon_shaw: Everybody was so fond of it.`,{...cp,music:'sorrow'}),
 pick('It is ten to five. The press is still warm. Two crates of Ruthanne\'s are not done yet, and there is a crate of the Deacon\'s that nobody has any labels for.',[
  ['deacon','Reset the type. "Magnolia Rag, by Deacon Shaw." The train may have to wait.','deacon','show_deacon_named',{sympathy:3,opinions:{deacon_shaw:35}}],
  ['finish','Finish Ruthanne\'s. The Deacon says so himself.','finish','show_ruth_all',{sympathy:1,opinions:{deacon_shaw:10}}]]),
 lab('deacon'),
 use(inn('dallas_jazz',-4,0),'Set the type, backwards, by candle','Print five hundred for the Deacon',{hold:5,say:`sylvester: How do you want it, Deacon? "Mister Shaw"?
  deacon_shaw: Put "R. Shaw". My mother would want to see the R.`}),
 st('race','You are late. Get the truck back to the market before the train crew arrives',{checkpoints:[road('dallas_pawn'),road('dallas_hotel'),road('dallas_market',22)],laps:1,rivals:[],timeLimit:150,...cp,music:'chase',spawn:[car('regent','truck_flatbed','dallas_jazz',10,{color:0x6b1f2a})]}),
 jump('back'),
 lab('finish'),
 st('deliver','Put the truck back exactly where it was',{vehicle:'regent',at:road('dallas_market',22),...cp}),
 lab('back'),
 st('hold_up','The watchman is awake, and he has a record in his hand',{key:'wm_a',spawn:[cop('wm_a','Regent watchman',open('dallas_market',18,10),{preset:'guard',faction:'guard',weapon:'bat',essential:true})],
  say:`wm_a: You brought it BACK? I been sitting here two hours, wondering what I'd say.
  bonnie: Say that you never slept.
  > any
  > st_clair: You will say that you never slept. You will say it with this ten dollars in your pocket.
  wm_a: Ruthanne Poole. Huh. She does my mother's sheets. She SING?`}),
 st('wait','Watch the train crew load nine thousand records',{seconds:7,hour:6,say:`ruthanne: There I go.
  clyde: Where to?
  > any
  ruthanne: Tulsa. Memphis. St. Louis. It says so on the crates. I never been past Waco.`}),
 ...either('show_deacon_named',[end('deacon','In January a letter came from a bandleader in St. Louis, to "R. Shaw, Esq." It asked if bar nine was a misprint. Deacon Shaw has had it framed.')],
  [end('finish','Every one of the nine thousand has her name on it. Deacon Shaw kept one of the other kind. He has not corrected it. He says that he knows who is playing.')])]);

// ============================================================ part three
const side=mission('other_side','The Other Side of the Record',[1933,3,18],'lila_fontaine','dallas_jazz',
 'Tonight Ruthanne Poole sings live, from Dallas, to half the country. There is a rope down the middle of the hall, and she has just seen which side her mother is on.',{after:'labels',
 setup:{hour:18.5,weather:'clear'},
 rewards:{money:100,sympathy:8,fame:6,items:{harmonica:1},unlock:{flags:{show_side_done:true}}},
 medals:[{id:'air',text:'On the air on time: under 16 minutes',test:'time<960'},{id:'peace',text:'Nobody is hurt at a party: no killing',test:'noKills'}],
 news:{headline:'BROADCAST COMES FROM WRONG ADDRESS',body:'Station WDT regrets that its Saturday concert did not come from the Elm Street Jazz Hall as announced, but from a place that is not on the map and has no license. The station has received four thousand letters. It regrets it less than it did.'}},[
 talk('ruthanne',`lila_fontaine: She won't come out of the dressing room. Forty minutes to the broadcast. The hall's sold. Both sides.
  ruthanne: Both sides of WHAT? I walked out there. There's a rope. My mother is standing up behind it, next to the kitchen, in her good hat. And there's four rows of empty chairs in front.
  Hall manager: It's the ordinance! It's for the RADIO people! It's only a rope!
  ruthanne: Then I'm only sick. Tell them that I've lost my voice. Tell them Dolly Vane can do it.
  bonnie: Where would you sing, if you could sing anywhere?
  > any
  > floyd: Miss Ruthanne, where'd you sing if it was only up to you?
  ruthanne: ...Pearl's. Where there's no rope, because there's no room for one.
  lila_fontaine: Pearl's is an hour south, in a field. It hasn't got a telephone. It's barely got a door.
  ruthanne: You asked me.`,{...cp,spawn:[who('lila_fontaine',inn('dallas_jazz',1,1)),soul('ruthanne','woman_town','Ruthanne Poole',inn('dallas_jazz',-3,-2))]}),
 st('collect','Split up. The radio men need their microphone, their amplifier and half a mile of wire. Take them',{keys:['mic','amp','wire'],...cp,spawn:[thing('mic',inn('dallas_jazz',0,-3),'WDT microphone'),thing('amp',roof('dallas_hotel',-2,1),'Remote amplifier, WDT'),thing('wire',back('dallas_garage',3,4),'Drum of telephone wire')],
  say:`clyde: How does it get from a field to New York?
  > any
  bonnie: Down a telephone line. So we need to find a telephone line, and be rude to it.
  > any
  > kelly: Telephone line. You climb the pole, you cut in, and you try not to fry. I know a guy who fried.`}),
 st('enter','Get Ruthanne, her mother and the band into the bus outside',{vehicle:'bus',spawn:[car('bus','bus','dallas_jazz',14),ped('mother','woman_town','Mrs. Poole',front('dallas_jazz',4,4),'follow',{essential:true}),who('deacon_shaw',front('dallas_jazz',6,4))]}),
 st('deliver','Drive south to Pearl\'s. Everybody on Elm Street has got into something and is following you',{vehicle:'bus',at:'juke_joint',timeLimit:330,...cp,music:'speakeasy',failIf:[{vehicleDestroyed:'bus'}],spawn:[who('pearl_washington',front('juke_joint',1,3))],
  say:`deacon_shaw: Sister, there are sixty automobiles behind us.
  ruthanne: Which side of the road are they on?
  deacon_shaw: ...All of it.`}),
 talk('pearl_washington',`pearl_washington: No. How many? NO. I've got one ham!
  lila_fontaine: Hello, Pearl.
  pearl_washington: Don't you hello me in that dress. Get in here and move a table.
  Mr. Stroop: Good evening. I have a court order. Miss Poole's voice belongs to Regent Records, in all territories, and that includes this field.
  pearl_washington: Does it? Does it say anything there about my shotgun?`,cp),
 use(open('juke_joint',46,-20),'Climb the pole and splice the line','One of you up the telephone pole. One of you hold the lamp',{hold:6,...cp,say:`Operator: Number, please? ...Why are you upside down?
  bonnie: Honey, get me WDT in Dallas, and then go and turn your radio on.
  > any: Miss, get me WDT in Dallas, and then go and turn your radio on.
  > nelson: Never mind where I am. Get me WDT.`}),
 st('defend','She is on the air. Keep Stroop\'s men off that wire until the end of the song',{at:open('juke_joint',46,-20),seconds:75,music:'speakeasy',
  waves:[{delay:5,spawn:[foe('cut_a','Stroop\'s man',open('juke_joint',74,-30),'bat'),foe('cut_b','Stroop\'s man',open('juke_joint',70,-6),'fists')]},{delay:40,spawn:[foe('cut_c','Stroop\'s man',open('juke_joint',60,-50),'bat'),foe('cut_d','Stroop\'s man',open('juke_joint',80,-16),'revolver')]}],
  say:`ruthanne: This is Ruthanne Poole. I'm at a friend's house. "I hung out the sheets, and the sky came down..."`}),
 cut('The other side',[{cam:{at:{spawn:'ruthanne2'},from:[1.6,1.6,2.6],look:{spawn:'ruthanne2'},fov:32,move:[-0.4,0,0]},dur:6,lines:L(`ruthanne2: I've got one more. It isn't on any record. It's for whoever is standing up.`)},
  {cam:{at:{spawn:'pearl_washington'},from:[-2.2,1.7,3],look:{spawn:'pearl_washington'},fov:36},dur:6,lines:L(`pearl_washington: Look at that. That's a banker, dancing with my cook. He doesn't even know that he's doing it.`)}],
  {...cp,spawn:[soul('ruthanne2','woman_town','Ruthanne Poole',inn('juke_joint',0,-1)),who('pearl_washington',inn('juke_joint',2,1))]}),
 talk('ruthanne2',`ruthanne2: New York rang. Upside down, up that pole. They want me for forty cities. They'd put my name on the train.
  ruthanne2: They'd want me to sing for the front half in all forty. You're famous. I don't know who else to ask. What's it LIKE?`,{music:'sorrow'}),
 pick('She has her good shoes in her hand. She means it.',[
  ['truth','"Everybody knows your face, and nobody asks how you are. You can\'t go home by the front door."','truth','show_ruth_stays',{sympathy:2}],
  ['go','"It\'s loud, and it goes by fast. But they\'d have to print your name. Every night. In forty cities."','go','show_ruth_goes',{sympathy:2}],
  ['ask','"Don\'t ask us. We never got to choose the song."','ask','show_ruth_terms',{sympathy:3}]]),
 lab('truth'),end('truth','She stayed. She teaches school again, in the mornings, and she sings at Pearl\'s on Saturdays. People drive from Memphis. There is still no room for a rope.'),jump('done'),
 lab('go'),end('go','She went. She wrote to Pearl from every one of the forty. The first few letters are long. The last one says, "They spelled it right again. I am so tired. How is the ham?"'),jump('done'),
 lab('ask'),end('ask','She wrote out four terms on the back of a church fan, and Attorney Baines sent them to New York. The third was "No rope." New York took five weeks to answer. She sang in eleven cities. In those eleven, there was no rope.'),
 lab('done')]);

// ============================================================ the film crew
const picture=mission('picture','It\'s Only a Picture',[1932,10,20],'dixie_rowe','kilgore_saloon',
 'Everybody in Kilgore has been told that if they hear shooting on Thursday, it is only a picture. There will be cameras. The bank guards have been given blanks.',{
 setup:{hour:9,weather:'clear'},
 rewards:{money:120,sympathy:2,fame:7,items:{camera_film:2,movie_magazine:1},unlock:{flags:{show_picture_done:true}}},
 medals:[{id:'cut',text:'One take: under 14 minutes',test:'time<840'},{id:'extras',text:'Nobody in the crowd scene dies: no killing',test:'noKills'}],
 epilogue:'The Kilgore Drillers Bank has a sign in the window now. It says NO PICTURES.'},[
 talk('dixie_rowe',`dixie_rowe: Honey, look at my FACE. I'm in the pictures. I scream at eleven, and I faint at five past.
  dixie_rowe: "Oil and Bullets." They're shooting it at the bank, today. Bandits run in, bandits run out. The sheriff's keeping the street clear for them, and he's bought a hat.
  clyde: Bandits.
  > any
  > nelson: Bandits. They paying somebody ELSE to do that?
  dixie_rowe: They're two short. Five dollars a day. I said I knew some folks with the right sort of look.
  bonnie: What sort of look?
  > any
  > st_clair: And what sort of look, precisely, is that?
  dixie_rowe: Well. Like you're listening for something.`,{...cp,spawn:[who('dixie_rowe',front('kilgore_saloon',2,3))]}),
 go(front('kilgore_bank',0,12),10,'Report to the director outside the Kilgore Drillers Bank',{...cp,spawn:[soul('orr','man_town','Maximilian Orr, director',front('kilgore_bank',3,10),'work'),soul('heavy','gangster','First Bandit',front('kilgore_bank',-3,11)),prop('tripod','crate',front('kilgore_bank',5,12)),ped('crowd','woman_town','Kilgore resident',front('kilgore_bank',12,14),'idle',{count:6,spread:6}),cop('bguard','Bank guard',front('kilgore_bank',1,2),{preset:'guard',faction:'guard',essential:true}),who('dixie_rowe',front('kilgore_bank',7,10))]}),
 talk('orr',`orr: The new bandits! Let me look. Hm. No. Too soft around the eyes. Can you SNARL?
  clyde: What for?
  > any
  > nelson: You want to see me snarl?
  > ma_barker: Young man, I have raised four boys. I do not snarl. I look.
  orr: Never mind. You stand by the door. You hold this, and you do nothing. The other four know their business.
  bguard: They gave me special bullets! They go bang, but nothing comes out!
  bonnie: Who gave you those?
  > any
  bguard: The picture people. They collected up all the real ones. For safety.`),
 st('minigame','Rehearsal. Mr. Orr would like to see you shoot at some bottles',{game:'shooting_gallery',opts:{difficulty:1,label:'Look dangerous'},say:`orr: No, no. You are HITTING them. It looks rehearsed.`}),
 st('collect','There is something the matter with this picture. Have a look round, one each: the camera, the van, the script',{keys:['reel','bags','script'],...cp,spawn:[thing('reel',front('kilgore_bank',5,12),'Film magazine, empty'),thing('bags',back('kilgore_bank',3,5),'Twelve mail sacks, folded'),thing('script',front('kilgore_bank',-5,12),'"Oil and Bullets", 1 page')],
  say:`bonnie: The script's one page. "They go in. They come out. Drive east."
  > any
  clyde: There's no film in that camera.
  > any
  > dillinger: There's no film in that camera. Oh, that's good. Oh, I wish I'd thought of that.
  bonnie: There's a real vault in that bank.
  > any`}),
 cut('Scene one, take one',[{cam:{at:{spawn:'orr'},from:[2,1.7,3.4],look:{spawn:'orr'},fov:36},dur:6,lines:L(`orr: Quiet, please, for the ART! Sheriff, a little to the left. Lovely hat. And... ACTION!`)},
  {cam:{at:{spawn:'heavy'},from:[-2,1.5,4],look:{spawn:'heavy'},fov:40,move:[0.6,0,-0.4]},dur:5,lines:L(`heavy: This is a stick-up! ...This is REALLY a stick-up, lady. Could you hurry?
   Bank teller: Ooh! Isn't he good!`)}]),
 pick('Four men are emptying a real vault. The town is applauding. The sheriff is holding the door for them.',[
  ['stop','Stop them. Those are oil hands\' wages.','stop','show_picture_stopped',{sympathy:5}],
  ['steal','Let them carry it all the way out to the van. Then take the van.','steal','show_picture_stolen',{sympathy:-3}],
  ['film','Dixie\'s photographer friend has a real camera, with film in it. Make it a real picture.','film','show_picture_filmed',{sympathy:3,fame:4}]],cp),
 lab('stop'),
 st('eliminate','Bring the bandits down. The guards only have blanks, so it is you or nobody',{keys:['band_0','band_1','band_2'],heat:1,music:'shootout',spawn:[foe('band','Bandit',front('kilgore_bank',0,6),'revolver',{count:3,spread:5})],
  say:`Kilgore resident: Look at that! You'd think it was REAL!
  dixie_rowe: AAAAAAH! ...Was that at eleven?`}),
 jump('orr'),
 lab('film'),
 st('photograph','Get all four of them in one frame, with the money, and their faces showing',{key:'heavy',say:`bonnie: Hold it up a little! Chins to me! Wonderful!
  > any
  > kelly: Hold it up! Bigger! Show me the money! That's the one!
  heavy: Who's the... that one's got FILM in it.`}),
 st('eliminate','They would like the camera back. Hang on to it',{keys:['band_0','band_1'],heat:1,music:'shootout',spawn:[foe('band','Bandit',front('kilgore_bank',0,8),'bat',{count:2,spread:5})]}),
 lab('orr'),
 st('chase','Mr. Orr has left the picture. He is driving east with the first four sacks',{key:'van',distance:12,path:[road('kilgore_bank',70),'kilgore_field','shreveport_docks'],...cp,music:'chase',failIf:[{dead:'orr_d'}],spawn:[soul('orr_d','man_town','Maximilian Orr, director',road('kilgore_bank',30),'drive'),car('van','truck_mail','kilgore_bank',30,{driver:'orr_d'})]}),
 st('hold_up','Cut',{key:'orr_d',say:`orr_d: You were MARVELOUS. Both of you. All of you. I would like to talk about a contract.
  clyde: Is there really a picture?
  > any
  orr_d: There was going to be! I had the script, I had the coat, and nobody would give me a camera! Then I thought, well. What does one need the camera FOR?`}),
 st('deliver','Take the wages back to the Drillers Bank',{vehicle:'van',at:'kilgore_bank',say:`Kilgore resident: They do it again BACKWARDS?`}),
 ...either('show_picture_filmed',[end('film','"The Kilgore Job", nine minutes, silent, played the Boomtown Dance Hall for three weeks. Everybody in town is in it. Dixie Rowe screams at eleven, and faints at five past. She is the only one who knew her lines.')],
  [end('stop','The sheriff was photographed with his new hat on, holding the door. Dixie Rowe got her five dollars. She says that it is the best-paid scream she ever did, and the only one that she meant.')]),
 jump('done'),
 lab('steal'),
 st('steal','Mr. Orr has very kindly loaded the van. Take it',{vehicle:'van',spawn:[car('van','truck_mail','kilgore_bank',30)],onDone:{money:900,heat:2.5}}),
 st('escape','The sheriff has begun to wonder about the ending',{heatBelow:1,music:'chase',say:`orr: That is MY van! I stole that!
  bonnie: Drive east. It's in the script.
  > any`}),
 end('steal','Forty oil hands were paid nine days late. Nobody in Kilgore has been able to describe the robbers. All that they remember is how natural they were.'),
 lab('done')]);

// ============================================================ impostors
const under=mission('understudies','The Understudies',[1933,11,4],'nora_lyle','drive_diner',
 'You had lunch at the Sixty-Six Diner yesterday. You left a five-dollar tip, and you dried the dishes. Nora Lyle would like to know who you are today.',{
 setup:{hour:12,weather:'clear'},heatMax:3,
 rewards:{money:60,sympathy:4,fame:5,items:{grease_paint:1,false_moustache:1},unlock:{flags:{show_under_done:true}}},
 medals:[{id:'cast',text:'The whole company takes a bow: no killing',test:'noKills'},{id:'show',text:'Curtain up in 15 minutes',test:'time<900'}],
 epilogue:'The Dove Players still have the false moustache. It is under glass, with a card. The card says "Authentic".'},[
 talk('nora_lyle',`nora_lyle: Coffee is a nickel. You had two yesterday, and you sang.
  clyde: We weren't in here yesterday.
  > any: I wasn't in here yesterday.
  nora_lyle: No. I can see that now. They were better dressed. They said they were you, and they held up the salesman in the end booth, and gave half of it to Dot for her teeth. Then they dried up. They've done four counties like that.
  bonnie: Somebody's going around being us?
  > any: Somebody's going around being me?
  > nelson: Somebody's going around being ME? And he's NICE?
  > st_clair: Somebody has been going about as me. And tipping. I shall need to sit down.
  nora_lyle: They're a good deal more popular than you are. They left a playbill. I expect that they do it without thinking.`,{...cp,spawn:[who('nora_lyle',inn('drive_diner',0,-1))]}),
 st('collect','Look over the end booth',{keys:['playbill'],spawn:[thing('playbill',inn('drive_diner',4,1),'Playbill: the Dove Players, in "Her Honor at Stake"')],say:`bonnie: "The Dove Players. Fourteen artistes. Closed." There's a tour on the back. The last stop's the fairground.
  > any`}),
 go(open('kansas_racetrack',40,28),12,'Find the Dove Players at the County Fairground',{...cp,spawn:[who('roscoe_finn',open('kansas_racetrack',34,22)),soul('percy','man_town','Mr. Percival Dove',open('kansas_racetrack',44,34)),soul('marguerite','woman_town','Mrs. Marguerite Dove',open('kansas_racetrack',47,34)),ped('troupe','man_town','Dove Player',open('kansas_racetrack',50,40),'sit',{count:5,spread:5})],
  say:`roscoe_finn: Outlaws, outlaws, a dime to see... Oh. You're the OTHER ones. Round the back. Don't scare them, they owe me rent.`}),
 cut('Notices',[{cam:{at:{spawn:'percy'},from:[1.6,1.6,3],look:{spawn:'percy'},fov:36},dur:6,lines:L(`percy: "Reach for the sky, friend. We only rob the rich." Is that too much? Marguerite, was that too much?`)},
  {cam:{at:{spawn:'marguerite'},from:[-1.6,1.6,3],look:{spawn:'marguerite'},fov:36},dur:6,lines:L(`marguerite: Percival. Don't turn round. I believe we have the authors in tonight.`)}]),
 talk('percy',`percy: We can explain! We had fourteen artistes in Tulsa, and the theater was turned into a bank. And then the bank closed!
  marguerite: We had not eaten since Sunday. Percival had a toy pistol, from the melodrama. He put it on a counter merely to look for his handkerchief. The man gave us forty dollars.
  percy: He asked if we were... you. And I have never in my life corrected an audience.
  clyde: Do I walk like that?
  > any
  > ma_barker: Is that meant to be me? I have never carried a tommy gun in my life. It's a pocketbook.
  > kelly: You hold it wrong. No, no, up here. Look, I'll show you.
  marguerite: You drag the left foot when you are thinking, dear. Everybody does something. We were so careful to get you RIGHT.
  > any: Everybody does something when they're thinking, dear. We were so careful to get you RIGHT.`,cp),
 talk('roscoe_finn',`roscoe_finn: Folks? There's a man at my gate, name of Grady Pruett, with a rifle and a hearse. He's been following "you" for four counties. He says he likes the ones that sing. He says they're easy.
  percy: He means... but we have only got the toy one.
  bonnie: They'll be killed. For being us.
  > any: They'll be killed. For a bit of acting.`,{music:'tension'}),
 pick('Fourteen actors, one toy pistol, and a man with a hearse. He wants to see you dead. So do a good many people.',[
  ['die','Then let him. Give the Dove Players the best death scene in Oklahoma.','die','show_under_died',{sympathy:2}],
  ['fight','Send the actors out by the back. You will play yourselves.','fight','show_under_fought',{sympathy:1}]],cp),
 lab('die'),
 use('@marguerite','Rehearse dying','Blanks, red paint, and a lesson from Mrs. Dove. Everybody takes a turn',{hold:5,music:'town',say:`marguerite: No, no. You do not CLUTCH. One is surprised. One thinks of something one had meant to say. Then one's knees go.
  clyde: That's about right, as a matter of fact.
  > any
  marguerite: ...I am sorry, dear. I forget that you've seen it from the other side.`}),
 st('minigame','Learn your last words',{game:'poem',opts:{difficulty:2,label:'"Tell my mother that I..."'}}),
 st('survive','Curtain. Stand on the grandstand roof in front of six hundred people, and be shot',{seconds:30,at:open('kansas_racetrack',10,-20,{layer:'roof'}),music:'shootout',disarm:true,spawn:[soul('grady','drifter','Grady Pruett',open('kansas_racetrack',30,10),'guard',{weapon:'rifle'})],
  say:`percy: You'll never take us, you cur!
  grady: Hold still, will you? You're MOVING.
  marguerite: Percival! Tell them... that the end of act two... was mine...`}),
 st('rescue','That one was not a blank. Get Percival Dove off the roof',{key:'percy',at:open('kansas_racetrack',44,40),failIf:[{dead:'percy'}],...cp,say:`percy: It's my arm. It really hurts! Marguerite, it's quite DIFFERENT!
  marguerite: Don't you dare come out of character.`}),
 st('deliver','Drive the deceased away in Mr. Pruett\'s own hearse, slowly, with your hats off',{vehicle:'hearse',at:'drive_diner',spawn:[car('hearse','hearse','kansas_racetrack',10)],music:'sorrow',onDone:{heat:-3}}),
 end('die','For nine days, everybody believed it. Nobody looked twice at anybody. The papers were kind, the flowers were real, and a man in Tulsa sold the coat. It was the best nine days you had had in years. You read your own notices at breakfast.'),
 jump('done'),
 lab('fight'),
 st('escort','Get the company into their truck, behind the stables',{key:'percy',at:open('kansas_racetrack',70,44),say:`percy: Break a leg! That is to say... do not. Please.`}),
 st('eliminate','Mr. Pruett has brought friends',{keys:['grady_a','grady_b','grady_c'],...cp,music:'shootout',spawn:[foe('grady_a','Grady Pruett',open('kansas_racetrack',10,30),'rifle',{health:130}),foe('grady_b','Pruett\'s cousin',open('kansas_racetrack',0,36),'shotgun'),foe('grady_c','Pruett\'s cousin',open('kansas_racetrack',18,40),'revolver')]}),
 talk('marguerite',`marguerite: We saw it, from the truck. It was not at all how we did it.
  bonnie: How did you do it?
  > any
  marguerite: We used to give them time to say something.`,{music:'sorrow'}),
 end('fight','The Dove Players went back to melodrama. "The Bandit\'s Bride" opened in Enid to good houses. In the last act the outlaw is forgiven. Mr. Dove was asked if he had based it on anybody, and he said no.'),
 lab('done')]);

// ============================================================ a stage magician
const box=mission('box','The Woman in the Box',[1932,12,3],'hazel_quinn','dallas_theatre',
 'On Saturday the Great Orsini made his assistant vanish in front of nine hundred people. They clapped for nine minutes. He has still not been able to get her back.',{
 setup:{hour:19,weather:'rain'},
 rewards:{money:90,sympathy:4,fame:4,items:{playing_cards:1,handcuffs:1},unlock:{flags:{show_box_done:true}}},
 medals:[{id:'trick',text:'A trick is not a crime: no killing',test:'noKills'},{id:'neat',text:'Come out of the box without a mark',test:'noDamage'}],
 epilogue:'Hazel Quinn plays da da da DUM a shade slower these days. She says that it gives a person time to decide.'},[
 talk('hazel_quinn',`hazel_quinn: The picture's rotten this week, so they've put a magician on between the reels. I play for him. Da da da DUM, and she's in the box. Da da da DUM, and she's gone. Only, on Saturday, she was GONE.
  bonnie: Isn't that the trick?
  > any
  hazel_quinn: She's supposed to come BACK. She's meant to walk in from the lobby, in the other dress. He stood there with his arm out for nine minutes. He got a standing ovation. Then he came off, and was sick in my piano.
  hazel_quinn: Lottie Bascombe. She was nice to me. Captain Teller says there's a body, and he only wants somewhere to look for it. Orsini's on in an hour, and he's got nobody to saw.`,{...cp,spawn:[who('hazel_quinn',front('dallas_theatre',2,3))]}),
 go(inn('dallas_theatre',0,-4),5,'Go backstage and look at the box',{...cp,spawn:[soul('orsini','man_town','The Great Orsini',inn('dallas_theatre',2,-5)),soul('stage','worker','Pike Mulvey, stagehand',inn('dallas_theatre',-4,-5),'work'),prop('cabinet','crate',inn('dallas_theatre',0,-6)),thing('dress',cellar('dallas_theatre',1,-5),'The other dress, pressed, on a hanger'),thing('notebook',cellar('dallas_theatre',-2,-4),'A notebook of drawings. Every trick in the act'),thing('stub',inn('dallas_theatre',6,4),'Ticket stub, row F, Tuesday')]}),
 talk('orsini',`orsini: I am Orsini. I have vanished an elephant, in Lisbon. ...That is not so. I have never been to Lisbon. My name is Otis Orr, and I do not know how the box WORKS.
  clyde: It's your act.
  > any
  > dillinger: Hold on. It's your box, and you don't know how to get out of it? Friend, that's jail.
  orsini: She builds them! She tells me where to stand! I wave! I have been waving for eleven years!
  stage: And hollering at her. Tell them that, too. "Clumsy," he called her, Saturday, in front of the band.`),
 st('collect','Down through the trap. Search below the stage, and the empty seats',{keys:['dress','notebook','stub'],music:'tension',say:`bonnie: She's hung the dress up. She pressed it first. You don't press a dress if somebody's dragging you.
  > any
  clyde: These drawings are hers. Every trick. They're signed L.B., with the dates.
  > any
  bonnie: And the cellar grating's been oiled, from this side. It goes to the storm drain.
  > any
  > if party 2`}),
 pick('A pressed dress. An oiled grating. A notebook of tricks, and a ticket stub from Tuesday, after she had vanished. What became of Lottie Bascombe?',[
  ['orsini','Orsini did away with her. He shouted at her, and he cannot say where she is.','orsini','show_box_accused',{sympathy:-2}],
  ['stage','Mulvey, the stagehand. He knows the cellar, and he hates Orsini.','stage'],
  ['walked','Nobody did anything. She walked out, and she has been back to watch.','walked','show_box_solved',{sympathy:2}]],cp),
 lab('orsini'),
 talk('roy_teller',`roy_teller: Well, now. That'll do me. Otis Orr, alias Orsini, alias any damn thing. Cuffs.
  orsini: But I LOVE her! I never told her! I called her clumsy!
  hazel_quinn: You've done it now. He goes on in ten minutes, in handcuffs, or nine hundred people want their money back from ME.
  roy_teller: Let him go on. I'll be in the front row. I'd like to see him get out of those.`,{spawn:[who('roy_teller',inn('dallas_theatre',4,2),{faction:'police'})],onDone:{flags:f('show_box_cuffed'),opinions:{hazel_quinn:-10}}}),
 jump('show'),
 lab('stage'),
 st('hold_up','Ask Mulvey about that grating',{key:'stage',say:`stage: I oiled it because she ASKED me to! She gave me two dollars and a kiss on the ear! She's not dead! She comes in on the balcony stairs, every night, in a black veil, and she watches him make a mess of it!`}),
 lab('walked'),lab('show'),
 talk('orsini',`orsini: They are calling for the box. I have no one to put in it.
  bonnie: Give me the notebook. Page thirty. "Curl up small, and breathe out."
  > any: Give me the notebook. Page thirty. "Curl up small, and breathe out." All right. How hard can it be?
  > buck: Page thirty says curl up small. Friend, I haven't been small since I was nine. All right. Shut the lid.
  > ma_barker: You are not sawing me in half. You may vanish me. I've been wanting a sit-down.
  > nelson: If anybody laughs, I'm coming out of there shooting.
  hazel_quinn: Da da da DUM. That's you.`,{...cp,hour:20}),
 st('minigame','You are in the box. Find the catch before the music stops',{game:'lockpick',opts:{difficulty:3,label:'The Bascombe Cabinet'},say:`orsini: And NOW! The... the... Marvel! Of the... Box!
  Man in the gallery: Speak up!`}),
 go(roof('dallas_theatre',-3,-2),5,'Out by the trap, up the back stairs. You are supposed to appear in the balcony, and somebody in a black veil is in your seat',{onFoot:true,timeLimit:80,music:'tension',spawn:[soul('lottie','woman_town','Lady in a black veil',roof('dallas_theatre',-4,-3),'sit')]}),
 talk('lottie',`lottie: You were nine seconds late on the catch. You breathe in at the wrong place. ...But you went in. I couldn't have paid anyone to do that.
  clyde: There's nine hundred people down there who think that you're dead.
  > any
  lottie: I built that box in his mother's garage. I've been in it four thousand times. He takes the bow, and I'm in the CELLAR, and I can hear it. Eleven years. I only wanted to be out front, once, and see what it looked like.
  bonnie: What does it look like?
  > any
  lottie: It looks like a man waving.`,{...cp,music:'sorrow'}),
 pick('On the stage Orsini has run out of patter. He has opened the empty box, and he has put his hand inside it, as if it might be warm.',[
  ['bill','"Go down there and make him say your name."','bill','show_box_equal',{sympathy:3}],
  ['his','"Go down there, and put HIM in the box."','his','show_box_hers',{sympathy:3,fame:2}],
  ['leave','"There\'s a storm drain, and a night train. You did the hard part."','leave','show_box_gone',{money:-20,sympathy:2}]]),
 lab('bill'),
 st('wait','Watch from the balcony',{seconds:8,say:`orsini: ...Ladies and gentlemen. I am a fraud. I wave. The person who does it is Miss Lottie Bascombe. If she were here I would tell her that she has never once been clumsy.
  lottie: Then would you kindly move your foot, Otis? You're standing on the trap.`}),
 end('bill','They clapped for eleven minutes. It is "Bascombe and Orsini" now, in that order. She argued for the "and".'),jump('done'),
 lab('his'),
 st('wait','Watch from the balcony',{seconds:8,say:`lottie: Good evening. I am the Great Bascombe. I shall now make a man disappear. It is very easy. You ask him to hold something.
  orsini: Lottie? Lottie, it's dark. Lottie, how do I... oh, that's CLEVER.`}),
 end('his','The Great Bascombe has been held over for a sixth week. Otis has the cellar, and a cushion. He says that you can hear it all from down there. He says it sounds like rain.'),jump('done'),
 lab('leave'),
 st('escort','Take her out by the drain to Union Terminal, unseen',{key:'lottie',at:back('dallas_station',0,8)}),
 end('leave','The Great Orsini opens an empty box every night, and closes it again. It is the saddest act in Texas, and people come back to see it twice. In San Francisco a Miss Bascombe has patented a cabinet.'),
 lab('done')]);

// ============================================================ boxing
const river=mission('river','Nobody\'s River',[1934,2,10],'knuckles_doyle','dallas_boxing',
 'The law says that Solomon Reese and Irish Eddie Corrigan may not fight each other in Texas. It says the same in Oklahoma. Knuckles Doyle has found a place in between.',{
 setup:{hour:14,weather:'cloudy'},
 rewards:{money:200,sympathy:4,fame:3,items:{championship_belt:1},unlock:{flags:{show_river_done:true}}},
 medals:[{id:'clean',text:'Marquess of Queensberry: no killing',test:'noKills'},{id:'ring',text:'Get the ring there in one piece: truck above 70%',test:'vehicleHealth>70'}],
 epilogue:'The barge is still tied up under the Wellington Bridge. Somebody has chalked a square on it. Two boys were seen there in the spring, one from each side of the tracks, sparring. They were quite evenly matched.'},[
 talk('knuckles_doyle',`knuckles_doyle: Irish Eddie's the champion of the South. He's never fought Solomon Reese. You know why?
  clyde: Because he'd lose.
  > any
  > nelson: Because Reese'd murder him.
  knuckles_doyle: Because one of them's black and one of them's white, and in Texas that's a crime, if there's a rope round it. A year in jail, for the bell! So says Austin. So Reese carries bags at the Terminal, and Eddie buys hats.
  knuckles_doyle: I trained them both. In the same room. In '29, one morning, with the blinds down, Solomon put him on the floor in four. Nobody saw but me and the bucket.
  knuckles_doyle: Now, Texas stops at the river bank. And Oklahoma's sheriff thinks that the river's Texas. I've got a barge. I've got a bell. Two hundred for you, if there's a ring on it by dark.`,{...cp,spawn:[who('knuckles_doyle',front('dallas_boxing',1,3)),car('ring_truck','truck_flatbed','dallas_boxing',10)]}),
 go(front('dallas_station',0,4),8,'Ask Solomon Reese if he will do it',{...cp,spawn:[soul('solomon','worker','Solomon Reese',front('dallas_station',2,4),'work'),who('gus_halloran',front('dallas_station',5,4))]}),
 talk('solomon',`solomon: Carry your bag? ...No. You're from Doyle.
  solomon: I'm thirty-four. I've had one real fight, and it had the blinds down. What do I get?
  bonnie: Half the purse. The same as him.
  > any
  > st_clair: Half the purse, in your own hand, before you take your coat off. I shall be standing next to it.
  solomon: That's money. I asked what I get.
  clyde: Nobody will stop it.
  > any
  > floyd: You get to find out. Out in the open. That's all I've got to offer, and I'll stand by it.
  solomon: ...I'll tell the stationmaster that I'm sick. I've never been sick. Let me get my shoes.`),
 st('deliver','Drive the ring, and the challenger, north to the Wellington Bridge',{vehicle:'ring_truck',at:road('red_river_bridge',-20),...cp,failIf:[{vehicleDestroyed:'ring_truck'}],
  say:`solomon: Drive easy. That's my corner post rattling.
  > any`}),
 use(open('red_river_bridge',14,18),'Set up the ring','Rope, posts, canvas, lamps. Many hands',{hold:6,hour:18,...cp,spawn:[prop('ringpost','crate',open('red_river_bridge',14,20)),who('knuckles_doyle',open('red_river_bridge',10,16)),soul('eddie','man_town','Irish Eddie Corrigan',open('red_river_bridge',20,18)),soul('morrow','gangster','Lucky Morrow, manager',open('red_river_bridge',22,15)),ped('crowd','worker','Fight fan',open('red_river_bridge',2,26),'idle',{count:8,spread:9}),soul('solomon','worker','Solomon Reese',open('red_river_bridge',12,22))],
  say:`knuckles_doyle: Whites on the Texas side, he says to me. I says, mister, it's a BARGE. Stand where you'll float.`}),
 st('collect','Eddie\'s manager has been alone with the gloves. Check both corners, and the water bucket',{keys:['glove','bucket'],spawn:[thing('glove',open('red_river_bridge',21,19),'Eddie\'s left glove. It is too heavy'),thing('bucket',open('red_river_bridge',12,23),'Reese\'s water. It smells of almonds and sleep')],
  say:`bonnie: Feel that. There's a strip of lead sewn in.
  > any
  > dillinger: Feel that. That's a sash weight. I've broken a window with one of those.
  clyde: And there's laudanum in Reese's bucket. Does Eddie know?
  > any`}),
 pick('Morrow is lighting a cigar. Eddie Corrigan is on his stool, staring at his own hands. Two minutes to the bell.',[
  ['tell','Hand Eddie the glove. Say nothing. Let him feel the weight of it.','tell','show_river_told',{sympathy:3}],
  ['swap','Swap the buckets round. Mr. Morrow looks thirsty.','swap','show_river_swapped',{sympathy:1}]]),
 lab('tell'),
 talk('eddie',`eddie: ...That's not mine.
  morrow: It's insurance, kid.
  eddie: I got put on the floor in '29, with the blinds down, and I've been the champion ever since. You know what that's LIKE? Cut it off me. Give me a straight glove.`),
 jump('bell'),
 lab('swap'),
 st('plant','Change over the buckets while Morrow is looking at the crowd',{item:'laudanum',at:open('red_river_bridge',22,16),say:`morrow: Good water, that. ...Say, does this river go round?`}),
 lab('bell'),
 st('minigame','Work Reese\'s corner: water, stool, ice, and tell him what you see',{game:'arm_wrestle',opts:{difficulty:3,rounds:8,label:'Rounds one to eight'},...cp,music:'shootout',
  say:`solomon: He's good. He's better than he was.
  bonnie: He drops his left when he's thinking.
  > any
  > ma_barker: He drops his left. And you're not eating enough. Get back out there.
  solomon: So do I. It was the same teacher.`}),
 st('defend','Morrow\'s backers have money on the champion, and rifles on the bridge. Get up there',{at:road('red_river_bridge',0),seconds:55,music:'shootout',waves:[{delay:3,spawn:[foe('bet_a','Gambler',road('red_river_bridge',24),'rifle'),foe('bet_b','Gambler',road('red_river_bridge',-24),'bat')]},{delay:28,spawn:[foe('bet_c','Gambler',road('red_river_bridge',30),'revolver'),foe('bet_d','Gambler',road('red_river_bridge',-30),'bat')]}],
  say:`Fight fan: Ninth! Ninth! Eddie's down! He's DOWN!
  knuckles_doyle: One! ...Two! ...`}),
 cut('Nine',[{cam:{at:{spawn:'eddie'},from:[1.8,.8,2.6],look:{spawn:'eddie'},fov:34},dur:6,lines:L(`knuckles_doyle: Eight! ...Nine! ...
  eddie: Say it, Knuckles. Say it with the blinds up.`)},{cam:{at:{spawn:'solomon'},from:[-2,1.6,3.4],look:{spawn:'solomon'},fov:36},dur:7,lines:L(`knuckles_doyle: Ten.
  solomon: ...Is that all it sounds like?`)}],{...cp,music:null}),
 st('photograph','Eddie Corrigan has got up, and is holding Reese\'s arm in the air. Take it',{key:'solomon',say:`Texas sheriff: This is an unlawful assembly in the State of Texas!
  Oklahoma sheriff: It's no such thing! It's unlawful in OKLAHOMA!
  Texas sheriff: Well, then you arrest them!
  Oklahoma sheriff: I'm not getting in that WATER!`}),
 st('escape','The two sheriffs have finally agreed about something',{heatBelow:1,heat:2,music:'chase',...cp}),
 talk('solomon2',`solomon2: No paper will print that I won. I know that. I knew it when I went for my shoes.
  bonnie: We have a picture of it.
  > any
  solomon2: If that gets printed, I'm champion of the South, and I've got no job, and a brick through my window by Tuesday.
  solomon2: If it doesn't, then it was the blinds down again. I keep on turning it over. What would you do?`,{hour:23,music:'sorrow',spawn:[soul('solomon2','worker','Solomon Reese',front('dallas_boxing',3,4))]}),
 pick('He is still wearing the gloves.',[
  ['give','Give him the plate. It is his face. He can choose the day.','give','show_river_plate',{sympathy:3}],
  ['print','"Opal Reeves would print it. And there are people who would sit on your porch all night, to see who came."','print','show_river_printed',{sympathy:2,fame:4}]]),
 lab('give'),end('give','He keeps it in his locker at Union Terminal, face to the wall. Young porters are shown it once. They carry the bags differently, after that.'),jump('done'),
 lab('print'),end('print','The Dispatch ran it on page nine, with no caption. The Chicago Defender ran it on page one, with a very long one. The brick came on the Tuesday. There were nineteen people on the porch, and one of them was Irish Eddie Corrigan.'),
 lab('done')]);

// ============================================================ radio
const hour=mission('hour','The Outlaw Hour',[1933,4,27],'opal_reeves','dallas_hotel',
 'Every Thursday at eight, WDT broadcasts the adventures of a gang of desperate outlaws. For the last three weeks it has been getting them right the day before they happen.',{
 setup:{hour:17,weather:'clear'},heatMax:3,
 rewards:{money:90,sympathy:2,fame:7,items:{radio_set:1,notebook:1},unlock:{flags:{show_hour_done:true}}},
 medals:[{id:'live',text:'No dead air: under 15 minutes',test:'time<900'},{id:'roof',text:'Leave by the roof unhurt',test:'noDamage'}],
 news:{headline:'POLICE SURROUND LOVE FIELD; FIND CROP DUSTER',body:'Forty officers under Captain Roy Teller lay in the wet grass at Love Field for three hours on Thursday night, awaiting a gang of outlaws who had announced on the wireless that they would be there. A Mr. Tolliver landed at nine, and surrendered to be polite.'}},[
 talk('opal_reeves',`opal_reeves: Do you own a radio? You should. You're on it. "Desperate Miles", Thursdays at eight, by the Lone Star Lard Company. Two weeks ago "the gang" hid at a sawmill. The next day, where were you?
  clyde: ...At a sawmill.
  > any
  opal_reeves: Last week they changed cars behind a church. I saw what was left of that church fence. Captain Teller has it figured out, too. He gets the script on Thursdays at six. He's stopped looking for you, he just turns the pages.
  bonnie: Somebody's talking.
  > any
  > st_clair: Somebody in this organization is talking. I have closed whole streets for less.
  opal_reeves: Somebody's writing. The studio's on the roof of the Annex. I'd ask nicely. It's a very good show.`,{...cp,spawn:[who('opal_reeves',front('dallas_hotel',3,3))]}),
 st('sneak','Up to the roof garden, past the captain\'s men in the lobby',{at:roof('dallas_hotel',0,0),radius:5,detectors:['lob_a','lob_b'],...cp,music:'tension',spawn:[cop('lob_a','Plain-clothes man',inn('dallas_hotel',2,3)),cop('lob_b','Plain-clothes man',inn('dallas_hotel',-3,2)),soul('eudora','woman_town','Miss Eudora Pym',roof('dallas_hotel',2,-2),'work'),soul('mackey','man_town','Ted Mackey, announcer',roof('dallas_hotel',-2,1)),soul('effects','worker','Mr. Bunce, sound effects',roof('dallas_hotel',4,1),'work')]}),
 st('collect','Three people touch the script before it goes on the air. Look in all three desks',{keys:['map_e','phone_b','bets_m'],spawn:[thing('map_e',roof('dallas_hotel',2,-3),'Road map, with coffee rings and train times'),thing('phone_b',roof('dallas_hotel',4,2),'Coconut shells, and a letter from his mother'),thing('bets_m',roof('dallas_hotel',-2,2),'Racing slips. Mr. Mackey is unlucky')],
  say:`bonnie: Receipts. Gas in Grapevine, nineteen gallons. Eggs at Stringtown. "Waitress says they were tired. Waitress says he cut her toast up for her." She's never met us. She's been eating behind us.
  > any: Receipts. Gas in Grapevine, nineteen gallons. Eggs at Stringtown. "Waitress says they looked tired." Whoever this is has been eating in every place, a day behind.
  clyde: No informer writes "motive?" in the margin and underlines it.
  > any`}),
 pick('Nobody has sold you. But somebody has worked you out. Who?',[
  ['mackey','Mackey, the announcer. He owes money, and Teller pays.','wrong','show_hour_blamed'],
  ['bunce','Bunce. He is only pretending to be interested in coconuts.','wrong','show_hour_blamed'],
  ['pym','Miss Pym, who writes it. She has never spoken to a policeman. She just keeps the receipts.','pym','show_hour_solved']],cp),
 lab('wrong'),
 talk('mackey',`mackey: Me? I only read it! I haven't understood a word since Easter!
  effects: I do the horses. Do you want to hear the horses?
  mackey: Now you've put him off, and he's gone home to his mother. We're on the air in twenty minutes, with no hooves.
  eudora: Excuse me. I think that perhaps you want me. You're standing just as I had you.`,{onDone:{flags:f('show_hour_nohooves')}}),
 lab('pym'),
 talk('eudora',`eudora: Oh! You're shorter. I'll have to change episode nine.
  eudora: I'm so sorry about the sawmill. I ask myself, where would I go, if I was frightened, and had eleven gallons? And then I go and have lunch there. I never thought that you'd be DOING it.
  clyde: Lady, the whole police force reads you.
  > any: Ma'am, the whole police force reads you.
  > nelson: You found me with a SANDWICH? They got sixty guys looking for me!
  eudora: The captain said that he was an admirer. ...Oh, dear. He is, isn't he? I've been so stupid. He has tonight's. You were going to cross the Wellington Bridge.
  bonnie: We WERE going to cross the Wellington Bridge.
  > any`,cp),
 pick('Eighteen minutes to eight. The actors have been arrested for drunkenness, by an admirer. Half of Texas is warming up its valves.',[
  ['selves','Write it again, and play it yourselves. Send the gang to Love Field.','selves','show_hour_played'],
  ['eudora','Miss Pym plays every part. You do the horses, and she sends the captain to Love Field.','eudora','show_hour_horses']]),
 lab('selves'),
 st('minigame','Eight o\'clock. Read what is on the page. It is you, but better',{game:'poem',opts:{difficulty:2,label:'"Desperate Miles", episode eight'},...cp,hour:20,say:`mackey: "Desperate Miles"! Brought to you by Lone Star Lard! It's whiter!
  bonnie: "Step on it, darling. We'll be at Love Field by nine, and in Mexico for breakfast."
  > any: "Step on it! We'll be at Love Field by nine, and in Mexico for breakfast."
  > ma_barker: "Step on it. I want to be at Love Field by nine." And put your scarf on. That's not in here, but it ought to be.
  clyde: "I... would... rather... die... than... go... back." Who talks like that?
  > any
  > kelly: "I would rather DIE than go BACK!" Hey, can I do that one again?`}),
 jump('raid'),
 lab('eudora'),
 st('minigame','Eight o\'clock. You are the horses, the rain, two doors and a gunfight',{game:'dice',opts:{difficulty:2,label:'Coconuts, in time'},...cp,hour:20,say:`eudora: (In a growl.) "To Love Field, boys, and don't spare the gas!" (In a lisp.) "Yes, boss."
  mackey: She's never done that before. She's terribly good.`}),
 lab('raid'),
 st('defend','Two plain-clothes men heard the wrong voices, and are coming up. Keep them off the roof until the theme tune',{at:roof('dallas_hotel',0,0),seconds:50,music:'shootout',disarm:true,waves:[{delay:3,spawn:[foe('pc_a','Plain-clothes man',roof('dallas_hotel',-5,4),'bat',{preset:'deputy',faction:'police'})]},{delay:22,spawn:[foe('pc_b','Plain-clothes man',roof('dallas_hotel',5,4),'fists',{preset:'deputy',faction:'police'})]}],
  say:`mackey: What a realistic scuffle, listeners! That is a REAL CHAIR!`}),
 talk('eudora',`eudora: The sponsor wants to know how it ends. The last episode is in June. He says that you have to be punished, or people won't buy the lard.
  bonnie: How does it end?
  > any
  eudora: I wrote two. In one of them it's a road, and it's morning, and there are men behind the trees. It's very well written. I cried.
  eudora: And in the other one you simply drive on, and I follow you for a bit, and then I lose you.`,{...cp,music:'sorrow'}),
 pick('She has both of them in her hand, typed, with a carbon. She is quite pale.',[
  ['road','"Broadcast the true one. Maybe somebody will listen to it."','road','show_hour_true',{sympathy:2}],
  ['lose','"Lose us."','lose','show_hour_lost',{sympathy:2}]]),
 lab('road'),
 use(roof('dallas_hotel',2,-3),'Read the last page','Read how it ends',{hold:4,music:'sorrow',say:`clyde: She's put in what we had for breakfast.
  > any`}),
 end('road','It went out on the first of June. The station had nine thousand letters, and every one of them asked for a different ending. The sponsor changed to soap.'),jump('leave'),
 lab('lose'),
 end('lose','The last episode is twenty minutes long, and nothing happens in it. They stop for gas. They look at a river. Then there is just the sound of a car, going away, for a very long time. Mr. Bunce said that it was the best thing he had ever done.'),
 lab('leave'),
 st('escape','Captain Teller has worked out that Love Field is a field. Leave by the fire escape',{heatBelow:1,heat:2.5,music:'chase',say:`eudora: Left at the pawn shop! That's what I'D do!`})]);

// ============================================================ fame, and what it costs
const yours=mission('autograph','Yours Truly',[1934,3,9],'walt_dunning','west_dallas_church',
 'A shopgirl of nineteen has held up a drugstore with a soap-colored toy. She signed the visitors\' book with your name. Sergeant Dunning would like you to come and be a disappointment to her.',{
 setup:{hour:15,weather:'cloudy'},heatMax:3,
 rewards:{money:0,sympathy:7,fame:-4,items:{fountain_pen:1},unlock:{flags:{show_auto_done:true}}},
 medals:[{id:'none',text:'Show her a day with nobody dead in it: no killing',test:'noKills'},{id:'steady',text:'One day, not a week: under 20 minutes',test:'time<1200'}],
 epilogue:'Mr. Abbot got up again in April. There is a girl behind his counter on Saturdays. She keeps the smelling salts where she can reach them.'},[
 talk('walt_dunning',`walt_dunning: Keep your hands where they are. I am not here. I have a girl named Winnie Sayer in my charge. She sells gloves at Titche's.
  walt_dunning: On Tuesday she pointed a toy at old Mr. Abbot, the druggist, and told him that she was with you. He is seventy. He fell down. He is at Parkland, and he may get up again.
  clyde: We never met her.
  > any: I never met her.
  walt_dunning: You are on her wall. She has the clippings in order. She is out until Monday, on my word, and there is a boy named Bud with a real gun who says that he will take her to find you.
  walt_dunning: I have told her what it is. I am fifty-three, and I have flat feet. She looked at me as if I was selling something. I want you to take her out for a day. A real one. That is all I am asking for.`,{...cp,spawn:[who('walt_dunning',front('west_dallas_church',2,4))]}),
 go(front('dallas_tailor',2,4),8,'Pick up Winnie Sayer outside Titche\'s',{...cp,spawn:[soul('winnie','woman_town','Winnie Sayer',front('dallas_tailor',3,4))]}),
 talk('winnie',`winnie: Oh. Oh, it's YOU. I knew it. I said to Bud that you'd come. I'm ready. I've got a bag. I cut my hair, do you see?
  bonnie: Get in the car, Winnie.
  > any
  > ma_barker: Get in the car, child. Sit up straight. Who cut that hair?
  winnie: Where are we going? Is it a bank?
  clyde: We're going to be cold for a while.
  > any
  > dillinger: Nowhere. That's most of it, kid. Nobody ever writes that part down.`),
 st('deliver','Drive out to the river camp, by the back roads, without stopping anywhere warm',{ped:'winnie',at:open('wd_camp',10,6),say:`winnie: Do you always look in the mirror so much?
  bonnie: Yes.
  > any
  winnie: What are you looking for?
  bonnie: Whoever it is, this time.
  > any
  > if party 2`}),
 st('wait','Supper. Cold beans, no fire. A fire can be seen',{seconds:8,hour:21,weather:'rain',...cp,spawn:[soul('winnie','woman_town','Winnie Sayer',open('wd_camp',8,6),'sit'),prop('cans','crate',open('wd_camp',9,7))],
  say:`winnie: Where do you wash?
  clyde: That's the river.
  > any
  winnie: Is there a... when do you go home?
  > any
  bonnie: I write to my mother that I'm fat.
  > any: I write home that I'm eating well.
  > blanche: I write to my father that I am well. I have a great many ways of putting it.`}),
 use('@winnie','Give her the needle','One of you has a wound that has opened again. Somebody has to sew it, and there is only one pair of steady hands',{hold:6,music:'sorrow',say:`winnie: I can't. I can't, it's... it's all... Doesn't it HURT?
  clyde: Small stitches. Talk about something. Tell me about gloves.
  > any
  winnie: ...Kid's the softest. You have to... you powder the inside. Oh, God. Oh, God, hold still.`}),
 go(front('dallas_hospital',3,4),8,'Morning. There is one more person for her to meet',{hour:7,weather:'fog',...cp,spawn:[soul('winnie','woman_town','Winnie Sayer',front('dallas_hospital',4,4)),who('irene_voss',front('dallas_hospital',1,3))]}),
 st('sneak','Walk Winnie through to the end ward without being recognized',{at:inn('dallas_hospital',4,-3),radius:4,detectors:['ward_a'],spawn:[cop('ward_a','Patrolman',inn('dallas_hospital',-1,0)),soul('abbot','man_town','Mr. Abbot, druggist',inn('dallas_hospital',5,-4),'sit')]}),
 talk('abbot',`abbot: Is that my daughter? I haven't got my glasses.
  winnie: ...No, sir. I'm. I sell gloves.
  abbot: That's nice. A girl came in the shop. She was shaking so. I thought, that child's not well, and I went to reach her the smelling salts, and down I went. Nobody's told me. Is she all right?
  > any`,{music:'sorrow'}),
 st('chase','She has run. Bud was waiting outside with the engine going, and he is not going to wait any longer',{key:'bud_car',distance:12,path:[road('dallas_hospital',70),'love_field','grapevine_store'],...cp,music:'chase',failIf:[{dead:'winnie_c'}],spawn:[soul('bud','drifter','Bud Tarley',road('dallas_hospital',30),'drive'),ped('winnie_c','woman_town','Winnie Sayer',road('dallas_hospital',32),'sit',{essential:true}),car('bud_car','ford_model_a','dallas_hospital',30,{driver:'bud'})]}),
 st('hold_up','Bud has a real gun, and has never fired it at anybody. Keep it that way',{key:'bud',say:`bud: Stay back! I'm, I'm Bud Tarley! You'll read about me!
  bonnie: No, honey. They only print it if you do it.
  > any: No, son. They only print it if you do it.
  > nelson: You're holding it sideways, stupid. Give me that before you lose a foot.
  bud: ...She said that you'd be taller.`}),
 talk('winnie_c',`winnie_c: He asked if I was all RIGHT.
  winnie_c: I've got a scrapbook. There's a bit in it about a man in a store, that you... there was a name. I read it, and I turned over, because there was a photograph on the next page, and you were laughing.
  winnie_c: Would you sign it? I brought a pen. I don't know why I'm asking. I don't know if I want you to.`,{...cp,music:'sorrow'}),
 pick('It is a good scrapbook. She has used proper corners. She is holding out the pen.',[
  ['names','Do not sign your own name. Turn to the page she skipped, and write his.','names','show_auto_names',{sympathy:4}],
  ['no','Keep the pen. "Go and give Mr. Abbot yours."','no','show_auto_refused',{sympathy:3}],
  ['sign','Sign it. She came all this way.','sign','show_auto_signed',{fame:6,sympathy:-3}]]),
 lab('names'),
 end('names','There were nine names, by the time you had finished, and it took both sides of the page. She did not say anything. She read them all, and shut the book, and asked to be taken to Parkland.'),jump('home'),
 lab('no'),
 end('no','She went back up to the end ward by herself. She was in there for an hour. When she came out she had his glasses, and she was taking them to be mended.'),jump('home'),
 lab('sign'),
 end('sign','She looked at it for a long time. "Yours truly." She said thank you. In June it was sold to a man from Kansas City, for eleven dollars, with the hair ribbon.'),
 lab('home'),
 st('deliver','Take Winnie back to Sergeant Dunning',{ped:'winnie_c',at:'west_dallas_church',spawn:[who('walt_dunning',front('west_dallas_church',2,4))],
  say:`walt_dunning: Well?
  winnie_c: They have beans, out of the can. They take turns to sleep.
  > any
  walt_dunning: Yes, miss.`})]);

// ============================================================ photographers and newspapermen
const hat=mission('hat','The Same Hat',[1933,6,2],'opal_reeves','dallas_paper',
 'Opal Reeves has laid out every murder photograph that the Dispatch has printed in four years. In eleven of them there is the same hat.',{
 setup:{hour:17,weather:'rain'},
 rewards:{money:80,sympathy:6,fame:3,items:{camera_folding:1,camera_film:2},unlock:{flags:{show_hat_done:true}}},
 medals:[{id:'midnight',text:'Ahead of midnight: under 18 minutes',test:'time<1080'},{id:'clean',text:'Nobody dies tonight: no killing',test:'noKills'}],
 epilogue:'The hat is on a hook by Opal Reeves\'s desk. It has a nick in the ribbon. New reporters are told to try it on.'},[
 talk('opal_reeves',`opal_reeves: Eleven murders. Eleven rooms. A gray snap-brim with a nick in the ribbon, on the floor, bottom left, every time.
  clyde: Somebody keeps leaving his hat?
  > any
  > kelly: So the guy's careless. I lost a hat like that once.
  opal_reeves: Somebody hanged for one of those hats. No. That isn't so, not yet. It's tonight. Joe Delk, a plasterer. He is at the Eastham farm, and at midnight they will walk him down the hall. The whole case was the hat. The jury tried it on him. It fitted.
  bonnie: It fits half of Texas.
  > any
  opal_reeves: I PRINTED it. I wrote the headline. "If the Hat Fits." I was pleased with that. All eleven were taken by Ansel Kettering, who's always there first. Help me find out why, and I'd like to be wrong about at least one thing.`,{...cp,spawn:[who('opal_reeves',front('dallas_paper',2,3))]}),
 use(roof('dallas_paper',3,-2),'Force the skylight','Kettering\'s darkroom is on the roof of the Dispatch. Get in through the skylight',{hold:3,...cp,music:'tension',spawn:[thing('neg',roof('dallas_paper',4,-3),'First exposure: the Delk room, and no hat'),thing('hatbox',roof('dallas_paper',2,-4),'A hatbox. A gray snap-brim, a doll, one lady\'s shoe'),thing('scanner',roof('dallas_paper',5,-1),'A short-wave set, tuned to the police')]}),
 st('collect','One of you hold the red lamp. Find his first exposures',{keys:['neg','hatbox','scanner'],say:`bonnie: He hears the call, and he drives like a fiend. That's how he's first. And this is the first plate. Look at the floor. Bottom left.
  > any
  clyde: There's nothing there.
  > any
  bonnie: And in the second plate, there's a hat.
  > any
  > if party 2`}),
 pick('The hat was not there, and then it was. Eleven times. Why?',[
  ['killer','Kettering is the murderer. He is there first because he did it.','killer','show_hat_wrong',{sympathy:-1}],
  ['police','The police plant it, and Kettering is paid to look the other way.','police'],
  ['prop','It is a prop. The corner looked empty, so he put a hat in it.','prop','show_hat_solved']],cp),
 lab('killer'),
 st('hold_up','Get a confession out of Ansel Kettering, in the alley behind the Blue Lantern',{key:'kettering',spawn:[soul('kettering','man_town','Ansel Kettering',back('dallas_speakeasy',0,5))],say:`kettering: Killed them? KILLED them? I can't look at them! Why do you think that I look through the camera?
  opal_reeves: We've lost twenty minutes, frightening him. He's bitten through his cigar.`}),
 jump('talk'),
 lab('police'),
 talk('walt_dunning',`walt_dunning: A hat. No. I will give you a good deal that my captain has done. But I was in the Delk room, before Kettering was. I wrote down what was on that floor. There was no hat. I told the court so. They said that I must have missed it, as there was a photograph.`,{spawn:[who('walt_dunning',back('dallas_police',2,5))]}),
 lab('prop'),lab('talk'),
 talk('kettering',`kettering: It's only composition. You've got a body, there, and a lamp, there, and the bottom left is just FLOOR. The eye falls out. So I put in something for it to land on. Sometimes a shoe. The hat reads best.
  opal_reeves: Ansel. They tried it on him.
  kettering: I know. I was at the trial. I took the picture of it.
  bonnie: And you didn't stand up?
  > any
  > floyd: And you sat there, with a man's life in your hatbox, and you didn't stand up.
  kettering: There are eleven of them. If one's false, they are all false. Four of those men did it. Four of them really did. They'd walk out on Monday. ...I thought that somebody would stop it. I thought, surely they can't hang a man for a HAT.`,{...cp,music:'sorrow',spawn:[soul('kettering','man_town','Ansel Kettering',back('dallas_speakeasy',0,5)),who('opal_reeves',back('dallas_speakeasy',3,6))]}),
 pick('Ten o\'clock. Delk has two hours. There are two ways to do this.',[
  ['plate','Only the Delk plate. Save the one man, and say nothing about the other ten.','plate','show_hat_one',{sympathy:2}],
  ['all','All eleven, and Kettering with them. Let the whole lot come down.','all','show_hat_all',{sympathy:3}]]),
 lab('plate'),
 st('race','Get the plate to Eastham before midnight',{checkpoints:[road('dallas_station'),road('huntsville_diner'),road('eastham_farm',-30)],laps:1,rivals:[],timeLimit:200,music:'chase',hour:23,...cp}),
 jump('gate'),
 lab('all'),
 st('deliver','Drive Kettering and his hatbox to Eastham before midnight',{ped:'kettering',at:road('eastham_farm',-30),timeLimit:210,music:'chase',hour:23,...cp,failIf:[{dead:'kettering'}],say:`kettering: Is it true that you can tell who took a picture, by where they stood?
  clyde: I'd say so. I'd say you can.
  > any`}),
 lab('gate'),
 st('rob','The warden\'s telephone line is down, and nobody has mended it. That is convenient for somebody. Take over the gatehouse',{at:road('eastham_farm',-10),heat:1.5,music:'tension',spawn:[cop('gate_a','Gate guard',road('eastham_farm',-6),{preset:'guard',faction:'guard'}),cop('gate_b','Gate guard',road('eastham_farm',4),{preset:'guard',faction:'guard'})]}),
 talk('cole_sutter',`cole_sutter: It is eleven fifty-two. I have a doctor, a chaplain and a warrant. What have you got?
  bonnie: A photograph of a floor.
  > any
  > st_clair: A photograph, Warden. And a newspaper which would very much like to know why you were in such a hurry.
  cole_sutter: ...There's no hat.
  clyde: No, sir. There never was.
  > any
  cole_sutter: I do not care for you, and I do not care for Delk. But I like a thing to be done once. Get the governor's man out of bed.`,{...cp,spawn:[who('cole_sutter',road('eastham_farm',2,4))]}),
 st('survive','Wait, with the engine running, for somebody to answer a telephone in Austin',{seconds:20,at:road('eastham_farm',-20),say:`opal_reeves: What if they don't pick up?
  > any
  Guard: Midnight, sir.
  cole_sutter: My watch is slow.`}),
 st('escape','That was the telephone. Delk will keep. You will not',{heatBelow:1,heat:2.5,music:'chase'}),
 ...either('show_hat_all',[end('all','Ten cases were opened again. Three men went home, and four guilty ones went with them, and one of those did it again in August. Opal Reeves wrote that down, too. It ran under her own name, below a picture of an empty floor. Kettering took it.')],
  [end('plate','Joe Delk went back to plastering. He does a very smooth wall. There are ten other photographs in a drawer at the Dispatch. Opal Reeves takes them out on Fridays, and looks at the bottom left.')])]);

// ============================================================ a travelling carnival
const circus=mission('carnival','One Night Only',[1933,8,19],'augusta_bell','ghost_town',
 'Captain Augusta Bell has been the mayor of nowhere for three years. She wants her circus back, for one night. It has scattered from the Ozarks to the Trinity, and it is all out of condition.',{
 setup:{hour:8,weather:'clear'},
 rewards:{money:80,sympathy:8,fame:3,items:{megaphone:1,kewpie:1},unlock:{flags:{show_carnival_done:true}}},
 medals:[{id:'curtain',text:'Curtain at eight: under 20 minutes',test:'time<1200'},{id:'whole',text:'Nobody falls: no damage',test:'noDamage'}],
 news:{headline:'BELL AND BANNERMAN PLAYS TO FULL HOUSE',body:'Four hundred persons from the relief camp saw a circus on Saturday, free of charge, in a tent with a hole in it. There was a strong man, a wire walker, and a lady of sixty-one who was shot out of a cannon. The Boise City doctor saw to the cannon.'},
 epilogue:'The tent is folded up in the opera house at Old Calico. The Mayor says that it is only being aired.'},[
 talk('augusta_bell',`augusta_bell: You will have noticed the poster. "One Night Only." I painted it last night. I have not got a circus. That is a detail.
  clyde: What happened to the last one?
  > any
  augusta_bell: Bannerman ran off with the payroll in Amarillo. I stood in the ring, and I said, "Ladies and gentlemen, there will be a short interval." That was in 1930. I have never liked to leave a sentence unfinished.
  augusta_bell: There are four hundred souls at that relief camp, and half of them are small. They think an elephant is a kind of tractor. Tonight, I am going to say, "And now". Bring me my people.
  bonnie: Who are your people?
  > any
  > kelly: You need a headliner? I got a name. People know the name.
  augusta_bell: Magda, who walked the wire. She washes windows at the Annex. Ivan the Terrible, who lifts. He is in the quarry. And my organ, which Roscoe Finn has stolen, and which he will tell you is his.`,{...cp,spawn:[who('augusta_bell',open('ghost_town',4,14))]}),
 use(roof('dallas_hotel',-4,3),'Lean over the edge and introduce yourself','Magda is outside the ninth-floor windows of the Adolphus Annex, on a plank. Talk to her from the roof',{hold:3,...cp,spawn:[soul('magda','woman_town','Magda Kuhn',roof('dallas_hotel',-5,4),'work')],
  say:`magda: She has sent you? No. I do not go up any more. I am a window cleaner.
  bonnie: You're nine floors up. On a plank.
  > any
  > ma_barker: Young lady, you are nine floors up on a plank. Whatever do you call that?
  magda: This is not UP. Up is when somebody is looking. ...Has she got a net?
  clyde: I don't think that she's got a tent.
  > any
  magda: Ha! It is her. I get my slippers.`}),
 go(open('joplin_quarry',8,12),9,'Find Ivan the Terrible at the Reddings Mill quarry',{...cp,spawn:[soul('ivan','worker','Ivan the Terrible',open('joplin_quarry',8,10),'work'),who('josef_nowak',open('joplin_quarry',12,10))]}),
 st('minigame','He will only talk to somebody who can hold him for ten seconds',{game:'arm_wrestle',opts:{difficulty:3,label:'Ivan the Terrible'},say:`ivan: Is Ernest. Ernest Potts, from Wichita. The accent was in the contract.
  ivan: She still owes me for a bearskin.
  josef_nowak: He is very sad here. He lifts things, and then nobody claps.`}),
 st('sneak','Roscoe Finn keeps the band organ under a sheet, behind the grandstand. Get to it',{at:open('kansas_racetrack',-30,24),radius:5,detectors:['roust_a','roust_b'],...cp,music:'tension',spawn:[cop('roust_a','Roustabout',open('kansas_racetrack',-20,18),{preset:'worker',faction:'guard',weapon:'bat'}),cop('roust_b','Roustabout',open('kansas_racetrack',-38,34),{preset:'worker',faction:'guard',weapon:'bat'}),car('organ','truck_flatbed','kansas_racetrack',-20,{color:0xb03a2e}),who('roscoe_finn',open('kansas_racetrack',-28,20))]}),
 talk('roscoe_finn',`roscoe_finn: Stop, thief! ...Is it for Augusta?
  bonnie: One night only.
  > any
  roscoe_finn: It plays a tune I never put in it. Third of every month, all on its own. I've had it to pieces. I was her outside talker for nine years, and I took it because she'd have SOLD it, see, to pay us. She'd have sold it to pay ME.
  roscoe_finn: You'll need somebody out front. You can't have a circus with nobody out front. Wait there. Let me get my cane.`),
 st('deliver','Drive the organ to the relief camp. It has started playing, and there is no way to turn it off',{vehicle:'organ',at:open('relief_camp',30,20),...cp,music:'speakeasy',failIf:[{vehicleDestroyed:'organ'}]}),
 use(open('relief_camp',34,26),'Haul on the rope','Everybody on a rope. Raise the tent before the wind gets up',{hold:7,hour:18,weather:'windy',spawn:[who('augusta_bell',open('relief_camp',30,28)),soul('ivan','worker','Ivan the Terrible',open('relief_camp',36,30),'work'),soul('magda','woman_town','Magda Kuhn',open('relief_camp',32,32)),who('june_hadley',open('relief_camp',24,24)),ped('camp','farmer','Camp family',open('relief_camp',22,30),'idle',{count:8,spread:7})],
  say:`augusta_bell: HEAVE! It is forty feet of canvas and nine years of my life! HEAVE!
  june_hadley: I've had some of these in bed for a month. They're all UP. Look at them.`}),
 st('rescue','A guy rope has gone, and Magda is on the wire. Get beneath her',{key:'magda',at:open('relief_camp',34,30),timeLimit:45,onFoot:true,...cp,music:'tension',failIf:[{dead:'magda'}],say:`magda: Do not shout! Nobody shout. I am only... thinking.
  ivan: I HAVE THE POLE! I have it! I hold it! I could hold it for a week!`}),
 talk('bannerman',`bannerman: Good evening, Augusta. What a sweet little house. As your partner, half of the gate is mine. And half the organ. I've brought a sheriff.
  augusta_bell: Clarence Bannerman. You took forty people's wages, in Amarillo.
  bannerman: And so did you. Tell them about the tub, my dear. "Gold paint." The last night's gate. She's had it under the ticket wagon since 1930. She never told a soul.
  augusta_bell: ...I could not pay them all. So I could not choose. So I painted the lid.`,{...cp,music:'sorrow',spawn:[soul('bannerman','banker','Clarence Bannerman',open('relief_camp',44,22)),cop('b_sheriff','Hired deputy',open('relief_camp',47,22),{essential:true})]}),
 pick('Magda has stopped chalking her slippers. Ivan has put down the pole. It is one minute to eight, and four hundred people are stamping their feet.',[
  ['pay','"Open the tub. Pay them now, in the ring, in front of everybody. That\'s the first act."','pay','show_carnival_paid',{sympathy:3}],
  ['banner','"She kept it. He spent his." Take Bannerman\'s wallet, and throw him out through the front of the tent.','banner','show_carnival_bannerman',{money:120,sympathy:1}]]),
 lab('pay'),
 cut('And now',[{cam:{at:{spawn:'augusta_bell'},from:[2.4,1.4,4],look:{spawn:'augusta_bell'},fov:38},dur:7,lines:L(`augusta_bell: Ladies and gentlemen. There has been a short interval. Magda Kuhn, forty-one dollars. Ernest Potts, thirty-eight, and one bearskin.`)},{cam:{at:{spawn:'magda'},from:[-2,1.6,3.4],look:{spawn:'magda'},fov:36},dur:6,lines:L(`magda: I would have come for nothing, you old fool.
  ivan: I also. But I take it.`)}]),
 jump('cannon'),
 lab('banner'),
 st('eliminate','Mr. Bannerman has two friends, and no sense of occasion. Fists only, there are children in the front row',{keys:['ban_a','ban_b'],disarm:true,music:'shootout',spawn:[foe('ban_a','Bannerman\'s man',open('relief_camp',50,26),'fists'),foe('ban_b','Bannerman\'s man',open('relief_camp',52,18),'bat')],say:`roscoe_finn: See him fly! See him land! One of these is genuine!`}),
 lab('cannon'),
 st('minigame','Light the cannon. Captain Bell has insisted on being in it',{game:'shooting_gallery',opts:{difficulty:2,label:'A little to the left of the haystack'},...cp,hour:20.5,music:'speakeasy',spawn:[prop('landing','haystack',open('relief_camp',60,40))],
  say:`augusta_bell: Four thousand times in a lion's mouth, and I have never once been the CANNONBALL! Is it lit? Have you lit it? AND NOW...`}),
 st('photograph','Take one picture, of the faces, and not of the cannon',{key:'camp_0',say:`june_hadley: That one hasn't spoken since the farm went. What's he saying?
  > any
  bonnie: He's saying "Again".
  > any`})]);

export default [five,labels,side,picture,under,box,river,hour,yours,hat,circus];
