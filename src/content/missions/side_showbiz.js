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
 'A blues record is selling in every store in Texas under a false name. The woman who really sings on it washes sheets in a Dallas hotel. She found out this morning, when she heard herself in a store.',{
 setup:{hour:18,weather:'clear'},
 rewards:{money:40,sympathy:5,fame:2,items:{phonograph_record:1,sheet_music:1},unlock:{flags:{show_five_done:true}}},
 medals:[{id:'tone',text:'Play it well: accuracy over 60%',test:'accuracy>60'},{id:'unseen',text:'Nobody at the hotel saw you',test:'stealth'}],
 news:{headline:'RECORDING MAN MISLAYS HIS LUGGAGE',body:'Mr. Carlisle Stroop of Regent Records reports that somebody has stolen papers and other property from his room at the Adolphus Annex. He offers a hundred dollars to get them back.'}},[
 talk('lila_fontaine',`lila_fontaine: Sit down and listen to this record.
  Phonograph: (A woman sings, low and slow.) "I hung out the sheets, and the sky came down..."
  bonnie: She's good. Who is that?
  > any
  > st_clair: I know that record. They play it in Harlem. Who is that?
  > ma_barker: I know that song. I've heard it on the radio. Who is that?
  lila_fontaine: The label says "Miss Dolly Vane". But there is no Dolly Vane. This is Ruthanne Poole. She does the laundry here. This morning she walked past Levy's Furniture and heard herself singing on their record player.
  ruthanne: I recorded six songs two years ago, in a hotel room, for a man named Stroop. He paid me five dollars for each. Then he told me they'd turned out badly, and he couldn't sell them.
  clyde: How many has he sold?
  > any
  > dillinger: How many has he sold?
  ruthanne: The boy in the store told me ninety thousand.`,{...cp,music:'speakeasy',spawn:[who('lila_fontaine',inn('dallas_jazz',1,1)),soul('ruthanne','woman_town','Ruthanne Poole',inn('dallas_jazz',-2,1))]}),
 go(front('dallas_pawn',3,3),7,'Take Ruthanne to the lawyer above the pawn shop',{...cp,spawn:[soul('baines','man_town','J. Whitfield Baines, attorney',front('dallas_pawn',2,2)),soul('ruthanne','woman_town','Ruthanne Poole',front('dallas_pawn',4,3))]}),
 talk('baines',`baines: I'm J. Whitfield Baines, attorney at law. What can I do for you, Miss Poole?
  baines: Did you sign a contract with this Mr. Stroop?
  ruthanne: No. He gave me a paper. It said he'd own my songs forever, so I didn't sign it. I only took the thirty dollars for the day's work.
  baines: I wrote to his office. They say you did sign, with an X, because you can't write.
  ruthanne: I used to be a schoolteacher!
  bonnie: Then he put that X there himself.
  > any
  > kelly: Then he put that X there himself.
  > nelson: Then he put that X there himself. Where is he?
  baines: Yes, and I could prove it in court, if I had the contract. I can't tell you to steal it. But Mr. Stroop is at the Adolphus Annex tonight, recording in room 610.`),
 use(back('dallas_jazz',2,4),'Ask Deacon Shaw about the music','Deacon Shaw writes down music for many singers in Deep Ellum. Ask him if he wrote down Ruthanne\'s songs',{hold:2,spawn:[who('deacon_shaw',back('dallas_jazz',2,4))],
  say:`deacon_shaw: Yes. Miss Poole sang the songs to me, and I wrote them down, in April 1930. The date is on the page. So this proves that they're hers.
  clyde: Do you always write the date on them?
  > any
  deacon_shaw: Since 1922. That year I sold a song of my own for nine dollars, and another man put his name on it. It's famous now, and I couldn't prove that it was mine. Take this page to Mr. Baines.`,onDone:{flags:f('show_ruth_page')}}),
 pick('Mr. Stroop is recording in room 610 of the hotel. There is a guard on the stairs. How do you get in?',[
  ['band','Go in as musicians. He needs a saxophone player tonight','band'],
  ['laundry','Go in with the laundry cart. Ruthanne has the keys','laundry']],cp),
 lab('band'),
 st('minigame','Play for Mr. Stroop while the others search the room',{game:'sax',opts:{song:'sheets_and_sky',tempo:66},hour:21,music:null,spawn:[soul('stroop','banker','Mr. Carlisle Stroop',inn('dallas_hotel',2,-2,{level:'top'}),'work')],
  say:`stroop: Very nice! I pay five dollars for each song. Just sign here.
  bonnie: Can we listen to the recording first?
  > any
  stroop: I'm afraid it didn't turn out well. They never do.`}),
 jump('room'),
 lab('laundry'),
 st('sneak','Go up the back stairs with the laundry cart',{at:inn('dallas_hotel',3,-3,{level:'top'}),radius:4,detectors:['stair_a','stair_b'],hour:21,music:'tension',
  spawn:[soul('stroop','banker','Mr. Carlisle Stroop',inn('dallas_hotel',2,-2,{level:'top'}),'work'),cop('stair_a','Stroop\'s man',inn('dallas_hotel',0,1,{level:'top'}),{preset:'gangster',faction:'guard'}),cop('stair_b','Hotel detective',inn('dallas_hotel',-3,2),{preset:'guard',faction:'guard'})],
  say:`ruthanne: Push the cart and look tired. Nobody looks at the laundry women.
  > any: Push the cart and look tired. Nobody looks at the laundry staff.`}),
 lab('room'),
 st('minigame','Open the trunk under the bed',{game:'lockpick',opts:{difficulty:2,label:'Regent Records, sample trunk'},...cp}),
 pick('There are two things in the trunk: the false contract with the X, and the six wax masters, from which all the records are made. Somebody is coming up the stairs. You can only carry one.',[
  ['paper','The contract. It proves that he lied','paper','show_ruth_contract',{sympathy:2}],
  ['wax','The masters. Without them he can\'t make any more records','wax','show_ruth_wax',{sympathy:2}]],{timeLimit:25}),
 lab('paper'),
 st('escape','Get the contract out of the hotel, and lose anybody who follows you',{heatBelow:1,heat:1.5,music:'chase'}),
 jump('home'),
 lab('wax'),
 st('deliver','Drive to the Jazz Hall carefully. The wax masters break easily',{item:'wax_box',at:'dallas_jazz',timeLimit:240,failMessage:'The wax masters got warm on the way, and the songs on them are lost.',music:'chase',spawn:[thing('wax_box',inn('dallas_hotel',2,-3,{level:'top'}),'Six wax masters')],
  say:`clyde: What happens if they get warm?
  > any
  bonnie: The wax melts, and then the songs are gone. So drive fast, but carefully.
  > any
  > if party 2`}),
 lab('home'),
 talk('ruthanne',`stroop: (on the telephone) To whoever took my property: I'm a reasonable man. I'll pay that girl five hundred dollars to get it back.
  lila_fontaine: It's Mr. Stroop. He wants to talk to you, Ruthanne.
  ruthanne: Mr. Stroop? This is Ruthanne Poole. No, sir. You can't buy it. They're my songs, and I'm going to court. Good night.
  ruthanne: Five hundred dollars! I've never had that much money in my life. Did I do the right thing?
  bonnie: Yes, you did.
  > any: Yes, you did.
  > nelson: I'd have taken the money. But yes, you did.
  > floyd: Yes, ma'am, you did.`,{...cp,spawn:[who('lila_fontaine',inn('dallas_jazz',1,1)),soul('ruthanne','woman_town','Ruthanne Poole',inn('dallas_jazz',-2,1)),soul('stroop','banker','Mr. Carlisle Stroop',inn('dallas_hotel',2,-2,{level:'top'}))]}),
 ...either('show_ruth_contract',[end('paper','Mr. Baines has the contract now, and the page of music with the date on it. He will take Mr. Stroop to court.')],
  [end('wax','Regent Records can sell the records that it has already made, but it can\'t make any new ones. The masters are kept in the ice house behind the Jazz Hall.')])]);

