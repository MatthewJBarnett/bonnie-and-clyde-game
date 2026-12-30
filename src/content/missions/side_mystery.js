// Side missions: murders, disappearances, hauntings and codes. Eleven stories, September 1932 to February 1934.
// In every one the clues are on the ground before the question is asked, a wrong answer is possible, and it costs somebody something.
// One slow case in three parts: Mile Forty-One -> Nine Coffins -> All Aboard (the wreck of the Limited, 1922). The other eight stand alone.
//
// Written for any crew of the ten playable characters: nobody in the party is ever named by the townspeople.
// The lines of clyde and bonnie are shared out among whoever is playing; some of the ten have words of their own.
//
// Flags written here
//  mys_birdsall_wronged | mys_birdsall_friend   mys_key_three               (Mile Forty-One)
//  mys_gaunt_witness | mys_gaunt_ledger         mys_gaunt_spooked           (Nine Coffins)
//  mys_crewe_law | mys_crewe_walks              mys_cap_cleared             (All Aboard)
//  mys_vim_onair | mys_vim_quiet                mys_vim_nurse_blamed        (The Dead Write In)
//  mys_pond_sister | mys_pond_pool | mys_pond_kept   mys_pond_mob           (X Marks the Spot)
//  mys_ghost_used | mys_ghost_rest              mys_ghost_prudence          (The Ghost Gave Notice)
//  mys_cave_buried | mys_cave_sold              mys_cave_carl_jailed        (Two Thousand Years Old)
//  mys_glove_burned | mys_glove_kept            mys_glove_lonnie            (Lost, One Grey Glove)
//  mys_calico_named | mys_calico_kept           mys_calico_orpha_blamed     (Supper on the Tables)
//  mys_short_line | mys_short_law               mys_short_band              (One Short)
//  mys_tree_silent | mys_tree_told              mys_tree_hunted             (What the Saw Hit)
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
const drain=(id,dx=0,dz=0)=>open(id,dx,dz,{layer:'drain'}),tunnel=(dx=0,dz=0)=>open('commerce_mine',dx,dz,{layer:'tunnel',indoor:true});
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
/*KIT END*/
const mission=(key,title,[y,m,d],giver,at,blurb,{after,heatMax=2,flags,...x},stages)=>({id:'sm_mystery_'+key,title,kind:'side',theme:'mystery',date:`${d} ${MONTHS[m-1]} ${y}`,
 giver:{name:IDS[giver][0],preset:IDS[giver][1],location:at,resident:giver},blurb,requires:{missions:after?['sm_mystery_'+after]:[],flags:{},heatMax,afterDay:day(y,m,d)},...x,stages:stages.flat()});

// ============================================================ the slow case, part one
const limited=mission('limited','Mile Forty-One',[1932,10,14],'cap_purdy','hoover_camp',
 'Ten years ago tonight the Limited ran into a freight at Stringtown siding, and nine people died. The conductor was blamed. Last night his watch stopped, and he opened the back.',{
 setup:{hour:17,weather:'cloudy'},
 rewards:{money:40,sympathy:4,fame:0,items:{lantern:1,pocket_watch:1},unlock:{flags:{mys_limited_done:true}}},
 medals:[{id:'gentle',text:'Nobody else dies of this wreck: no killing',test:'noKills'},{id:'unseen',text:'Read the key book without being seen',test:'stealth'}],
 news:{headline:'TEN YEARS SINCE STRINGTOWN',body:'Friday was the anniversary of the wreck of the Limited. The railroad sent a wreath. A second wreath, of willow and baling wire, was left on the siding, and not on the main line. The railroad could not say why anybody would put it there.'},
 epilogue:'Cap Purdy wound the watch again. It has not lost a second since.'},[
 talk('cap_purdy',`cap_purdy: State your name and your trade. No. On reflection, do not.
  cap_purdy: Ten years ago tonight the Limited met a freight head-on at Stringtown. Nine dead. The inquiry found that the conductor had ignored a train order. I was the conductor.
  clyde: Did you ignore it?
   > st_clair: And did you? I ask it once.
   > blanche: I am sorry, Captain, but I have to ask. Did you?
  cap_purdy: I said there was no order. I have said so for ten years, chiefly to men looking at their own watches. Now, this one was my fireman's. Amos Teale. His sister put it in my hand at the graveside. Last night it stopped, and I took the back off.
  bonnie: There's paper folded in there.
  cap_purdy: "Limited, take the siding at Stringtown and wait for freight six." So there WAS an order. Amos had it, and it has been ticking against my ribs for ten years.
  cap_purdy: I should like to know what else I have been wrong about. The place is mile forty-one. I do not go there. Would you?`,{...cp,music:'sorrow',spawn:[who('cap_purdy',open('hoover_camp',6,4)),prop('campfire','campfire',open('hoover_camp',9,6))]}),
 go(open('stringtown_dance',-24,30),10,'Drive to the railroad siding beside the Stringtown dance platform',{...cp,spawn:[who('zeke_malloy',open('stringtown_dance',4,6)),thing('lens',open('stringtown_dance',-34,42),'Switch lamp lens, red paint over green glass'),prop('mile','fence_post',open('stringtown_dance',-26,36))],
  say:`bonnie: What are we looking for? It's ten years old.
   > nelson: Ten YEARS old? What am I supposed to find, a ticket?
  clyde: Whatever nobody bothered to pick up.`}),
 st('photograph','Two tracks: the main line and the siding. Photograph the rails where the old burn marks are',{at:open('stringtown_dance',-28,38),
  say:`clyde: The rails on the main line are stamped 1909. These are stamped 1922. They replaced the SIDING.
  bonnie: Then this is where it burned. The Limited wasn't on the main line at all.
  clyde: She was in the siding, waiting. Exactly where the order told her to be.`}),
 st('collect','Search the weeds along the siding for anything off the signal',{keys:['lens'],
  say:`bonnie: Lamp glass. It's red one side, and green where it's chipped. Somebody painted it.
  clyde: Paint's on the inside. You'd do that at a bench, with a lamp and a good chair. Not out here in the dark.
   > ma_barker: Paint's on the inside. That was done sitting down, at a table, by somebody with good light and a bad conscience.`}),
 talk('zeke_malloy',`zeke_malloy: YOU'RE STANDING ON IT! That's where the dining car was!
  bonnie: You were here that night?
  zeke_malloy: Calling the dance. It was a Saturday. We were in the middle of "Leather Britches" and the freight came by blowing, and then it turned off the main line, neat as you please, into the side where the Limited was sitting. Like it had been asked.
  clyde: A freight doesn't turn by itself. Somebody threw the switch.
   > dillinger: Freights don't turn by themselves. I've lain under enough of them to know. Somebody threw the switch.
  zeke_malloy: WELL, I SAID SO! They told me a fiddler isn't a witness. I kept the padlock off that switch. It's in the box under the platform with everything else folks have dropped here. Mind the teeth.`,cp),
 use(open('stringtown_dance',2,2,{layer:'back'}),'Dig through forty years of lost property','Find the switch padlock under the dance platform',{hold:4,
  say:`bonnie: Garters. A glass eye. Here. It isn't broken. It isn't even scratched.
  clyde: It was opened with a key, then. There's a number filed on the hasp where it was last turned. Three.
  zeke_malloy: EVERY RAILROAD KEY HAS A NUMBER! They'd have it wrote down, at the Terminal!`}),
 st('sneak','Get into the lamp room behind Union Terminal without the yard bulls seeing you',{at:back('dallas_station',4,5),radius:4,detectors:['bull_a','bull_b'],hour:22,...cp,music:'tension',
  spawn:[cop('bull_a','Yard bull',back('dallas_station',-8,10),{preset:'guard',faction:'guard',weapon:'bat'}),cop('bull_b','Yard bull',back('dallas_station',14,12),{preset:'guard',faction:'guard',weapon:'bat'})]}),
 use(back('dallas_station',4,3),'Read the key book for 1922','One of you hold the lantern, one of you find October 1922',{hold:4,
  say:`bonnie: "Key fourteen, section foreman, N. Birdsall." "Key twenty, telegrapher, I. Lund." Key three... the page has been cut out. With a razor.
  clyde: What are one and two?
  bonnie: "President." "Chief engineer." It goes down by rank.
  clyde: And there's a bench, a lamp and four pots of signal paint.`}),
 pick('A key opened that switch, and it was number three. The lens was painted beforehand, indoors. The page is gone. Who do you go and see?',[
  ['foreman','Noble Birdsall, the section foreman. He looked after that switch, and he has been drunk ever since.','foreman','mys_birdsall_wronged',{sympathy:-2}],
  ['tramps','Train wreckers after the express car. Ask among the old hands at the Hooverville, loudly.','tramps','mys_wreckers_asked'],
  ['officers','Somebody high enough to have a low number. Ask Birdsall, politely, who that was.','officers','mys_birdsall_friend',{sympathy:2}]],cp),
 lab('foreman'),
 st('hold_up','Corner Noble Birdsall behind the cement works',{key:'birdsall',spawn:[soul('birdsall','worker','Noble Birdsall',back('cement_works',0,8))],
  say:`birdsall: I knew it. Ten years. Go ahead, then. I greased that switch every Friday, and it killed nine people, and I've not slept a night through.
  clyde: Where's your key?
  birdsall: On my neck. Fourteen. It's been on my neck since the day.`}),
 talk('birdsall',`bonnie: Fourteen. Not three. He's got the wrong number.
  birdsall: Three? ...Three was Mr. Crewe. The superintendent of the division. Lord. I had a diary, with who was on the line that week. When I saw you coming with that gun I put it in the stove.
  clyde: You burned it?
  birdsall: I thought you were from the railroad. That's how the railroad comes.`,{music:'sorrow'}),
 jump('back'),
 lab('tramps'),
 st('wait','Ask around the Hooverville fires who wrecked the Limited',{seconds:6,at:open('hoover_camp',14,12),
  say:`Old brakeman: Wreckers? With a KEY? Son, a wrecker uses a crowbar. You want somebody who signs for things.
  Old brakeman: And keep your voice down. There's a fellow in a good overcoat been listening to you since the second fire.`}),
 jump('back'),
 lab('officers'),
 go(back('cement_works',0,8),5,'Find Noble Birdsall behind the cement works. Bring him some coffee',{spawn:[soul('birdsall','worker','Noble Birdsall',back('cement_works',0,8),'sit')]}),
 talk('birdsall',`birdsall: You're the first that ever brought coffee. The others all brought a notebook.
  clyde: Who carried key three?
  birdsall: Mr. Crewe. Thaddeus Crewe, superintendent of the division. He came through on a handcar the afternoon before. An officer, on a handcar! In a good overcoat! I put it in my diary, because nobody would believe it.
  birdsall: Here. You have it. I only keep it so as I'd know I hadn't dreamed him.`,{onDone:{flags:f('mys_birdsall_diary')}}),
 lab('back'),
 st('defend','Somebody has been told about the watch. Get back to Cap Purdy and keep them off him',{key:'cap_purdy',seconds:70,...cp,hour:23,music:'shootout',failIf:[{dead:'cap_purdy'}],
  spawn:[who('cap_purdy',open('hoover_camp',6,4),{essential:false,health:160})],
  waves:[{delay:4,spawn:[foe('tie_a','Railroad detective',open('hoover_camp',34,-10),'bat'),foe('tie_b','Railroad detective',open('hoover_camp',36,6),'bat')]},{delay:34,spawn:[foe('tie_c','Railroad detective',open('hoover_camp',-26,20),'revolver'),foe('tie_d','Railroad detective',open('hoover_camp',30,18),'bat')]}],
  say:`cap_purdy: Gentlemen! This camp observes silence at ten!`}),
 talk('cap_purdy',`clyde: Your train was where it should have been, Cap. She was standing in the siding. The freight was turned into her on purpose.
   > floyd: You were right where you ought to have been, Cap. She was in the siding. Somebody turned the freight in on her.
  cap_purdy: ...In the siding. Amos took the siding. Good boy. Good boy, Amos.
  bonnie: The key belonged to the superintendent, Thaddeus Crewe.
  cap_purdy: He pinned the badge back on my cap himself, after the inquiry. He said he bore me no ill will. He is a vice-president now.
  cap_purdy: Why would a man wreck his own train? No. Do not answer. You do not guess with a railroad. You look it up.`,{music:'sorrow',onDone:{flags:f('mys_key_three'),opinions:{cap_purdy:20,zeke_malloy:8}}})]);