// ============================================================ part two
const labels=mission('labels','Nine Thousand Labels',[1932,12,19],'deacon_shaw','dallas_jazz',
 'Regent Records is sending nine thousand of Ruthanne\'s records to the stores for Christmas, with the wrong name on them. Her friends want to paste the right name on every one before morning.',{after:'five_dollars',
 setup:{hour:20,weather:'cloudy'},
 rewards:{money:60,sympathy:7,fame:3,items:{phonograph_record:2},unlock:{flags:{show_labels_done:true}}},
 medals:[{id:'dawn',text:'Finished before dawn: under 15 minutes',test:'time<900'},{id:'truck',text:'The records break easily. Truck above 70%',test:'vehicleHealth>70'}],
 news:{headline:'WHO IS RUTHANNE POOLE?',body:'People who bought a popular record for Christmas were surprised to find that the singer is not Miss Dolly Vane, but Miss Ruthanne Poole. Her name is printed on every label. Regent Records does not know how that happened.'}},[
 talk('deacon_shaw',`deacon_shaw: Good evening, everybody. Come in and shut the door. Mr. Baines will explain why we're here.
  baines: The court won't hear Miss Poole's case until June. But tonight Regent Records sends nine thousand of her records to the stores, with the name "Dolly Vane" on them. After Christmas everybody will know the wrong name.
  sylvester: I'm Sylvester Poole, Ruthanne's brother. I have a print shop. I've printed nine thousand new labels, with her real name.
  clyde: So you want to paste them over the old ones, tonight, on all nine thousand records?
  > any
  > ma_barker: So you want to paste them over the old ones, tonight, on all nine thousand records?
  > kelly: So you want to paste them over the old ones, tonight, on all nine thousand records?
  deacon_shaw: Yes. Sixty people from this street will help. But first we need the records. They're in a truck at the Regent warehouse, behind the market, and there's a watchman.
  ruthanne: And before morning you put them all back, so Regent sends them out itself.`,{...cp,music:'speakeasy',spawn:[who('deacon_shaw',inn('dallas_jazz',1,1)),soul('ruthanne','woman_town','Ruthanne Poole',inn('dallas_jazz',-2,1)),soul('baines','man_town','J. Whitfield Baines, attorney',inn('dallas_jazz',3,0)),soul('sylvester','worker','Sylvester Poole',inn('dallas_jazz',-4,0))]}),
 st('sneak','Get to the Regent truck behind the Farmers Market',{at:open('dallas_market',22,10),radius:5,detectors:['wm_a','wm_b'],...cp,music:'tension',spawn:[cop('wm_a','Regent watchman',open('dallas_market',14,-6),{preset:'guard',faction:'guard',weapon:'bat'}),cop('wm_b','Regent watchman',open('dallas_market',30,18),{preset:'guard',faction:'guard',weapon:'bat'}),car('regent','truck_flatbed','dallas_market',22,{color:0x6b1f2a})]}),
 st('steal','Take the truck with the nine thousand records',{vehicle:'regent',say:`bonnie: It says "fragile" on all the boxes.
  > any
  clyde: Then I'll drive slowly.
  > any
  > if party 2`}),
 st('deliver','Bring the truck to the back of the Jazz Hall. Avoid the potholes',{vehicle:'regent',at:back('dallas_jazz',0,8),...cp,failIf:[{vehicleDestroyed:'regent'}]}),
 use(back('dallas_jazz',3,5),'Take a box to the barbershop','Carry the boxes in: some to the barbershop, some to the bandstand, some to the kitchen',{hold:5,hour:23,music:'speakeasy',spawn:[ped('pasters','woman_town','Neighbor with a brush',inn('dallas_jazz',0,2),'work',{count:7,spread:5}),who('moses_tate',inn('dallas_jazz',4,2)),who('bessie_tate',inn('dallas_jazz',-4,3))],
  say:`bessie_tate: Brush the paste on, put the label on, press it flat, and pass it on! Lonnie, that one's upside down!
  moses_tate: I've done two hundred already.
  ruthanne: My name is on every single one. I keep looking at it.`}),
 st('minigame','Paste the labels in time with the music',{game:'sax',opts:{song:'sheets_and_sky',tempo:120,label:'Sheets and Sky, at double speed'}}),
 talk('deacon_shaw',`sylvester: There's one more box here, but it's a different record. "Magnolia Rag. Words and music by Carlisle Stroop."
  deacon_shaw: Let me see that.
  deacon_shaw: That's my song. That's the one I sold for nine dollars in 1922. There's a wrong note in bar nine that I left in, and it's still there.
  moses_tate: Deacon, I've known that song for ten years. You never told me you wrote it.
  deacon_shaw: I couldn't prove it, so I didn't say anything.`,{...cp,music:'sorrow'}),
 pick('It is ten to five in the morning. Two boxes of Ruthanne\'s records are not finished. There is also the box with the Deacon\'s song, and the press is still running. There is not enough time for both.',[
  ['deacon','Print new labels for the Deacon: "Magnolia Rag, by R. Shaw". The truck will be late','deacon','show_deacon_named',{sympathy:3,opinions:{deacon_shaw:35}}],
  ['finish','Finish Ruthanne\'s records. The Deacon says so himself','finish','show_ruth_all',{sympathy:1,opinions:{deacon_shaw:10}}]]),
 lab('deacon'),
 use(inn('dallas_jazz',-4,0),'Set the type','Print five hundred labels for the Deacon',{hold:5,say:`sylvester: What name should I print, Deacon?
  deacon_shaw: "R. Shaw", please. That's how I signed it in 1922.`}),
 st('race','You are late. Get the truck back to the market before the train crew comes',{checkpoints:[road('dallas_pawn'),road('dallas_hotel'),road('dallas_market',22)],laps:1,rivals:[],timeLimit:150,failMessage:'The train crew came to the market, and the truck was not there.',...cp,music:'chase',spawn:[car('regent','truck_flatbed','dallas_jazz',10,{color:0x6b1f2a})]}),
 jump('back'),
 lab('finish'),
 st('deliver','Put the truck back where it was',{vehicle:'regent',at:road('dallas_market',22),...cp}),
 lab('back'),
 st('hold_up','The watchman is awake, and he has a record in his hand',{key:'wm_a',spawn:[cop('wm_a','Regent watchman',open('dallas_market',18,10),{preset:'guard',faction:'guard',weapon:'bat',essential:true})],
  say:`wm_a: You brought the truck back? I thought it was stolen! I've been sitting here for two hours, afraid to tell my boss.
  bonnie: You don't have to tell him. Nothing's missing. You never saw us.
  > any
  > st_clair: You don't have to tell him. Nothing is missing, and you never saw us. Here are ten dollars.
  wm_a: It says "Ruthanne Poole" on this one. I know her. She does my mother's laundry. That's her singing?`}),
 st('wait','Watch the train crew load the records',{seconds:7,hour:6,say:`ruthanne: There they go. All nine thousand.
  clyde: Where are they going?
  > any
  ruthanne: Tulsa, Memphis, St. Louis. It's on the boxes. People there will hear my name.`}),
 ...either('show_deacon_named',[end('deacon','In January a bandleader from St. Louis wrote to "Mr. R. Shaw" and asked about a wrong note in bar nine. It was the first letter that the Deacon ever got about his song.')],
  [end('finish','All nine thousand records have Ruthanne\'s name on them. The Deacon\'s song still has the wrong name. He kept one of the records.')])]);

// ============================================================ part three
const side=mission('other_side','The Other Side of the Record',[1933,3,18],'lila_fontaine','dallas_jazz',
 'Tonight Ruthanne Poole sings on the radio for half the country. But in the concert hall the audience is divided by a rope, white in front and black behind, and her own mother has to stand at the back.',{after:'labels',
 setup:{hour:18.5,weather:'clear'},
 rewards:{money:100,sympathy:8,fame:6,items:{harmonica:1},unlock:{flags:{show_side_done:true}}},
 medals:[{id:'air',text:'On the air in time: under 16 minutes',test:'time<960'},{id:'peace',text:'Nobody is hurt at a party: no killing',test:'noKills'}],
 news:{headline:'BROADCAST COMES FROM WRONG ADDRESS',body:'Last night\'s concert on Station WDT did not come from the Elm Street Jazz Hall as planned, but from Pearl\'s, a small place in the country, where nobody was kept apart. The station has received four thousand letters about it, nearly all of them friendly.'}},[
 talk('ruthanne',`lila_fontaine: Ruthanne won't come out of her dressing room, and she's on the radio in forty minutes.
  ruthanne: There's a rope across the hall! The white people sit in front of it, and there are four rows of empty chairs. My mother has to stand behind it, next to the kitchen. She came to hear me sing!
  Hall manager: It's the law, miss! If I take the rope away, they'll close the hall!
  ruthanne: Then I won't sing. Tell the radio people I\'m sick.
  bonnie: Is there a place where you would sing?
  > any
  > floyd: Is there a place where you would sing, Miss Ruthanne?
  ruthanne: Yes. Pearl's. Everybody sits together there.
  lila_fontaine: Pearl's is an hour south of here, in the middle of a field. It doesn't even have a telephone line.
  ruthanne: They asked me where I'd sing. I'd sing there.`,{...cp,spawn:[who('lila_fontaine',inn('dallas_jazz',1,1)),soul('ruthanne','woman_town','Ruthanne Poole',inn('dallas_jazz',-3,-2))]}),
 st('collect','Split up. Take the microphone, the amplifier and the drum of wire from the radio men',{keys:['mic','amp','wire'],...cp,spawn:[thing('mic',inn('dallas_jazz',0,-3),'WDT microphone'),thing('amp',roof('dallas_hotel',-2,1),'Remote amplifier, WDT'),thing('wire',back('dallas_garage',3,4),'Drum of telephone wire')],
  say:`clyde: How do we get her song from a field to the radio station?
  > any
  bonnie: Through a telephone line. There's one along the road. We climb up a pole and connect our wire to it.
  > any
  > kelly: Through a telephone line. There's one along the road. We climb up a pole and connect our wire to it.`}),
 st('enter','Get Ruthanne, her mother and the band into the bus outside',{vehicle:'bus',spawn:[car('bus','bus','dallas_jazz',14),ped('mother','woman_town','Mrs. Poole',front('dallas_jazz',4,4),'follow',{essential:true}),who('deacon_shaw',front('dallas_jazz',6,4))]}),
 st('deliver','Drive south to Pearl\'s. The whole audience is following you in their cars',{vehicle:'bus',at:'juke_joint',timeLimit:330,failMessage:'You took too long. The audience has turned around and gone home.',...cp,music:'speakeasy',failIf:[{vehicleDestroyed:'bus'}],spawn:[who('pearl_washington',front('juke_joint',1,3))],
  say:`deacon_shaw: There are sixty cars behind us. The whole audience is coming.
  ruthanne: Which half? The white people or the black people?
  deacon_shaw: All of them.`}),
 talk('pearl_washington',`pearl_washington: Sixty cars? I can't feed that many people! I've got one ham!
  lila_fontaine: Hello, Pearl. Can Ruthanne sing here tonight, on the radio?
  pearl_washington: Of course she can. Come in and help me move the tables.
  Mr. Stroop: I'm Carlisle Stroop of Regent Records. This is a court order. Miss Poole may not sing anywhere without my permission.
  pearl_washington: This is my land, mister, and this is my shotgun. Get off it.`,cp),
 use(open('juke_joint',46,-20),'Climb the pole and connect the wire','One of you climbs the telephone pole. One of you holds the lamp',{hold:6,...cp,say:`Operator: Number, please? Hello? Who is this?
  bonnie: Connect me to station WDT in Dallas, please. It's for the concert. And then turn on your radio, miss, you'll like it.
  > any: Connect me to station WDT in Dallas, please. It's for the concert. And then turn on your radio, miss, you'll like it.
  > nelson: Connect me to station WDT in Dallas. It's for the concert. And hurry up.`}),
 st('defend','She is on the air. Keep Stroop\'s men away from the wire until the end of the song',{at:open('juke_joint',46,-20),seconds:75,music:'speakeasy',
  waves:[{delay:5,spawn:[foe('cut_a','Stroop\'s man',open('juke_joint',74,-30),'bat'),foe('cut_b','Stroop\'s man',open('juke_joint',70,-6),'fists')]},{delay:40,spawn:[foe('cut_c','Stroop\'s man',open('juke_joint',60,-50),'bat'),foe('cut_d','Stroop\'s man',open('juke_joint',80,-16),'revolver')]}],
  say:`ruthanne: This is Ruthanne Poole. I'm singing for you from Pearl's, because everybody can sit where they like here. "I hung out the sheets, and the sky came down..."`}),
 cut('The other side',[{cam:{at:{spawn:'ruthanne2'},from:[1.6,1.6,2.6],look:{spawn:'ruthanne2'},fov:32,move:[-0.4,0,0]},dur:6,lines:L(`ruthanne2: I have one more song. It's a new one, and it isn't on any record.`)},
  {cam:{at:{spawn:'pearl_washington'},from:[-2.2,1.7,3],look:{spawn:'pearl_washington'},fov:36},dur:6,lines:L(`pearl_washington: Look at that. The banker's dancing with my cook.`)}],
  {...cp,spawn:[soul('ruthanne2','woman_town','Ruthanne Poole',inn('juke_joint',0,-1)),who('pearl_washington',inn('juke_joint',2,1))]}),
 talk('ruthanne2',`ruthanne2: A man from New York just telephoned. He wants me to sing in forty cities, and my name would be on all the posters.
  ruthanne2: But he says there'd be a rope in most of the halls. You've seen more of the country than I have. Should I do it?`,{music:'sorrow'}),
 pick('Ruthanne wants honest advice.',[
  ['truth','"Everybody would know your face, and you could never live here in peace again. I\'d stay."','truth','show_ruth_stays',{sympathy:2}],
  ['go','"Do it. It\'s hard, but in forty cities they would have to print your real name."','go','show_ruth_goes',{sympathy:2}],
  ['ask','"Don\'t ask us. Ask yourself what you want, and make them agree to it."','ask','show_ruth_terms',{sympathy:3}]]),
 lab('truth'),end('truth','She stayed. She is a schoolteacher again, and she sings at Pearl\'s on Saturdays. People come from as far away as Memphis to hear her.'),jump('done'),
 lab('go'),end('go','She went, and sang in all forty cities. Her name was on every poster. She wrote to Pearl from every town, and the last letters say how tired she is.'),jump('done'),
 lab('ask'),end('ask','She told New York that she would only sing in halls without a rope. Most of them refused. She sang in the eleven cities that agreed.'),
 lab('done')]);

// ============================================================ the film crew
const picture=mission('picture','It\'s Only a Picture',[1932,10,20],'dixie_rowe','kilgore_saloon',
 'A movie company is filming a bank robbery at the Kilgore bank on Thursday. The whole town has been told that the shooting is only pretend, and the bank guards have been given blank cartridges. But the robbery is real.',{
 setup:{hour:9,weather:'clear'},
 rewards:{money:120,sympathy:2,fame:7,items:{camera_film:2,movie_magazine:1},unlock:{flags:{show_picture_done:true}}},
 medals:[{id:'cut',text:'Done quickly: under 14 minutes',test:'time<840'},{id:'extras',text:'Nobody in the crowd dies: no killing',test:'noKills'}],
 epilogue:'The Kilgore Drillers Bank does not allow cameras inside anymore.'},[
 talk('dixie_rowe',`dixie_rowe: I'm going to be in a picture! They're filming at the bank today. I get to scream and faint.
  dixie_rowe: It's called "Oil and Bullets", and it's about a bank robbery. The sheriff has closed the street for them, and everybody in town is going to watch.
  clyde: They're filming a robbery in a real bank?
  > any
  > nelson: They're filming a robbery in a real bank?
  dixie_rowe: Yes. And they still need two people to play bandits. It pays five dollars a day. I told them I knew somebody.
  bonnie: Why did you think of us?
  > any
  > st_clair: Why did you think of us?
  dixie_rowe: Because you look like bank robbers. I mean, in a good way.`,{...cp,spawn:[who('dixie_rowe',front('kilgore_saloon',2,3))]}),
 go(road('kilgore_bank',0),10,'Go to the director outside the Kilgore Drillers Bank',{...cp,spawn:[soul('orr','man_town','Maximilian Orr, director',road('kilgore_bank',4,1),'work'),soul('heavy','gangster','First Bandit',road('kilgore_bank',-4,1)),prop('tripod','crate',road('kilgore_bank',7,-1)),ped('crowd','woman_town','Kilgore resident',front('kilgore_bank',12,14),'idle',{count:6,spread:6}),cop('bguard','Bank guard',road('kilgore_bank',1,3),{preset:'guard',faction:'guard',essential:true}),who('dixie_rowe',front('kilgore_bank',7,10))]}),
 talk('orr',`orr: Are you the new bandits? You look too friendly. Can you look angry for me?
  clyde: Like this?
  > any
  > nelson: Like this?
  > ma_barker: Like this?
  orr: It'll do. Stand by the door, hold this gun, and don't do anything. The other four know what to do.
  bguard: They gave me blank cartridges. They make a loud bang, but nothing comes out.
  bonnie: Who gave you those? And where are your real ones?
  > any
  bguard: The movie people took them away, for safety. All the guards had to give them up.`),
 st('minigame','Rehearsal. Shoot at some bottles for Mr. Orr',{game:'shooting_gallery',opts:{difficulty:1,label:'Shoot the bottles'},say:`orr: Stop, stop! You hit every one of them. Actors don't shoot that well.`}),
 st('collect','Something is wrong here. Split up and look at the camera, the van and the script',{keys:['reel','bags','script'],...cp,spawn:[thing('reel',road('kilgore_bank',8,-1),'Film magazine, empty'),thing('bags',back('kilgore_bank',3,5),'Twelve mail sacks, folded'),thing('script',road('kilgore_bank',-6,-1),'"Oil and Bullets", 1 page')],
  say:`bonnie: The script is only one page long. "They go in. They come out. They drive east."
  > any
  clyde: There's no film in that camera.
  > any
  > dillinger: There's no film in that camera.
  bonnie: And the guards can't shoot. This isn\'t a movie. They\'re going to rob the bank for real.
  > any`}),
 cut('Scene one, take one',[{cam:{at:{spawn:'orr'},from:[2,1.7,3.4],look:{spawn:'orr'},fov:36},dur:6,lines:L(`orr: Quiet, please! Sheriff, hold the door open for the bandits. Thank you. And... action!`)},
  {cam:{at:{spawn:'heavy'},from:[-2,1.5,4],look:{spawn:'heavy'},fov:40,move:[0.6,0,-0.4]},dur:5,lines:L(`heavy: This is a robbery! Fill these sacks with money. No, lady, really. This is a real robbery!
   Bank teller: Isn't he a good actor!`)}]),
 pick('Four men are robbing the bank for real. The whole town is applauding, because everybody thinks it is a movie. What do you do?',[
  ['stop','Stop them. That money is the oil workers\' wages','stop','show_picture_stopped',{sympathy:5}],
  ['steal','Let them carry the money out to the van. Then steal the van','steal','show_picture_stolen',{sympathy:-3}],
  ['film','Dixie\'s friend is a photographer with a real camera. Film the robbers\' faces as evidence','film','show_picture_filmed',{sympathy:3,fame:4}]],cp),
 lab('stop'),
 st('eliminate','Stop the bandits. The guards only have blanks, so nobody else can',{keys:['band_0','band_1','band_2'],heat:1,music:'shootout',spawn:[foe('band','Bandit',road('kilgore_bank',0,2),'revolver',{count:3,spread:5})],
  say:`Kilgore resident: Look at that! It looks so real!
  dixie_rowe: (screaming) Was that right? Do I faint now?`}),
 jump('orr'),
 lab('film'),
 st('photograph','Film all four bandits with the money, so their faces can be seen',{key:'heavy',say:`bonnie: Hold the sacks up a little! And look over here, please! Thank you!
  > any
  > kelly: Hold the sacks up a little! And look over here! Thank you!
  heavy: Wait a minute. That camera has film in it! Get it!`}),
 st('eliminate','They want the camera. Do not let them take it',{keys:['band_0','band_1'],heat:1,music:'shootout',spawn:[foe('band','Bandit',road('kilgore_bank',2),'bat',{count:2,spread:5})]}),
 lab('orr'),
 st('chase','Mr. Orr is escaping in the van with the first four sacks. Follow him',{key:'van',distance:12,path:[road('kilgore_bank',70),'kilgore_field','shreveport_docks'],...cp,music:'chase',failIf:[{dead:'orr_d'}],spawn:[soul('orr_d','man_town','Maximilian Orr, director',road('kilgore_bank',30),'drive'),car('van','truck_mail','kilgore_bank',30,{driver:'orr_d'})]}),
 st('hold_up','Catch Mr. Orr',{key:'orr_d',say:`orr_d: You two are very good. Please don't shoot me. I could make you famous.
  clyde: Was there ever a real film?
  > any
  orr_d: There was supposed to be. I had a script, but nobody would lend me money for a camera. So I used the script to rob a bank instead.`}),
 st('deliver','Take the wages back to the Drillers Bank',{vehicle:'van',at:'kilgore_bank',say:`Kilgore resident: Look, now they're bringing the money back! What kind of movie is this?`}),
 ...either('show_picture_filmed',[end('film','The four bandits were recognized from the film and arrested. The film itself was shown at the Kilgore dance hall for three weeks. Dixie Rowe screams in it.')],
  [end('stop','The oil workers got their wages. The newspaper printed a photograph of the sheriff holding the door open for the robbers. Dixie Rowe was paid her five dollars.')]),
 jump('done'),
 lab('steal'),
 st('steal','Mr. Orr has loaded the money into the van. Take the van',{vehicle:'van',spawn:[car('van','truck_mail','kilgore_bank',30)],onDone:{money:900,heat:2.5}}),
 st('escape','The sheriff has understood that the robbery is real. Get away',{heatBelow:1,music:'chase',say:`orr: Stop! That's my van! I need that money!
  bonnie: Drive! The sheriff's finally noticed.
  > any`}),
 end('steal','The oil workers had to wait nine days for their wages. Nobody in Kilgore could describe the robbers, because everybody had thought they were actors.'),
 lab('done')]);