// ============================================================ part two
const coffins=mission('ninth','Nine Coffins',[1932,12,9],'gus_halloran','dallas_station',
 'Gus Halloran helped load the dead from the Stringtown wreck, ten years ago. Eight of the coffins took four men to lift. The ninth took two.',{after:'limited',
 setup:{hour:20,weather:'rain'},
 rewards:{money:120,sympathy:2,fame:1,items:{gold_watch:1},unlock:{flags:{mys_ninth_done:true}}},
 medals:[{id:'grave',text:'Out of the churchyard and into the baths without a shot: no killing',test:'noKills'},{id:'car',text:'Keep the dead man\'s ride above 70%',test:'vehicleHealth>70'}],
 news:{headline:'GRAVE FOUND TIDIED AT EAGLE FORD',body:'A pastor in West Dallas reports that a grave in his churchyard has been opened and closed again by persons who replaced the turf in squares and left flowers. Nothing was taken. He is asking them to come back and do the rest of the row.'}},[
 talk('gus_halloran',`gus_halloran: Cap says you can be told things. I've had one stuck in me since '22.
  gus_halloran: I loaded them. The dead from the Limited, on this platform, in the rain. Eight of those boxes took four men each. The ninth took me and a boy.
  clyde: Small man?
  gus_halloran: Six foot. Merritt Gaunt, the railroad's own auditor. It's on the plate. I said to the boy, he's light, and the boy said, maybe he was hungry.
  bonnie: Where is he buried?
  gus_halloran: Nobody claimed him. Railroad bought a plot behind Eagle Ford Chapel. I go past it on the 8:15 every night, and every night I think, two men.`,{...cp,spawn:[who('gus_halloran',front('dallas_station',4,4))]}),
 go(back('west_dallas_church',6,12),7,'Find the railroad plot behind Eagle Ford Chapel',{hour:23,...cp,music:'tension',spawn:[who('eli_greer',back('west_dallas_church',12,6)),prop('stone','crate',back('west_dallas_church',6,14))]}),
 talk('eli_greer',`eli_greer: I heard shovels. I came out to say something from Scripture, and then I saw it was you.
  clyde: We only want to look, Pastor.
   > blanche: My father is a preacher, sir. I would not do this if I could think of another way.
   > kelly: We're just looking, Padre. Honest.
  eli_greer: That is what they said at the other tomb, and it was empty too. Dig in the soft end. And I want that turf back in squares.`),
 use(back('west_dallas_church',6,13),'Dig','Take turns with the shovel. Somebody watch the road',{hold:7,say:`bonnie: It's nailed. Properly nailed.
  clyde: Open it.
  bonnie: ...Gravel. It's a box of railroad gravel. And somebody's shirt, so it wouldn't rattle.`}),
 st('collect','Take what is in the coffin',{keys:['shirt'],spawn:[thing('shirt',back('west_dallas_church',6,13),'A good shirt, scorched on the right cuff')],
  say:`clyde: Good shirt. Handmade. One shoulder's been cut lower than the other.
  bonnie: Right cuff's burned. So he was in the fire, and he got out, and somebody kept the shirt.
  clyde: Who would know a man by his shoulder?`}),
 go(front('dallas_tailor',0,3),7,'Show the shirt to Anton Lindqvist at Titche Tailors',{hour:9,weather:'cloudy',...cp,spawn:[who('anton_lindqvist',front('dallas_tailor',1,2))]}),
 talk('anton_lindqvist',`anton_lindqvist: Stand still, I am not looking at you, I am looking at the shirt. Left shoulder two fingers low. A desk man. He carries one bag, always the same hand.
  anton_lindqvist: I made this. I make it still. Two each spring, by post. He pays cash, he gives no name, and I send to the Hot Springs Bathhouse, "to be called for".
  bonnie: Still? As in, this year?
  anton_lindqvist: In April. He has got fatter. It is not a crime. Is it?`),
 go(front('hot_springs',0,4),9,'Drive to the Hot Springs Bathhouse and ask Ola Benton',{...cp,hour:15,spawn:[who('ola_benton',front('hot_springs',2,3)),soul('bather_a','man_town','Colonel Bassett',back('hot_springs',-6,5),'sit'),soul('bather_b','man_town','Mr. Lovelace',back('hot_springs',0,6),'sit'),soul('bather_c','man_town','Professor Whitby',back('hot_springs',7,5),'sit')]}),
 talk('ola_benton',`ola_benton: Shoes there, troubles there. A man who comes for his shirts? I've got three who never say where they're from.
  ola_benton: The Colonel has a burn all up his right arm, and he'll tell you about the war till your water's cold. The Professor travels on a railroad pass and leans to the left when he walks. Mr. Lovelace has the end bath, plays solitaire, and never takes his right glove off. In the water.
  clyde: Anything else?
  ola_benton: The 3:10 whistles at the grade every day. Two of them look up. One of them puts his head under. Go in and see. Walk soft, I just did that floor.`),
 st('wait','Sit in the steam and watch three men while the 3:10 goes by',{seconds:7,at:back('hot_springs',0,5),
  say:`bonnie: There it is. The whistle.
  clyde: The Colonel's looking at the clock. The Professor's waving at it. He LIKES trains.
  bonnie: And there's nobody in the end bath. No. There he is. He was underneath.`}),
 pick('Low left shoulder, a burned right hand, and something the matter with trains. Which of them is the late Merritt Gaunt?',[
  ['colonel','Colonel Bassett, with the burned arm','wrong','mys_gaunt_spooked'],
  ['professor','Professor Whitby, who leans to the left and has a railroad pass','wrong','mys_gaunt_spooked'],
  ['lovelace','Mr. Lovelace, who keeps one glove on','right']]),
 lab('wrong'),
 talk('bather_b',`Hotel guest: Sir! I have never been called DEAD in my life!
  bather_b: ...Did somebody say Gaunt? Excuse me. I have left something on the stove. In another state.`),
 st('chase','That was him, in the glove, going out by the kitchens. Catch him',{key:'gaunt_car',distance:12,path:[road('hot_springs',90),'lumber_mill'],...cp,music:'chase',failIf:[{dead:'bather_b'}],
  spawn:[soul('bather_b','man_town','Mr. Lovelace',road('hot_springs',30),'drive'),car('gaunt_car','buick_roadster','hot_springs',30,{driver:'bather_b'})]}),
 st('hold_up','Persuade him to turn off the engine',{key:'bather_b',say:`bather_b: All right. All right! I have been dead for ten years, and I have never once been this tired.`}),
 jump('gaunt'),
 lab('right'),
 use('@bather_b','Sit down across his cards','Join Mr. Lovelace, quietly',{hold:2,say:`clyde: Black nine on the red ten, Mr. Gaunt.
   > st_clair: Black nine on the red ten, Mr. Gaunt. You bank as badly as you play.
  bather_b: ...How did you know?
  bonnie: You went under when the train came.`}),
 lab('gaunt'),
 talk('bather_b',`bather_b: I audited the signals. Crewe had billed for two hundred new lamps, over six years. There were no lamps. There were painted ones. He had bought a house with them.
  bather_b: My books were in the express car. So was I, near enough. He did not want to kill the passengers. He wanted a small fire, and he sent it a freight train.
  clyde: And he paid you to stay in that coffin.
  bather_b: Two hundred a month. The first week I meant to go to the police. Then it was the second week. I have the true ledger. It is the only reason I am still a dead man, and not a dead man.
  bonnie: Cap Purdy eats out of a lard can.
   > floyd: Cap Purdy eats out of a lard can. He'd have shared it with you.
  bather_b: I know where he eats. I looked it up. I look it up every year.`,{...cp,music:'sorrow'}),
 pick('Two cars have pulled up under the trees. Gaunt has gone white. He sent Crewe a telegram the minute he saw you.',[
  ['witness','"You are getting up out of that coffin." Bring him, alive, to say it aloud.','witness','mys_gaunt_witness',{sympathy:3}],
  ['ledger','Take the true ledger, and let him go on being dead.','ledger','mys_gaunt_ledger',{money:200,sympathy:-1}]]),
 lab('witness'),
 st('eliminate','Crewe\'s men want him back in the box. Stop them',{keys:['hush_0','hush_1','hush_2'],heat:1,music:'shootout',failIf:[{dead:'bather_b'}],spawn:[foe('hush','Crewe\'s man',front('hot_springs',10,14),'revolver',{count:3,spread:7})]}),
 st('deliver','Drive the late Mr. Gaunt to Eagle Ford Chapel. The pastor has room',{ped:'bather_b',at:'west_dallas_church',...cp,failIf:[{dead:'bather_b'}],say:`bather_b: Is that... is that my grave?
  clyde: The turf goes back in squares.
   > if party 2
  bather_b: They spelled my name right. I always wondered.`}),
 end('witness','Merritt Gaunt lives in the vestry, and sweeps the chapel. He has been over to read his own stone several times. Pastor Greer has him weeding the row.'),
 jump('done'),
 lab('ledger'),
 use(back('hot_springs',0,6),'Take the ledger from under the bath','It is in an oilskin, under the end bath',{hold:3,say:`bather_b: You will want page ninety. Page ninety is the paint.`}),
 st('escape','Crewe\'s men have brought the county with them. Get the ledger out of Arkansas',{heatBelow:1,heat:2,music:'chase',...cp}),
 end('ledger','The ninth passenger left Hot Springs that night on foot. He would not take the train. He has two hundred a month less than he had, and he is as dead as he ever was.'),
 lab('done')]);

// ============================================================ part three
const aboard=mission('aboard','All Aboard',[1933,3,25],'cap_purdy','hoover_camp',
 'The railroad is putting up a monument to the dead of Stringtown. There are nine names on the front of it. On the back there is a tenth, under the word "negligence".',{after:'ninth',
 setup:{hour:8,weather:'clear'},
 rewards:{money:150,sympathy:9,fame:6,items:{gold_watch:1},unlock:{flags:{mys_aboard_done:true}}},
 medals:[{id:'proof',text:'On time: under 20 minutes',test:'time<1200'},{id:'nodead',text:'Nine is enough: no killing',test:'noKills'}],
 news:{headline:'CONDUCTOR CLEARED, TEN YEARS LATE',body:'The unveiling of the Stringtown memorial was interrupted on Saturday by its principal defendant. Mr. Elias Purdy, 71, late of the Limited, was shown to have done his duty. Mr. T. Crewe, vice-president, has resigned for his health. The stone is being turned to face the other way.'},
 epilogue:'The railroad found Cap Purdy\'s pension in a drawer. He bought the camp a stove with it. The latrine committee has a brass plate.'},[
 talk('cap_purdy',`cap_purdy: The invitation is quite correct. Black edges. "To the families of the nine." It came to me by mistake, because I once wrote and asked for the addresses.
  gus_halloran: I saw the stone come through on a flatcar. There's a back to it, Cap. I didn't like to say.
  cap_purdy: "Lost through the negligence of E. Purdy, conductor." In granite. I have looked at my shoes for ten years. Granite is a good deal longer.
  clyde: Crewe's unveiling it himself?
   > kelly: And this Crewe's showing up in person? He's got some neck.
   > st_clair: Mr. Crewe attends in person? How convenient of him.
  cap_purdy: At noon. I am going to attend. I have pressed the coat. What I require is somebody to stand next to me and be believed.`,{...cp,music:'sorrow',spawn:[who('cap_purdy',open('hoover_camp',6,4)),who('gus_halloran',open('hoover_camp',9,3))]}),
 pick('Crewe will have an answer for everything. What do you still need, before noon?',[
  ['key','Key number three. Gus says Crewe wears it on his watch chain, for luck.','key'],
  ['crowd','The families. A crowd he cannot have arrested.','crowd','mys_families_first']]),
 lab('crowd'),
 go(front('grapevine_store',0,4),9,'Fetch Amos Teale\'s sister from Grapevine General Store',{spawn:[soul('teale','woman_town','Miss Lettie Teale',front('grapevine_store',2,3))]}),
 talk('teale',`teale: I gave that old man my brother's watch so he would have to hear it. Every second. I wanted it to hurt.
  bonnie: It did. Then it stopped, and he opened it.
  teale: ...I'll get my hat. I know where the others live.`,{onDone:{flags:f('mys_teale_there')}}),
 lab('key'),
 st('sneak','Crewe\'s private car is on the siding at Union Terminal. Board it without being seen',{at:back('dallas_station',-10,14),radius:4,detectors:['porter_a','porter_b'],...cp,hour:9.5,music:'tension',
  spawn:[cop('porter_a','Railroad detective',back('dallas_station',-2,12),{faction:'guard'}),cop('porter_b','Railroad detective',back('dallas_station',-18,16),{faction:'guard'}),soul('crewe','banker','Mr. Thaddeus Crewe',back('dallas_station',-12,18),'sit')]}),
 st('minigame','He is asleep in the barber\'s chair with a hot towel on his face. Take the key off his watch chain',{game:'lockpick',opts:{difficulty:3,label:'Lift the key off the chain'},say:`crewe: Closer on the left, George.
  clyde: (Very quietly.) Yes, sir.`}),
 use(back('dallas_station',-13,16),'Look in his writing desk','While he is under the towel, see what he means to say',{hold:3,onDone:{flags:f('mys_crewe_speech')},
  say:`bonnie: It's his speech. He cries on page two. It says "pause and weep".
  clyde: What's the last page?
   > if party 2
  bonnie: "Any questions will be answered by the sheriff."`}),
 use(road('dallas_station',10,2),'Help Cap up onto the step','Gus has borrowed an engine. Put Cap Purdy aboard',{...cp,hour:10.5,spawn:[who('cap_purdy',front('dallas_station',4,4)),who('gus_halloran',front('dallas_station',6,4))],
  say:`gus_halloran: One engine, one coach, and nobody's asked me what for yet. She's yours, Cap.
  cap_purdy: I have not... It has been some time. Stand clear, please. Stand clear of the... All... All aboard.
  gus_halloran: LOUDER, Cap!
  cap_purdy: ALL ABOARD!`}),
 st('race','Crewe\'s detectives mean to throw the switch against them again. Beat the train to Stringtown',{checkpoints:[road('dallas_theatre',20),road('love_field'),road('state_line_store'),road('stringtown_dance',-20)],laps:1,rivals:[],timeLimit:260,train:{roll:['dallas_station','stringtown_dance']},music:'chase'}),
 st('eliminate','Two men are at the siding with a key and a crowbar. Put them on the ground. Fists will do',{keys:['switch_a','switch_b'],...cp,
  spawn:[foe('switch_a','Railroad detective',open('stringtown_dance',-26,36),'bat'),foe('switch_b','Railroad detective',open('stringtown_dance',-22,40),'fists')],say:`bonnie: Same switch. Same trick. He doesn't have much imagination.
   > dillinger: Same switch, same trick. If you're going to be a crook, have a second idea.`}),
 use(open('stringtown_dance',-26,37),'Hold the switch for the main line','Set the switch, and stand on it until she is by',{hold:6,say:`clyde: Here she comes. Hold it. Hold it.
  cap_purdy: MILE FORTY-ONE! Mind the step!`}),
 talk('crewe',`crewe: "...and so we carve in stone what we can never..." Who let that man up here?
  cap_purdy: I have a ticket. I have order number nine, from Amos Teale's watch. "Take the siding at Stringtown."
  crewe: Then you admit you had an order! My friends, he condemns himself. He had it, and he disobeyed it!`,{...cp,hour:12,spawn:[soul('crewe','banker','Mr. Thaddeus Crewe',open('stringtown_dance',2,10)),who('cap_purdy',open('stringtown_dance',5,12)),who('zeke_malloy',open('stringtown_dance',-4,8)),ped('families','woman_town','Family of the nine',open('stringtown_dance',4,20),'idle',{count:7,spread:6}),cop('sheriff','County deputy',open('stringtown_dance',10,8))]}),
 pick('The families are looking at Cap. What do you show them first?',[
  ['rails','The photograph of the rails. The burned track is the siding. The Limited was where she was told to be.','second','mys_proof_rails'],
  ['ledger','The ledger. Two hundred lamps that were never bought.','stumble'],
  ['lens','The painted lamp glass.','stumble']]),
 lab('stumble'),
 talk('crewe',`crewe: Paint! Bookkeeping! What has that to do with an old man who ran past his orders? Deputy, there is a warrant for these people, I believe, in six states.
  zeke_malloy: SHE WAS IN THE SIDING! I WAS HERE! LOOK AT THE RAILS, YOU GREAT TURNIPS!
  bonnie: The fiddler's right. Look down. You are standing on it.
   > buck: The old boy's right. Look down, folks. You're standing on it.`,{heat:1,onDone:{flags:f('mys_stumbled'),sympathy:-1}}),
 lab('second'),
 talk('crewe',`crewe: ...In the siding. Very well. Then the freight ran in by some accident of the switch. A tramp. A wrecker with a crowbar. Who can say, after ten years?`),
 pick('He is sweating. The deputy has not moved, but he has stopped looking at you, and started looking at Crewe.',[
  ['wrecker','"Ask him about the lamp glass. Somebody painted it."','slip'],
  ['three','Hold up the padlock and the key. "Not a mark on it. It opened with number three. Try it, Mr. Crewe. It was on your watch chain this morning."','locked','mys_proof_key']]),
 lab('slip'),
 talk('crewe',`crewe: Exactly! Somebody! A vandal with a paintbrush! Now, if there is nothing else...
  bonnie: There is something else. What's that you keep feeling for, on your watch chain?
   > ma_barker: Stand still when I'm speaking to you. What is it that you keep feeling for, on that watch chain?
  crewe: My... where is my key?
  clyde: Number three. Here.`),
 lab('locked'),
 ...either('mys_gaunt_witness',[talk('gaunt',`gaunt: Hello, Thaddeus. I am on your list. Seventh name down. I should like to be taken off.
  crewe: You are DEAD. I have the receipts!`,{spawn:[soul('gaunt','man_town','The late Merritt Gaunt',open('stringtown_dance',7,14))]})],
  [talk('cap_purdy',`cap_purdy: Page ninety, ladies and gentlemen. "To paint, red, in place of lamps." He signed for it. One dollar and ten cents.`)]),
 st('chase','Crewe has taken the deputy\'s car. Do not let him reach the state line',{key:'crewe_car',distance:10,path:[road('stringtown_dance',80),'state_line_store'],...cp,music:'chase',failIf:[{dead:'crewe'}],spawn:[soul('crewe','banker','Mr. Thaddeus Crewe',road('stringtown_dance',30),'drive'),car('crewe_car','ford_police','stringtown_dance',30,{driver:'crewe'})]}),
 pick('Crewe is sitting in the road beside his hat. It is Cap\'s railroad. What happens to a man who throws a switch?',[
  ['law','"You go back, and you say it to the deputy, with the families listening."','law','mys_crewe_law',{sympathy:3}],
  ['walk','Take his money, his shoes and his railroad pass. It is a long way to anywhere, and he can hear the trains go by.','walk','mys_crewe_walks',{money:260}]]),
 lab('law'),st('deliver','Bring Crewe back to the siding',{ped:'crewe',at:open('stringtown_dance',2,16),onDone:{flags:f('mys_cap_cleared')}}),jump('names'),
 lab('walk'),go(open('stringtown_dance',2,16),9,'Go back to the siding',{onDone:{flags:f('mys_cap_cleared')}}),
 lab('names'),
 st('wait','Stand with the families while Cap Purdy calls the roll',{seconds:12,music:'sorrow',say:`cap_purdy: Teale, Amos. Fireman. ...Dunn, Margaret. Dunn, infant. Ruiz, Hector, cook. I had these by heart. I never had anybody to say them to.
  cap_purdy: The Limited is reported... The Limited is reported on time.`,onDone:{opinions:{cap_purdy:40,gus_halloran:15,zeke_malloy:10}}})]);

// ============================================================ the border radio quack
const vim=mission('vim','The Dead Write In',[1932,11,3],'sparks_delgado','radio_mast',
 'Every night at nine Dr. Lucius Bodine reads out letters from people cured by his radium water. Sparks Delgado has begun looking them up. They are all dead.',{
 setup:{hour:16,weather:'windy'},
 rewards:{money:110,sympathy:5,fame:3,items:{patent_tonic:1,headphones_wire:1},unlock:{flags:{mys_vim_done:true}}},
 medals:[{id:'air',text:'Before the nine o\'clock show: under 15 minutes',test:'time<900'},{id:'kill',text:'No more names on the list: no killing',test:'noKills'}],
 news:{headline:'BORDER STATION DROPS "VIM HOUR"',body:'Dr. Lucius Bodine\'s nightly talk on radium will not be heard again. In its place the station played four hours of dance music. Purchasers of Radium Vim are asked by Parkland Hospital to put the bottle down, walk away from it, and telephone.'}},[
 talk('sparks_delgado',`sparks_delgado: Listen to this. "Dear Doctor, since taking Radium Vim I feel twenty years younger. Mrs. Edith Crowell, Enid." That went out Tuesday. A hundred thousand watts.
  clyde: Good for Mrs. Crowell.
   > ma_barker: I took a bottle of that once. It took the paint off a sink.
  sparks_delgado: She was buried in March! Her nephew sells me valves! So I looked up the others. Five names. Five funerals. I am broadcasting to Canada on behalf of a graveyard!
  bonnie: Maybe he just doesn't keep up with his post.
  sparks_delgado: Then who is WRITING it? Bodine's got the back rooms. Him, his nurse Miss Hallam, and Mr. Voight, who handles the money. The letters come in on that trolley. Look at them. I'll be over here, being an engineer.`,{...cp,spawn:[who('sparks_delgado',front('radio_mast',2,3)),thing('letter_a',inn('radio_mast',-2,-1),'Letter from Mrs. Crowell'),thing('letter_b',inn('radio_mast',3,-2),'Letter from Mr. Tibbs of Guymon'),thing('letter_c',back('radio_mast',-3,3),'Letter from the late Judge Orme')]}),
 st('collect','Spread out and find three of the letters. One blew out of the back door',{keys:['letter_a','letter_b','letter_c'],say:`clyde: Three towns, three people, one typewriter. Look at the letter e. It drops.
  bonnie: And the first letter of every line on this one. M, U, R, D... That's not a testimonial.
  clyde: Whoever typed these wasn't trying to sell water.`}),
 go(open('relief_camp',8,6),9,'Ask June Hadley at the relief camp how they died',{...cp,spawn:[who('june_hadley',open('relief_camp',8,4)),prop('cot','crate',open('relief_camp',10,3))]}),
 talk('june_hadley',`june_hadley: Edith Crowell? Her teeth came out. Then a piece of her jaw. I had never seen it before. She was still sending him two dollars a week.
  clyde: From the water?
  june_hadley: It takes a year. Most of his bottles are only ditch water and salts, I've tested them. It's the dear ones that kill. The gold label. For Life Members.
  bonnie: What does a life member get?
  june_hadley: They sign over their life insurance, for a discount. Find a gold label and don't put it in your pocket. I mean that. Carry it like a snake.`),
 st('sneak','Get into the bottling cellar behind the station',{at:cellar('radio_mast',-2,-4),radius:4,detectors:['bottler_a','bottler_b'],...cp,hour:19,music:'tension',
  spawn:[cop('bottler_a','Bottler',back('radio_mast',-6,7),{preset:'worker',faction:'guard',weapon:'bat'}),cop('bottler_b','Bottler',back('radio_mast',7,8),{preset:'worker',faction:'guard',weapon:'bat'}),prop('vats','barrel',cellar('radio_mast',-4,-5))]}),
 st('photograph','Photograph the shelf of gold labels. The photograph will come out by itself',{at:cellar('radio_mast',-3,-5),say:`bonnie: They glow. They're pretty.
  clyde: Don't touch the... Look at this. A ledger. "Voight Mutual Benefit." Every life member, and what he's worth, and a tick. The ticks are in green ink.
   > blanche: Don't touch that. Don't breathe near it, either. Now look at this ledger. "Voight Mutual Benefit." Every life member, and what he's worth, and a tick. The ticks are in green ink.
  bonnie: Bodine signs his photographs in purple. Everything he owns is purple.
  clyde: And there's an empty gold label in the bin with a set of teeth marks in the cork. There's a case marked "L.B., personal". Somebody here drinks it.`}),
 pick('A dropped e. Green ink. A man who drinks his own medicine. Who is killing the life members?',[
  ['nurse','Miss Hallam. She types the letters, and she knows they are dead.','nurse','mys_vim_nurse_blamed'],
  ['bodine','Dr. Bodine. It is his face on the bottle.','bodine'],
  ['voight','Voight. He chooses who gets the gold label, and the ink is his.','voight','mys_vim_solved',{sympathy:2}]],cp),
 lab('nurse'),
 talk('voight',`voight: Miss Hallam! Well, I never. In our own office. I am so grateful to you. I shall deal with her myself.
  bonnie: He's shut her in the cold store. He thanked us, and he shut her in.
  clyde: What color was that pen in his pocket?
  bonnie: ...Green.`,{spawn:[soul('voight','banker','Mr. Harley Voight',inn('radio_mast',2,2))]}),
 st('rescue','Get Miss Hallam out of the cold store and up into the air',{key:'hallam',at:back('radio_mast',2,8),failIf:[{dead:'hallam'}],spawn:[soul('hallam','woman_town','Miss Alice Hallam',cellar('radio_mast',3,-4),'cower')]}),
 jump('truth'),
 lab('bodine'),
 st('hold_up','Put it to Dr. Bodine in his dressing room',{key:'bodine',spawn:[soul('bodine','doctor','Dr. Lucius Bodine',inn('radio_mast',-3,0),'sit')],say:`bodine: Poison? My dear friends, I take four bottles a day! Look at me! I have never... forgive me. It is only a tooth. They have been loose.
  clyde: He doesn't know. Lord. He believes it.
   > dillinger: He doesn't know. I've met every kind of con man there is, and this fellow bought his own bottle.`}),
 lab('voight'),
 lab('truth'),
 talk('hallam',`hallam: You read the first letters. Somebody finally read the first letters.
  hallam: Edith Crowell was my mother. I took this job in April to find out what was in the bottle, and by then he had sixty life members, and three lawyers, and a sheriff.
  bonnie: So you wrote to him from the dead.
   > st_clair: So you let the dead do the writing. My dear, that is the best letter campaign I ever saw.
  hallam: I thought, somebody will hear a name and say, "But I went to her funeral." A hundred thousand watts, every night for five months. You are the first who ever looked it up.
  clyde: That was Sparks. He's shy about it.`,{...cp,music:'sorrow',spawn:[soul('hallam','woman_town','Miss Alice Hallam',back('radio_mast',2,8))]}),
 st('chase','Voight is leaving in the mail truck with two hundred gold labels for Dallas. Stop him',{key:'vim_truck',distance:12,path:[road('radio_mast',90),'kansas_racetrack'],music:'chase',failIf:[{dead:'voight_d'}],spawn:[soul('voight_d','banker','Mr. Harley Voight',road('radio_mast',40),'drive'),car('vim_truck','truck_mail','radio_mast',40,{driver:'voight_d'})]}),
 st('hold_up','Take the green pen away from Mr. Voight',{key:'voight_d',say:`voight_d: They signed of their own free will! They felt BETTER! Do you know what people will pay to feel better?`}),
 go(back('radio_mast',0,5),7,'It is five minutes to nine. Get back to the station',{...cp,hour:20.9,spawn:[soul('bodine','doctor','Dr. Lucius Bodine',inn('radio_mast',-3,0),'sit')]}),
 pick('The red light is about to come on. Bodine is arranging his letters, with a handkerchief held to his jaw. Nobody has told him.',[
  ['air','Give Miss Hallam the microphone. Let her read the names.','air','mys_vim_onair',{sympathy:3}],
  ['quiet','Send Miss Hallam in to tell him first, alone, with the door shut. Play the band.','quiet','mys_vim_quiet',{sympathy:2}]]),
 lab('air'),
 st('defend','Keep the bottlers off the studio door until she has read all sixty',{at:inn('radio_mast',0,0),seconds:60,music:'tension',waves:[{delay:4,spawn:[foe('vim_a','Bottler',front('radio_mast',4,8),'bat',{preset:'worker'}),foe('vim_b','Bottler',front('radio_mast',-4,8),'fists',{preset:'worker'})]},{delay:30,spawn:[foe('vim_c','Voight\'s driver',back('radio_mast',0,7),'revolver')]}],
  say:`hallam: This is the Vim Hour. I have some letters here, from people who cannot be with us. Mrs. Edith Crowell, of Enid. She was my mother. She felt twenty years younger.`}),
 end('air','Forty-one of the sixty were still living. Eleven hundred bottles came back in the post, some from Canada. Dr. Bodine sat and listened to all of it with his hat in his lap. He asked if he might answer the letters.'),
 jump('done'),
 lab('quiet'),
 st('minigame','Fill the hour. Give Sparks some dance music',{game:'sax',opts:{song:'hot_house_two_step',tempo:104},say:`sparks_delgado: We regret that Dr. Bodine is, uh. We regret Dr. Bodine. Here's something with a horn in it.`}),
 end('quiet','They sat in there until midnight. Then he came out and poured the case marked "personal" down the sink. He wrote to all sixty himself, by hand, in purple. He had until about the spring, she said. He spent it on stamps.'),
 lab('done')]);