// ============================================================ impostors
const under=mission('understudies','The Understudies',[1933,11,4],'nora_lyle','drive_diner',
 'Two people who say they are you are robbing stores in four counties. They are very polite, and people like them. Nora Lyle at the Sixty-Six Diner has met them.',{
 setup:{hour:12,weather:'clear'},heatMax:3,
 rewards:{money:60,sympathy:4,fame:5,items:{grease_paint:1,false_moustache:1},unlock:{flags:{show_under_done:true}}},
 medals:[{id:'cast',text:'None of the actors dies: no killing',test:'noKills'},{id:'show',text:'In time: under 15 minutes',test:'time<900'}],
 epilogue:'The Dove Players have a new play, and they do not use real names in it anymore.'},[
 talk('nora_lyle',`nora_lyle: I know you from the newspaper. But somebody was here yesterday who said the same name, and it wasn't you.
  clyde: We weren't here yesterday.
  > any: I wasn't here yesterday.
  nora_lyle: No. Those two said they were you. They robbed the salesman in the last booth, gave half the money to my waitress, and washed their own dishes. They've done it in four counties.
  bonnie: Somebody's pretending to be us?
  > any: Somebody's pretending to be me?
  > nelson: Somebody's pretending to be me? And he's being nice?
  > st_clair: Somebody is pretending to be me? Who?
  nora_lyle: They left this paper on the table. It's for a theater. I think they're actors.`,{...cp,spawn:[who('nora_lyle',inn('drive_diner',0,-1))]}),
 st('collect','Look at what they left in the last booth',{keys:['playbill'],spawn:[thing('playbill',inn('drive_diner',4,1),'Playbill: the Dove Players, in "Her Honor at Stake"')],say:`bonnie: "The Dove Players. Fourteen actors." There's a list of towns on the back. The last one is the fairground here.
  > any`}),
 go(open('kansas_racetrack',40,28),12,'Find the Dove Players at the County Fairground',{...cp,spawn:[who('roscoe_finn',open('kansas_racetrack',34,22)),soul('percy','man_town','Mr. Percival Dove',open('kansas_racetrack',44,34)),soul('marguerite','woman_town','Mrs. Marguerite Dove',open('kansas_racetrack',47,34)),ped('troupe','man_town','Dove Player',open('kansas_racetrack',50,40),'sit',{count:5,spread:5})],
  say:`roscoe_finn: Come and see the famous outlaws, only ten cents! Oh. You're the real ones. The actors are around the back. Please don't hurt them, they owe me rent.`}),
 cut('Notices',[{cam:{at:{spawn:'percy'},from:[1.6,1.6,3],look:{spawn:'percy'},fov:36},dur:6,lines:L(`percy: "Put your hands up, friend. We only rob the rich." Is that how he would say it, Marguerite?`)},
  {cam:{at:{spawn:'marguerite'},from:[-1.6,1.6,3],look:{spawn:'marguerite'},fov:36},dur:6,lines:L(`marguerite: Percival, be quiet. They're standing behind you. The real ones.`)}]),
 talk('percy',`percy: Please don't shoot! We're only actors. Our theater closed down, and nobody paid us.
  marguerite: We hadn't eaten for days. Percival went into a store with a toy pistol in his pocket, from a play. He put it on the counter while he looked for his money. The man thought it was a robbery, and gave us forty dollars.
  percy: Then he asked if we were you, the famous outlaws. And I said yes. It worked so well that we did it again.
  clyde: Is that supposed to be me? Do I really walk like that?
  > any
  > ma_barker: Is that supposed to be me? I have never carried a machine gun in my life.
  > kelly: Is that supposed to be me? You're holding the gun wrong.
  marguerite: Yes, dear. You drag your left foot a little. We read everything about you in the newspapers, to get it right.
  > any: We read everything about you in the newspapers, dear, to get it right.`,cp),
 talk('roscoe_finn',`roscoe_finn: There's a man at my gate with a rifle. His name's Grady Pruett. He hunts outlaws for the reward, and he's been following the actors for four counties. He thinks they're you.
  percy: But we only have a toy gun!
  bonnie: He's going to kill them, because he thinks they're us.
  > any: He's going to kill them, because he thinks they're me.`,{music:'tension'}),
 pick('Grady Pruett has come to kill you for the reward, and he thinks the actors are you. How do you save them?',[
  ['die','Let him think he did it. The actors will play your deaths on stage','die','show_under_died',{sympathy:2}],
  ['fight','Send the actors away through the back, and face him yourselves','fight','show_under_fought',{sympathy:1}]],cp),
 lab('die'),
 use('@marguerite','Practice falling down dead','Get blank cartridges and red paint, and learn from Mrs. Dove how to die on stage',{hold:5,music:'town',say:`marguerite: No, don't hold your chest. First you look surprised. Then your knees give way, and you fall.
  clyde: That's right. I've seen it. That's how it looks.
  > any
  marguerite: I'm sorry, dear. I forgot that it isn't a play for you.`}),
 st('minigame','Learn your last words',{game:'poem',opts:{difficulty:2,label:'"Tell my mother that I..."'}}),
 st('survive','The show is starting. Stand on the roof of the grandstand in front of six hundred people, and pretend to be shot',{seconds:30,at:open('kansas_racetrack',10,-20,{layer:'roof'}),music:'shootout',disarm:true,spawn:[soul('grady','drifter','Grady Pruett',open('kansas_racetrack',30,10),'guard',{weapon:'rifle'})],
  say:`percy: You'll never take us alive!
  grady: Stand still! I can't aim!
  marguerite: I'm hit! Tell them... that I was... a great actress...`}),
 st('rescue','Pruett is shooting real bullets. Get Percival Dove off the roof',{key:'percy',at:open('kansas_racetrack',44,40),failIf:[{dead:'percy'}],...cp,say:`percy: He hit my arm! This isn't paint, Marguerite! It really hurts!
  marguerite: Lie still, Percival! You're supposed to be dead!`}),
 st('deliver','Drive the "dead" away slowly in Mr. Pruett\'s hearse',{vehicle:'hearse',at:'drive_diner',spawn:[car('hearse','hearse','kansas_racetrack',10)],music:'sorrow',onDone:{heat:-3}}),
 end('die','For nine days everybody believed you were dead, and nobody looked for you. Then somebody saw you, and it was in the newspaper.'),
 jump('done'),
 lab('fight'),
 st('escort','Get the actors to their truck behind the stables',{key:'percy',at:open('kansas_racetrack',70,44),say:`percy: Good luck! And please don't get shot!`}),
 st('eliminate','Mr. Pruett has brought friends. Stop them',{keys:['grady_a','grady_b','grady_c'],...cp,music:'shootout',spawn:[foe('grady_a','Grady Pruett',open('kansas_racetrack',10,30),'rifle',{health:130}),foe('grady_b','Pruett\'s cousin',open('kansas_racetrack',0,36),'shotgun'),foe('grady_c','Pruett\'s cousin',open('kansas_racetrack',18,40),'revolver')]}),
 talk('marguerite',`marguerite: We saw it from the truck. It wasn't like it is on the stage at all.
  bonnie: What's different on the stage?
  > any
  marguerite: On the stage nobody screams for that long.`,{music:'sorrow'}),
 end('fight','The Dove Players went back to the theater. Their new play about two outlaws is doing well. In the last act the outlaws get away.'),
 lab('done')]);

// ============================================================ a stage magician
const box=mission('box','The Woman in the Box',[1932,12,3],'hazel_quinn','dallas_theatre',
 'On Saturday a magician made his assistant disappear on stage in Dallas, and nine hundred people clapped. But she never came back, and he does not know where she is. The police think he killed her.',{
 setup:{hour:19,weather:'rain'},
 rewards:{money:90,sympathy:4,fame:4,items:{playing_cards:1,handcuffs:1},unlock:{flags:{show_box_done:true}}},
 medals:[{id:'trick',text:'Nobody dies: no killing',test:'noKills'},{id:'neat',text:'Get out of the box unhurt',test:'noDamage'}],
 epilogue:'Hazel Quinn still plays the piano for the magic show. She says it is much better now.'},[
 talk('hazel_quinn',`hazel_quinn: I play the piano here for a magician, the Great Orsini. On Saturday he put his assistant in a box and made her disappear. That's the trick. But this time she really disappeared.
  bonnie: What do you mean? She was supposed to disappear.
  > any
  hazel_quinn: She's supposed to come back in through the lobby, in another dress. He stood there and waited for nine minutes, and she didn't come. He was so upset that he was sick.
  hazel_quinn: Her name's Lottie Bascombe, and she's my friend. Captain Teller thinks Orsini killed her. The next show starts in an hour. Please find out what happened to her before then.`,{...cp,spawn:[who('hazel_quinn',front('dallas_theatre',2,3))]}),
 go(inn('dallas_theatre',0,-4),5,'Go behind the stage and look at the box',{...cp,spawn:[soul('orsini','man_town','The Great Orsini',inn('dallas_theatre',2,-5)),soul('stage','worker','Pike Mulvey, stagehand',inn('dallas_theatre',-4,-5),'work'),prop('cabinet','crate',inn('dallas_theatre',0,-6)),thing('dress',cellar('dallas_theatre',1,-5),'Lottie\'s other dress, ironed, on a hanger'),thing('notebook',cellar('dallas_theatre',-2,-4),'A notebook with drawings of all the tricks'),thing('stub',inn('dallas_theatre',6,4),'A theater ticket for Tuesday')]}),
 talk('orsini',`orsini: I'm Orsini. My real name is Otis Orr. I didn't kill Lottie! I don't know where she is. I don't even know how the box works!
  clyde: But it's your trick.
  > any
  > dillinger: But it's your trick.
  orsini: No, it's hers. She invents all the tricks, and she builds them. I only stand there and wave my hands. I've done that for eleven years.
  stage: And he shouts at her. On Saturday he called her clumsy, in front of the whole band.`),
 st('collect','Go down through the trap door. Search below the stage, and the seats',{keys:['dress','notebook','stub'],music:'tension',say:`bonnie: Her other dress is hanging here. She ironed it and hung it up. Nobody dragged her away.
  > any
  clyde: This notebook has drawings of all the tricks. They're signed "L.B." Lottie Bascombe. So he's telling the truth. They're all hers.
  > any
  bonnie: The cellar has a grating to the storm drain, and somebody has oiled it. That's how she got out.
  > any
  > if party 2`}),
 pick('Lottie hung up her dress. The grating was oiled beforehand. And somebody sat in her favorite seat on Tuesday, three days after she disappeared. What happened to her?',[
  ['orsini','Orsini killed her. He shouted at her, and he does not know where she is','orsini','show_box_accused',{sympathy:-2}],
  ['stage','Mulvey, the stagehand, killed her. He knows the cellar, and he hates Orsini','stage'],
  ['walked','Nobody killed her. She left on her own, and came back to watch the show','walked','show_box_solved',{sympathy:2}]],cp),
 lab('orsini'),
 talk('roy_teller',`roy_teller: So Orsini did it? Good. Otis Orr, you're under arrest.
  orsini: But I love her! I never told her. I called her clumsy, and now she's gone!
  hazel_quinn: You can't take him now! The show starts in ten minutes, and nine hundred people have paid!
  roy_teller: All right. He can do his show first, in handcuffs. I'll sit in the front row and watch him.`,{spawn:[who('roy_teller',inn('dallas_theatre',4,2),{faction:'police'})],onDone:{flags:f('show_box_cuffed'),opinions:{hazel_quinn:-10}}}),
 jump('show'),
 lab('stage'),
 st('hold_up','Ask Mulvey about the grating',{key:'stage',say:`stage: Yes, I oiled it, because she asked me to! She isn't dead! She comes here every night in a black veil, and sits in the balcony, and watches him do the show without her!`}),
 lab('walked'),lab('show'),
 talk('orsini',`orsini: The audience wants to see the box trick. But I have nobody to put in the box.
  bonnie: Then I'll do it. It's all in her notebook: "Curl up small, and breathe out."
  > any: Then I'll do it. It's all in her notebook: "Curl up small, and breathe out."
  > buck: Then I'll do it. It says in her notebook: "Curl up small." I'll try.
  > ma_barker: Then I'll do it. But nobody saws me in half.
  > nelson: Then I'll do it. But if anybody laughs, I'm coming out.
  hazel_quinn: I'll play the music. When I stop, you have to be gone.`,{...cp,hour:20}),
 st('minigame','You are in the box. Find the catch before the music stops',{game:'lockpick',opts:{difficulty:3,label:'The Bascombe Cabinet'},say:`orsini: And now, ladies and gentlemen, the magic box!
  Man in the gallery: We can't hear you!`}),
 go(roof('dallas_theatre',-3,-2),5,'Go through the trap door and up the back stairs to the balcony. A woman in a black veil is sitting there',{onFoot:true,timeLimit:80,failMessage:'The woman in the black veil has left the balcony.',music:'tension',spawn:[soul('lottie','woman_town','Lady in a black veil',roof('dallas_theatre',-4,-3),'sit')]}),
 talk('lottie',`lottie: You were nine seconds late, because you breathed in. But you got out. That was good, for the first time.
  clyde: You're Lottie Bascombe. Everybody thinks you're dead. They want to arrest Orsini for it.
  > any
  lottie: I built that box, and I've done that trick four thousand times. Every night he gets the applause, and I sit in the cellar and listen. For eleven years. I wanted him to see what he is without me.
  bonnie: And what is he without you?
  > any
  lottie: A man who waves his hands. Look at him.`,{...cp,music:'sorrow'}),
 pick('On the stage Orsini does not know what to do next. He has opened the empty box and is looking for her inside.',[
  ['bill','"Go down there, and make him tell everybody that the tricks are yours."','bill','show_box_equal',{sympathy:3}],
  ['his','"Go down there, and do the show yourself. Put him in the box."','his','show_box_hers',{sympathy:3,fame:2}],
  ['leave','"Don\'t go back. There\'s a train tonight. Start over somewhere else."','leave','show_box_gone',{money:-20,sympathy:2}]]),
 lab('bill'),
 st('wait','Watch from the balcony',{seconds:8,say:`orsini: Ladies and gentlemen, I have to tell you something. I'm a fraud. All these tricks were invented by Miss Lottie Bascombe. I called her clumsy, and that was a lie. I wish she would come back.
  lottie: I'm here, Otis. You're standing on the trap door.`}),
 end('bill','The show is called "Bascombe and Orsini" now. Lottie\'s name comes first.'),jump('done'),
 lab('his'),
 st('wait','Watch from the balcony',{seconds:8,say:`lottie: Good evening. I am Lottie Bascombe. I invented these tricks. And now I shall make this man disappear.
  orsini: Lottie? It's dark in here. How do I get out? Lottie?`}),
 end('his','The Great Bascombe has the stage to herself now, and the show is sold out every night. Otis works in the cellar.'),jump('done'),
 lab('leave'),
 st('escort','Take her through the storm drain to Union Terminal without being seen',{key:'lottie',at:back('dallas_station',0,8)}),
 end('leave','Lottie Bascombe has her own show in San Francisco now. Orsini was not arrested, because she wrote to the police. He had to learn some new tricks.'),
 lab('done')]);

// ============================================================ boxing
const river=mission('river','Nobody\'s River',[1934,2,10],'knuckles_doyle','dallas_boxing',
 'In Texas it is against the law for a black man and a white man to box against each other. Two of the best boxers in the South want to do it anyway. Knuckles Doyle has found a place where the law does not reach.',{
 setup:{hour:14,weather:'cloudy'},
 rewards:{money:200,sympathy:4,fame:3,items:{championship_belt:1},unlock:{flags:{show_river_done:true}}},
 medals:[{id:'clean',text:'A clean fight: no killing',test:'noKills'},{id:'ring',text:'Bring the ring there in one piece: truck above 70%',test:'vehicleHealth>70'}],
 epilogue:'There is still a square of canvas nailed to the middle of the Wellington Bridge. On Sundays boys from both sides of the tracks practice boxing on it.'},[
 talk('knuckles_doyle',`knuckles_doyle: Irish Eddie Corrigan is boxing champion of the South. But he's never fought Solomon Reese, and Reese is better.
  clyde: Why haven't they fought?
  > any
  > nelson: Why haven't they fought?
  knuckles_doyle: Because Reese is black and Corrigan is white, and in Texas that fight is a crime. You go to jail for a year. So Eddie is the champion, and Solomon carries bags at the train station.
  knuckles_doyle: I trained them both. In 1929 they had one fight in my gym, in secret, with the blinds down. Solomon knocked him out in the fourth round. Nobody knows about it but us.
  knuckles_doyle: The river is the border between Texas and Oklahoma, and neither sheriff thinks it belongs to him. So I'm going to put a boxing ring in the middle of the bridge. I'll pay you two hundred dollars to bring it there by dark.`,{...cp,spawn:[who('knuckles_doyle',front('dallas_boxing',1,3)),car('ring_truck','truck_flatbed','dallas_boxing',10)]}),
 go(front('dallas_station',0,4),8,'Ask Solomon Reese if he will do it',{...cp,spawn:[soul('solomon','worker','Solomon Reese',front('dallas_station',2,4),'work'),who('gus_halloran',front('dallas_station',-1,4))]}),
 talk('solomon',`solomon: Can I carry your bag? Oh. Doyle sent you.
  solomon: I'm thirty-four. I've beaten Eddie once, and nobody was allowed to know. What do I get this time?
  bonnie: Half of the prize money, the same as him.
  > any
  > st_clair: Half of the prize money, the same as him, and you get it before the fight.
  solomon: That's good money. But will people see it? Will they let us finish?
  clyde: Yes. There'll be a crowd, and nobody will stop it.
  > any
  > floyd: Yes. There'll be a crowd, and nobody will stop it. I give you my word.
  solomon: Then I'll do it. Wait while I get my boxing shoes.`),
 st('deliver','Drive Solomon Reese and the boxing ring north to the Wellington Bridge',{vehicle:'ring_truck',at:road('red_river_bridge',-20),...cp,failIf:[{vehicleDestroyed:'ring_truck'}],
  say:`solomon: Drive carefully. The ring's coming loose.
  > any`}),
 use(road('red_river_bridge',0),'Set up the ring','Carry the ropes, posts and lamps to the middle of the bridge',{hold:6,hour:18,...cp,spawn:[prop('ringpost','crate',road('red_river_bridge',1,1)),who('knuckles_doyle',road('red_river_bridge',-2,1)),soul('eddie','man_town','Irish Eddie Corrigan',road('red_river_bridge',5,1)),soul('morrow','gangster','Lucky Morrow, manager',road('red_river_bridge',7,-1)),ped('crowd','worker','Fight fan',road('red_river_bridge',-12),'idle',{count:8,spread:5}),soul('solomon','worker','Solomon Reese',road('red_river_bridge',-5,-1))],
  say:`knuckles_doyle: A man asked me where the white people have to stand. I told him it's a bridge, and he can stand where he likes.`}),
 st('collect','Eddie\'s manager has been alone with the gloves. Check both corners and the water bucket',{keys:['glove','bucket'],spawn:[thing('glove',road('red_river_bridge',6,1),'Eddie\'s left glove. It is too heavy'),thing('bucket',road('red_river_bridge',-6,-1),'Reese\'s water. It smells of medicine')],
  say:`bonnie: This glove's too heavy. There's a piece of lead sewn into it.
  > any
  > dillinger: This glove's too heavy. There's a piece of lead sewn into it.
  clyde: And somebody put sleeping medicine in Reese's water. That was Morrow, Eddie's manager. Does Eddie know about this?
  > any`}),
 pick('Morrow wants to make sure Eddie wins. Eddie is sitting in his corner and does not know. The fight starts in two minutes.',[
  ['tell','Give Eddie the heavy glove, so he finds out himself','tell','show_river_told',{sympathy:3}],
  ['swap','Swap the buckets, so Morrow drinks the water himself','swap','show_river_swapped',{sympathy:1}]]),
 lab('tell'),
 talk('eddie',`eddie: This glove's too heavy. What's in it?
  morrow: It's a piece of lead, kid. So we can be sure.
  eddie: Solomon beat me in 1929, and nobody knows. I've been ashamed of it ever since. I want to fight him fairly. Take that glove off me and give me a real one.`),
 jump('bell'),
 lab('swap'),
 st('plant','Swap the buckets while Morrow is not looking',{item:'laudanum',at:road('red_river_bridge',8,-1),say:`morrow: That's good water. I feel so tired all of a sudden.`}),
 lab('bell'),
 st('minigame','Help in Reese\'s corner. Give him water and ice, and tell him what you see',{game:'arm_wrestle',opts:{difficulty:3,rounds:8,label:'Rounds one to eight'},...cp,music:'shootout',
  say:`solomon: He's good. He's much better than he was in 1929.
  bonnie: He drops his left hand before he hits. Watch for it.
  > any
  > ma_barker: He drops his left hand before he hits. Watch for it.
  solomon: So do I. Doyle taught us both.`}),
 st('defend','Morrow\'s friends have bet on Eddie, and they are coming from both ends of the bridge with rifles. Stop them',{at:road('red_river_bridge',0),seconds:55,music:'shootout',waves:[{delay:3,spawn:[foe('bet_a','Gambler',road('red_river_bridge',24),'rifle'),foe('bet_b','Gambler',road('red_river_bridge',-24),'bat')]},{delay:28,spawn:[foe('bet_c','Gambler',road('red_river_bridge',30),'revolver'),foe('bet_d','Gambler',road('red_river_bridge',-30),'bat')]}],
  say:`Fight fan: Ninth round! Eddie's down! He's down!
  knuckles_doyle: One! Two! Three!`}),
 cut('Nine',[{cam:{at:{spawn:'eddie'},from:[1.8,.8,2.6],look:{spawn:'eddie'},fov:34},dur:6,lines:L(`knuckles_doyle: Eight! Nine!
  eddie: Say it, Knuckles. Say it out loud this time.`)},{cam:{at:{spawn:'solomon'},from:[-2,1.6,3.4],look:{spawn:'solomon'},fov:36},dur:7,lines:L(`knuckles_doyle: Ten! Solomon Reese wins!
  solomon: I won. And everybody saw it.`)}],{...cp,music:null}),
 st('photograph','Eddie Corrigan is holding up Solomon\'s arm. Photograph it',{key:'solomon',say:`Texas sheriff: This fight is illegal in the State of Texas!
  Oklahoma sheriff: This half of the bridge is Texas! It's your job to arrest them!
  Texas sheriff: No, it's yours! The river belongs to Oklahoma!
  Oklahoma sheriff: Not this end of it, it doesn't!`}),
 st('escape','Now both sheriffs are coming after you. Get away',{heatBelow:1,heat:2,music:'chase',...cp}),
 talk('solomon2',`solomon2: No newspaper will print that I won. I knew that before I came.
  bonnie: We have a photograph of it.
  > any
  solomon2: If you print it, everybody will know I'm the champion. And I'll lose my job, and somebody will throw a brick through my window.
  solomon2: If you don't, nobody will ever know, just like in 1929. What should I do?`,{hour:23,music:'sorrow',spawn:[soul('solomon2','worker','Solomon Reese',front('dallas_boxing',3,4))]}),
 pick('Solomon Reese is asking for your advice.',[
  ['give','Give him the photograph. He can decide himself when to show it','give','show_river_plate',{sympathy:3}],
  ['print','"Let Opal Reeves print it. We\'ll find people to guard your house."','print','show_river_printed',{sympathy:2,fame:4}]]),
 lab('give'),end('give','He kept his job. The photograph is in his locker at Union Terminal, and he shows it to the young porters.'),jump('done'),
 lab('print'),end('print','The Dispatch printed it on page nine, and the Chicago Defender on page one. Somebody did throw a brick. After that nineteen people sat on his porch every night, and one of them was Eddie Corrigan.'),
 lab('done')]);