// ============================================================ buried treasure
const pond=mission('pond','X Marks the Spot',[1932,9,17],'viola_crabtree','red_crown',
 'There are thirty men digging in the field behind Slim\'s Castle, and every one of them has the only map in the world.',{
 setup:{hour:10,weather:'clear'},
 rewards:{money:60,sympathy:4,fame:1,items:{gold_coins:1,shovel:1},unlock:{flags:{mys_pond_done:true}}},
 medals:[{id:'fists',text:'Break up a gold rush with nobody killed',test:'noKills'},{id:'quick',text:'Before dark: under 16 minutes',test:'time<960'}],
 epilogue:'Slim\'s Castle has the only swimming pool on Route 66 with a headstone at the deep end. People take their hats off, and then the rest.'},[
 talk('viola_crabtree',`viola_crabtree: Good morning, how many are we? Never mind. Look out of that window, and tell me what you see.
  clyde: Men with shovels.
  viola_crabtree: Thirty. Since Monday. They come into my tavern covered in clay and whisper. Each one of them has told me, in confidence, that he alone has the map to the Dalton gold. I have seen the map. It is on butcher's paper. So are the other twenty-nine.
  bonnie: And who sells butcher's paper?
  viola_crabtree: He is six foot four, he has a turret, and I will not say his name before lunch.`,{...cp,spawn:[who('viola_crabtree',front('red_crown',3,3))]}),
 use(front('platte_store',1,2),'Buy a map, one dollar','Ask at the counter of Slim\'s Castle about buried treasure',{onDone:{money:-1},spawn:[who('slim_dawkins',front('platte_store',0,2))],
  say:`slim_dawkins: Shh! I got just the one. Found it in the wall. My own dear grandmother wept to part with it.
  bonnie: The ink's wet.
   > kelly: The ink's still... hey. That's a good racket.
  slim_dawkins: That's how you know it's fresh.`}),
 go(back('platte_store',0,24),12,'Follow the map to the X',{onFoot:true,spawn:[ped('diggers','farmer','Treasure hunter',back('platte_store',0,34),'work',{count:8,spread:9}),prop('spoil','haystack',back('platte_store',10,30)),prop('spoil2','sandbags',back('platte_store',-8,30))],
  say:`clyde: It's a very square hole.
  bonnie: It's a rectangle. Thirty feet by sixty. It's deeper at one end.
  clyde: He's got thirty men digging him a swimming pool, and they've paid HIM.
   > dillinger: He's got thirty men digging him a swimming pool, and they've paid HIM. I have been in the wrong business.
   > st_clair: Thirty men are digging him a swimming pool, and have paid for the privilege. I should like to meet this Slim.`}),
 use(back('platte_store',2,34),'Dig, since you are here','Take a shovel each. You did pay a dollar',{hold:6,...cp,say:`bonnie: I hit something. It rang.
   > nelson: I hit something. If this is another rock, I'm shooting it.
  clyde: If this is a cash box, I am going to apologize to a man in a paper crown.
  bonnie: It's a roof. It's the roof of a CAR.`}),
 st('collect','Clear the mud from the windows, and see what the car has kept',{keys:['satchel','key_two','jug'],spawn:[prop('buried','crate',back('platte_store',2,35)),thing('satchel',back('platte_store',3,36),'Satchel: gold coins and a receipt'),thing('key_two',back('platte_store',1,35),'Cabin key, Red Crown, number 2'),thing('jug',back('platte_store',2,37),'Stone jug, empty')],
  say:`bonnie: There's somebody in it. He's been in it a good long while. He's still got his hat on.
  clyde: No hole in the hat. No hole in the glass. The lamps are switched on. The brake's off, and it's in third gear.
  bonnie: Nine hundred dollars in gold, and a paper. "For my half of the Castle, paid back in full. J. Crull." Dated June 1926. He never got to sign the other half.`}),
 talk('slim_dawkins',`slim_dawkins: Jasper Crull. My partner. He lit out for California in June of '26 with nine hundred dollars of my... Where'd you say you found him?
  Treasure hunter: That's a dead man, with gold on him, in Slim's yard!
  Treasure hunter: And who told us to dig everyplace in this field but HERE?
  slim_dawkins: I never! There's a big X! Boys. Boys, put the shovels down.`,{...cp,spawn:[who('slim_dawkins',back('platte_store',4,28)),who('viola_crabtree',back('platte_store',8,28))]}),
 use('@viola_crabtree','Ask about cabin two','Ask Viola Crabtree why he had her key',{hold:1.5,say:`viola_crabtree: Mr. Crull took cabin two for the night of the great storm, the ninth of June. The road was a river. He said he was walking out on Slim. Then he sat and looked at the wall for an hour, and he said, "No. I'll go and give it back to the long fool."
  viola_crabtree: He had had a drink. He drove off with his lamps on, and I never got the key.`}),
 talk('slim_dawkins',`clyde: What was this field, in June of '26?
  slim_dawkins: The moat. I started a proper moat, that spring. Twelve foot deep. Then the storm filled it to the brim, and in the morning it was all just mud, and I thought, well, that's a sign, and I had a fellow with a mule push the rest in on top.
  slim_dawkins: I never looked. Why would I look? It was a hole full of mud.`),
 pick('Lamps on, third gear, no wound, nine hundred dollars nobody took. A storm. A moat with no fence. Thirty men with shovels want an answer.',[
  ['slim','Slim killed him for the money and buried him.','mob','mys_pond_mob',{sympathy:-3}],
  ['viola','Viola Crabtree. She was the last to see him, and he had her key.','mobv','mys_pond_mob',{opinions:{viola_crabtree:-30}}],
  ['nobody','Nobody. He drove into the moat in the dark, on his way to give the money back.','truth','mys_pond_solved',{sympathy:3}]],cp),
 lab('mobv'),
 talk('viola_crabtree',`viola_crabtree: I beg your PARDON? I sent him a BILL!
  slim_dawkins: Now hold on. She's a hard woman, but she'd never waste a cabin key.
  Treasure hunter: Then it was him! Get the rope off the well!`),
 lab('mob'),
 st('eliminate','They are going to hang him from his own turret. Knock them down, and do not shoot anybody',{keys:['mob_0','mob_1','mob_2','mob_3'],disarm:true,music:'shootout',failIf:[{dead:'slim_dawkins'}],spawn:[ped('mob','farmer','Treasure hunter',back('platte_store',6,24),'hostile',{count:4,spread:5,weapon:'fists',faction:'criminal',health:60})],
  say:`bonnie: Look at the LAMPS! The lamps are on! Would you bury a man with his lamps on?`}),
 lab('truth'),
 talk('slim_dawkins',`slim_dawkins: He was coming back.
  clyde: He'd got as far as your front yard.
   > buck: He'd got as far as your front yard, friend. That's a brother, or near enough to one.
  slim_dawkins: Six years I've told that story. "My partner, the thief." I tell it to every tourist. I do the voice. His sister comes by, every June. She pays for her own pie. She stands there and lets me do the voice.`,{...cp,music:'sorrow'}),
 pick('Nine hundred dollars in gold, in a dead man\'s satchel, with a receipt.',[
  ['sister','It goes to his sister in Joplin. Slim carries it up the steps himself.','sister','mys_pond_sister',{sympathy:4}],
  ['pool','It was meant for Slim. He finishes the hole, and puts Jasper\'s name on it.','pool','mys_pond_pool',{sympathy:2}],
  ['keep','It was buried treasure, and you had a map.','keep','mys_pond_kept',{money:900,sympathy:-6}]]),
 lab('sister'),
 st('deliver','Drive Slim to Miss Crull\'s rooms, above Main Street Drugs',{ped:'slim_dawkins',at:'platte_doctor',say:`slim_dawkins: What do I say? I only know the voice.
  bonnie: Leave out the voice.`,spawn:[soul('crull','woman_town','Miss Nettie Crull',front('platte_doctor',2,3))]}),
 talk('crull',`slim_dawkins: Miss Crull. Your brother was coming back.
  crull: ...I know. I always knew it. I just came every year to see if you did.`),
 end('sister','Miss Crull gave half of it back. She said that Jasper would have wanted to see the moat.'),jump('done'),
 lab('pool'),
 use(back('platte_store',2,30),'Carve the marker','Help Slim put up a board',{hold:4,say:`slim_dawkins: "Jasper Crull. Partner." Is that enough?
  clyde: It's what he drove back for.
   > floyd: That's a good word. I'd be glad of it on mine.`}),
 end('pool','The hole was finished in October. Thirty men had already done most of it, at a dollar a head.'),jump('done'),
 lab('keep'),
 st('escape','Thirty men with shovels have the same idea. Leave',{heatBelow:1,heat:1,music:'chase'}),
 end('keep','It is good gold, 1908 and earlier. There is a little clay in the lettering, and it does not come out.'),
 lab('done')]);

// ============================================================ a haunting with a human cause
const ghost=mission('ghost','The Ghost Gave Notice',[1933,1,14],'lena_ostrander','boise_hotel',
 'Lena Ostrander hired an actor to haunt the Crystal Hotel, for trade. He quit on Tuesday. On Wednesday the ghost walked anyway.',{
 setup:{hour:18,weather:'windy'},
 rewards:{money:70,sympathy:5,fame:1,items:{candlesticks:1},unlock:{flags:{mys_ghost_done:true}}},
 medals:[{id:'soft',text:'Never raise your voice: no killing',test:'noKills'},{id:'unhurt',text:'Come down off the roof without a scratch',test:'noDamage'}],
 news:{headline:'CRYSTAL HOTEL IS HAUNTED NO LONGER',body:'Mrs. Lena Ostrander announces with regret that the White Lady of the Crystal has moved on. The rate for room fourteen returns to one dollar. The gentleman who used to be paid to rattle the chain is available for weddings.'}},[
 talk('lena_ostrander',`lena_ostrander: Darlings. Look at the chandelier. Now look at me. I am ruined, by a ghost.
  clyde: You have a ghost?
  lena_ostrander: I had an excellent ghost! Mr. Basil Fane, late of the Orpheum. Two dollars a night, his own sheet. The salesmen adored it. On Tuesday he found something better in Tulsa. On Wednesday, at ten past three, it walked.
  bonnie: Somebody else has borrowed the sheet.
   > nelson: So shoot it. If it bleeds, throw it out.
  lena_ostrander: There is no sheet! It is barefoot, it is slow, and it SPEAKS. It says the names of the dead. Room nine heard it. Four of my five guests are packing. I would like it to stop, or I would like it to sign a contract.`,{...cp,spawn:[who('lena_ostrander',inn('boise_hotel',1,3))]}),
 st('collect','Share out the floors and search: the landing, the linen room, the back stairs',{keys:['print','button','matches'],spawn:[thing('print',inn('boise_hotel',-3,-2,{level:'top'}),'Tracing of a bare footprint, broad, turned out'),thing('button',inn('boise_hotel',4,1,{level:'top'}),'Waistcoat button, shiny with wear'),thing('matches',back('boise_hotel',2,3),'Three pencils, dropped by the back stairs')],
  say:`bonnie: A foot in the dust. It's broad. It turns out like a duck's.
  clyde: A man's waistcoat button. The cloth's worn to a mirror.
  bonnie: And three pencils on the back stairs, sharpened like needles. There are two people walking about at night in here.`}),
 talk('lena_ostrander',`lena_ostrander: Who is in the house? Mr. Crane, in six, who dines on soup under a silver cover. Miss Tuttle, in four, who works at the bank and creeps about. Mr. Tolliver, nine, when he remembers. And Mr. Pell is not a guest, he is a stain. He sits in the lobby till ten and has nowhere he wants to be.
  clyde: What names does it say?
  lena_ostrander: Vogel. Harte. Nygaard. Harker. Tandy. I thought, dead people. And then I thought, no, I know them. They had farms.`),
 use(inn('boise_hotel',0,2,{level:'top'}),'Turn down the lamp','Take room fourteen, and wait for ten past three',{hold:3,hour:3,...cp,music:'tension',
  say:`bonnie: Do you believe in them?
   > if party 2
  clyde: I've got a few of my own. They don't use the stairs.
   > if party 2
  bonnie: ...Listen. Bare feet.`}),
 st('follow','Something is walking down the corridor. Stay close, and do not let the boards creak',{key:'walker',path:[inn('boise_hotel',-3,-2,{level:'top'}),inn('boise_hotel',3,2),front('boise_hotel',0,5),front('boise_bank',0,8)],min:3,max:18,spawn:[soul('walker','man_town','The ghost',inn('boise_hotel',-4,-3,{level:'top'}),'scripted'),who('prudence_tuttle',back('boise_hotel',3,4))],
  say:`walker: Lot nineteen. Vogel, one hundred and sixty acres. Sold. Lot twenty. Harte. Sold. Lot twenty-one...
  bonnie: It's bidding.
   > floyd: That's an auction. I've stood at those. Those are people's farms.
  clyde: It's tried the bank's door. It's turning round. Where did it... there's a step on the back stairs.`}),
 pick('It went into the dark, and there is somebody on the back stairs with a lamp. A broad foot. A worn waistcoat. Lots, sold, one after another. Who walks?',[
  ['prudence','Miss Tuttle. She has the pencils, and she knows every farm the bank ever took.','prudence','mys_ghost_prudence',{opinions:{prudence_tuttle:-20}}],
  ['crane','Mr. Crane himself. It is his conscience, if he has one.','crane'],
  ['pell','Horace Pell. He is the one who says "sold".','pell','mys_ghost_solved']],cp),
 lab('prudence'),
 talk('prudence_tuttle',`prudence_tuttle: Please don't SHOUT. I'm not a... I only copy things. At night. When Mr. Crane is... oh. Oh, he's heard you.
  Mr. Crane: Miss Tuttle? What are you doing with my cash book at a quarter past three in the morning?
  bonnie: That's a lady's shoe. That's a size four. We looked at a foot the size of a shovel.
  prudence_tuttle: He's going to dismiss me. I had such a lot of it copied.`,{onDone:{sympathy:-2,opinions:{prudence_tuttle:-10}}}),
 jump('roof'),
 lab('crane'),
 talk('lena_ostrander',`clyde: Crane's door is locked from the inside, and he's snoring.
  lena_ostrander: I could have told you. He sleeps like a baby. That is how you know he has nothing in there to wake him.
  prudence_tuttle: It's... if you please. It's Mr. Pell. I didn't like to say.`),
 lab('pell'),lab('roof'),
 talk('prudence_tuttle',`prudence_tuttle: He walks in his sleep. He signs for the farms, you see. Mr. Crane buys them and Mr. Pell's name goes on the paper. I follow him, so that he doesn't... Where is he? Is the roof door open?
  lena_ostrander: The wind is getting up. Dear God. He's gone up to sell the sky.`,{weather:'duststorm'}),
 go(roof('boise_hotel',-4,-3),6,'Get up to the roof of the Crystal before he reaches the edge of it',{...cp,timeLimit:90,onFoot:true,music:'tension',spawn:[who('horace_pell',roof('boise_hotel',4,4),{behavior:'scripted'})]}),
 pick('Pell is standing on the parapet in his socks, asleep, with a black wall of dust behind him. "Lot forty-three," he says. "What am I bid?"',[
  ['wake','Shout his name.','wake','mys_ghost_woke'],
  ['bid','Bid. "Ten dollars. And you come down here and take it."','bid',null,{sympathy:2}]],{timeLimit:20}),
 lab('wake'),
 st('rescue','He has woken up, on the edge of a roof, in a dust storm. Get hold of him',{key:'horace_pell',at:roof('boise_hotel',-4,-3),timeLimit:40,onFoot:true,say:`horace_pell: Where's... oh. Oh, no. Oh, don't let go. No. Do. I don't know. DON'T!`}),
 jump('down'),
 lab('bid'),
 st('escort','Keep bidding, and walk him back to the stairs',{key:'horace_pell',at:roof('boise_hotel',-4,-3),say:`horace_pell: Ten I have. Do I hear fifteen?
  bonnie: Fifteen!
  horace_pell: Sold. Sold, to the voice at the... Is it morning?`}),
 lab('down'),
 talk('horace_pell',`horace_pell: Did I say the names? I count them, to get off to sleep. Other people have sheep.
  bonnie: You said a number as well. "Second book, behind the flour, in the Mercantile's old cellar."
  horace_pell: Did I? That's where he keeps the real one. Mr. Crane. What he paid and what he said he paid. I carried it there. I wasn't ever going to tell. I suppose I didn't.
  clyde: You were asleep. Nobody can hold you to it.
   > blanche: You were asleep, Mr. Pell. Nobody is judged for what they say asleep. I have looked into it.
  horace_pell: That's the first good news I've had in about four years.`,{...cp,music:'sorrow'}),
 pick('He is asleep again before you have found him a blanket. Properly, this time. He told you where the second book is, and he will never know that he did.',[
  ['use','Get the book tonight, while the dust is up.','use','mys_ghost_used',{opinions:{silas_crane:-15}}],
  ['rest','Leave it. A man ought to be able to talk in his sleep. Make him an offer when he wakes.','rest','mys_ghost_rest',{sympathy:3,opinions:{horace_pell:30}}]]),
 lab('use'),
 use(cellar('boise_store',2,-3),'Move the flour bin','Get into the cellar of the Cimarron Mercantile through the dust',{hold:4,spawn:[thing('second_book',cellar('boise_store',3,-4),'Silas Crane\'s second book')]}),
 st('collect','Take the second book',{keys:['second_book']}),
 st('eliminate','Crane\'s men had the same thought. Deal with them before the Yoders wake',{keys:['crane_a','crane_b'],spawn:[foe('crane_a','Crane\'s collector',front('boise_store',4,8),'bat'),foe('crane_b','Crane\'s collector',front('boise_store',-4,9),'revolver')]}),
 end('use','Prudence Tuttle copied it out in one night, and sent the copy to Washington in a cake tin. Horace Pell heard that somebody had talked. He was very frightened, and said he wished that he had had the nerve.'),jump('done'),
 lab('rest'),
 st('wait','Sit with him until it gets light',{seconds:8,hour:7,weather:'clear',say:`horace_pell: You're still here. I dreamed somebody bought something, and I got down.
  bonnie: Mr. Pell, if a man asked you, wide awake, where that book was...
  horace_pell: ...Then I believe I'd say it. I believe I'd like to have been awake for it.`}),
 end('rest','He went to Deputy Beecham on the Monday, with his good suit on, and told it from the beginning. It took two hours. Then he went home and slept until Thursday.'),
 lab('done')]);

// ============================================================ the cave
const cave=mission('cave','Two Thousand Years Old',[1933,2,24],'hollis_finch','platte_doctor',
 'The professor says that the man in Bluff Dweller Cave has been dead for two thousand years. Doc Finch says that he set that arm himself, in 1919.',{
 setup:{hour:11,weather:'cloudy'},
 rewards:{money:90,sympathy:4,fame:2,items:{carbide_lamp:1},unlock:{flags:{mys_cave_done:true}}},
 medals:[{id:'grave',text:'Let the dead be the only dead: no killing',test:'noKills'},{id:'unseen',text:'Into the drift and out again unseen',test:'stealth'}],
 news:{headline:'"CAVE MAN" OF JOPLIN IS WITHDRAWN FROM VIEW',body:'The celebrated Bluff Dweller will not go to Kansas City as announced. Professor Linwood Ames-Carter explains that science is a process of elimination. The Lead and Zinc Company says that it has never heard of a Number Six drift, and will have it filled in directly.'}},[
 talk('hollis_finch',`hollis_finch: You went out to the cave, perhaps? Everyone has. Ten cents. "The Bluff Dweller, two thousand years old." I took Mrs. Pruitt, on Sunday. She thought that he looked peaceful.
  hollis_finch: The left arm is broken below the elbow, and mended, with a steel pin and two screws. I am not asking whether that strikes you. I only observe that they were my screws.
  clyde: You know who he is.
   > st_clair: You know perfectly well who he is, Doctor. You have come to be asked.
  hollis_finch: Dewey Strand. A miner. He talked too much, and I liked him. In the winter of 1920 he left for Montana, everybody said so. He left owing me four dollars.
  hollis_finch: A museum is paying five hundred for him on Saturday. I should like to know how he got from Montana to two thousand years ago. And I would rather that you asked than I did.`,{...cp,spawn:[who('hollis_finch',front('platte_doctor',1,2))]}),
 go(open('ozark_mine_cave',4,10),10,'Pay your dime at Bluff Dweller Cave',{onDone:{money:-0.1},...cp,spawn:[soul('carl','worker','Carl Strand',open('ozark_mine_cave',2,8)),soul('prof','man_town','Professor Ames-Carter',open('ozark_mine_cave',-4,6)),ped('trippers','woman_town','Sightseer',open('ozark_mine_cave',8,14),'wander',{count:4,spread:5})]}),
 talk('carl',`carl: Step this way, mind your heads. He was a chief, or a priest, or a hunter. The professor says any of those. Don't touch him, ma'am. Please don't touch him.
  bonnie: Strand. You'd be a relation of Dewey Strand's?
   > buck: Strand. Would you be Dewey Strand's brother? I've got a brother myself. You look like you have.
  carl: My brother. He's in Montana. He's got a ranch. ...That's ten cents each.`),
 st('photograph','Photograph the Bluff Dweller while Carl is counting dimes',{at:open('ozark_mine_cave',-3,-14,{layer:'cellar',indoor:true}),spawn:[prop('mummy','crate',open('ozark_mine_cave',-3,-16,{layer:'cellar',indoor:true})),thing('tag',open('ozark_mine_cave',-6,-17,{layer:'cellar',indoor:true}),'Brass lamp tag, number 88'),thing('knot',open('ozark_mine_cave',1,-18,{layer:'cellar',indoor:true}),'A length of new rope, tied by a timberman')],
  say:`clyde: His skin's gone green. Like a church roof.
  bonnie: Copper water. The caves here are limestone, they're dry as a cracker. There's only one place in this county with green water, and it's down a shaft.`}),
 st('collect','Search the back of the cave with a lamp each',{keys:['tag','knot'],say:`bonnie: A lamp tag, number eighty-eight. A man hands it in when he comes up.
  clyde: Then he never came up. And this rope's new. He's been dead ten years or more, and the rope that lowered him was bought last month.`}),
 go(front('joplin_saloon',0,3),7,'Ask Big Stan Kowalski about lamp eighty-eight',{...cp,spawn:[who('stan_kowalski',front('joplin_saloon',2,2))]}),
 talk('stan_kowalski',`stan_kowalski: Eighty-eight was Dewey. He started this union. You know who got his chair when he went to Montana? Me. Go on, say it. People did.
  stan_kowalski: I will tell you what I have. There was a drift called Number Six, and it is on no map. In February of 1920 the company wired it shut, on a Sunday. On Monday there were four men in Montana.
  bonnie: Four?
  stan_kowalski: Strand, Pohl, the two Garzas. All of them had ranches. It must be crowded, Montana.
  stan_kowalski: They opened up the old ventilation shaft last month, for the timber. Carl Strand was on that gang.`),
 st('sneak','Find Number Six. Get past the company guards into the mine tunnel',{at:tunnel(-14,-10),radius:5,detectors:['shaft_a','shaft_b'],hour:21,...cp,music:'tension',spawn:[cop('shaft_a','Company guard',open('commerce_mine',10,12),{preset:'guard',faction:'guard',weapon:'shotgun'}),cop('shaft_b','Company guard',open('commerce_mine',-12,16),{preset:'guard',faction:'guard'})]}),
 use(tunnel(-22,-16),'Pull down the new boards','Somebody hold the lamp. Somebody pull',{hold:5,say:`clyde: The water's green. It's up to my knees.
  bonnie: Three pairs of boots, on a ledge, out of the wet. They'd lit candles. They'd eaten their lunch. They thought somebody was coming.
  clyde: The fall's behind them, not on top of them. They could have been dug out.
  bonnie: There's writing on the timber. "Sunday. We hear you talking up there."`}),
 pick('Green water. A brass tag. Four men in Montana. New rope, and a brother who asks people not to touch. How did Dewey Strand die?',[
  ['carl','Carl killed his brother, and he is selling the evidence.','carl','mys_cave_carl_jailed',{sympathy:-3}],
  ['stan','Stan Kowalski wanted the chair.','stan',null,{opinions:{stan_kowalski:-25}}],
  ['company','The company heard them, and nailed it shut. Carl only found him.','company','mys_cave_solved',{sympathy:2}]],cp),
 lab('carl'),
 talk('orrin_maddox',`orrin_maddox: Carl Strand, for murder? Well, that's a help. The company's been after me to arrest somebody by the name of Strand since 1919.
  carl: I didn't... I found him. I FOUND him! Ask them who nailed the boards!
  bonnie: The boards were nailed from the outside. In 1920. How old was Carl, in 1920?
   > dillinger: Those boards were nailed from the outside. I know which side of a door I'm on. How old was Carl, in 1920?
  clyde: ...Fifteen.
  orrin_maddox: I can lose the key for a day or two. That's as far as I go.`,{spawn:[who('orrin_maddox',front('joplin_police',2,3)),soul('carl','worker','Carl Strand',front('joplin_police',4,3),'surrender')]}),
 st('hold_up','Persuade the jailer to lose the key at once',{key:'jailer',spawn:[cop('jailer','Jailer',front('joplin_police',-3,4),{essential:true})],onDone:{heat:1.5}}),
 jump('home'),
 lab('stan'),
 talk('stan_kowalski',`stan_kowalski: I dug, that Sunday. With my hands. They took me off that heap with a pick handle, and it is why I do not hear on this side.
  stan_kowalski: Ask it once, I forgive you. I have asked it myself. Now go and ask the company.`,{spawn:[who('stan_kowalski',open('commerce_mine',22,22))]}),
 lab('company'),lab('home'),
 talk('carl2',`carl2: He was on the ledge. The water had kept him. He looked just the way he did going out of the door. I knew him by the arm.
  clyde: And you charged ten cents.
   > nelson: And you sold TICKETS?
   > blanche: And you let them pay ten cents.
  carl2: I went to the company. They said that he was in Montana, and showed me the letter. So I thought, all right. If he's nobody, he can be anybody. Ma's owed thirteen years of him. The professor gave me fifty dollars, just to look.
  carl2: He'd have laughed. Dewey. He'd have laughed till he was sick. ...I can't stop people from touching him.`,{...cp,music:'sorrow',spawn:[soul('carl2','worker','Carl Strand',open('ozark_mine_cave',2,8),'sit'),soul('prof2','man_town','Professor Ames-Carter',open('ozark_mine_cave',-4,6)),car('museum','truck_mail','ozark_mine_cave',12)]}),
 pick('The museum\'s truck is here, with straw in a crate. Five hundred dollars. His mother is seventy, and rents one room.',[
  ['bury','Take him home. Bury all four, with their names, and print the photograph of that timber.','bury','mys_cave_buried',{sympathy:4}],
  ['sell','Let the professor have his chief. She gets the five hundred, and Dewey gets the best joke in Missouri.','sell','mys_cave_sold',{money:50,sympathy:1}]]),
 lab('bury'),
 st('eliminate','The company would rather he stayed ancient. Keep its men away from the cave',{keys:['co_a','co_b','co_c'],music:'shootout',spawn:[foe('co_a','Company man',open('ozark_mine_cave',30,18),'shotgun'),foe('co_b','Company man',open('ozark_mine_cave',26,26),'revolver'),foe('co_c','Company man',open('ozark_mine_cave',34,8),'bat')]}),
 st('deliver','Drive him to the burying ground above the quarry. Slowly',{vehicle:'museum',at:'joplin_quarry',...cp,failIf:[{vehicleDestroyed:'museum'}],say:`carl2: He always said he'd get out of that hole on his own two feet.
  bonnie: You carried him. That counts.
   > buck: You carried him. When it's your brother, that's the whole job.`}),
 end('bury','There were four hundred at the quarry on Sunday, in their work clothes, with their lamps lit. Doc Finch wrote out the certificate himself. Under "cause" he put a good deal more than there was room for. Then he paid the four dollars.'),jump('done'),
 lab('sell'),
 use('@prof2','Take the five hundred','Close the sale with the professor',{hold:2,say:`prof2: A priest, I believe. Observe the serenity. One feels that he knew his own importance.
  carl2: Yes, sir. He did. He never shut up about it.`}),
 end('sell','He is in Kansas City, under glass, with a card that says "Chieftain (?)". Mrs. Strand has two rooms, and a stove. She went up on the train to see him, once. She was asked not to lean on the case.'),
 lab('done')]);