// ============================================================ radio
const hour=mission('hour','The Outlaw Hour',[1933,4,27],'opal_reeves','dallas_hotel',
 'Every Thursday there is a radio play about a gang of outlaws. For three weeks it has described where you will hide, one day before you do it. The police are listening.',{
 setup:{hour:17,weather:'clear'},heatMax:3,
 rewards:{money:90,sympathy:2,fame:7,items:{radio_set:1,notebook:1},unlock:{flags:{show_hour_done:true}}},
 medals:[{id:'live',text:'On the air in time: under 15 minutes',test:'time<900'},{id:'roof',text:'Leave by the roof unhurt',test:'noDamage'}],
 news:{headline:'POLICE SURROUND LOVE FIELD; FIND CROP DUSTER',body:'Last night forty policemen under Captain Roy Teller waited for three hours at Love Field for a gang of outlaws, because a radio play had said they would be there. Nobody came.'}},[
 talk('opal_reeves',`opal_reeves: Do you listen to the radio? There's a play every Thursday at eight, "Desperate Miles". It's about a gang like yours. Two weeks ago they hid in a sawmill. Where were you the next day?
  clyde: In a sawmill.
  > any
  opal_reeves: And last week they changed cars behind a church, and so did you, the day after. Captain Teller has noticed it too. He gets the script before the show, and uses it to find you.
  bonnie: So somebody's telling them where we are.
  > any
  > st_clair: So somebody is telling them where we are.
  opal_reeves: Or somebody's very good at guessing. The studio is on the roof of the Adolphus Annex. Go and find out who writes it.`,{...cp,spawn:[who('opal_reeves',front('dallas_hotel',3,3))]}),
 st('sneak','Get to the studio on the roof, past the captain\'s men in the lobby',{at:roof('dallas_hotel',0,0),radius:5,detectors:['lob_a','lob_b'],...cp,music:'tension',spawn:[cop('lob_a','Plain-clothes man',inn('dallas_hotel',2,3)),cop('lob_b','Plain-clothes man',inn('dallas_hotel',-3,2)),soul('eudora','woman_town','Miss Eudora Pym',roof('dallas_hotel',2,-2),'work'),soul('mackey','man_town','Ted Mackey, announcer',roof('dallas_hotel',-2,1)),soul('effects','worker','Mr. Bunce, sound effects',roof('dallas_hotel',4,1),'work')]}),
 st('collect','Three people see the script before the show. Search their desks',{keys:['map_e','phone_b','bets_m'],spawn:[thing('map_e',roof('dallas_hotel',2,-3),'Road map, with coffee rings and train times'),thing('phone_b',roof('dallas_hotel',4,2),'Coconut shells, and a letter from his mother'),thing('bets_m',roof('dallas_hotel',-2,2),'Betting slips. Mr. Mackey owes money')],
  say:`bonnie: These are receipts from places where we've been. "Gas in Grapevine. Eggs at Stringtown. The waitress says they looked tired." Somebody's following us, one day behind.
  > any: These are receipts from places where I've been. "Gas in Grapevine. Eggs at Stringtown. The waitress says they looked tired." Somebody's following me, one day behind.
  clyde: And there's a map with our route on it. Then this person works out where we'll go next. That's not an informer. That's a writer.
  > any`}),
 pick('Who has been working out where you will go next?',[
  ['mackey','Mackey, the announcer. He owes money, and the police pay informers','wrong','show_hour_blamed'],
  ['bunce','Bunce, who makes the sound effects','wrong','show_hour_blamed'],
  ['pym','Miss Pym, who writes the script. She keeps the receipts','pym','show_hour_solved']],cp),
 lab('wrong'),
 talk('mackey',`mackey: Me? No! I only read out what it says on the page!
  effects: I only do the horses, with the coconuts. I don't know anything about you!
  mackey: Now you've frightened him, and he's gone home. We're on the air in twenty minutes, and there's nobody to do the sound effects!
  eudora: Excuse me. I think you're looking for me. I write it.`,{onDone:{flags:f('show_hour_nohooves')}}),
 lab('pym'),
 talk('eudora',`eudora: Oh! You're the real ones! I'm Eudora Pym. I write the show.
  eudora: I'm so sorry about the sawmill. I visit the places where you've been, and then I think about where I'd go next in your place. I never thought I'd be right.
  clyde: You were right three times. The police read your script to find us.
  > any: You were right three times. The police read your script to find me.
  > nelson: You were right three times! The police read your script to find me!
  eudora: The captain told me he liked the show! Oh, no. And I've already sent him tonight's script. In it you cross the Wellington Bridge.
  bonnie: We were going to cross the Wellington Bridge tonight.
  > any`,cp),
 pick('The show starts in eighteen minutes, and Captain Teller has arrested the actors. What do you do?',[
  ['selves','Change the script and play the parts yourselves. In the show the gang goes to Love Field','selves','show_hour_played'],
  ['eudora','Miss Pym plays all the parts, and you make the sound effects. In the show the gang goes to Love Field','eudora','show_hour_horses']]),
 lab('selves'),
 st('minigame','You are on the air. Read your part',{game:'poem',opts:{difficulty:2,label:'"Desperate Miles", episode eight'},...cp,hour:20,say:`mackey: "Desperate Miles"! Brought to you by Lone Star Lard!
  bonnie: "Drive faster, darling. We have to be at Love Field by nine. A plane is waiting for us."
  > any: "Drive faster! We have to be at Love Field by nine. A plane is waiting for us."
  > ma_barker: "Drive faster. We have to be at Love Field by nine. A plane is waiting for us."
  clyde: "I would rather die than go back." Nobody talks like that.
  > any
  > kelly: "I would rather die than go back!" That's a good line.`}),
 jump('raid'),
 lab('eudora'),
 st('minigame','You are on the air. Make the sounds of the horses, the rain and the gunfight',{game:'dice',opts:{difficulty:2,label:'Coconuts, in time'},...cp,hour:20,say:`eudora: (in a deep voice) "To Love Field, boys! The plane leaves at nine!" (in a high voice) "Yes, boss!"
  mackey: She's never acted before. She's very good.`}),
 lab('raid'),
 st('defend','Two policemen heard the voices are different, and they are coming up. Keep them away until the show is over',{at:roof('dallas_hotel',0,0),seconds:50,music:'shootout',disarm:true,waves:[{delay:3,spawn:[foe('pc_a','Plain-clothes man',roof('dallas_hotel',-5,4),'bat',{preset:'deputy',faction:'police'})]},{delay:22,spawn:[foe('pc_b','Plain-clothes man',roof('dallas_hotel',5,4),'fists',{preset:'deputy',faction:'police'})]}],
  say:`mackey: Listen to that fight, ladies and gentlemen! It sounds just like the real thing!`}),
 talk('eudora',`eudora: The last show is in June, and the sponsor wants to know how it ends. He says the gang has to be punished.
  bonnie: How does it end?
  > any
  eudora: I've written two endings. In the first one the gang robs one bank too many. The police are waiting inside, and nobody gets away.
  eudora: In the second one you drive away, and nobody ever finds you.`,{...cp,music:'sorrow'}),
 pick('Miss Pym wants you to choose the ending.',[
  ['road','"Use the first one. Maybe somebody will learn from it."','road','show_hour_true',{sympathy:2}],
  ['lose','"Use the second one. Let us get away."','lose','show_hour_lost',{sympathy:2}]]),
 lab('road'),
 use(roof('dallas_hotel',2,-3),'Read the last page','Read the ending',{hold:4,music:'sorrow',say:`clyde: I would never have walked into that bank. But it's a good ending.
  > any`}),
 end('road','It was broadcast on June 1. Nine thousand people wrote to the station, and nearly all of them wanted a different ending.'),jump('leave'),
 lab('lose'),
 end('lose','In the last show the gang drives away, and nobody finds them. Listeners said it was the best one of all.'),
 lab('leave'),
 st('escape','Captain Teller is back from Love Field, and he is angry. Leave by the fire escape',{heatBelow:1,heat:2.5,music:'chase',say:`eudora: Go left at the pawn shop! They won't look there!`})]);