// ============================================================ codes
const glove=mission('glove','Lost, One Grey Glove',[1933,10,9],'moses_tate','dallas_barber',
 'Every Monday, somebody pays forty cents to tell the readers of the Dispatch that he has lost the same grey glove. The last three people who came to find it have vanished.',{
 setup:{hour:19,weather:'fog',limp:['bonnie']},
 rewards:{money:30,sympathy:8,fame:0,items:{safety_razor:1},unlock:{flags:{mys_glove_done:true}}},
 medals:[{id:'quiet',text:'Over the roofs unseen',test:'stealth'},{id:'none',text:'Lose nobody, and kill nobody',test:'noKills'}],
 epilogue:'There is a new advertisement on Mondays. It offers a piano, "nearly in tune". Nobody has ever rung up about it, except the people it is for.'},[
 talk('moses_tate',`moses_tate: Lock the door. Sit in the second chair. The third one is out of order.
  moses_tate: "LOST, one grey glove, left hand, near Main and Akard. Reward, 9." There is no glove. Left hand means the storm drain. Right hand would be the roofs. Main and Akard is where to stand. Nine is the hour.
  bonnie: It's a timetable.
   > st_clair: It is a timetable. In Harlem we did it with numbers. This is much prettier.
  moses_tate: Some people have to leave Dallas between one evening and the next morning. A man who was accused of looking. A woman who testified. For eleven years they have read the paper, and gone where it says, and been in Chicago by Wednesday. Twenty-nine of them.
  moses_tate: The last three stood where I told them to stand. And nobody in Chicago has seen them. Somebody is reading my newspaper.`,{...cp,music:'tension',spawn:[who('moses_tate',inn('dallas_barber',1,0)),who('lonnie_tate',inn('dallas_barber',-3,1))]}),
 st('collect','Three people know this code. Find what each of them left behind, here and in the alley',{keys:['clip_a','clip_b','draft'],spawn:[thing('clip_a',inn('dallas_barber',3,-1),'Clipping, 2 October, "near Elm and Akard"'),thing('clip_b',back('dallas_barber',2,3),'A handbill: reward for runaways, Colonel Gadsby\'s Labor Agency'),thing('draft',inn('dallas_barber',-2,-2),'Moses\'s own draft for 2 October, "near Main and Akard"')],
  say:`clyde: You wrote "Main". The paper printed "Elm".
  moses_tate: A misprint. It happens. I ran out and stood at Main myself, to catch the man. Mr. Purcell. He was never there, so I thought he had been afraid.
  bonnie: He read the paper. He went to Elm.`}),
 use(front('dallas_jazz',4,4),'Ask who was on the corner of Elm and Akard last Monday','Ask outside the Jazz Hall what happened on Elm last Monday',{...cp,spawn:[who('deacon_shaw',front('dallas_jazz',4,3)),who('lila_fontaine',front('dallas_jazz',6,3))],
  say:`deacon_shaw: Peace, sister, brother. Yes. A grey van, at the corner of Elm. It was there from half past eight, with its lamps out. Four men sitting in it, waiting.
  lila_fontaine: They were there before he was. He walked straight up to them with one glove on.
  clyde: On Elm. Not on Main.`}),
 talk('moses_tate',`moses_tate: Three of us could have sold it. I could. My nephew carries the envelope to the newspaper, and he owes money to men with large hands. Gus Halloran meets them at the freight yard with a car door open. And there is Mr. Purviance, on the classified counter, who takes my forty cents and says "Better luck this week".
  lonnie_tate: Uncle Moses, I never. I never even READ it.
  moses_tate: Hush. I am not asking you. I am asking them.`),
 pick('Moses wrote "Main". So Lonnie\'s envelope said "Main", and Gus was told "Main". The van was waiting on Elm.',[
  ['lonnie','Lonnie. He owes money, and he is sweating.','lonnie','mys_glove_lonnie',{sympathy:-2,opinions:{lonnie_tate:-35,moses_tate:-10}}],
  ['gus','Gus Halloran. He is the last man they were supposed to meet.','gus',null,{opinions:{gus_halloran:-15}}],
  ['clerk','Whoever only ever saw it in print: the clerk, Purviance. He looks for the glove in his own paper.','clerk','mys_glove_solved',{sympathy:2}]],cp),
 lab('lonnie'),
 st('follow','Lonnie has bolted through the back. Stay with him',{key:'lonnie_tate',path:[back('dallas_barber',2,4),back('dallas_pawn',0,6),back('dallas_jazz',0,8)],min:3,max:40,failIf:[{dead:'lonnie_tate'}]}),
 talk('lonnie_tate',`lonnie_tate: He'll believe it! He'll believe it because it's ME! I carry that envelope past every card game in Dallas, and I never once opened it, and I wanted to so BAD!
  bonnie: What did it say, on the front?
  lonnie_tate: "Main." He always writes the street on the front! ...What? What did I say?
  clyde: The van was on Elm.`),
 jump('clerk'),
 lab('gus'),
 talk('gus_halloran',`gus_halloran: Me? I stood in that yard at half past nine with a boxcar open and a sack of sandwiches. "Main and Akard, coming by the drain." I waited until the 11:20.
  bonnie: They told you Main.
  gus_halloran: That's what the man said. Why? What did the paper say? I can't afford the paper.`,{spawn:[who('gus_halloran',back('dallas_station',0,10))]}),
 lab('clerk'),
 use(roof('dallas_paper',2,0),'Look down through the skylight','Get onto the roof of the Dispatch, and watch the classified counter',{hour:22,...cp,music:'tension',spawn:[soul('purviance','man_town','Mr. Purviance',inn('dallas_paper',0,0),'work')],
  say:`bonnie: He's got a scrapbook. He's pasted in every one of them, for a year. He's underlined them.
  clyde: He's telephoning. "Tonight's, Colonel. Left hand. The usual fee."
   > kelly: He's on the phone. "Tonight's, Colonel. Left hand. The usual fee." The little rat's got a USUAL.`}),
 pick('There is an advertisement in tomorrow\'s paper, and it is not from Moses. Somebody has to answer it.',[
  ['bait','Go yourselves. One grey glove, in the fog, at the mouth of the drain. The others stay close.','bait'],
  ['tail','Do not wait to be collected. Follow the van from the Colonel\'s own yard.','tail']]),
 lab('bait'),
 st('survive','Stand in the fog with one glove on, and let them take you',{seconds:25,at:drain('dallas_market',-10,-20),spawn:[foe('van_a','Gadsby\'s man',drain('dallas_market',-4,-16),'bat',{behavior:'guard'}),foe('van_b','Gadsby\'s man',drain('dallas_market',-14,-12),'bat',{behavior:'guard'})],say:`van_a: Lost something?
  clyde: A glove.
   > nelson: Yeah. A glove. You got a problem?
  van_a: Get in. We've got a whole box of them.`}),
 jump('works'),
 lab('tail'),
 st('follow','Follow the grey van from the Farmers Market through the fog',{key:'van',path:['dallas_station','west_dallas','cement_works'],min:15,max:120,spawn:[foe('van_d','Gadsby\'s man',road('dallas_market',10),'bat',{behavior:'drive'}),car('van','truck_flatbed','dallas_market',10,{driver:'van_d',color:0x70757a})]}),
 lab('works'),
 st('eliminate','The kiln house at the cement works. Take the guards quietly, or do not',{keys:['kiln_a','kiln_b','kiln_c'],...cp,hour:23.5,music:'shootout',spawn:[foe('kiln_a','Gadsby\'s man',back('cement_works',-6,8),'shotgun'),foe('kiln_b','Gadsby\'s man',back('cement_works',8,8),'revolver'),foe('kiln_c','Gadsby\'s man',front('cement_works',0,8),'bat')]}),
 st('minigame','Three doors, three padlocks. Take one each',{game:'lockpick',opts:{difficulty:2}}),
 st('escort','Bring them out through the drain to the freight yard. The 11:20 is held',{key:'purcell',at:back('dallas_station',0,12),...cp,failIf:[{dead:'purcell'}],spawn:[soul('purcell','man_town','Mr. Purcell',cellar('cement_works',0,0),'follow'),ped('ruth','woman_town','Mrs. Ruth Avery',cellar('cement_works',2,1),'follow',{essential:true}),ped('teddy','worker','Theodore Banks',cellar('cement_works',-2,1),'follow',{essential:true}),who('gus_halloran',back('dallas_station',2,12))],
  say:`purcell: They sell you to a turpentine camp, in Florida. So much a head. They said nobody would ever advertise for us.
  ruth: I still have the glove.`}),
 talk('moses_tate',`moses_tate: They are on the train? All three? ...Then I will sit down.
  moses_tate: This is the list. Twenty-nine, and now three. It has been under that board for eleven years. If Mr. Purviance could find the glove, then somebody can find the board.
  clyde: What do you need it for?
   > ma_barker: You ought to have burned that years ago. Why ever did you keep it?
   > st_clair: One does not keep such a list, Mr. Tate. Unless one cannot help it.
  moses_tate: For nothing. So that somebody knows. That is all it was ever for.`,{...cp,music:'sorrow',spawn:[who('moses_tate',inn('dallas_barber',1,0)),who('lonnie_tate',inn('dallas_barber',-3,1))]}),
 pick('Thirty-two names, in three different hands. There is a stove in the corner, for the towels.',[
  ['burn','Burn it. Each of you learns ten names first.','burn','mys_glove_burned',{sympathy:3}],
  ['keep','Keep it. One day people ought to be able to read it. But not under a barber\'s chair.','keep','mys_glove_kept',{sympathy:2}]]),
 lab('burn'),
 use(inn('dallas_barber',3,0),'Read ten names aloud, and burn the page','Learn the list, and put it in the stove',{hold:6,say:`lonnie_tate: Purcell, Avery, Banks. Whitcomb. Odessa's boy, Samuel... I got it, Uncle Moses. I got all thirty-two.
  moses_tate: ...Say them again.`}),
 end('burn','Lonnie Tate has never remembered to sweep under the chairs. He can say all thirty-two names, in order, and he does it when he is shaving people. They think that it is a song.'),jump('done'),
 lab('keep'),
 st('deliver','Take the list to Eagle Ford Chapel. The Pastor has a very dull row of ledgers',{item:'glove_list',at:'west_dallas_church',spawn:[thing('glove_list',inn('dallas_barber',2,-1),'Thirty-two names')]}),
 end('keep','It is in the chapel safe, bound in with the burial club accounts for 1911, where no one will look until somebody ought to.'),
 lab('done')]);

// ============================================================ the ghost town
const supper=mission('calico','Supper on the Tables',[1933,4,29],'augusta_bell','ghost_town',
 'In 1884 everybody left Old Calico on the same night, with their supper on the tables. Captain Augusta Bell, who is mayor of it, has just found the reason written on a wall.',{
 setup:{hour:16,weather:'clear'},
 rewards:{money:140,sympathy:4,fame:2,items:{silver_coins:2,lantern:1},unlock:{flags:{mys_calico_done:true}}},
 medals:[{id:'dig',text:'Half a century solved in 18 minutes',test:'time<1080'},{id:'calm',text:'No one else dies of Old Calico: no killing',test:'noKills'}],
 news:{headline:'GHOST TOWN SCHOOLTEACHER WAS NO THIEF',body:'Miss Harriet Lowe, sought since the ninth of May 1884 for the silver payroll of the Calico mine, has been found beneath the school bell, where she had been all along. She had the bell rope in her hand.'}},[
 talk('augusta_bell',`augusta_bell: Ladies! Gentlemen! And whichever of the two you are! I give you, the vanished town of Calico!
  augusta_bell: One hundred and sixty souls. On the ninth of May, 1884, they rose from the supper table, and they walked into the desert, and they did not come back for their hats. Plates on the tables! I ate off one for a year!
  clyde: What drove them out?
   > buck: So what got into them?
  augusta_bell: The legend says that Miss Lowe, the schoolteacher, rang the bell to call them to church, and robbed the mine payroll while they prayed. She was never found. Nor was it. But last night the plaster came down in the assay office. And somebody has written behind it.
  bonnie: What does it say?
  augusta_bell: "DO NOT DRINK. H. LOWE." In red. I have been drinking it for three years, darling. Do I look well?`,{...cp,spawn:[who('augusta_bell',open('ghost_town',4,14))]}),
 st('collect','Divide the town between you. Search the assay office, the saloon and the school',{keys:['assay','plate','bell_rope'],...cp,spawn:[thing('assay',open('ghost_town',-16,6),'Assay book: arsenic, May 1884'),thing('plate',open('ghost_town',18,-4),'Tin plate, supper, never eaten'),thing('bell_rope',open('ghost_town',-4,-32),'Bell rope, cut short'),prop('bell','barrel',open('ghost_town',-4,-34))],
  say:`bonnie: The assay book. "North well, May 7th. Arsenic, from the new tailings pond. Told Mr. Harlow. Mr. Harlow says that a panic would close the mine." Signed by the assayer, and copied in another hand. A teacher's hand.
  clyde: The plates have got food on, and the cups are all turned upside down. Somebody ran from house to house turning over cups.
  bonnie: Bell rope's cut. Look, it's been sawn through from above.`}),
 st('photograph','Photograph the writing on the assay office wall',{at:open('ghost_town',-17,4),say:`clyde: It isn't paint. She'd used red ink. For marking.`}),
 go(open('relief_camp',-6,10),9,'There is one person living who was in Calico that night. Find Orpha Teel at the relief camp',{...cp,spawn:[who('orpha_teel',open('relief_camp',-6,8),{behavior:'sit'})]}),
 talk('orpha_teel',`orpha_teel: You have a wet foot, dear. The left. Calico? I was twenty-three, and I washed glasses at the Silver Dollar.
  orpha_teel: I told them that the north well was wicked. The stick would not dip. It leaned away, like a horse. Then the Pruett baby died. Then two more. And people began to look at me, and not at the well.
  bonnie: They thought you'd done it.
   > st_clair: You told them the truth, and so they blamed you. Yes. I am familiar with the arrangement.
  orpha_teel: Somebody has to have done it, dear. Mr. Harlow said witch. Miss Lowe said arsenic, and nobody knew what that was. That night she rang the bell to tell them all. It rang nine times. Then it stopped. In the middle.
  orpha_teel: Mr. Harlow came out and said that she had taken the money and run, and that the well was cursed. So they all ran, too. And I ran in front, because of the rope.`),
 pick('Who made the ninth of May 1884? Harlow\'s payroll was in the assay office safe. The bell stopped in the middle.',[
  ['teacher','Miss Lowe. She emptied the town, and she took the silver.','teacher','mys_calico_teacher'],
  ['orpha','Orpha. She hated them, she knew wells, and she got away.','orpha','mys_calico_orpha_blamed',{sympathy:-3,opinions:{orpha_teel:-40}}],
  ['harlow','Harlow, who owned the mine. He stopped the bell.','harlow','mys_calico_solved',{sympathy:2}]],cp),
 lab('teacher'),
 talk('augusta_bell',`augusta_bell: A woman who stops to turn over a hundred and sixty cups, and is also in a hurry? No, no. I have worked with thieves. They do not do the washing up.
  clyde: ...No. She'd have been gone by the first bell.`,{spawn:[who('augusta_bell',open('ghost_town',4,14))]}),
 jump('harlow'),
 lab('orpha'),
 talk('orpha_teel',`orpha_teel: Yes, dear. That is what they said. You have the same face on that they had.
  orpha_teel: I was the one who said not to drink it. Fifty years, and it still comes out as the same thing. Would you help me up? I should like to sit with somebody else.
  bonnie: We had the assay book in our HAND.
   > if party 2
  clyde: I know. I know we did.
   > if party 2`,{music:'sorrow'}),
 lab('harlow'),
 go(open('ghost_town',-4,-30),7,'The bell stopped in the middle. Look underneath it',{...cp,hour:21,music:'tension',spawn:[who('augusta_bell',open('ghost_town',0,-26))]}),
 use(open('ghost_town',-4,-34,{layer:'cellar'}),'Lift the fallen bell','The bell fell through the floor. It wants everybody\'s shoulders',{hold:7,say:`augusta_bell: On three! I have lifted an elephant! One!
  bonnie: There's a cellar under it. There's... oh. There she is.
   > blanche: There's a cellar under it. There's... oh, Lord. There she is. Would somebody take his hat off.
  clyde: She's still holding the rope. The other end of it. Cut. He went up, and he cut it, and he dropped a ton of bronze on her.
  bonnie: And that's an iron box. He put the payroll down here with her, so there'd be somebody to have stolen it.`}),
 st('minigame','Open the payroll box',{game:'safecrack',opts:{difficulty:2,label:'Wells pattern box, 1880'},say:`clyde: It's all here. Every dollar. He never came back for it.
  augusta_bell: Mr. Harlow stayed one night longer than the rest. To be sure. He made himself some coffee. He is in the churchyard, under a very nice angel. He was the only man in Calico who had not been told about the water.`}),
 st('eliminate','Two gentlemen have been camping in the livery stable, waiting for someone else to find it',{keys:['jump_a','jump_b','jump_c'],...cp,music:'shootout',spawn:[foe('jump_a','Claim jumper',open('ghost_town',20,-22),'revolver'),foe('jump_b','Claim jumper',open('ghost_town',16,-34),'shotgun'),foe('jump_c','Claim jumper',open('ghost_town',-24,-24),'bat')]}),
 go(open('relief_camp',-6,10),9,'Somebody ought to tell Orpha Teel',{hour:8,...cp,spawn:[who('orpha_teel',open('relief_camp',-6,8),{behavior:'sit'})]}),
 talk('orpha_teel',`orpha_teel: Nine times, and then she stopped. I have always thought, why did you stop, Harriet? I was so angry with her for stopping.
  bonnie: She didn't stop.
  orpha_teel: No. ...Well. There now.`,{music:'sorrow'}),
 pick('A hundred and forty pounds of silver payroll, half a century late. The company is gone. The men it was owed to are gone.',[
  ['name','Raise the bell again, with her name on it, and dig a clean well. The rest goes to the camp.','name','mys_calico_named',{sympathy:5}],
  ['keep','Bury Miss Lowe decently, and take the silver. Nobody living is short of it.','keep','mys_calico_kept',{money:320,sympathy:-2}]]),
 lab('name'),
 st('escort','Bring Orpha to Calico. She wants to hear it',{key:'orpha_teel',at:open('ghost_town',0,-26),say:`orpha_teel: The stick is dipping, dear. Here. By the hitching rail. It's sweet. It was ten yards away, all that time.`}),
 use(open('ghost_town',-2,-30),'Ring it','Ring the tenth bell',{hold:3,say:`orpha_teel: ...Ten.`}),
 end('name','The town of Old Calico, population two, has a school bell and a well. On the ninth of May the Mayor rings it ten times. An old woman in a hat with a bird on it comes up from the camp, and counts.'),jump('done'),
 lab('keep'),
 use(open('ghost_town',10,-40),'Lay the last stone','Bury Harriet Lowe on the hill, away from the angel',{hold:5}),
 end('keep','Her stone faces the school. The Mayor lettered it herself, in red. "DO NOT DRINK. H. LOWE." She thought that Miss Lowe would want it to be useful.'),
 lab('done')]);

// ============================================================ a man who went up and did not come down
const short=mission('short','One Short',[1933,11,17],'cecil_monroe','dallas_hotel',
 'For nineteen years Cecil Monroe has counted them in and counted them out. On Tuesday a man went up to the eighth floor of the Adolphus Annex, and he has not come down, and he is not there.',{
 setup:{hour:21,weather:'rain',limp:['bonnie']},
 rewards:{money:120,sympathy:2,fame:0,items:{cufflinks:1},unlock:{flags:{mys_short_done:true}}},
 medals:[{id:'discreet',text:'The guests noticed nothing',test:'stealth'},{id:'clean',text:'One is enough: no killing',test:'noKills'}],
 epilogue:'Cecil Monroe\'s daybook for 1933 is in the trunk with the other eighteen. He has never opened it at November.'},[
 talk('cecil_monroe',`cecil_monroe: Good evening. Mind the step. Walk with me as if you had asked about a taxi.
  cecil_monroe: On Tuesday two hundred and fourteen persons entered this building, and two hundred and thirteen left it. I count, sir. I count, madam. I have never been one short.
  clyde: Who is it?
   > dillinger: I walk out of places without being counted all the time. Who is it?
  cecil_monroe: Mr. Loomis, of 812. Pleasant. Generous. He carried his own small case, and would not let me touch it. I went up. The bed is made. The case is gone. His hat is on the hook. No gentleman of that kind goes out in the rain without his hat.
  cecil_monroe: The house detective tells me that I have miscounted. I should like very much to have miscounted. Will you go up? You may use the front door. I shall hold it.`,{...cp,spawn:[who('cecil_monroe',front('dallas_hotel',2,3))]}),
 st('collect','Search 812, the linen chute and the ninth floor, which is closed. Take one each',{keys:['hat','plates_s','gravel'],...cp,spawn:[thing('hat',inn('dallas_hotel',4,-3,{level:'top'}),'Mr. Loomis\'s hat. There is a list in the lining'),thing('plates_s',inn('dallas_hotel',-4,-3,{level:'top'}),'Eleven photographs, and what each one costs'),thing('gravel',roof('dallas_hotel',3,2),'One cufflink, L, in the roof gravel')],
  say:`bonnie: He sold photographs. No. He sold them BACK. Eleven people, and a price beside every one.
   > st_clair: He sold photographs. No. He sold them BACK. Eleven people, and a price beside every one. In my trade that is the one thing which is not done.
  clyde: Cufflink on the roof, by the elevator housing. There's a smear on the ladder. He came up here to meet somebody.
  bonnie: The ninth floor's been closed since the Crash. So why's the dust been swept, from the elevator to the wall?`}),
 talk('mabel_dunning',`mabel_dunning: Number, please. Oh, it's you. Hold this wool. 812 made one call, on Tuesday. To the elevator. I thought, who telephones an elevator?
  clyde: Who was in and out that night?
  mabel_dunning: The orchestra from the roof garden, Mr. Ted Vance and his Silver Nine. They carried a bass fiddle in with one man, and out with two. Mr. Cobley, the house detective, went up at ten and came down with a new watch.
  mabel_dunning: And Emmett Rudge ran the elevator. He's run it since before there was a roof garden. His girl used to do the flowers here. She doesn't, now.`,{...cp,spawn:[who('mabel_dunning',inn('dallas_hotel',-2,1))]}),
 use(back('dallas_hotel',4,5),'Open the bass fiddle case','The Silver Nine are loading up in the alley. Look in that case',{hold:3,spawn:[soul('vance','man_town','Ted Vance',back('dallas_hotel',6,6)),prop('bass','crate',back('dallas_hotel',4,6))],
  say:`bonnie: Beer. Forty-eight bottles of the hotel's own beer.
  vance: It's MEDICINAL. Look, we're a nine-piece band, and they pay us in sandwiches!`}),
 use(inn('dallas_hotel',0,-4,{level:'top'}),'Pry open the elevator doors on nine','Look at the dial over the elevator. It has been stuck at nine since Tuesday',{hold:4,
  say:`clyde: Eleventh name on the list: "E. Rudge. Daughter. Everything he has."
  bonnie: Everything he has. That's an amount?
   > if party 2
  clyde: Look down the shaft. No, don't. He's on top of the counterweight. He's been going up and down with it for three days.`}),
 pick('A list with a price on eleven heads. A bass case full of beer. A detective with a new watch. A dial stuck at nine. Who met Loomis on the roof?',[
  ['vance','The orchestra. They carried something heavy out.','vance','mys_short_band',{sympathy:-2}],
  ['cobley','Cobley, the house detective. New watch, no questions.','cobley'],
  ['rudge','Emmett Rudge, the elevator man.','rudge','mys_short_solved']],cp),
 lab('vance'),
 talk('cobley',`cobley: The band! There we are, then. I'll have the lot of them in the tank. No, no, you've been a great help.
  cobley: And if a fellow named Loomis left any photographs about, those come to me.
  bonnie: That was quick. He never even asked what they'd done.
  clyde: Nine men and a bass fiddle. And they never went higher than the garden.`,{spawn:[soul('cobley','guard','Mr. Cobley, house detective',inn('dallas_hotel',2,2))],onDone:{sympathy:-1}}),
 jump('rudge'),
 lab('cobley'),
 st('hold_up','Ask Mr. Cobley about the watch',{key:'cobley',spawn:[soul('cobley','guard','Mr. Cobley, house detective',inn('dallas_hotel',2,2))],say:`cobley: He tipped me! Loomis did! Ten per cent, to look at the ceiling! He was alive when I left him, he was CHARMING!`}),
 lab('rudge'),
 st('wait','Step into the elevator, and ride up with Emmett Rudge',{seconds:5,at:inn('dallas_hotel',0,1),...cp,music:'sorrow',spawn:[soul('rudge','worker','Emmett Rudge',inn('dallas_hotel',0,0))],say:`rudge: Floor?
  clyde: Nine.
  rudge: ...Nine's closed.`}),
 talk('rudge',`rudge: He'd got a picture of my Nora. She was seventeen, she'd been told it was for a soap advertisement. He'd had two hundred dollars off me. Then he rang down, and he said, "Let's say the rest of your wages, Emmett. Until you retire."
  rudge: I only went up to beg. He laughed, and he stepped back to light his cigar. The doors were open. I'd left the doors open. In thirty-one years I never left the doors open.
  bonnie: Did you push him?
   > floyd: Did you push him, Mr. Rudge? You can say. I've no stones to throw.
  rudge: I've gone up and down with that, all week. I didn't catch him. I was near enough. I've thought about it, and I believe that I just watched the dial.`),
 pick('Ten other people are on that list. One is a judge. One is a schoolteacher. Cobley is on his way up to look for the photographs.',[
  ['burn','Burn all the photographs in the boiler, before he gets there.','burn',null,{sympathy:3}],
  ['sell','Keep the judge\'s. Burn the rest.','burn','mys_short_judge',{money:150,sympathy:1}]]),
 lab('burn'),
 st('sneak','Down the service stairs to the boiler, without meeting Mr. Cobley',{at:cellar('dallas_hotel',-3,-3),radius:4,detectors:['cobley2','clerk_n'],...cp,music:'tension',spawn:[cop('cobley2','Mr. Cobley, house detective',inn('dallas_hotel',2,3),{preset:'guard'}),cop('clerk_n','Night clerk',inn('dallas_hotel',-2,4),{preset:'man_town',faction:'guard',weapon:undefined})]}),
 st('plant','Put them in the boiler',{item:'matches',at:cellar('dallas_hotel',-3,-3),fuse:3}),
 talk('cecil_monroe',`cecil_monroe: So. Two hundred and fourteen.
  clyde: He's in the building, Cecil. He never left it.
  cecil_monroe: Emmett Rudge taught me the bells. My first week, no one else in this house would speak to me.
  cecil_monroe: If Mr. Loomis walked out at ten on Tuesday, in the rain, then he is a gentleman who left without his hat, and the police will look in Kansas City. It wants one line, in my hand. I have written in that book for nineteen years, and there is not a false word in it. It is the only thing in this hotel that is mine.`,{...cp,music:'sorrow',spawn:[who('cecil_monroe',front('dallas_hotel',2,3))]}),
 pick('He is holding the pen. He is asking you.',[
  ['line','"Ten o\'clock. Mr. Loomis, out." You say it. He only has to write down what he was told.','line','mys_short_line',{sympathy:2,opinions:{cecil_monroe:10}}],
  ['law','Leave the book true. Take Emmett to Sergeant Dunning, and tell it all, laughing and cigar and doors.','law','mys_short_law',{opinions:{walt_dunning:10,cecil_monroe:15}}]]),
 lab('line'),
 st('rescue','There is still Mr. Loomis. Out through the laundry, and into the storm drain, before the day staff',{key:'loomis',at:drain('dallas_hotel',10,30),spawn:[ped('loomis','man_town','Mr. Loomis, deceased',cellar('dallas_hotel',2,-2),'scripted',{essential:true})]}),
 end('line','Mr. Loomis is sought in Kansas City. The entry for Tuesday is in a good clear hand, and says two hundred and fourteen. The full stop after it has gone right through the paper.'),jump('done'),
 lab('law'),
 st('escort','Walk Emmett Rudge to Police Headquarters',{key:'rudge',at:front('dallas_police',0,4),spawn:[soul('rudge','worker','Emmett Rudge',front('dallas_hotel',0,3)),who('walt_dunning',front('dallas_police',1,3))]}),
 talk('walt_dunning',`walt_dunning: The doors were open, he stepped back, and you did not catch him. Is that your statement?
  rudge: I might have.
  walt_dunning: "Might have" is not a thing that I have a form for. Sit down, Mr. Rudge. Have you had any supper?`),
 end('law','The coroner said misadventure, and looked at nobody. Emmett Rudge went back to the elevator. He calls every floor. He looks at the doors, and then he looks at the doors.'),
 lab('done')]);