// ============================================================ fame, and what it costs
const yours=mission('autograph','Yours Truly',[1934,3,9],'walt_dunning','west_dallas_church',
 'A girl of nineteen robbed a drugstore with a toy gun and said she belonged to your gang. Sergeant Dunning asks you to show her what your life is really like, before she tries it again.',{
 setup:{hour:15,weather:'cloudy'},heatMax:3,
 rewards:{money:0,sympathy:7,fame:-4,items:{fountain_pen:1},unlock:{flags:{show_auto_done:true}}},
 medals:[{id:'none',text:'Nobody dies while she is with you: no killing',test:'noKills'},{id:'steady',text:'One day only: under 20 minutes',test:'time<1200'}],
 epilogue:'Mr. Abbot, the druggist, got well again in April. Winnie works in his store on Saturdays.'},[
 talk('walt_dunning',`walt_dunning: I'm not here to arrest you. I want to ask for your help. I have arrested a girl of nineteen named Winnie Sayer. She sells gloves in a department store.
  walt_dunning: On Tuesday she pointed a toy gun at old Mr. Abbot, the druggist, and said she was in your gang. He's seventy. He had a heart attack, and he's in the hospital.
  clyde: We don't know her.
  > any: I don't know her.
  walt_dunning: No, but she admires you. She collects everything the newspapers write about you. She's free until Monday, and a boy named Bud has promised to take her to you. Bud has a real gun.
  walt_dunning: She won't listen to me. She might listen to you. Take her with you for one day, and show her what your life is really like. That's all I ask.`,{...cp,spawn:[who('walt_dunning',front('west_dallas_church',2,4))]}),
 go(front('dallas_tailor',2,4),8,'Pick up Winnie Sayer outside the department store',{...cp,spawn:[soul('winnie','woman_town','Winnie Sayer',front('dallas_tailor',3,4))]}),
 talk('winnie',`winnie: Is it really you? I told Bud you'd come for me! I've packed my bag. I've even cut my hair like yours!
  bonnie: Get in the car, Winnie.
  > any
  > ma_barker: Get in the car, child.
  winnie: Where are we going? Are we going to rob a bank?
  clyde: No. We're going to hide. That's what we do most days.
  > any
  > dillinger: No. We're going to hide. That's what I do most days.`),
 st('deliver','Drive to the river camp on the back roads',{ped:'winnie',at:open('wd_camp',10,6),say:`winnie: Why do you keep looking in the mirror?
  bonnie: To see if somebody's following us.
  > any
  winnie: Do they follow you every day?
  bonnie: We never know. So we look every day.
  > any
  > if party 2`}),
 st('wait','Eat supper: cold beans, and no fire, because somebody could see it',{seconds:8,hour:21,weather:'rain',...cp,spawn:[soul('winnie','woman_town','Winnie Sayer',open('wd_camp',8,6),'sit'),prop('cans','crate',open('wd_camp',9,7))],
  say:`winnie: Where do you wash?
  clyde: In the river.
  > any
  winnie: When do you go home?
  > any
  bonnie: We can't. The police are watching my mother's house. I write her that I'm well.
  > any: I can't. The police are watching the house. I write home that I'm well.
  > blanche: I can't. The police are watching my father's house. I write him that I'm well.`}),
 use('@winnie','Give her the needle','An old gunshot wound has opened again. Somebody has to sew it up, and Winnie has the steadiest hands',{hold:6,music:'sorrow',say:`winnie: I can't do that! There's so much blood! Doesn't it hurt?
  clyde: Yes. That's why you have to do it quickly. Make small stitches. And talk to me. Tell me about your work.
  > any
  winnie: I sell gloves. The softest ones are made of kidskin. You have to... Oh God. Please hold still.`}),
 go(front('dallas_hospital',3,4),8,'The next morning. Take Winnie to the hospital, to see Mr. Abbot',{hour:7,weather:'fog',...cp,spawn:[soul('winnie','woman_town','Winnie Sayer',front('dallas_hospital',4,4)),who('irene_voss',front('dallas_hospital',1,3))]}),
 st('sneak','Bring Winnie to the last ward without being recognized',{at:inn('dallas_hospital',4,-3),radius:4,detectors:['ward_a'],spawn:[cop('ward_a','Patrolman',inn('dallas_hospital',-1,0)),soul('abbot','man_town','Mr. Abbot, druggist',inn('dallas_hospital',5,-4),'sit')]}),
 talk('abbot',`abbot: Is that my daughter? I can't see without my glasses.
  winnie: No, sir. I'm... I sell gloves.
  abbot: That's nice. You know, a girl came into my store on Tuesday. She was shaking all over. I thought she was sick, and I wanted to get her something. Then I fell down. Do you know if she's all right?
  > any`,{music:'sorrow'}),
 st('chase','Winnie has run out. Bud was waiting for her with his car. Follow them',{key:'bud_car',distance:12,path:[road('dallas_hospital',70),'love_field','grapevine_store'],...cp,music:'chase',failIf:[{dead:'winnie_c'}],spawn:[soul('bud','drifter','Bud Tarley',road('dallas_hospital',30),'drive'),ped('winnie_c','woman_town','Winnie Sayer',road('dallas_hospital',32),'sit',{essential:true}),car('bud_car','ford_model_a','dallas_hospital',30,{driver:'bud'})]}),
 st('hold_up','Bud has a real gun. Take it from him before he shoots anybody',{key:'bud',say:`bud: Stay back! I'm Bud Tarley! I'm going to be famous!
  bonnie: No, you won't. You'll go to jail, or you'll be shot. Put it down, Bud.
  > any: No, you won't. You'll go to jail, or you'll be shot. Put it down, Bud.
  > nelson: No, you won't. You don't even know how to hold it. Give it to me.
  bud: All right. I didn't want to shoot anybody.`}),
 talk('winnie_c',`winnie_c: He asked if I was all right. I nearly killed him, and he asked if I was all right.
  winnie_c: I have a scrapbook with everything about you. There's one page about a man in a store who was shot. I read his name, and then I turned the page, because on the next one there was a picture of you, laughing.
  winnie_c: I wanted to ask you to sign it. Now I don't know if I still want that.`,{...cp,music:'sorrow'}),
 pick('Winnie is holding out her scrapbook and a pen.',[
  ['names','Do not sign your name. Write down the name of the dead man, on his page','names','show_auto_names',{sympathy:4}],
  ['no','Do not sign it. "Go and tell Mr. Abbot that it was you"','no','show_auto_refused',{sympathy:3}],
  ['sign','Sign it for her','sign','show_auto_signed',{fame:6,sympathy:-3}]]),
 lab('names'),
 end('names','You wrote down the names of all the people who were killed. There were nine. Winnie read them, and then she asked you to take her to Mr. Abbot.'),jump('home'),
 lab('no'),
 end('no','She went back to Mr. Abbot and told him she was the girl with the toy gun. She stayed for an hour. Then she took his glasses to be fixed.'),jump('home'),
 lab('sign'),
 end('sign','She thanked you. In June she sold it to a collector from Kansas City for eleven dollars.'),
 lab('home'),
 st('deliver','Take Winnie back to Sergeant Dunning',{ped:'winnie_c',at:'west_dallas_church',spawn:[who('walt_dunning',front('west_dallas_church',2,4))],
  say:`walt_dunning: Well, Miss Sayer? What was it like?
  winnie_c: They eat cold beans, and they take turns sleeping. They're always afraid. I don't want that.
  > any
  walt_dunning: Good. Then get in, and I'll take you home.`})]);

// ============================================================ photographers and newspapermen
const hat=mission('hat','The Same Hat',[1933,6,2],'opal_reeves','dallas_paper',
 'For four years the same photographer has been first at every murder in Dallas. In eleven of his photographs the same hat lies on the floor. Tonight a man will be executed because of that hat.',{
 setup:{hour:17,weather:'rain'},
 rewards:{money:80,sympathy:6,fame:3,items:{camera_folding:1,camera_film:2},unlock:{flags:{show_hat_done:true}}},
 medals:[{id:'midnight',text:'Before midnight: under 18 minutes',test:'time<1080'},{id:'clean',text:'Nobody dies tonight: no killing',test:'noKills'}],
 epilogue:'The hat hangs in Opal Reeves\'s office now, to remind the newspaper to check its photographs.'},[
 talk('opal_reeves',`opal_reeves: Look at these photographs. They're from eleven different murders. And in every one of them there's the same gray hat on the floor, at the bottom left.
  clyde: Then the same man was there every time, and left his hat?
  > any
  > kelly: Then the same man was there every time, and left his hat?
  opal_reeves: That's what I have to find out, and quickly. At midnight tonight they take Joe Delk to the electric chair in Huntsville for one of these murders. The jury found him guilty because that hat fit him. I'm sure he didn't do it.
  bonnie: That's a common size. It would fit thousands of men.
  > any
  opal_reeves: Yes. And I printed the photograph that convicted him. All eleven were taken by the same man, Ansel Kettering. He's always there before anybody else. Please find out why.`,{...cp,spawn:[who('opal_reeves',front('dallas_paper',2,3))]}),
 use(roof('dallas_paper',3,-2),'Open the skylight','Kettering\'s darkroom is on the roof of the Dispatch. Get in through the skylight',{hold:3,...cp,music:'tension',spawn:[thing('neg',roof('dallas_paper',4,-3),'First photograph of the Delk room, without a hat'),thing('hatbox',roof('dallas_paper',2,-4),'A box with a gray hat, a doll and a lady\'s shoe'),thing('scanner',roof('dallas_paper',5,-1),'A radio, tuned to the police')]}),
 st('collect','One of you holds the red lamp. Find his first photographs',{keys:['neg','hatbox','scanner'],say:`bonnie: He listens to the police radio. That's why he's always there first. And here's the first photograph he took in the Delk room. Look at the floor, at the bottom left.
  > any
  clyde: There's no hat.
  > any
  bonnie: And in his second photograph there is one. It's the hat from this box.
  > any
  > if party 2`}),
 pick('The hat was not in the room at first. Kettering brought it, all eleven times. Why?',[
  ['killer','Kettering is the murderer. That is why he is always first','killer','show_hat_wrong',{sympathy:-1}],
  ['police','The police put it there as evidence, and pay Kettering to keep quiet','police'],
  ['prop','He put it there to make a better picture','prop','show_hat_solved']],cp),
 lab('killer'),
 st('hold_up','Make Ansel Kettering talk, in the alley behind the Blue Lantern',{key:'kettering',spawn:[soul('kettering','man_town','Ansel Kettering',back('dallas_speakeasy',0,5))],say:`kettering: Killed them? No! I never hurt anybody! I only take photographs!
  opal_reeves: He's telling the truth. He didn't kill them. And we've lost twenty minutes.`}),
 jump('talk'),
 lab('police'),
 talk('walt_dunning',`walt_dunning: The police didn't put it there. I was in the Delk room before Kettering came, and there was no hat. I told the court that. But they believed the photograph and not me.`,{spawn:[who('walt_dunning',back('dallas_police',2,5))]}),
 lab('prop'),lab('talk'),
 talk('kettering',`kettering: I put it there because the picture looked empty in that corner. I always do it. Sometimes I use a shoe or a doll. The hat looks best.
  opal_reeves: Ansel, they made Joe Delk try on that hat. He'll be executed because of it.
  kettering: I know. I was at the trial. I took photographs there.
  bonnie: And you didn't say anything?
  > any
  > floyd: And you didn't say anything?
  kettering: If I admit that one photograph is false, then all eleven are. Four of those men really are murderers, and they'd go free. And I'd lose my job. I kept hoping they'd let Delk go without it.`,{...cp,music:'sorrow',spawn:[soul('kettering','man_town','Ansel Kettering',back('dallas_speakeasy',0,5)),who('opal_reeves',back('dallas_speakeasy',3,6))]}),
 pick('It is ten o\'clock. In two hours they take Joe Delk from Eastham to the electric chair in Huntsville. What do you do?',[
  ['plate','Take only the photograph of the Delk room. That saves him, and nobody learns about the other ten','plate','show_hat_one',{sympathy:2}],
  ['all','Take all eleven, and make Kettering confess. All the cases will be opened again','all','show_hat_all',{sympathy:3}]]),
 lab('plate'),
 st('race','Bring the photograph to Eastham prison before midnight',{checkpoints:[road('dallas_station'),road('huntsville_diner'),road('eastham_farm',-30)],laps:1,rivals:[],timeLimit:200,failMessage:'It is past midnight, and Joe Delk is on his way to the electric chair.',music:'chase',hour:23,...cp}),
 jump('gate'),
 lab('all'),
 st('deliver','Bring Kettering and his photographs to Eastham prison before midnight',{ped:'kettering',at:road('eastham_farm',-30),timeLimit:210,failMessage:'It is past midnight, and Joe Delk is on his way to the electric chair.',music:'chase',hour:23,...cp,failIf:[{dead:'kettering'}],say:`kettering: Will I go to prison for this?
  clyde: Maybe. But Joe Delk won't die for it.
  > any`}),
 lab('gate'),
 st('rob','The prison\'s telephone line is dead, so nobody can call the governor. Get past the guards at the gate',{at:road('eastham_farm',-10),heat:1.5,music:'tension',spawn:[cop('gate_a','Gate guard',road('eastham_farm',-6),{preset:'guard',faction:'guard'}),cop('gate_b','Gate guard',road('eastham_farm',4),{preset:'guard',faction:'guard'})]}),
 talk('cole_sutter',`cole_sutter: I'm the warden. In eight minutes the car takes Delk to Huntsville, to the electric chair. What do you want?
  bonnie: Look at this photograph, Warden. It's the room where the murder was, before anybody touched it.
  > any
  > st_clair: Look at this photograph, Warden. It's the room where the murder was, before anybody touched it. If they kill him tonight, it'll be in the newspaper tomorrow.
  cole_sutter: There's no hat.
  clyde: No, sir. The photographer put it there afterward. Joe Delk is innocent.
  > any
  cole_sutter: Then he isn't going to Huntsville tonight. Stop that car, and fix the telephone! I need to speak to the governor!`,{...cp,spawn:[who('cole_sutter',road('eastham_farm',2,4))]}),
 st('survive','Wait for the governor\'s answer',{seconds:20,at:road('eastham_farm',-20),say:`opal_reeves: What if nobody answers?
  > any
  Guard: It's midnight, sir. They're waiting for him in Huntsville.
  cole_sutter: Then they can wait. Delk stays here until I've spoken to the governor.`}),
 st('escape','The governor has stopped the execution. Now get away, before they arrest you',{heatBelow:1,heat:2.5,music:'chase'}),
 ...either('show_hat_all',[end('all','All eleven cases were opened again. Three innocent men went home. Four guilty ones were set free as well, and one of them killed again in August. Opal Reeves printed all of it.')],
  [end('plate','Joe Delk is free, and works as a plasterer again. Nobody ever heard about the other ten photographs. Opal Reeves keeps them in her desk, and it troubles her.')])]);

// ============================================================ a travelling carnival
const circus=mission('carnival','One Night Only',[1933,8,19],'augusta_bell','ghost_town',
 'Augusta Bell used to own a circus. Tonight she wants to put on one last show, for the four hundred people in the relief camp. First you have to find her performers.',{
 setup:{hour:8,weather:'clear'},
 rewards:{money:80,sympathy:8,fame:3,items:{megaphone:1,kewpie:1},unlock:{flags:{show_carnival_done:true}}},
 medals:[{id:'curtain',text:'The show starts at eight: under 20 minutes',test:'time<1200'},{id:'whole',text:'Nobody falls: Magda is not hurt',test:'noDamage'}],
 news:{headline:'BELL AND BANNERMAN PLAYS TO FULL HOUSE',body:'Yesterday four hundred people from the relief camp near Boise City saw a circus free of charge. There was a strong man and a wire walker, and the owner, who is sixty-one, was shot out of a cannon. She was not hurt.'},
 epilogue:'Augusta Bell keeps the tent in Old Calico. She is planning another show.'},[
 talk('augusta_bell',`augusta_bell: Did you see my poster? "Circus, one night only!" The show is tonight at eight. But I don't have a circus yet.
  clyde: Didn't you have one before?
  > any
  augusta_bell: Yes, until 1930. Then my partner, Clarence Bannerman, ran away with all the money. I couldn't pay my people, so they left.
  augusta_bell: There are four hundred people in the relief camp, and half of them are children. They've never seen a circus. I want to give them one. Will you help me find my performers?
  bonnie: Who do you need?
  > any
  > kelly: Who do you need?
  augusta_bell: Three people. Magda, the wire walker, who washes windows in Dallas now. Ivan the Terrible, the strong man, who works in a quarry. And Roscoe Finn at the fairground, who has my organ.`,{...cp,spawn:[who('augusta_bell',open('ghost_town',4,14))]}),
 use(roof('dallas_hotel',-4,3),'Lean over the edge and call her','Magda is washing the ninth-floor windows of the Adolphus Annex. Talk to her from the roof',{hold:3,...cp,spawn:[soul('magda','woman_town','Magda Kuhn',roof('dallas_hotel',-5,4),'work')],
  say:`magda: Augusta sent you? No. I don't walk on the wire anymore. I fell once. I'm a window cleaner now.
  bonnie: But you're nine floors up, standing on a plank.
  > any
  > ma_barker: But you're nine floors up, young lady, standing on a plank.
  magda: That's different. Nobody is watching me. Does Augusta have a safety net this time?
  clyde: I don't think so. She only has a tent.
  > any
  magda: That's just like her. All right. I'll get my shoes.`}),
 go(open('joplin_quarry',8,12),9,'Find Ivan the Terrible at the Reddings Mill quarry',{...cp,spawn:[soul('ivan','worker','Ivan the Terrible',open('joplin_quarry',8,10),'work'),who('josef_nowak',open('joplin_quarry',12,10))]}),
 st('minigame','He only talks to people who are stronger than he is. Hold him for ten seconds',{game:'arm_wrestle',opts:{difficulty:3,label:'Ivan the Terrible'},say:`ivan: All right, you win. My real name is Ernest Potts, and I come from Wichita. The Russian accent was for the circus.
  ivan: Augusta still owes me money. But I miss her.
  josef_nowak: He should go. He's unhappy here. In the circus people clapped for him.`}),
 st('sneak','Roscoe Finn keeps the organ under a sheet behind the grandstand. Get to it',{at:open('kansas_racetrack',-30,24),radius:5,detectors:['roust_a','roust_b'],...cp,music:'tension',spawn:[cop('roust_a','Roustabout',open('kansas_racetrack',-20,18),{preset:'worker',faction:'guard',weapon:'bat'}),cop('roust_b','Roustabout',open('kansas_racetrack',-38,34),{preset:'worker',faction:'guard',weapon:'bat'}),car('organ','truck_flatbed','kansas_racetrack',-20,{color:0xb03a2e}),who('roscoe_finn',open('kansas_racetrack',-28,20))]}),
 talk('roscoe_finn',`roscoe_finn: Stop, thief! Oh. Did Augusta send you?
  bonnie: Yes. She's having a circus tonight, for one night only.
  > any
  roscoe_finn: I took the organ when we broke up, because she wanted to sell it to pay our wages. I couldn't let her do that. It's yours. Take it.
  roscoe_finn: And she'll need somebody at the entrance to call the people in. That was my job for nine years. Wait, I'm coming with you.`),
 st('deliver','Drive the organ to the relief camp',{vehicle:'organ',at:open('relief_camp',30,20),...cp,music:'speakeasy',failIf:[{vehicleDestroyed:'organ'}]}),
 use(open('relief_camp',34,26),'Pull the rope','Everybody takes a rope. Put the tent up before the wind gets stronger',{hold:7,hour:18,weather:'windy',spawn:[who('augusta_bell',open('relief_camp',30,28)),soul('ivan','worker','Ivan the Terrible',open('relief_camp',36,30),'work'),soul('magda','woman_town','Magda Kuhn',open('relief_camp',32,32)),who('june_hadley',open('relief_camp',24,24)),ped('camp','farmer','Camp family',open('relief_camp',22,30),'idle',{count:8,spread:7})],
  say:`augusta_bell: Pull! All together! Pull!
  june_hadley: Some of these people have been in bed for a month. Look at them. They all want to help.`}),
 st('rescue','A rope has come loose, and Magda is on the wire. Stand underneath and catch her if she falls',{key:'magda',at:open('relief_camp',34,30),timeLimit:45,failMessage:'Magda fell, and nobody was there to catch her.',onFoot:true,...cp,music:'tension',failIf:[{dead:'magda'}],say:`magda: Don't shout, please. I have to concentrate.
  ivan: I've got the pole! I'm holding it! Take your time, Magda!`}),
 talk('bannerman',`bannerman: Good evening, Augusta. I'm still your partner, so half of tonight's money is mine. And half of the organ. I've brought a deputy with me.
  augusta_bell: Clarence Bannerman! You stole the wages of forty people in Amarillo!
  bannerman: Not all of them. Tell your friends what's in that tub, Augusta. It says "gold paint". It's the money from our last show. She hid it, and she never told anybody.
  augusta_bell: It's true. It wasn't enough to pay everybody, and I didn't know who to pay first. So I hid it and said nothing. I'm ashamed of it.`,{...cp,music:'sorrow',spawn:[soul('bannerman','banker','Clarence Bannerman',open('relief_camp',44,22)),cop('b_sheriff','Hired deputy',open('relief_camp',47,22),{essential:true})]}),
 pick('Magda and Ivan have heard it. They never got their wages, and Augusta had money all the time. The show starts in one minute.',[
  ['pay','"Open the tub, and pay them now, in front of everybody. Then start the show."','pay','show_carnival_paid',{sympathy:3}],
  ['banner','"She kept hers, but he spent his. Take Bannerman\'s wallet, and throw him out."','banner','show_carnival_bannerman',{money:120,sympathy:1}]]),
 lab('pay'),
 cut('And now',[{cam:{at:{spawn:'augusta_bell'},from:[2.4,1.4,4],look:{spawn:'augusta_bell'},fov:38},dur:7,lines:L(`augusta_bell: Ladies and gentlemen, before we begin, I have a debt to pay. Magda Kuhn, forty-one dollars. Ernest Potts, thirty-eight dollars. I'm three years late, and I'm sorry.`)},{cam:{at:{spawn:'magda'},from:[-2,1.6,3.4],look:{spawn:'magda'},fov:36},dur:6,lines:L(`magda: I would have come without the money, Augusta.
  ivan: So would I. But I'll take it.`)}]),
 jump('cannon'),
 lab('banner'),
 st('eliminate','Mr. Bannerman has two men with him. Use only your fists. There are children here',{keys:['ban_a','ban_b'],disarm:true,music:'shootout',spawn:[foe('ban_a','Bannerman\'s man',open('relief_camp',50,26),'fists'),foe('ban_b','Bannerman\'s man',open('relief_camp',52,18),'bat')],say:`roscoe_finn: Come and see the strong man! Come and see the lady on the wire! It costs nothing!`}),
 lab('cannon'),
 st('minigame','Augusta Bell wants to be shot out of the cannon. Aim it and light it',{game:'shooting_gallery',opts:{difficulty:2,label:'Aim at the haystack'},...cp,hour:20.5,music:'speakeasy',spawn:[prop('landing','haystack',open('relief_camp',60,40))],
  say:`augusta_bell: I've trained lions, but I've never been in the cannon before! Is it lit? Ladies and gentlemen, here I come!`}),
 st('photograph','Photograph the faces of the audience',{key:'camp_0',say:`june_hadley: That little boy hasn't said a word since his family lost their farm. What's he saying now?
  > any
  bonnie: He's saying "Again!"
  > any`})]);

export default [five,labels,side,picture,under,box,river,hour,yours,hat,circus];