// ============================================================ the lumber mill
const tree=mission('tree','What the Saw Hit',[1934,2,12],'axel_larsen','lumber_mill',
 'The big saw at Piney Woods broke forty teeth on a cypress on Monday. There is an iron cuff inside the tree. The tree has grown shut around it.',{
 setup:{hour:7,weather:'fog',limp:['bonnie']},
 rewards:{money:80,sympathy:6,fame:0,items:{axe:1,compass:1},unlock:{flags:{mys_tree_done:true}}},
 medals:[{id:'rings',text:'Count carefully: accuracy over 60%',test:'accuracy>60'},{id:'peace',text:'Nobody dies in these woods again: no killing',test:'noKills'}],
 epilogue:'Axel Larsen kept the slab. It is a table now, in the mill kitchen. If you put your hand flat in the middle, there is something colder than the wood.'},[
 talk('axel_larsen',`axel_larsen: Look. No. There.
  clyde: That's a leg iron.
   > clyde: That's a leg iron. I've worn that. I know the make.
   > buck: That's a leg iron. I've had one of those on. You don't forget the weight.
   > dillinger: That's a leg iron. It wasn't bought at a store.
  axel_larsen: Ja. The saw found it. I count the rings on top of it. Twenty-two. So, 1912.
  bonnie: What was here in 1912?
  axel_larsen: A camp. The State rented men to the mill. In chains. Before me. People do not say it. The old overseer, Captain Lucas Mallory, says one man ran away, and the bayou took him. The cuff is shut. The chain is cut on the other side. A man does not run away and leave the cuff shut.
  axel_larsen: There was a foot in it once. I do not cut the rest until I know whose.`,{...cp,spawn:[who('axel_larsen',open('lumber_mill',6,8)),prop('slab','crate',open('lumber_mill',9,9))]}),
 st('photograph','Photograph the cuff in the heart of the tree',{at:open('lumber_mill',9,10),say:`bonnie: There's a number stamped on it. Thirty-one.
  clyde: And the inside edge is worn smooth on one side only. He'd been at it for weeks. With sand.`}),
 go(open('lumber_mill',-60,-50),10,'Go out into the pines to the stump it came from',{onFoot:true,...cp,spawn:[thing('spoon',open('lumber_mill',-64,-54),'Spoon handle, ground to a hook'),thing('collar',open('lumber_mill',-56,-60),'Dog collar, brass plate: "Mallory"'),prop('stump','barrel',open('lumber_mill',-62,-52))]}),
 st('collect','Spread out and search around the stump',{keys:['spoon','collar'],say:`clyde: A spoon handle, filed to a hook. It was pushed into the bark, high up. Somebody meant to come back for it.
  bonnie: And here's one of the dogs. Buried properly, with stones on. Somebody ran from these dogs, and then somebody buried one.
  clyde: You don't bury the dog that's killed you.`}),
 go(front('gibsland_church',0,4),8,'Ask Sister Odessa who worked at the old camp',{...cp,hour:11,weather:'clear',spawn:[who('sister_odessa',front('gibsland_church',1,3))]}),
 talk('sister_odessa',`sister_odessa: Number thirty-one. You lower your voice when you say that on my step.
  sister_odessa: There were sixty men in that camp. They were sold there for sleeping in a depot, for spitting, for owing four dollars. Thirty-one was a boy of twenty-five named Nathaniel Cross. He could read. They did not like it.
  bonnie: Did he drown?
   > floyd: Ma'am, did he drown? Or is that just what we ought to say?
  sister_odessa: There is a stone in my churchyard with his name on it. I put flowers there every spring. You may take from that whatever you are able to.
  clyde: You didn't say yes.
  sister_odessa: Stand up straight, child. I noticed that, too.`),
 use(back('gibsland_church',5,9),'Look at the stone','Find Nathaniel Cross in the churchyard',{hold:2,say:`bonnie: "N. Cross, 1912. He is not here." That's Luke. That's Easter.
  clyde: That's what it SAYS. The ground's flat. It's never been dug.`}),
 go(front('gibsland_store',0,3),8,'Hear Captain Mallory\'s side of it. He sits outside the Mercantile',{spawn:[soul('mallory','man_town','Captain Lucas Mallory',front('gibsland_store',2,2),'sit')]}),
 talk('mallory',`mallory: Thirty-one? I remember all my numbers. Best pair of hands in the camp. He read my newspaper to me when I had the fever, and in the morning he was gone, and so was my best dog.
  mallory: I told the State that he drowned, or they'd have docked me two hundred dollars for him. Why? You find some of him?
  bonnie: What if we had?
  mallory: Then I'd be easy in my mind. A man that's loose is loose, however long. There's no end date on it. I looked that up.`),
 pick('A cuff worked open with sand, a hook left where a hand could reach. A buried dog. An empty grave, and flowers. What happened to Number Thirty-one?',[
  ['mallory','Mallory killed him, chained to that tree, and lied to the State.','mallory','mys_tree_hunted',{sympathy:-2}],
  ['drowned','He got loose, and the bayou took him, just as they say.','drowned'],
  ['alive','He got away. Sister Odessa puts flowers on an empty grave so that nobody will look.','alive','mys_tree_solved',{sympathy:3}]],cp),
 lab('mallory'),
 talk('mallory',`mallory: Killed him! I never laid a... You think that he DIED there? With his hook put away, and my dog buried under stones?
  mallory: Well, I'm damned. You've been out there, and you've worked it out for me. He got clean off. He's walking about. And I've still got the paper on him.
  clyde: What have we done?
   > if party 2
  bonnie: We've told him.
   > any: And I'm the one who told him.`,{onDone:{opinions:{sister_odessa:-20}}}),
 jump('row'),
 lab('drowned'),
 talk('sister_odessa',`sister_odessa: Is that what you think? Then it is what you think. God bless you, and close the gate.
  bonnie: She was RELIEVED.
  clyde: She was. Who's relieved to hear that somebody drowned?`,{spawn:[who('sister_odessa',front('gibsland_church',1,3))]}),
 lab('alive'),lab('row'),
 go(open('sharecropper_row',8,6),9,'Sister Odessa sends one newspaper every week, to Sharecropper Row. Go and see who reads it',{...cp,hour:17,spawn:[who('isaiah_booker',open('sharecropper_row',6,4)),soul('cross','farmer','Mr. Nathan Easter',open('sharecropper_row',10,3),'work')]}),
 talk('cross',`cross: Evening. If it's about the pump, it wants a new washer. Everything does.
  isaiah_booker: Mr. Easter has kept our school stove lit for twenty years. What is it that you want with him?
  bonnie: Axel Larsen cut down a cypress. It had something in it.
  cross: ...Did it, now.
  cross: I thought about that iron, some nights. I thought, that tree is holding on to it for me. I left the hook up there in case the next man needed it. How big had it got?
  clyde: Twenty-two rings.
   > ma_barker: Twenty-two rings, Mr. Easter. It had got to be a good size. So have you.
  cross: I had a boy, in that time. And two girls. And a stove.`,{music:'sorrow'}),
 ...either('mys_tree_hunted',[
  st('defend','Mallory has followed you, with two deputies and a paper from 1912. Keep them off the porch',{key:'cross',seconds:65,...cp,music:'shootout',failIf:[{dead:'cross'}],waves:[{delay:3,spawn:[foe('mal_a','Mallory\'s nephew',open('sharecropper_row',34,20),'shotgun'),foe('mal_b','Mallory\'s nephew',open('sharecropper_row',38,8),'bat')]},{delay:32,spawn:[foe('mal_c','Mallory\'s nephew',open('sharecropper_row',-20,26),'revolver')]}]}),
  talk('cross',`cross: Twenty-two years, and it took them one afternoon. No, I don't blame you. I'd like to sit down, is all.`)],
  [talk('isaiah_booker',`isaiah_booker: Captain Mallory asks after him every year, at the county office. Every year the clerk says that the file is lost. The clerk is in our Bible class.`)]),
 pick('There is no end date on it. A warrant from 1912 is as good as new. What do you tell Axel Larsen, who will not cut the tree until he knows?',[
  ['silent','Nothing. Some cases should stay open. Get Mallory\'s paper, and let that be the end of it.','silent','mys_tree_silent',{sympathy:3}],
  ['told','Mr. Easter tells him, himself. And Opal Reeves prints what that camp was, with no name in it.','told','mys_tree_told',{sympathy:3,fame:3}]],cp),
 lab('silent'),
 use(back('gibsland_store',3,4),'Go through the Captain\'s strongbox','Mallory keeps the paper over the Mercantile. Get it while he is at supper',{hold:4,hour:20,say:`bonnie: "Number 31. Property of the State." He's kept it ironed.
  clyde: Not any more.
   > if party 2`}),
 go(open('lumber_mill',8,10),8,'Go and see Axel Larsen',{hour:7,spawn:[who('axel_larsen',open('lumber_mill',6,8))]}),
 talk('axel_larsen',`axel_larsen: You know whose foot?
  clyde: It got away, Axel.
  axel_larsen: Good. That is all I ask. I do not need to know where.
  axel_larsen: Now I make a table.`),
 end('silent','At the office in Gibsland, the case of Number 31 is marked "Drowned". It is in the clerk\'s best writing. Under it somebody has put: "Luke 24, verse 6."'),jump('done'),
 lab('told'),
 st('deliver','Drive Mr. Easter to the mill',{ped:'cross',at:'lumber_mill',failIf:[{dead:'cross'}],spawn:[who('axel_larsen',open('lumber_mill',6,8))]}),
 talk('axel_larsen',`cross: That's a good clean cut.
  axel_larsen: It is a good tree. It shut its mouth, for twenty-two years.
  cross: Yes, sir. It did. I'd like to shake hands with it, if that isn't foolish.`),
 end('told','THE CAMP AT PINEY WOODS ran to three columns, and gave sixty numbers. Readers wrote in. Forty-four of the numbers have names now. One of them, the Dispatch says, "is known to us, and is well".'),
 lab('done')]);

export default [limited,coffins,aboard,vim,pond,ghost,cave,glove,supper,short,tree];
