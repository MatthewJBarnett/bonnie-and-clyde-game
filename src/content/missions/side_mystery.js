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
 'Ten years ago tonight the Limited hit a freight train at Stringtown, and nine people died. The conductor was blamed for it. Last night he found proof that he may have been wrong about what happened.',{
 setup:{hour:17,weather:'cloudy'},
 rewards:{money:40,sympathy:4,fame:0,items:{lantern:1,pocket_watch:1},unlock:{flags:{mys_limited_done:true}}},
 medals:[{id:'gentle',text:'Nobody else dies of this wreck: no killing',test:'noKills'},{id:'unseen',text:'Read the key book without being seen',test:'stealth'}],
 news:{headline:'TEN YEARS SINCE STRINGTOWN',body:'Yesterday was the tenth anniversary of the wreck of the Limited. The railroad sent a wreath to the main line. Somebody else left a second wreath on the siding.'},
 epilogue:'Cap Purdy had the watch repaired. He still carries it.'},[
 talk('cap_purdy',`cap_purdy: Sit down. I won't ask your names. I need somebody to look into something for me, and I can't go to the railroad with it.
  cap_purdy: I was the conductor of a passenger train, the Limited. Ten years ago tonight we hit a freight train head-on at Stringtown, and nine people died. The inquiry said that I had ignored a train order.
  clyde: Did you?
   > st_clair: Did you?
   > blanche: I'm sorry, Captain, but I have to ask. Did you?
  cap_purdy: I always swore that I never got an order. This watch belonged to my fireman, Amos Teale, who died that night. His sister gave it to me at the funeral. Last night it stopped, so I opened the back.
  bonnie: There's a piece of paper folded up inside.
  cap_purdy: It says: "Limited, take the siding at Stringtown and wait for freight six." So there was an order after all. Amos had it, and he never told me.
  cap_purdy: Please go to Stringtown and find out what really happened that night. I can't go there. I have never been back.`,{...cp,music:'sorrow',spawn:[who('cap_purdy',open('hoover_camp',6,4)),prop('campfire','campfire',open('hoover_camp',9,6))]}),
 go(open('stringtown_dance',-24,30),10,'Drive to the railroad siding beside the Stringtown dance platform',{...cp,spawn:[who('zeke_malloy',open('stringtown_dance',4,6)),thing('lens',open('stringtown_dance',-34,42),'Switch lamp glass, red paint over green'),prop('mile','fence_post',open('stringtown_dance',-26,36))],
  say:`bonnie: What can we find there after ten years?
   > nelson: What are we supposed to find there after ten years?
  clyde: The rails that burned, and whatever nobody cleared away.`}),
 st('photograph','There are two tracks, the main line and the siding. Photograph the rails where the old burn marks are',{at:open('stringtown_dance',-28,38),
  say:`clyde: The rails on the main line are old. They're stamped 1909. But the rails on the siding are stamped 1922. So they had to replace the siding after the wreck.
  bonnie: Then the crash was on the siding. The Limited wasn't on the main line at all.
  clyde: So the Limited was waiting on the siding, exactly as the order said. Cap did nothing wrong. The freight train hit them there.`}),
 st('collect','Search the weeds along the siding for parts of the old signal',{keys:['lens'],
  say:`bonnie: This is glass from the signal lamp. It was green, and somebody painted it red.
  clyde: The paint is on the inside, and it's very neat. That wasn't done out here in the dark. Somebody did it beforehand, in a workshop.
   > ma_barker: The paint is on the inside, and it's very neat. That wasn't done out here in the dark. Somebody did it beforehand, at a table with good light.`}),
 talk('zeke_malloy',`zeke_malloy: Hey! You're standing where the dining car was!
  bonnie: Were you here on the night of the wreck?
  zeke_malloy: Yes. I was playing the fiddle at the dance. The Limited was standing on the siding. Then the freight came along the main line, and it turned off onto the siding and ran straight into her.
  clyde: A train can't turn by itself. Somebody moved the switch.
   > dillinger: A train can't turn by itself. Somebody moved the switch.
  zeke_malloy: That's what I told the inquiry, and they wouldn't listen to me. I kept the padlock from that switch. It's in the box under the dance floor, with the lost property.`,cp),
 use(open('stringtown_dance',2,2,{layer:'back'}),'Search the box of lost property','Find the padlock of the switch under the dance platform',{hold:4,
  say:`bonnie: Here's the padlock. It isn't broken. There isn't even a scratch on it.
  clyde: Then it was opened with a key. And there's a number stamped next to the keyhole, a three.
  zeke_malloy: Every railroad key has a number! There's a book at Union Terminal that says who had which key!`}),
 st('sneak','Get into the lamp room behind Union Terminal without the railroad guards seeing you',{at:back('dallas_station',4,5),radius:4,detectors:['bull_a','bull_b'],hour:22,...cp,music:'tension',
  spawn:[cop('bull_a','Railroad guard',back('dallas_station',-8,10),{preset:'guard',faction:'guard',weapon:'bat'}),cop('bull_b','Railroad guard',back('dallas_station',14,12),{preset:'guard',faction:'guard',weapon:'bat'})]}),
 use(back('dallas_station',4,3),'Read the key book for 1922','One of you holds the lantern, one of you finds October 1922',{hold:4,
  say:`bonnie: "Key fourteen, N. Birdsall, section foreman. Key twenty, I. Lund, telegrapher." But the page with key three has been cut out.
  clyde: Who had keys one and two?
  bonnie: The president and the chief engineer. The lowest numbers went to the most important men. So key three belonged to somebody high up.
  clyde: And look at this. There's a workbench here, with a lamp and four pots of red signal paint.`}),
 pick('Somebody opened the switch with key number three. The lamp glass was painted beforehand in this room. The page with the name is gone. Who do you go and see?',[
  ['foreman','Noble Birdsall, the section foreman. He looked after that switch, and he has been drinking ever since.','foreman','mys_birdsall_wronged',{sympathy:-2}],
  ['tramps','Train robbers who wanted the money in the express car. Ask the old railroad men at the Hooverville.','tramps','mys_wreckers_asked'],
  ['officers','Somebody high up in the railroad. Ask Birdsall politely who had key three.','officers','mys_birdsall_friend',{sympathy:2}]],cp),
 lab('foreman'),
 st('hold_up','Confront Noble Birdsall behind the cement works',{key:'birdsall',spawn:[soul('birdsall','worker','Noble Birdsall',back('cement_works',0,8))],
  say:`birdsall: I knew somebody would come one day. I looked after that switch. I greased it every Friday, and nine people died there. I haven't slept well since.
  clyde: Which key did you have?
  birdsall: Number fourteen. I still wear it around my neck. Look.`}),
 talk('birdsall',`bonnie: Fourteen, not three. It wasn't him.
  birdsall: Three? That was Mr. Crewe's key. He was the superintendent then. I had a diary that proved he was there the day before. But when I saw you coming with a gun, I burned it.
  clyde: Why did you burn it?
  birdsall: I thought the railroad had sent you to shut me up.`,{music:'sorrow'}),
 jump('back'),
 lab('tramps'),
 st('wait','Ask at the Hooverville fires who wrecked the Limited',{seconds:6,at:open('hoover_camp',14,12),
  say:`Old brakeman: Train robbers? With a key? Robbers break a lock with a crowbar. If it was opened with a key, it was a railroad man.
  Old brakeman: And be careful. A man in a good overcoat has been listening to you since you got here.`}),
 jump('back'),
 lab('officers'),
 go(back('cement_works',0,8),5,'Find Noble Birdsall behind the cement works, and bring him some coffee',{spawn:[soul('birdsall','worker','Noble Birdsall',back('cement_works',0,8),'sit')]}),
 talk('birdsall',`birdsall: Thank you for the coffee. Nobody ever asked me politely before.
  clyde: Who had key number three?
  birdsall: Mr. Crewe. Thaddeus Crewe, the superintendent. The day before the wreck he came out to that switch alone, on a handcar. A superintendent never does that. So I wrote it in my diary.
  birdsall: Here, take the diary. It has the date in it. I was always too afraid to show it to anybody.`,{onDone:{flags:f('mys_birdsall_diary')}}),
 lab('back'),
 st('defend','Somebody told the railroad about the watch. Get back to Cap Purdy and protect him',{key:'cap_purdy',seconds:70,...cp,hour:23,music:'shootout',failIf:[{dead:'cap_purdy'}],
  spawn:[who('cap_purdy',open('hoover_camp',6,4),{essential:false,health:160})],
  waves:[{delay:4,spawn:[foe('tie_a','Railroad detective',open('hoover_camp',34,-10),'bat'),foe('tie_b','Railroad detective',open('hoover_camp',36,6),'bat')]},{delay:34,spawn:[foe('tie_c','Railroad detective',open('hoover_camp',-26,20),'revolver'),foe('tie_d','Railroad detective',open('hoover_camp',30,18),'bat')]}],
  say:`cap_purdy: Leave these people alone! This camp has done nothing to you!`}),
 talk('cap_purdy',`clyde: You did nothing wrong, Cap. Your train was on the siding, where the order said. Somebody turned the freight train onto the siding on purpose.
   > floyd: You did nothing wrong, Cap. Your train was on the siding, where the order said. Somebody turned the freight train onto the siding on purpose.
  cap_purdy: On the siding? Then Amos obeyed the order. He was a good man. And I have blamed myself for ten years.
  bonnie: The switch was opened with key number three. That belonged to the superintendent, Thaddeus Crewe.
  cap_purdy: Crewe led the inquiry against me. He's a vice-president of the railroad now.
  cap_purdy: But why would he wreck his own train? There must be a reason, and it will be in the railroad's papers. I'll send word when I find somebody who knows.`,{music:'sorrow',onDone:{flags:f('mys_key_three'),opinions:{cap_purdy:20,zeke_malloy:8}}})]);

// ============================================================ part two
const coffins=mission('ninth','Nine Coffins',[1932,12,9],'gus_halloran','dallas_station',
 'Gus Halloran loaded the coffins after the Stringtown wreck ten years ago. Eight of them took four men to lift. Two men could lift the ninth, and it held a tall man.',{after:'limited',
 setup:{hour:20,weather:'rain'},
 rewards:{money:120,sympathy:2,fame:1,items:{gold_watch:1},unlock:{flags:{mys_ninth_done:true}}},
 medals:[{id:'grave',text:'Out of the churchyard and out of the bathhouse without a shot: no killing',test:'noKills'},{id:'car',text:'Bring the passenger back with the car above 70%',test:'vehicleHealth>70'}],
 news:{headline:'GRAVE FOUND TIDIED AT EAGLE FORD',body:'A pastor in West Dallas reports that somebody opened a grave in his churchyard and closed it again carefully. Nothing was stolen.'}},[
 talk('gus_halloran',`gus_halloran: Cap Purdy told me you're looking into the Stringtown wreck. There's something I never told anybody.
  gus_halloran: I loaded the nine coffins onto the train here. Eight of them were so heavy that it took four men to lift each one. The ninth was light. A boy and I lifted it by ourselves.
  clyde: Was it a small man?
  gus_halloran: No, he was six feet tall. The plate said Merritt Gaunt. He checked the railroad's accounts. So why was the coffin so light?
  bonnie: Where is he buried?
  gus_halloran: Behind Eagle Ford Chapel. He had no family, so the railroad paid for the grave. I think you should dig it up and see what's in it.`,{...cp,spawn:[who('gus_halloran',front('dallas_station',4,4))]}),
 go(back('west_dallas_church',6,12),7,'Find the railroad plot behind Eagle Ford Chapel',{hour:23,...cp,music:'tension',spawn:[who('eli_greer',back('west_dallas_church',12,6)),prop('stone','crate',back('west_dallas_church',6,14))]}),
 talk('eli_greer',`eli_greer: I heard somebody digging, so I came out. What are you doing in my churchyard?
  clyde: We only want to look into one grave, Pastor. We think it's empty.
   > blanche: My father is a preacher, sir, and I wouldn't do this if there was another way. We think this grave is empty.
   > kelly: We only want to look into one grave, Padre. We think it's empty.
  eli_greer: If it is empty, then I want to know that too. Go ahead. But put the grass back as you found it.`),
 use(back('west_dallas_church',6,13),'Dig','Dig up the coffin. One of you watches the road',{hold:7,say:`bonnie: The lid is nailed shut.
  clyde: Open it.
  bonnie: There's nobody in it. It's full of gravel. And there's a shirt.`}),
 st('collect','Take the shirt from the coffin',{keys:['shirt'],spawn:[thing('shirt',back('west_dallas_church',6,13),'A good shirt, burned on the right cuff')],
  say:`clyde: This shirt was made by a tailor. The left shoulder is cut lower than the right.
  bonnie: And the right cuff is burned. So Merritt Gaunt was in the fire, and he got out alive. Somebody buried gravel instead of him.
  clyde: A good tailor remembers his customers. Let's show the shirt to Anton Lindqvist.`}),
 go(front('dallas_tailor',0,3),7,'Show the shirt to Anton Lindqvist at Worsted & Sons',{hour:9,weather:'cloudy',...cp,spawn:[who('anton_lindqvist',front('dallas_tailor',1,2))]}),
 talk('anton_lindqvist',`anton_lindqvist: Yes, I made this. The left shoulder is two fingers lower than the right. I remember that customer.
  anton_lindqvist: I still make shirts for him, two every spring. He never tells me his name. I send them to the Hot Springs Bathhouse, and somebody there picks them up.
  bonnie: You still do? So he's alive?
  anton_lindqvist: He was in April. He sent the money.`),
 go(front('hot_springs',0,4),9,'Drive to the Hot Springs Bathhouse and ask Ola Benton',{...cp,hour:15,spawn:[who('ola_benton',front('hot_springs',2,3)),soul('bather_a','man_town','Colonel Bassett',back('hot_springs',-6,5),'sit'),soul('bather_b','man_town','Mr. Lovelace',back('hot_springs',0,6),'sit'),soul('bather_c','man_town','Professor Whitby',back('hot_springs',7,5),'sit')]}),
 talk('ola_benton',`ola_benton: Take off your shoes, please. You're looking for a man who gets his shirts by mail? Three of our guests never say who they are. It could be any of them.
  ola_benton: Colonel Bassett has a burn on his right arm. He says that it's from the war. Professor Whitby has a free railroad pass, and he leans to the left when he walks. Mr. Lovelace plays cards alone, and he never takes the glove off his right hand, not even in the bath.
  clyde: Is there anything else you've noticed about them?
  ola_benton: Every day at ten past three a train goes by and whistles. One of those three hides under the water when he hears it. Go in and watch.`),
 st('wait','Sit in the steam and watch the three men while the train goes by',{seconds:7,at:back('hot_springs',0,5),
  say:`bonnie: There's the train whistle.
  clyde: The Colonel is only looking at the clock. The Professor is waving at the train. He likes trains.
  bonnie: And the man in the end bath is gone. No, there he is. He was hiding under the water.`}),
 pick('Merritt Gaunt has a low left shoulder and a burned right hand, and he was in a train wreck. Which of these men is he?',[
  ['colonel','Colonel Bassett, who has a burn on his arm','wrong','mys_gaunt_spooked'],
  ['professor','Professor Whitby, who leans to the left and has a railroad pass','wrong','mys_gaunt_spooked'],
  ['lovelace','Mr. Lovelace, who hides one hand and is afraid of the train','right']]),
 lab('wrong'),
 talk('bather_b',`Hotel guest: Merritt Gaunt? I'm not Merritt Gaunt! I've never heard of him!
  bather_b: Did somebody say Gaunt? Excuse me. I have to go.`),
 st('chase','The man with the glove is running away through the kitchen. He is Merritt Gaunt. Catch him',{key:'gaunt_car',distance:12,path:[road('hot_springs',90),'lumber_mill'],...cp,music:'chase',failIf:[{dead:'bather_b'}],
  spawn:[soul('bather_b','man_town','Mr. Lovelace',road('hot_springs',30),'drive'),car('gaunt_car','buick_roadster','hot_springs',30,{driver:'bather_b'})]}),
 st('hold_up','Make him stop the car',{key:'bather_b',say:`bather_b: All right! I'll stop! I'm Merritt Gaunt. I'm tired of hiding.`}),
 jump('gaunt'),
 lab('right'),
 use('@bather_b','Sit down at his card table','Go to Mr. Lovelace quietly',{hold:2,say:`clyde: Hello, Mr. Gaunt.
   > st_clair: Hello, Mr. Gaunt.
  bather_b: How did you know that it was me?
  bonnie: You hid under the water when the train came.`}),
 lab('gaunt'),
 talk('bather_b',`bather_b: I checked the railroad's accounts. Crewe had charged for two hundred new signal lamps. He never bought them. He had the old ones painted, and he kept the money.
  bather_b: I was on the Limited with the account books, to report him. He wanted to burn the books. So he turned that freight train onto our track. Nine people were killed because of my books.
  clyde: But you got out. Why did you stay hidden?
  bather_b: He pays me two hundred dollars a month to stay dead. I was afraid of him, so I took it. But I still have the real ledger, and it proves everything.
  bonnie: Cap Purdy was blamed for it. He lives in a camp for the homeless.
   > floyd: Cap Purdy was blamed for it. He lives in a camp for the homeless.
  bather_b: I know. I think of him every day.`,{...cp,music:'sorrow'}),
 pick('Two cars have stopped outside. When Gaunt saw you, he sent Crewe a telegram, and now he is sorry. Crewe\'s men have come to silence him.',[
  ['witness','Take Gaunt back with you, so he can tell everybody the truth','witness','mys_gaunt_witness',{sympathy:3}],
  ['ledger','Take the ledger, and let Gaunt stay hidden','ledger','mys_gaunt_ledger',{money:200,sympathy:-1}]]),
 lab('witness'),
 st('eliminate','Crewe\'s men want to kill Gaunt. Stop them',{keys:['hush_0','hush_1','hush_2'],heat:1,music:'shootout',failIf:[{dead:'bather_b'}],spawn:[foe('hush','Crewe\'s man',front('hot_springs',10,14),'revolver',{count:3,spread:7})]}),
 st('deliver','Drive Mr. Gaunt to Eagle Ford Chapel. The pastor will hide him',{ped:'bather_b',at:'west_dallas_church',...cp,failIf:[{dead:'bather_b'}],say:`bather_b: Is that my grave?
  clyde: It was full of gravel. We opened it.
   > if party 2
  bather_b: They spelled my name right.`}),
 end('witness','Merritt Gaunt stays hidden at the chapel until Crewe can be accused. He works in the pastor\'s garden.'),
 jump('done'),
 lab('ledger'),
 use(back('hot_springs',0,6),'Take the ledger from under the bath','The ledger is hidden under the end bath',{hold:3,say:`bather_b: Look at page ninety. It shows what he paid for the red paint, instead of new lamps.`}),
 st('escape','Crewe\'s men and the county police are after you. Bring the ledger out of Arkansas',{heatBelow:1,heat:2,music:'chase',...cp}),
 end('ledger','Merritt Gaunt left Hot Springs on foot that night. Nobody knows where he went. But you have his ledger.'),
 lab('done')]);

// ============================================================ part three
const aboard=mission('aboard','All Aboard',[1933,3,25],'cap_purdy','hoover_camp',
 'The railroad is putting up a monument to the people who died at Stringtown. On the back it blames Cap Purdy for the wreck. The man who really caused it will give the speech.',{after:'ninth',
 setup:{hour:8,weather:'clear'},
 rewards:{money:150,sympathy:9,fame:6,items:{gold_watch:1},unlock:{flags:{mys_aboard_done:true}}},
 medals:[{id:'proof',text:'On time: under 20 minutes',test:'time<1200'},{id:'nodead',text:'Nine deaths are enough: no killing',test:'noKills'}],
 news:{headline:'CONDUCTOR CLEARED, TEN YEARS LATE',body:'At the unveiling of the Stringtown memorial yesterday, it was proved that the conductor, Mr. Elias Purdy, 71, was not to blame for the wreck. Mr. T. Crewe, vice-president of the railroad, is accused of causing it. The inscription will be removed.'},
 epilogue:'The railroad paid Cap Purdy his pension for the last ten years. He bought the camp a stove.'},[
 talk('cap_purdy',`cap_purdy: The railroad has invited me to the unveiling of the monument by mistake. It was meant for the families of the nine.
  gus_halloran: I saw the stone when it came through on the train, Cap. There's something written on the back of it. It's about you.
  cap_purdy: It says: "Lost through the negligence of E. Purdy, conductor." If that stands there in stone, everybody will believe it forever.
  clyde: Will Crewe be there himself?
   > kelly: Will Crewe be there himself?
   > st_clair: Will Crewe be there himself?
  cap_purdy: Yes, he gives the speech at noon. I'm going. I want to tell the families the truth, with Crewe standing there. But nobody will believe me unless you come with the evidence.`,{...cp,music:'sorrow',spawn:[who('cap_purdy',open('hoover_camp',6,4)),who('gus_halloran',open('hoover_camp',9,3))]}),
 pick('Crewe will deny everything. What else do you need before noon?',[
  ['key','Key number three. Gus says that Crewe still wears it on his watch chain.','key'],
  ['crowd','The families of the dead. Crewe can\'t have a whole crowd arrested.','crowd','mys_families_first']]),
 lab('crowd'),
 go(front('grapevine_store',0,4),9,'Fetch Amos Teale\'s sister from the Grapevine General Store',{spawn:[soul('teale','woman_town','Miss Lettie Teale',front('grapevine_store',2,3))]}),
 talk('teale',`teale: My brother Amos died on that train. I gave Cap Purdy his watch because I blamed him. I wanted him to think of Amos every day.
  bonnie: He did. There was an order inside that watch. It proves that Cap and your brother did nothing wrong.
  teale: Nothing? Then I have to come with you. I know where the other families live, too.`,{onDone:{flags:f('mys_teale_there')}}),
 lab('key'),
 st('sneak','Crewe is in his private railroad car at Union Terminal. Get on board without being seen',{at:back('dallas_station',-10,14),radius:4,detectors:['porter_a','porter_b'],...cp,hour:9.5,music:'tension',
  spawn:[cop('porter_a','Railroad detective',back('dallas_station',-2,12),{faction:'guard'}),cop('porter_b','Railroad detective',back('dallas_station',-18,16),{faction:'guard'}),soul('crewe','banker','Mr. Thaddeus Crewe',back('dallas_station',-12,18),'sit')]}),
 st('minigame','Crewe is asleep in a barber\'s chair with a towel over his face. Take the key from his watch chain',{game:'lockpick',opts:{difficulty:3,label:'Take the key off the chain'},say:`crewe: George? Shave me a little closer on the left.
  clyde: (quietly) Yes, sir.`}),
 use(back('dallas_station',-13,16),'Look in his writing desk','Find out what he is going to say in his speech',{hold:3,onDone:{flags:f('mys_crewe_speech')},
  say:`bonnie: Here's his speech. It says that Cap Purdy killed nine people.
  clyde: What's on the last page?
   > if party 2
  bonnie: "If Purdy comes, the sheriff will arrest him."`}),
 use(road('dallas_station',10,2),'Help Cap up the step','Gus has borrowed a train. Help Cap Purdy get on',{...cp,hour:10.5,spawn:[who('cap_purdy',front('dallas_station',4,4)),who('gus_halloran',front('dallas_station',6,4))],
  say:`gus_halloran: I've borrowed one engine and one car, Cap. Will you be the conductor?
  cap_purdy: I haven't done this for ten years. Stand clear of the doors, please. All aboard.
  gus_halloran: Louder, Cap!
  cap_purdy: All aboard!`}),
 st('race','Crewe\'s detectives want to wreck this train too. Get to the switch at Stringtown before the train does',{checkpoints:[road('dallas_theatre',20),road('love_field'),road('state_line_store'),road('stringtown_dance',-20)],laps:1,rivals:[],timeLimit:260,failMessage:'The train reached the switch before you did.',train:{roll:['dallas_station','stringtown_dance']},music:'chase'}),
 st('eliminate','Two men are at the switch with a key. Knock them down, without guns',{keys:['switch_a','switch_b'],...cp,
  spawn:[foe('switch_a','Railroad detective',open('stringtown_dance',-26,36),'bat'),foe('switch_b','Railroad detective',open('stringtown_dance',-22,40),'fists')],say:`bonnie: They're trying to turn our train onto the wrong track. The same trick as ten years ago.
   > dillinger: They're trying to turn our train onto the wrong track. The same trick as ten years ago.`}),
 use(open('stringtown_dance',-26,37),'Hold the switch for the main line','Set the switch, and hold it until the train has passed',{hold:6,say:`clyde: Here comes the train. Hold the switch.
  cap_purdy: Stringtown! Mind the step!`}),
 talk('crewe',`crewe: "And so this stone will remind us forever whose fault it was." Who let that man up here?
  cap_purdy: I'm Elias Purdy. I was the conductor. This is the train order that I never saw. It was hidden in my fireman's watch: "Take the siding at Stringtown."
  crewe: So he admits that there was an order! He had it, and he didn't obey it!`,{...cp,hour:12,spawn:[soul('crewe','banker','Mr. Thaddeus Crewe',open('stringtown_dance',2,10)),who('cap_purdy',open('stringtown_dance',5,12)),who('zeke_malloy',open('stringtown_dance',-4,8)),ped('families','woman_town','Family of the nine',open('stringtown_dance',4,20),'idle',{count:7,spread:6}),cop('sheriff','County deputy',open('stringtown_dance',10,8))]}),
 pick('The families are looking at Cap Purdy. What do you show them first, to prove that the Limited obeyed the order?',[
  ['rails','The photograph of the rails. The burned track is the siding, so the Limited was where the order told it to be.','second','mys_proof_rails'],
  ['ledger','The ledger. It shows that Crewe never bought two hundred lamps.','stumble'],
  ['lens','The painted glass from the signal lamp.','stumble']]),
 lab('stumble'),
 talk('crewe',`crewe: What does that have to do with it? This man ran past his orders! Deputy, these people are wanted in six states. Arrest them!
  zeke_malloy: The train was on the siding! I was here! Look at the rails!
  bonnie: He's right. Look at the rails you're standing on. The siding is the track that burned. The Limited was where the order told it to be.
   > buck: He's right. Look at the rails you're standing on. The siding is the track that burned. The Limited was where the order told it to be.`,{heat:1,onDone:{flags:f('mys_stumbled'),sympathy:-1}}),
 lab('second'),
 talk('crewe',`crewe: All right, it was on the siding. Then somebody else moved the switch and sent the freight train there. A tramp, or a train robber. We'll never know who.`),
 pick('Crewe is sweating. The deputy is waiting for your answer. What proves that it was Crewe who moved the switch?',[
  ['wrecker','"Ask him about the lamp glass. Somebody painted it."','slip'],
  ['three','Hold up the padlock and the key. "The lock isn\'t damaged. It was opened with key number three, and that is your key, Mr. Crewe."','locked','mys_proof_key']]),
 lab('slip'),
 talk('crewe',`crewe: Somebody painted a lamp? That could have been anybody. And now, if there is nothing else...
  bonnie: There is. The switch was opened with a railroad key, number three. Where's your key, Mr. Crewe?
   > ma_barker: There is. The switch was opened with a railroad key, number three. Where's your key, Mr. Crewe?
  crewe: It's here on my chain. It's always... Where is it?
  clyde: Here it is. Number three. It opens the lock.`),
 lab('locked'),
 ...either('mys_gaunt_witness',[talk('gaunt',`gaunt: Hello, Thaddeus. I'm Merritt Gaunt. My name is on that stone too, but I'm alive. You've been paying me to keep quiet.
  crewe: That's not possible! You're supposed to be dead! I paid you!`,{spawn:[soul('gaunt','man_town','Merritt Gaunt',open('stringtown_dance',7,14))]})],
  [talk('cap_purdy',`cap_purdy: And this is why he did it. He charged the railroad for two hundred new lamps, and bought paint for one dollar and ten cents. The ledger that proves it was on my train.`)]),
 st('chase','Crewe has taken the deputy\'s car. Catch him before he reaches the state line',{key:'crewe_car',distance:10,path:[road('stringtown_dance',80),'state_line_store'],...cp,music:'chase',failIf:[{dead:'crewe'}],spawn:[soul('crewe','banker','Mr. Thaddeus Crewe',road('stringtown_dance',30),'drive'),car('crewe_car','ford_police','stringtown_dance',30,{driver:'crewe'})]}),
 pick('You have caught Crewe. He killed nine people. What do you do with him?',[
  ['law','Take him back, and make him confess to the deputy in front of the families','law','mys_crewe_law',{sympathy:3}],
  ['walk','Take his money and his shoes, and leave him on the road','walk','mys_crewe_walks',{money:260}]]),
 lab('law'),st('deliver','Bring Crewe back to the siding',{ped:'crewe',at:open('stringtown_dance',2,16),onDone:{flags:f('mys_cap_cleared')}}),jump('names'),
 lab('walk'),go(open('stringtown_dance',2,16),9,'Go back to the siding',{onDone:{flags:f('mys_cap_cleared')}}),
 lab('names'),
 st('wait','Stand with the families while Cap Purdy calls the roll',{seconds:12,music:'sorrow',say:`cap_purdy: Amos Teale, fireman. Margaret Dunn. Her baby. Hector Ruiz, cook. I know all nine names by heart. I never had anybody I could say them to.
  cap_purdy: Those are the names. And the Limited was where she should have been that night. Thank you for proving it.`,onDone:{opinions:{cap_purdy:40,gus_halloran:15,zeke_malloy:10}}})]);

// ============================================================ the border radio quack
const vim=mission('vim','The Dead Write In',[1932,11,3],'sparks_delgado','radio_mast',
 'Every night Dr. Bodine reads letters on the radio from people who say that his radium water cured them. Sparks Delgado looked up the people who wrote them. They are all dead.',{
 setup:{hour:16,weather:'windy'},
 rewards:{money:110,sympathy:5,fame:3,items:{patent_tonic:1,headphones_wire:1},unlock:{flags:{mys_vim_done:true}}},
 medals:[{id:'air',text:'Before the show at nine o\'clock: under 15 minutes',test:'time<900'},{id:'kill',text:'No more names on the list: no killing',test:'noKills'}],
 news:{headline:'BORDER STATION DROPS "VIM HOUR"',body:'Dr. Lucius Bodine\'s radio talks have been stopped. His radium water is poisonous. Parkland Hospital asks everybody who bought Radium Vim not to drink it, and to telephone the hospital.'}},[
 talk('sparks_delgado',`sparks_delgado: Dr. Bodine sells radium water on my radio station. On Tuesday he read out this letter: "Since I drink Radium Vim I feel twenty years younger. Mrs. Edith Crowell, Enid."
  clyde: What's wrong with that?
   > ma_barker: What's wrong with that? Besides the water. I bought a bottle once and it smelled bad.
  sparks_delgado: Mrs. Crowell was buried in March! So I looked up five of the others. All five are dead too.
  bonnie: Maybe they wrote to him before they died.
  sparks_delgado: No, the letters are new. Somebody here is writing them. There are only three people in Bodine's office: Dr. Bodine, his nurse Miss Hallam, and Mr. Voight, who handles the money. The letters are on that trolley. Take a look at them.`,{...cp,spawn:[who('sparks_delgado',front('radio_mast',2,3)),thing('letter_a',inn('radio_mast',-2,-1),'Letter from Mrs. Crowell'),thing('letter_b',inn('radio_mast',3,-2),'Letter from Mr. Tibbs of Guymon'),thing('letter_c',back('radio_mast',-3,3),'Letter from Judge Orme')]}),
 st('collect','Spread out and find three of the letters. One of them blew out of the back door',{keys:['letter_a','letter_b','letter_c'],say:`clyde: These are from three people in three towns, but they were all typed on the same typewriter. The letter e always sits too low.
  bonnie: Read the first letter of every line on this one. M, U, R, D, E, R. It's a hidden message.
  clyde: So whoever typed them wants somebody to notice that these people were murdered.`}),
 go(open('relief_camp',8,6),9,'Ask June Hadley at the relief camp how they died',{...cp,spawn:[who('june_hadley',open('relief_camp',8,4)),prop('cot','crate',open('relief_camp',10,3))]}),
 talk('june_hadley',`june_hadley: I knew Edith Crowell. First her teeth fell out, then part of her jaw. She was still buying his water every week.
  clyde: Did the water do that?
  june_hadley: Yes. Most of his bottles are only salt water. I've tested them. But the expensive ones, with the gold label, have real radium in them. It takes about a year to kill you. Only his "Life Members" get those.
  bonnie: What's a Life Member?
  june_hadley: They get the water cheaper, and for that they sign over their life insurance to the company. So when they die, the company gets the money. If you find a gold bottle, don't touch it.`),
 st('sneak','Get into the bottling cellar behind the station',{at:cellar('radio_mast',-2,-4),radius:4,detectors:['bottler_a','bottler_b'],...cp,hour:19,music:'tension',
  spawn:[cop('bottler_a','Bottle worker',back('radio_mast',-6,7),{preset:'worker',faction:'guard',weapon:'bat'}),cop('bottler_b','Bottle worker',back('radio_mast',7,8),{preset:'worker',faction:'guard',weapon:'bat'}),prop('vats','barrel',cellar('radio_mast',-4,-5))]}),
 st('photograph','Photograph the shelf with the gold labels',{at:cellar('radio_mast',-3,-5),say:`bonnie: These bottles glow in the dark.
  clyde: Don't touch them. Look at this book. "Voight Mutual Benefit." It lists every Life Member, what they're insured for, and a tick when they've died. The ticks are in green ink.
   > blanche: Don't touch them. Look at this book. "Voight Mutual Benefit." It lists every Life Member, what they're insured for, and a tick when they've died. The ticks are in green ink.
  bonnie: Dr. Bodine signs everything in purple ink. So it isn't his writing.
  clyde: And this case of gold bottles has a label: "L.B., personal." Lucius Bodine. He drinks it himself. He can't know that it's poison.`}),
 pick('The letters were written to warn people. The list of the dead is in green ink. Dr. Bodine drinks the poison himself. Who is killing the Life Members?',[
  ['nurse','Miss Hallam. She types the letters, so she knows that they are dead.','nurse','mys_vim_nurse_blamed'],
  ['bodine','Dr. Bodine. It is his face on the bottle.','bodine'],
  ['voight','Mr. Voight. He handles the insurance money, and the list is in green ink.','voight','mys_vim_solved',{sympathy:2}]],cp),
 lab('nurse'),
 talk('voight',`voight: Miss Hallam wrote those letters? Thank you for telling me. I'll deal with her myself.
  bonnie: He's locked her in the cold store! Why would he do that?
  clyde: What color was the pen in his pocket?
  bonnie: Green. It's Voight. We told the wrong person.`,{spawn:[soul('voight','banker','Mr. Harley Voight',inn('radio_mast',2,2))]}),
 st('rescue','Get Miss Hallam out of the cold store',{key:'hallam',at:back('radio_mast',2,8),failIf:[{dead:'hallam'}],spawn:[soul('hallam','woman_town','Miss Alice Hallam',cellar('radio_mast',3,-4),'cower')]}),
 jump('truth'),
 lab('bodine'),
 st('hold_up','Tell Dr. Bodine what is in his bottles',{key:'bodine',spawn:[soul('bodine','doctor','Dr. Lucius Bodine',inn('radio_mast',-3,0),'sit')],say:`bodine: Poison? But I drink four bottles a day myself! It makes me feel... Excuse me. My tooth hurts. They've all been loose lately.
  clyde: He really doesn't know. He's poisoned himself.
   > dillinger: He really doesn't know. He's poisoned himself.`}),
 lab('voight'),
 lab('truth'),
 talk('hallam',`hallam: You found the hidden message in my letters. Finally somebody did.
  hallam: Edith Crowell was my mother. I took this job to find out what killed her. It was the gold bottles. But Mr. Voight has lawyers, and the sheriff is on his side. So nobody would have believed me.
  bonnie: So you wrote letters from the dead, for Dr. Bodine to read out.
   > st_clair: So you wrote letters from the dead, for Dr. Bodine to read out.
  hallam: I hoped that somebody would hear the name and say: "But I went to her funeral." I've done it every night for five months. You're the first who noticed.
  clyde: Sparks noticed. He sent us.`,{...cp,music:'sorrow',spawn:[soul('hallam','woman_town','Miss Alice Hallam',back('radio_mast',2,8))]}),
 st('chase','Mr. Voight is taking two hundred gold bottles to Dallas in the mail truck. Stop him',{key:'vim_truck',distance:12,path:[road('radio_mast',90),'kansas_racetrack'],music:'chase',failIf:[{dead:'voight_d'}],spawn:[soul('voight_d','banker','Mr. Harley Voight',road('radio_mast',40),'drive'),car('vim_truck','truck_mail','radio_mast',40,{driver:'voight_d'})]}),
 st('hold_up','Stop Mr. Voight',{key:'voight_d',say:`voight_d: They all signed because they wanted to! They thought it made them feel better! That isn't murder!`}),
 go(back('radio_mast',0,5),7,'It is five minutes to nine. Get back to the station before the show starts',{...cp,hour:20.9,spawn:[soul('bodine','doctor','Dr. Lucius Bodine',inn('radio_mast',-3,0),'sit')]}),
 pick('The show starts in a minute. Dr. Bodine is ready to read the letters. His jaw hurts, and nobody has told him why. What do you do?',[
  ['air','Give Miss Hallam the microphone, so she can warn the listeners','air','mys_vim_onair',{sympathy:3}],
  ['quiet','Let Miss Hallam tell Dr. Bodine the truth alone, and play music instead of the show','quiet','mys_vim_quiet',{sympathy:2}]]),
 lab('air'),
 st('defend','Keep the bottle workers away from the studio until she has read all sixty names',{at:inn('radio_mast',0,0),seconds:60,music:'tension',waves:[{delay:4,spawn:[foe('vim_a','Bottle worker',front('radio_mast',4,8),'bat',{preset:'worker'}),foe('vim_b','Bottle worker',front('radio_mast',-4,8),'fists',{preset:'worker'})]},{delay:30,spawn:[foe('vim_c','Voight\'s driver',back('radio_mast',0,7),'revolver')]}],
  say:`hallam: This is the Radium Vim show. Please do not drink the water with the gold label. It is poison. I will read you the names of the people who bought it. The first is Mrs. Edith Crowell of Enid. She was my mother, and it killed her.`}),
 end('air','Forty-one of the sixty Life Members were still alive, and they were warned in time. Eleven hundred bottles were sent back. Dr. Bodine heard the whole program. He wrote to every one of them to say that he was sorry.'),
 jump('done'),
 lab('quiet'),
 st('minigame','Play dance music in place of the show',{game:'sax',opts:{song:'hot_house_two_step',tempo:104},say:`sparks_delgado: Dr. Bodine can't be with us tonight. We're playing dance music instead.`}),
 end('quiet','She told him everything. Then he poured his own bottles down the sink. He wrote to all sixty Life Members by hand to warn them. He died in the spring.'),
 lab('done')]);

// ============================================================ buried treasure
const pond=mission('pond','X Marks the Spot',[1932,9,17],'viola_crabtree','red_crown',
 'Thirty men are digging for treasure behind Slim\'s Castle, and each of them thinks that he has the only map.',{
 setup:{hour:10,weather:'clear'},
 rewards:{money:60,sympathy:4,fame:1,items:{gold_coins:1,shovel:1},unlock:{flags:{mys_pond_done:true}}},
 medals:[{id:'fists',text:'Break up a gold rush with nobody killed',test:'noKills'},{id:'quick',text:'Before dark: under 16 minutes',test:'time<960'}],
 epilogue:'The hole behind Slim\'s Castle is a swimming pool now. There is a stone for Jasper Crull beside it.'},[
 talk('viola_crabtree',`viola_crabtree: Good morning. Please look out of that window and tell me what you see.
  clyde: Men digging holes in a field.
  viola_crabtree: Thirty of them, since Monday. They think that a gang called the Daltons buried gold there. Each of them told me in secret that he has the only map. But they all have the same map, drawn on the same butcher's paper.
  bonnie: Who sold them the maps?
  viola_crabtree: Slim Dawkins, who owns the castle next door. Please make him stop. Those men come in here covered in mud.`,{...cp,spawn:[who('viola_crabtree',front('red_crown',3,3))]}),
 use(front('platte_store',1,2),'Buy a map, one dollar','Ask Slim about buried treasure at the counter of his castle',{onDone:{money:-1},spawn:[who('slim_dawkins',front('platte_store',0,2))],
  say:`slim_dawkins: Shh! I've got one map left. It's very old. My grandmother found it.
  bonnie: The ink's still wet.
   > kelly: The ink's still wet.
  slim_dawkins: All right, I drew it. One dollar. Do you want it or not?`}),
 go(back('platte_store',0,24),12,'Follow the map to the X',{onFoot:true,spawn:[ped('diggers','farmer','Treasure hunter',back('platte_store',0,34),'work',{count:8,spread:9}),prop('spoil','haystack',back('platte_store',10,30)),prop('spoil2','sandbags',back('platte_store',-8,30))],
  say:`clyde: This hole is a perfect rectangle.
  bonnie: Thirty feet by sixty, and deeper at one end. It's a swimming pool.
  clyde: So he's getting a swimming pool dug for free, and the men are even paying him for it.
   > dillinger: So he's getting a swimming pool dug for free, and the men are even paying him for it.
   > st_clair: So he is getting a swimming pool dug for free, and the men are even paying him for it.`}),
 use(back('platte_store',2,34),'Dig at the X','You bought a map too. Take a shovel each and dig',{hold:6,...cp,say:`bonnie: I hit something. It's metal.
   > nelson: I hit something. It's metal.
  clyde: Is it a treasure chest after all?
  bonnie: No. It's the roof of a car.`}),
 st('collect','Clean the windows and look inside the car',{keys:['satchel','key_two','jug'],spawn:[prop('buried','crate',back('platte_store',2,35)),thing('satchel',back('platte_store',3,36),'Satchel: gold coins and a receipt'),thing('key_two',back('platte_store',1,35),'Cabin key, Red Crown, number 2'),thing('jug',back('platte_store',2,37),'Stone jug, empty')],
  say:`bonnie: There's a dead man at the wheel. He's been here for years.
  clyde: Nobody shot him. There's no hole in the glass, and none in his hat. The headlamps are switched on, and the car is in gear. So he was driving.
  bonnie: There's nine hundred dollars in gold in this bag. And a paper: "For my half of the Castle, paid back in full. J. Crull. June 1926."`}),
 talk('slim_dawkins',`slim_dawkins: Jasper Crull? He was my partner. He ran off to California in 1926 with nine hundred dollars of mine. Where did you find him?
  Treasure hunter: There's a dead man in Slim's field, with gold on him!
  Treasure hunter: And Slim sold us maps that sent us to dig over there, away from this spot! He knew about it!
  slim_dawkins: I didn't know! I swear! Boys, put the shovels down!`,{...cp,spawn:[who('slim_dawkins',back('platte_store',4,28)),who('viola_crabtree',back('platte_store',8,28))]}),
 use('@viola_crabtree','Ask about cabin two','Ask Viola Crabtree why the dead man had one of her room keys',{hold:1.5,say:`viola_crabtree: Mr. Crull took room two on the ninth of June, 1926. There was a terrible storm that night. He told me that he had taken Slim's money and was leaving. Then he changed his mind. He said: "I'll go back and give it to him."
  viola_crabtree: He had been drinking, and he drove off in the storm with his headlamps on. He never came back with the key.`}),
 talk('slim_dawkins',`clyde: Slim, what was in this field in June 1926?
  slim_dawkins: I'd dug a moat for the castle, twelve feet deep. The storm that night filled it with water. In the morning it was all mud, so I gave up and had it filled in.
  slim_dawkins: I never looked inside. It was a hole full of mud.`),
 pick('The headlamps were on, the car was in gear, and nobody took the nine hundred dollars. There was a storm, and a deep moat without a fence. The men want to know who killed Jasper Crull. What do you tell them?',[
  ['slim','Slim killed him for the money, and buried him','mob','mys_pond_mob',{sympathy:-3}],
  ['viola','Viola Crabtree killed him. She was the last to see him','mobv','mys_pond_mob',{opinions:{viola_crabtree:-30}}],
  ['nobody','Nobody did. He drove into the moat in the dark, on his way to give the money back','truth','mys_pond_solved',{sympathy:3}]],cp),
 lab('mobv'),
 talk('viola_crabtree',`viola_crabtree: I did not! Why would I leave nine hundred dollars in the car?
  slim_dawkins: She's right. That doesn't make sense.
  Treasure hunter: Then it was Slim! He buried him! Get the rope from the well!`),
 lab('mob'),
 st('eliminate','They want to hang Slim. Knock them down, but do not shoot anybody',{keys:['mob_0','mob_1','mob_2','mob_3'],disarm:true,music:'shootout',failIf:[{dead:'slim_dawkins'}],spawn:[ped('mob','farmer','Treasure hunter',back('platte_store',6,24),'hostile',{count:4,spread:5,weapon:'fists',faction:'criminal',health:60})],
  say:`bonnie: Look at the headlamps! They're still switched on! Nobody buries a man with his lamps on. He drove in there himself, in the storm!`}),
 lab('truth'),
 talk('slim_dawkins',`slim_dawkins: So Jasper was coming back to give me the money.
  clyde: Yes. He almost made it to your door.
   > buck: Yes. He almost made it to your door.
  slim_dawkins: For six years I've told everybody that he was a thief. I even tell it to the tourists, as a joke. And his sister comes here every year and has to hear it.`,{...cp,music:'sorrow'}),
 pick('What should happen with the nine hundred dollars?',[
  ['sister','Give it to his sister in Joplin. Slim takes it to her himself, and tells her the truth','sister','mys_pond_sister',{sympathy:4}],
  ['pool','Give it to Slim. Jasper wanted him to have it. Slim puts up a stone for him','pool','mys_pond_pool',{sympathy:2}],
  ['keep','Keep it. You found it','keep','mys_pond_kept',{money:900,sympathy:-6}]]),
 lab('sister'),
 st('deliver','Drive Slim to Miss Crull\'s rooms, above the drugstore on Main Street',{ped:'slim_dawkins',at:'platte_doctor',say:`slim_dawkins: What do I say to her?
  bonnie: Tell her what happened. And say you're sorry.`,spawn:[soul('crull','woman_town','Miss Nettie Crull',front('platte_doctor',2,3))]}),
 talk('crull',`slim_dawkins: Miss Crull, your brother didn't steal my money. He was bringing it back to me when he died. I'm sorry for what I said about him.
  crull: Thank you. I never believed that he was a thief. I came every year because I hoped you'd find out.`),
 end('sister','Miss Crull kept half of the money and gave the other half to Slim.'),jump('done'),
 lab('pool'),
 use(back('platte_store',2,30),'Carve the marker','Help Slim put up a stone',{hold:4,say:`slim_dawkins: "Jasper Crull, my partner." Is that enough?
  clyde: Yes. That's what he came back for.
   > floyd: Yes. That's what he came back for.`}),
 end('pool','Slim finished the swimming pool in October. He stopped selling maps.'),jump('done'),
 lab('keep'),
 st('escape','The thirty men want the gold too. Get away',{heatBelow:1,heat:1,music:'chase'}),
 end('keep','You keep the nine hundred dollars. Slim never got his money back.'),
 lab('done')]);

// ============================================================ a haunting with a human cause
const ghost=mission('ghost','The Ghost Gave Notice',[1933,1,14],'lena_ostrander','boise_hotel',
 'Lena Ostrander paid an actor to play a ghost in her hotel, because it brought in guests. He quit on Tuesday. On Wednesday there was a ghost again.',{
 setup:{hour:18,weather:'windy'},
 rewards:{money:70,sympathy:5,fame:1,items:{candlesticks:1},unlock:{flags:{mys_ghost_done:true}}},
 medals:[{id:'soft',text:'Nobody dies: no killing',test:'noKills'},{id:'unhurt',text:'Come down off the roof without a scratch',test:'noDamage'}],
 news:{headline:'CRYSTAL HOTEL IS HAUNTED NO LONGER',body:'Mrs. Lena Ostrander announces that there is no ghost at the Crystal Hotel any more. Room fourteen costs one dollar a night again.'}},[
 talk('lena_ostrander',`lena_ostrander: Thank goodness you're here. My hotel has a ghost, and it's driving my guests away.
  clyde: You believe in ghosts?
  lena_ostrander: Of course not! I had a false one. An actor walked around in a sheet for two dollars a night, and the guests loved it. On Tuesday he took another job. But on Wednesday, at ten past three in the morning, something walked through the hall again.
  bonnie: Then somebody else is playing the ghost.
   > nelson: Then somebody else is playing the ghost. I'll shoot him.
  lena_ostrander: This one doesn't wear a sheet. It walks barefoot, very slowly, and it says the names of people in this town. Four of my five guests want to leave. Please find out who it is.`,{...cp,spawn:[who('lena_ostrander',inn('boise_hotel',1,3))]}),
 st('collect','Split up and search the landing, the linen room and the back stairs',{keys:['print','button','matches'],spawn:[thing('print',inn('boise_hotel',-3,-2,{level:'top'}),'Bare footprint, broad, toes turned out'),thing('button',inn('boise_hotel',4,1,{level:'top'}),'Waistcoat button, shiny with wear'),thing('matches',back('boise_hotel',2,3),'Three pencils from the back stairs')],
  say:`bonnie: Here's a bare footprint in the dust. It's broad, and the toes turn out.
  clyde: A button from a man's waistcoat. It's old and worn.
  bonnie: And three sharpened pencils on the back stairs. The barefoot man wouldn't carry those. So two different people are walking around here at night.`}),
 talk('lena_ostrander',`lena_ostrander: Who sleeps in the house? Mr. Crane, the banker, in room six. Miss Tuttle, who works for him, in room four. Mr. Tolliver in room nine. And Mr. Pell, the auctioneer, sits in the lobby every evening.
  clyde: What names does the ghost say?
  lena_ostrander: Vogel, Harte, Nygaard, Harker, Tandy. They're all farmers who lost their farms to Mr. Crane's bank.`),
 use(inn('boise_hotel',0,2,{level:'top'}),'Turn down the lamp','Wait in room fourteen until ten past three',{hold:3,hour:3,...cp,music:'tension',
  say:`bonnie: Do you believe in ghosts?
   > if party 2
  clyde: No. But I don't like waiting in the dark for one.
   > if party 2
  bonnie: Listen. Somebody's walking barefoot in the hall.`}),
 st('follow','Follow the ghost down the hall. Stay close, and do not let it hear you',{key:'walker',path:[inn('boise_hotel',-3,-2,{level:'top'}),inn('boise_hotel',3,2),front('boise_hotel',0,5),front('boise_bank',0,8)],min:3,max:18,spawn:[soul('walker','man_town','The ghost',inn('boise_hotel',-4,-3,{level:'top'}),'scripted'),who('prudence_tuttle',back('boise_hotel',3,4))],
  say:`walker: Lot nineteen. Vogel, one hundred and sixty acres. Sold. Lot twenty. Harte. Sold. Lot twenty-one...
  bonnie: He's selling farms. It sounds like an auction.
   > floyd: That's a farm auction. I've stood at those. He's selling people's farms.
  clyde: He tried Mr. Crane's door, and now he's gone. And somebody else is on the back stairs with a lamp.`}),
 pick('The ghost has a broad bare foot and wears an old waistcoat. It calls out farms and says "sold". Who is it?',[
  ['prudence','Miss Tuttle. She has the pencils, and she knows every farm that the bank took','prudence','mys_ghost_prudence',{opinions:{prudence_tuttle:-20}}],
  ['crane','Mr. Crane. He took the farms','crane'],
  ['pell','Horace Pell, the auctioneer. He sold the farms','pell','mys_ghost_solved']],cp),
 lab('prudence'),
 talk('prudence_tuttle',`prudence_tuttle: Please don't shout! I'm not the ghost! I only copy Mr. Crane's books at night, as evidence. Oh no. He's heard you.
  Mr. Crane: Miss Tuttle? What are you doing with my cash book at this hour?
  bonnie: Her shoes are far too small. The footprint was a man's. It wasn't her.
  prudence_tuttle: He's going to dismiss me now. I wasn't finished.`,{onDone:{sympathy:-2,opinions:{prudence_tuttle:-10}}}),
 jump('roof'),
 lab('crane'),
 talk('lena_ostrander',`clyde: Mr. Crane's door is locked from the inside, and I can hear him snoring. It isn't him.
  lena_ostrander: Of course it isn't. He sleeps well every night. He doesn't care about those farmers.
  prudence_tuttle: It's Mr. Pell. I've known for a week. I didn't want to get him into trouble.`),
 lab('pell'),lab('roof'),
 talk('prudence_tuttle',`prudence_tuttle: He walks in his sleep. Mr. Crane makes him sell the farmers' land, and he can't forget it. I follow him at night so that he doesn't hurt himself. Where is he now?
  lena_ostrander: The door to the roof is open, and there's a dust storm coming. He's gone up there!`,{weather:'duststorm'}),
 go(roof('boise_hotel',-4,-3),6,'Get to the roof of the hotel before Mr. Pell reaches the edge',{...cp,timeLimit:90,failMessage:'You were too late. Mr. Pell walked off the edge of the roof in his sleep.',onFoot:true,music:'tension',spawn:[who('horace_pell',roof('boise_hotel',4,4),{behavior:'scripted'})]}),
 pick('Mr. Pell is standing at the edge of the roof, asleep. "Lot forty-three," he says. "What am I bid?" How do you get him down?',[
  ['wake','Shout his name','wake','mys_ghost_woke'],
  ['bid','Play along. Bid ten dollars, and tell him to come and get it','bid',null,{sympathy:2}]],{timeLimit:20}),
 lab('wake'),
 st('rescue','You woke him, and he is about to fall. Get hold of him',{key:'horace_pell',at:roof('boise_hotel',-4,-3),timeLimit:40,failMessage:'Nobody got hold of Mr. Pell in time, and he fell.',onFoot:true,say:`horace_pell: Where am I? Oh God. Don't let go of me!`}),
 jump('down'),
 lab('bid'),
 st('escort','Keep bidding, and lead him back to the stairs',{key:'horace_pell',at:roof('boise_hotel',-4,-3),say:`horace_pell: I have ten dollars. Do I hear fifteen?
  bonnie: Fifteen! Come over here and take it!
  horace_pell: Sold for fifteen dollars, to the... Where am I? Is it morning?`}),
 lab('down'),
 talk('horace_pell',`horace_pell: I was walking in my sleep again, wasn't I? Did I say the farmers' names? I can't get them out of my head.
  bonnie: Yes. And you said something else: "The second book is behind the flour, in the old cellar of the Mercantile."
  horace_pell: I said that? It's Mr. Crane's real account book. It shows what he really paid for the farms. He made me hide it there. I promised never to tell anybody.
  clyde: You were asleep. Nobody can blame you for that.
   > blanche: You were asleep, Mr. Pell. Nobody can blame you for that.
  horace_pell: Thank you. That's a relief.`,{...cp,music:'sorrow'}),
 pick('Mr. Pell has fallen asleep again. He told you where the banker\'s real account book is. What do you do?',[
  ['use','Get the book tonight, during the dust storm','use','mys_ghost_used',{opinions:{silas_crane:-15}}],
  ['rest','Wait until he wakes up, and ask him to tell the police himself','rest','mys_ghost_rest',{sympathy:3,opinions:{horace_pell:30}}]]),
 lab('use'),
 use(cellar('boise_store',2,-3),'Move the flour bin','Get into the cellar of the Cimarron Mercantile through the dust',{hold:4,spawn:[thing('second_book',cellar('boise_store',3,-4),'Silas Crane\'s second book')]}),
 st('collect','Take the second book',{keys:['second_book']}),
 st('eliminate','Crane\'s men want the book too. Deal with them',{keys:['crane_a','crane_b'],spawn:[foe('crane_a','Crane\'s collector',front('boise_store',4,8),'bat'),foe('crane_b','Crane\'s collector',front('boise_store',-4,9),'revolver')]}),
 end('use','Prudence Tuttle copied the book in one night and sent the copy to Washington. Nobody ever told Mr. Pell that he gave it away.'),jump('done'),
 lab('rest'),
 st('wait','Stay with him until morning',{seconds:8,hour:7,weather:'clear',say:`horace_pell: You're still here? I had a dream that somebody helped me down from a roof.
  bonnie: That was us. Mr. Pell, will you tell the police where the second book is?
  horace_pell: Yes. I will. I should have done it long ago.`}),
 end('rest','On Monday Horace Pell told Deputy Beecham everything. It took two hours. He has not walked in his sleep since.'),
 lab('done')]);

// ============================================================ the cave
const cave=mission('cave','Two Thousand Years Old',[1933,2,24],'hollis_finch','platte_doctor',
 'A dead man is on show in a cave near Joplin. The professor says that he is two thousand years old. Doc Finch says that he set that man\'s broken arm himself, in 1919.',{
 setup:{hour:11,weather:'cloudy'},
 rewards:{money:90,sympathy:4,fame:2,items:{carbide_lamp:1},unlock:{flags:{mys_cave_done:true}}},
 medals:[{id:'grave',text:'No more dead: no killing',test:'noKills'},{id:'unseen',text:'Into the mine and out again unseen',test:'stealth'}],
 news:{headline:'"CAVE MAN" OF JOPLIN IS WITHDRAWN FROM VIEW',body:'The "Bluff Dweller" will not be sold to the museum in Kansas City. The professor who examined him admits that he made a mistake. The Lead and Zinc Company says that it never had a mine shaft called Number Six.'}},[
 talk('hollis_finch',`hollis_finch: Have you seen the Bluff Dweller, in the cave? They charge ten cents. They say that he's two thousand years old. I went on Sunday with a patient.
  hollis_finch: His left arm was broken once, and it was mended with a steel pin and two screws. I'm a doctor, and those are my screws. I put them in, in 1919.
  clyde: Then you know who he is.
   > st_clair: Then you know who he is, Doctor.
  hollis_finch: Dewey Strand. He was a miner, and he told people to join the union. In the winter of 1920 he disappeared. The company said that he had moved to Montana.
  hollis_finch: On Saturday a museum is going to buy his body for five hundred dollars. Before that happens, I want to know how he died. Will you find out for me?`,{...cp,spawn:[who('hollis_finch',front('platte_doctor',1,2))]}),
 go(open('ozark_mine_cave',4,10),10,'Pay ten cents and go into Bluff Dweller Cave',{onDone:{money:-0.1},...cp,spawn:[soul('carl','worker','Carl Strand',open('ozark_mine_cave',2,8)),soul('prof','man_town','Professor Ames-Carter',open('ozark_mine_cave',-4,6)),ped('trippers','woman_town','Sightseer',open('ozark_mine_cave',8,14),'wander',{count:4,spread:5})]}),
 talk('carl',`carl: Come in, please, and mind your heads. This man was a chief, two thousand years ago. The professor says so. Please don't touch him, ma'am.
  bonnie: Your name is Strand? Are you related to Dewey Strand?
   > buck: Your name is Strand? Are you related to Dewey Strand?
  carl: He's my brother. He lives in Montana. That's ten cents each, please.`),
 st('photograph','Photograph the Bluff Dweller while Carl is not looking',{at:open('ozark_mine_cave',-3,-14,{layer:'cellar',indoor:true}),spawn:[prop('mummy','crate',open('ozark_mine_cave',-3,-16,{layer:'cellar',indoor:true})),thing('tag',open('ozark_mine_cave',-6,-17,{layer:'cellar',indoor:true}),'Brass lamp tag, number 88'),thing('knot',open('ozark_mine_cave',1,-18,{layer:'cellar',indoor:true}),'A length of new rope')],
  say:`clyde: His skin has turned green.
  bonnie: That comes from water with copper in it. This cave is dry. But there's green water like that down in the mines. So he didn't die here. Somebody brought him.`}),
 st('collect','Search the back of the cave',{keys:['tag','knot'],say:`bonnie: Here's a miner's lamp tag, number eighty-eight. Every miner has to hand it in when he comes up out of the mine.
  clyde: So he never came up. And look, this rope is new. He's been dead for years, but somebody brought him here only last month.`}),
 go(front('joplin_saloon',0,3),7,'Ask Big Stan Kowalski about lamp eighty-eight',{...cp,spawn:[who('stan_kowalski',front('joplin_saloon',2,2))]}),
 talk('stan_kowalski',`stan_kowalski: Eighty-eight was Dewey Strand's number. He started our union. When he was gone, I got his place. Some people said I killed him for it. I did not.
  stan_kowalski: I tell you what I know. There was a mine shaft called Number Six. In February 1920 there was an accident, and the company closed it, on a Sunday. On Monday they told us that four miners had moved to Montana.
  bonnie: Four men, all at once?
  stan_kowalski: Yes. Dewey Strand, Pohl, and the two Garza brothers. Nobody ever had a letter from them.
  stan_kowalski: Last month the company opened an old shaft near there. Dewey's brother Carl worked on that job.`),
 st('sneak','Find Number Six. Get past the company guards into the mine',{at:tunnel(-14,-10),radius:5,detectors:['shaft_a','shaft_b'],hour:21,...cp,music:'tension',spawn:[cop('shaft_a','Company guard',open('commerce_mine',10,12),{preset:'guard',faction:'guard',weapon:'shotgun'}),cop('shaft_b','Company guard',open('commerce_mine',-12,16),{preset:'guard',faction:'guard'})]}),
 use(tunnel(-22,-16),'Pull down the new boards','One of you holds the lamp. One of you pulls',{hold:5,say:`clyde: There's the green water. It's up to my knees.
  bonnie: There are three pairs of boots on this ledge, and candles, and an empty lunch pail. They sat here and waited for somebody to get them out.
  clyde: The rocks fell behind them, not on them. They were alive. Somebody could have dug them out.
  bonnie: They wrote something on this beam: "Sunday. We hear you talking up there."`}),
 pick('The body was in the green water of Number Six for years. The four men were alive after the accident, and the entrance was closed with boards. The rope in the cave is new. How did Dewey Strand die?',[
  ['carl','His brother Carl killed him, and now he sells the body','carl','mys_cave_carl_jailed',{sympathy:-3}],
  ['stan','Stan Kowalski killed him, to become head of the union','stan',null,{opinions:{stan_kowalski:-25}}],
  ['company','The company closed the mine with the men still alive inside. Carl only found the body','company','mys_cave_solved',{sympathy:2}]],cp),
 lab('carl'),
 talk('orrin_maddox',`orrin_maddox: You say that Carl Strand murdered his brother? Good. The company never liked that family. I'll lock him up.
  carl: I didn't kill him! I found him in the mine! Ask them who nailed it shut!
  bonnie: Wait. Those boards were nailed from the outside, in 1920. How old was Carl then?
   > dillinger: Wait. Those boards were nailed from the outside, in 1920. How old was Carl then?
  clyde: Fifteen. It can't have been him. We've had the wrong man arrested.
  orrin_maddox: I can't let him go now. But I won't look too closely if the key goes missing.`,{spawn:[who('orrin_maddox',front('joplin_police',2,3)),soul('carl','worker','Carl Strand',front('joplin_police',4,3),'surrender')]}),
 st('hold_up','Persuade the jailer to let Carl out',{key:'jailer',spawn:[cop('jailer','Jailer',front('joplin_police',-3,4),{essential:true})],onDone:{heat:1.5}}),
 jump('home'),
 lab('stan'),
 talk('stan_kowalski',`stan_kowalski: I did not kill him! That Sunday I tried to dig them out with my hands. The company's men beat me until I stopped. Since then I am deaf in this ear.
  stan_kowalski: You asked, and I forgive you. Now go and ask the company why they closed it.`,{spawn:[who('stan_kowalski',open('commerce_mine',22,22))]}),
 lab('company'),lab('home'),
 talk('carl2',`carl2: I found Dewey on that ledge last month. The water had kept him just as he was. I knew him by his arm.
  clyde: And then you showed him to people for ten cents?
   > nelson: And then you showed him to people for ten cents?
   > blanche: And then you showed him to people for ten cents?
  carl2: I went to the company first. They said he was in Montana, and showed me a false letter. Nobody would believe me. Our mother is seventy, and she never got a cent for him. The professor gave me fifty dollars.
  carl2: I'm ashamed of it. I can't stand it when they touch him.`,{...cp,music:'sorrow',spawn:[soul('carl2','worker','Carl Strand',open('ozark_mine_cave',2,8),'sit'),soul('prof2','man_town','Professor Ames-Carter',open('ozark_mine_cave',-4,6)),car('museum','truck_mail','ozark_mine_cave',12)]}),
 pick('The museum\'s truck has come. They will pay five hundred dollars for the body. Carl\'s mother is seventy, and very poor. What should happen?',[
  ['bury','Bury him with the other three, under their real names, and print the photograph of the beam','bury','mys_cave_buried',{sympathy:4}],
  ['sell','Sell him to the museum as a chief, and give his mother the five hundred dollars','sell','mys_cave_sold',{money:50,sympathy:1}]]),
 lab('bury'),
 st('eliminate','The company does not want anybody to know who he is. Keep its men away from the cave',{keys:['co_a','co_b','co_c'],music:'shootout',spawn:[foe('co_a','Company man',open('ozark_mine_cave',30,18),'shotgun'),foe('co_b','Company man',open('ozark_mine_cave',26,26),'revolver'),foe('co_c','Company man',open('ozark_mine_cave',34,8),'bat')]}),
 st('deliver','Drive him to the cemetery above the quarry, slowly',{vehicle:'museum',at:'joplin_quarry',...cp,failIf:[{vehicleDestroyed:'museum'}],say:`carl2: Dewey always told me that he'd get out of that mine alive.
  bonnie: You got him out, Carl. Now he'll have a grave with his name on it.
   > buck: You got him out, Carl. That's what a brother does. Now he'll have a grave with his name on it.`}),
 end('bury','Four hundred miners came to the funeral on Sunday. Doc Finch wrote the death certificate himself. It says that the company closed the mine while four men were alive inside.'),jump('done'),
 lab('sell'),
 use('@prof2','Take the five hundred','Sell the body to the professor',{hold:2,say:`prof2: He was a priest, I believe. You can see it by his calm face.
  carl2: If you say so, Professor. That's five hundred dollars.`}),
 end('sell','He is in Kansas City now, behind glass. The card says "Chieftain". His mother could pay for a better room. She went to see him once.'),
 lab('done')]);

// ============================================================ codes
const glove=mission('glove','Lost, One Grey Glove',[1933,10,9],'moses_tate','dallas_barber',
 'Every Monday there is an advertisement in the Dispatch for a lost grey glove. It is a secret message for people who have to flee from Dallas. The last three people who followed it have disappeared.',{
 setup:{hour:19,weather:'fog',limp:['bonnie']},
 rewards:{money:30,sympathy:8,fame:0,items:{safety_razor:1},unlock:{flags:{mys_glove_done:true}}},
 medals:[{id:'quiet',text:'Over the roofs without being seen',test:'stealth'},{id:'none',text:'Save all three, and kill nobody',test:'noKills'}],
 epilogue:'There is a new advertisement in the Dispatch on Mondays now. It offers a piano for sale. The people it is meant for know what it means.'},[
 talk('moses_tate',`moses_tate: Lock the door, please. Nobody can hear this.
  moses_tate: Look at this advertisement: "LOST, one grey glove, left hand, near Main and Akard. Reward, 9." I put it in the paper. There is no glove. It tells people where to meet. Left hand means the storm drain. The place is Main and Akard, and the time is nine o'clock.
  bonnie: It's a secret message. Who is it for?
   > st_clair: It is a secret message. We used numbers in Harlem. Who is it for?
  moses_tate: For people who have to leave Dallas quickly, because somebody wants to kill them. A man who was falsely accused. A woman who spoke in court. We hide them, and put them on a train to Chicago. In eleven years we have saved twenty-nine people.
  moses_tate: But the last three never got to Chicago. They went to the meeting place, and they disappeared. Somebody knows the code. Please find out who it is.`,{...cp,music:'tension',spawn:[who('moses_tate',inn('dallas_barber',1,0)),who('lonnie_tate',inn('dallas_barber',-3,1))]}),
 st('collect','Three people know the code. Search the shop and the alley for clues',{keys:['clip_a','clip_b','draft'],spawn:[thing('clip_a',inn('dallas_barber',3,-1),'Newspaper cutting, 2 October: "near Elm and Akard"'),thing('clip_b',back('dallas_barber',2,3),'Handbill: Colonel Gadsby\'s Labor Agency pays for runaways'),thing('draft',inn('dallas_barber',-2,-2),'Moses\'s own note for 2 October: "near Main and Akard"')],
  say:`clyde: Mr. Tate, in your own note it says "Main". But in the newspaper it says "Elm".
  moses_tate: I thought that it was a printing mistake. So I went to Main myself that night, to meet Mr. Purcell. He never came.
  bonnie: Because he read "Elm" in the paper. So he went there.`}),
 use(front('dallas_jazz',4,4),'Ask who was on the corner of Elm and Akard last Monday','Ask outside the Jazz Hall what happened on Elm last Monday',{...cp,spawn:[who('deacon_shaw',front('dallas_jazz',4,3)),who('lila_fontaine',front('dallas_jazz',6,3))],
  say:`deacon_shaw: Yes, I saw it. A grey van was standing on the corner of Elm from half past eight. There were four men in it, waiting.
  lila_fontaine: Then a man came, with one glove on, and they pulled him into the van.
  clyde: So they knew that he would come to Elm, and not to Main.`}),
 talk('moses_tate',`moses_tate: Three people could have told them. My nephew Lonnie takes the advertisement to the newspaper, and he owes money to gamblers. Gus Halloran puts the people on the train. And Mr. Purviance, the clerk at the newspaper, takes the advertisement at his counter.
  lonnie_tate: Uncle Moses, I didn't do it! I never even read it!
  moses_tate: I'm not accusing you, Lonnie. I'm only telling them who knows.`),
 pick('Moses wrote "Main" and told Lonnie and Gus "Main". Only the printed newspaper said "Elm", and the van was waiting on Elm. Who betrayed them?',[
  ['lonnie','Lonnie. He owes money, and he is nervous','lonnie','mys_glove_lonnie',{sympathy:-2,opinions:{lonnie_tate:-35,moses_tate:-10}}],
  ['gus','Gus Halloran. He was supposed to meet them','gus',null,{opinions:{gus_halloran:-15}}],
  ['clerk','Mr. Purviance, the clerk. He could change the street before it was printed','clerk','mys_glove_solved',{sympathy:2}]],cp),
 lab('lonnie'),
 st('follow','Lonnie is running away through the back. Follow him',{key:'lonnie_tate',path:[back('dallas_barber',2,4),back('dallas_pawn',0,6),back('dallas_jazz',0,8)],min:3,max:40,failIf:[{dead:'lonnie_tate'}]}),
 talk('lonnie_tate',`lonnie_tate: You all think it was me, because I gamble! But I never opened that envelope, not once!
  bonnie: Which street was written on the envelope?
  lonnie_tate: Main! It was always written on the outside. Why? What did I say?
  clyde: The van was on Elm. So you didn't know about it. It wasn't you, Lonnie. I'm sorry.`),
 jump('clerk'),
 lab('gus'),
 talk('gus_halloran',`gus_halloran: Me? I waited in the freight yard that night with a car open and food for him, until twenty past eleven. They told me that he'd come from Main and Akard.
  bonnie: They told you Main? Not Elm?
  gus_halloran: Yes, Main. Why, what did it say in the paper? I never see the paper.`,{spawn:[who('gus_halloran',back('dallas_station',0,10))]}),
 lab('clerk'),
 use(roof('dallas_paper',2,0),'Look down through the skylight','Get on the roof of the Dispatch, and watch the clerk at his counter',{hour:22,...cp,music:'tension',spawn:[soul('purviance','man_town','Mr. Purviance',inn('dallas_paper',0,0),'work')],
  say:`bonnie: That's Mr. Purviance. He has a book with all the glove advertisements in it, and he's marked the streets.
  clyde: He's on the telephone. "It's tonight, Colonel. I changed the street again. I want the usual money."
   > kelly: He's on the telephone. "It's tonight, Colonel. I changed the street again. I want the usual money."`}),
 pick('There is a new advertisement in tomorrow\'s paper. Purviance wrote it himself, as a trap. How do you find the three people?',[
  ['bait','Go to the meeting place yourselves, with one grey glove on, and let the van take you','bait'],
  ['tail','Follow the van from the Colonel\'s yard to where they keep the people','tail']]),
 lab('bait'),
 st('survive','Stand in the fog with one glove on, and let the men take you',{seconds:25,at:drain('dallas_market',-10,-20),spawn:[foe('van_a','Gadsby\'s man',drain('dallas_market',-4,-16),'bat',{behavior:'guard'}),foe('van_b','Gadsby\'s man',drain('dallas_market',-14,-12),'bat',{behavior:'guard'})],say:`van_a: Did you lose something?
  clyde: Yes. A glove.
   > nelson: Yes. A glove.
  van_a: Then get in the van. Now.`}),
 jump('works'),
 lab('tail'),
 st('follow','Follow the grey van from the Farmers Market through the fog',{key:'van',path:['dallas_station','west_dallas','cement_works'],min:15,max:120,spawn:[foe('van_d','Gadsby\'s man',road('dallas_market',10),'bat',{behavior:'drive'}),car('van','truck_flatbed','dallas_market',10,{driver:'van_d',color:0x70757a})]}),
 lab('works'),
 st('eliminate','They keep the people in the kiln house at the cement works. Get past the guards',{keys:['kiln_a','kiln_b','kiln_c'],...cp,hour:23.5,music:'shootout',spawn:[foe('kiln_a','Gadsby\'s man',back('cement_works',-6,8),'shotgun'),foe('kiln_b','Gadsby\'s man',back('cement_works',8,8),'revolver'),foe('kiln_c','Gadsby\'s man',front('cement_works',0,8),'bat')]}),
 st('minigame','There are three doors. Open one each',{game:'lockpick',opts:{difficulty:2}}),
 st('escort','Bring the three people through the storm drain to the freight yard. The train to Chicago is waiting',{key:'purcell',at:back('dallas_station',0,12),...cp,failIf:[{dead:'purcell'}],spawn:[soul('purcell','man_town','Mr. Purcell',cellar('cement_works',0,0),'follow'),ped('ruth','woman_town','Mrs. Ruth Avery',cellar('cement_works',2,1),'follow',{essential:true}),ped('teddy','worker','Theodore Banks',cellar('cement_works',-2,1),'follow',{essential:true}),who('gus_halloran',back('dallas_station',2,12))],
  say:`purcell: They were going to sell us to a work camp in Florida. They said nobody would come looking for us.
  ruth: But Mr. Tate looked for us. Tell him that we are alive.`}),
 talk('moses_tate',`moses_tate: Are all three of them on the train? Thank God.
  moses_tate: There is one more thing. This is a list of everybody we saved, thirty-two names. I've hidden it under that floorboard for eleven years. If Mr. Purviance could find out about the glove, somebody can find this too.
  clyde: Why did you keep a list at all? It's dangerous.
   > ma_barker: Why did you keep a list at all? It's dangerous.
   > st_clair: Why did you keep a list at all? It is dangerous.
  moses_tate: Because somebody should know who they were, and what happened to them.`,{...cp,music:'sorrow',spawn:[who('moses_tate',inn('dallas_barber',1,0)),who('lonnie_tate',inn('dallas_barber',-3,1))]}),
 pick('If the wrong people find this list, they will know where to look for all thirty-two. What should Moses do with it?',[
  ['burn','Burn it. Each of you learns ten names by heart first','burn','mys_glove_burned',{sympathy:3}],
  ['keep','Keep it, but hide it in a better place, so people can read it one day','keep','mys_glove_kept',{sympathy:2}]]),
 lab('burn'),
 use(inn('dallas_barber',3,0),'Read ten names aloud, and burn the page','Learn the names, and burn the list',{hold:6,say:`lonnie_tate: Purcell, Avery, Banks, Whitcomb... I know them all, Uncle Moses. All thirty-two.
  moses_tate: Good. Then say them to me once more, and we'll burn it.`}),
 end('burn','The list is burned. Lonnie Tate knows all thirty-two names by heart.'),jump('done'),
 lab('keep'),
 st('deliver','Take the list to Pastor Greer at Eagle Ford Chapel. He will hide it',{item:'glove_list',at:'west_dallas_church',spawn:[thing('glove_list',inn('dallas_barber',2,-1),'Thirty-two names')]}),
 end('keep','The list is hidden in the chapel, inside an old account book from 1911. It will be there when it is safe to read it.'),
 lab('done')]);

// ============================================================ the ghost town
const supper=mission('calico','Supper on the Tables',[1933,4,29],'augusta_bell','ghost_town',
 'In 1884 everybody in the town of Calico left on the same night. Their supper was still on the tables. Now a message has been found behind a wall, and it may explain why.',{
 setup:{hour:16,weather:'clear'},
 rewards:{money:140,sympathy:4,fame:2,items:{silver_coins:2,lantern:1},unlock:{flags:{mys_calico_done:true}}},
 medals:[{id:'dig',text:'Half a century solved in 18 minutes',test:'time<1080'},{id:'calm',text:'No one else dies of Old Calico: no killing',test:'noKills'}],
 news:{headline:'GHOST TOWN SCHOOLTEACHER WAS NO THIEF',body:'Miss Harriet Lowe was accused of stealing the silver of the Calico mine in 1884. Her body has now been found under the school bell in Calico, together with the silver. She was murdered.'}},[
 talk('augusta_bell',`augusta_bell: Welcome to Old Calico! I'm Augusta Bell, the mayor. Nobody else lives here.
  augusta_bell: One hundred and sixty people used to live here. On the ninth of May, 1884, they all left in one night, and never came back. Their supper was still on the tables.
  clyde: Why did they leave?
   > buck: Why did they leave?
  augusta_bell: People say that Miss Lowe, the schoolteacher, rang the school bell to call everybody together, and then stole the silver from the mine while nobody was looking. She was never found. But last night some plaster fell off a wall, and there's a message behind it.
  bonnie: What does it say?
  augusta_bell: "Do not drink. H. Lowe." H. Lowe is the schoolteacher! And I've been drinking the water here for three years. Please find out what happened.`,{...cp,spawn:[who('augusta_bell',open('ghost_town',4,14))]}),
 st('collect','Split up. Search the assay office, the saloon and the school',{keys:['assay','plate','bell_rope'],...cp,spawn:[thing('assay',open('ghost_town',-16,6),'Mine record book: arsenic, May 1884'),thing('plate',open('ghost_town',18,-4),'Tin plate with supper on it, never eaten'),thing('bell_rope',open('ghost_town',-4,-32),'Bell rope, cut short'),prop('bell','barrel',open('ghost_town',-4,-34))],
  say:`bonnie: This is the mine's record book. "May 7th. There is arsenic in the north well. It comes from the mine. I told Mr. Harlow. He says that we must keep it secret, or the mine will be closed." And Miss Lowe signed it too.
  clyde: There's food on all the plates, but every cup is turned upside down. Somebody went from house to house and stopped people from drinking.
  bonnie: The bell rope has been cut. It was cut from above, with a knife.`}),
 st('photograph','Photograph the writing on the assay office wall',{at:open('ghost_town',-17,4),say:`clyde: It's written in red ink. A teacher would have that.`}),
 go(open('relief_camp',-6,10),9,'One person who lived in Calico that night is still alive. Find Orpha Teel at the relief camp',{...cp,spawn:[who('orpha_teel',open('relief_camp',-6,8),{behavior:'sit'})]}),
 talk('orpha_teel',`orpha_teel: Calico? Yes, I was there. I was twenty-three, and I washed glasses in the saloon.
  orpha_teel: I can find water with a stick, and I told them that the north well was bad. Nobody listened. Then three babies died, and people said that I had put a curse on the well.
  bonnie: They blamed you for it?
   > st_clair: They blamed you for it?
  orpha_teel: Yes. Mr. Harlow, who owned the mine, called me a witch. Only Miss Lowe said that it was arsenic. That night she rang the school bell, to call everybody together and tell them. It rang nine times, and then it stopped.
  orpha_teel: Then Mr. Harlow came out. He said that she had stolen the silver and run away, and that the well was cursed. So everybody fled. I ran first, because they wanted to hang me.`),
 pick('Miss Lowe wanted to tell everybody about the poison. The bell stopped after nine rings, and its rope was cut from above. Then Mr. Harlow told people that she had run off with the silver. What really happened?',[
  ['teacher','Miss Lowe emptied the town with her bell, and stole the silver','teacher','mys_calico_teacher'],
  ['orpha','Orpha poisoned the well, because she hated them all','orpha','mys_calico_orpha_blamed',{sympathy:-3,opinions:{orpha_teel:-40}}],
  ['harlow','Mr. Harlow stopped the bell, so that nobody would hear about the poison','harlow','mys_calico_solved',{sympathy:2}]],cp),
 lab('teacher'),
 talk('augusta_bell',`augusta_bell: That can't be right. She went to a hundred and sixty people's tables and turned over their cups to save them. A thief who's running away doesn't do that.
  clyde: You're right. She wasn't a thief.`,{spawn:[who('augusta_bell',open('ghost_town',4,14))]}),
 jump('harlow'),
 lab('orpha'),
 talk('orpha_teel',`orpha_teel: They said exactly the same thing in 1884.
  orpha_teel: I was the one who warned them not to drink the water. Please go. I don't want to talk to you.
  bonnie: We had the record book. It says that the poison came from the mine. We were wrong about her.
   > if party 2
  clyde: Yes. We should have thought before we said that.
   > if party 2`,{music:'sorrow'}),
 lab('harlow'),
 go(open('ghost_town',-4,-30),7,'The bell stopped after nine rings. Look underneath it',{...cp,hour:21,music:'tension',spawn:[who('augusta_bell',open('ghost_town',0,-26))]}),
 use(open('ghost_town',-4,-34,{layer:'cellar'}),'Lift the fallen bell','The bell fell through the floor. Lift it together',{hold:7,say:`augusta_bell: All together, on three! One, two, three!
  bonnie: There's a cellar under the bell. And there's somebody in it. It's Miss Lowe.
   > blanche: There's a cellar under the bell. And there's somebody in it. Oh, Lord. It's Miss Lowe.
  clyde: She's still holding the end of the rope. Harlow climbed up and cut it, and the bell fell on her.
  bonnie: And here's the box with the silver. He hid it down here with her, so that everybody would think she had stolen it.`}),
 st('minigame','Open the payroll box',{game:'safecrack',opts:{difficulty:2,label:'Wells pattern box, 1880'},say:`clyde: It's all still here. Why did Harlow never come back for it?
  augusta_bell: Because he died here. He stayed one night longer than the others, and he made himself some coffee, with water from the well. His grave is in the churchyard.`}),
 st('eliminate','Two men have been waiting for somebody to find the silver. Fight them off',{keys:['jump_a','jump_b','jump_c'],...cp,music:'shootout',spawn:[foe('jump_a','Claim jumper',open('ghost_town',20,-22),'revolver'),foe('jump_b','Claim jumper',open('ghost_town',16,-34),'shotgun'),foe('jump_c','Claim jumper',open('ghost_town',-24,-24),'bat')]}),
 go(open('relief_camp',-6,10),9,'Go and tell Orpha Teel what you found',{hour:8,...cp,spawn:[who('orpha_teel',open('relief_camp',-6,8),{behavior:'sit'})]}),
 talk('orpha_teel',`orpha_teel: So that's what happened. All these years I was angry with Harriet, because she stopped ringing.
  bonnie: She didn't stop. Harlow killed her.
  orpha_teel: Then she kept her word to me. Thank you for telling me.`,{music:'sorrow'}),
 pick('The silver was meant for the miners\' wages, fifty years ago. The mine is gone, and so are the miners. What do you do with it?',[
  ['name','Put the bell up again with Miss Lowe\'s name on it, and dig a clean well. The rest goes to the relief camp','name','mys_calico_named',{sympathy:5}],
  ['keep','Bury Miss Lowe, and keep the silver','keep','mys_calico_kept',{money:320,sympathy:-2}]]),
 lab('name'),
 st('escort','Bring Orpha to Calico to hear the bell',{key:'orpha_teel',at:open('ghost_town',0,-26),say:`orpha_teel: There's good water here, by the hitching rail. The stick is pulling down. It was here all the time.`}),
 use(open('ghost_town',-2,-30),'Ring it','Ring the bell a tenth time',{hold:3,say:`orpha_teel: Ten. Now they've all heard it, Harriet.`}),
 end('name','Calico has a clean well and a school bell again. Every year on the ninth of May the mayor rings it ten times.'),jump('done'),
 lab('keep'),
 use(open('ghost_town',10,-40),'Lay the last stone','Bury Harriet Lowe on the hill',{hold:5}),
 end('keep','The mayor made the stone herself. It says: "Harriet Lowe, teacher. She tried to warn them."'),
 lab('done')]);

// ============================================================ a man who went up and did not come down
const short=mission('short','One Short',[1933,11,17],'cecil_monroe','dallas_hotel',
 'Cecil Monroe is the doorman of a hotel in Dallas, and he counts everybody who goes in and out. On Tuesday a man went up to the eighth floor. He never came down, and he is not in his room.',{
 setup:{hour:21,weather:'rain',limp:['bonnie']},
 rewards:{money:120,sympathy:2,fame:0,items:{cufflinks:1},unlock:{flags:{mys_short_done:true}}},
 medals:[{id:'discreet',text:'The guests noticed nothing',test:'stealth'},{id:'clean',text:'One death is enough: no killing',test:'noKills'}],
 epilogue:'Cecil Monroe still counts the guests every night. He does not talk about November.'},[
 talk('cecil_monroe',`cecil_monroe: Good evening. Please walk with me, as if you were asking for a taxi. I don't want the staff to hear this.
  cecil_monroe: I'm the doorman here, and I count everybody who goes in and out. On Tuesday two hundred and fourteen people went in, and only two hundred and thirteen came out. I have never made a mistake.
  clyde: Who's missing?
   > dillinger: Who's missing?
  cecil_monroe: Mr. Loomis, from room 812. I went up to look. His bed is made, and his suitcase is gone. But his hat is still there, and it was raining that night. A gentleman doesn't go out in the rain without his hat.
  cecil_monroe: The hotel detective, Mr. Cobley, says that I counted wrong. I don't believe him. Will you go up and look for Mr. Loomis?`,{...cp,spawn:[who('cecil_monroe',front('dallas_hotel',2,3))]}),
 st('collect','Search room 812, the linen chute and the ninth floor, which is closed. Take one each',{keys:['hat','plates_s','gravel'],...cp,spawn:[thing('hat',inn('dallas_hotel',4,-3,{level:'top'}),'Mr. Loomis\'s hat, with a list hidden inside'),thing('plates_s',inn('dallas_hotel',-4,-3,{level:'top'}),'Eleven photographs, each with a price'),thing('gravel',roof('dallas_hotel',3,2),'A cufflink with an L, from the roof')],
  say:`bonnie: These are photographs of eleven people, with a price for each. He was blackmailing them.
   > st_clair: These are photographs of eleven people, with a price for each. He was blackmailing them.
  clyde: I found his cufflink on the roof, next to the elevator housing. There's blood on the ladder. He met somebody up there.
  bonnie: The ninth floor has been closed for four years. But somebody has walked through the dust, from the elevator to the back wall.`}),
 talk('mabel_dunning',`mabel_dunning: Number, please. Oh, it's you. Room 812? He made one telephone call on Tuesday night, to the elevator. I thought that was strange.
  clyde: Who else was here that night?
  mabel_dunning: The orchestra, Ted Vance and his Silver Nine. One man carried the bass case in, and it took two men to carry it out. Then Mr. Cobley, the hotel detective. He went up at ten, and he's had a new watch since then.
  mabel_dunning: And Emmett Rudge, who runs the elevator. He's done it for thirty-one years. His daughter used to sell flowers here, but she doesn't come any more.`,{...cp,spawn:[who('mabel_dunning',inn('dallas_hotel',-2,1))]}),
 use(back('dallas_hotel',4,5),'Open the bass fiddle case','The Silver Nine are loading their car in the alley. Look into the bass case',{hold:3,spawn:[soul('vance','man_town','Ted Vance',back('dallas_hotel',6,6)),prop('bass','crate',back('dallas_hotel',4,6))],
  say:`bonnie: It's full of beer. Forty-eight bottles, from the hotel.
  vance: Please don't tell anybody! They pay us so badly that we take the beer!`}),
 use(inn('dallas_hotel',0,-4,{level:'top'}),'Pry open the elevator doors on nine','The dial over the elevator has been stuck at nine since Tuesday. Find out why',{hold:4,
  say:`clyde: I've read the whole list now. The last name is "E. Rudge. Daughter. Everything he has."
  bonnie: Emmett Rudge, the elevator man. So Loomis had a photograph of his daughter, and he wanted all of Rudge's money.
   > if party 2
  clyde: I've found Loomis. He's dead. He's lying down there, on top of the elevator's counterweight.`}),
 pick('Loomis fell down the elevator shaft from the ninth floor. He had telephoned the elevator that night. He was blackmailing eleven people. Who met him up there?',[
  ['vance','The orchestra. They carried something heavy out','vance','mys_short_band',{sympathy:-2}],
  ['cobley','Mr. Cobley, the hotel detective. He has a new watch','cobley'],
  ['rudge','Emmett Rudge, the elevator man. He was on the list, and he runs the elevator','rudge','mys_short_solved']],cp),
 lab('vance'),
 talk('cobley',`cobley: The band did it? Good. I'll have them all arrested. Thank you for your help.
  cobley: And if you find any photographs that belong to Loomis, bring them to me.
  bonnie: He didn't ask why they did it. He only wants the photographs, so he can go on with the blackmail.
  clyde: And the band only had beer in that case. They never went up to the ninth floor. It wasn't them.`,{spawn:[soul('cobley','guard','Mr. Cobley, house detective',inn('dallas_hotel',2,2))],onDone:{sympathy:-1}}),
 jump('rudge'),
 lab('cobley'),
 st('hold_up','Ask Mr. Cobley about the watch',{key:'cobley',spawn:[soul('cobley','guard','Mr. Cobley, house detective',inn('dallas_hotel',2,2))],say:`cobley: Mr. Loomis gave me the watch! He paid me not to ask what he was doing here. But he was alive when I left him, I swear!`}),
 lab('rudge'),
 st('wait','Ride up in the elevator with Emmett Rudge',{seconds:5,at:inn('dallas_hotel',0,1),...cp,music:'sorrow',spawn:[soul('rudge','worker','Emmett Rudge',inn('dallas_hotel',0,0))],say:`rudge: Which floor?
  clyde: The ninth floor.
  rudge: The ninth floor's closed. You know, don't you?`}),
 talk('rudge',`rudge: Loomis had a photograph of my daughter Nora. She was seventeen, and somebody tricked her into it. I'd already paid him two hundred dollars. On Tuesday he called me up here, and he wanted all my wages, for the rest of my life.
  rudge: I begged him to give it back. He laughed at me, and stepped back to light a cigar. I'd left the elevator doors open behind him. He fell.
  bonnie: Did you push him?
   > floyd: Did you push him, Mr. Rudge?
  rudge: No. But I saw him fall, and I was close enough to catch him. I didn't. I've thought about it all week.`),
 pick('There are ten other people in those photographs. One is a judge, and one is a schoolteacher. Mr. Cobley is on his way up to get them. What do you do?',[
  ['burn','Burn all the photographs in the boiler before he gets them','burn',null,{sympathy:3}],
  ['sell','Keep the photograph of the judge, and burn the rest','burn','mys_short_judge',{money:150,sympathy:1}]]),
 lab('burn'),
 st('sneak','Go down the service stairs to the boiler, without meeting Mr. Cobley',{at:cellar('dallas_hotel',-3,-3),radius:4,detectors:['cobley2','clerk_n'],...cp,music:'tension',spawn:[cop('cobley2','Mr. Cobley, house detective',inn('dallas_hotel',2,3),{preset:'guard'}),cop('clerk_n','Night clerk',inn('dallas_hotel',-2,4),{preset:'man_town',faction:'guard',weapon:undefined})]}),
 st('plant','Burn the photographs in the boiler',{item:'matches',at:cellar('dallas_hotel',-3,-3),fuse:3}),
 talk('cecil_monroe',`cecil_monroe: Did you find Mr. Loomis?
  clyde: You counted right, Cecil. He never left the building. He fell down the elevator shaft, and Emmett Rudge let it happen. Loomis was blackmailing him.
  cecil_monroe: Emmett? He's my friend. When I started here, he was the only one who spoke to me.
  cecil_monroe: The police will ask to see my book. I could write in it that Mr. Loomis left at ten o'clock on Tuesday. Then they would never look here. But I have written that book for nineteen years, and there isn't one false word in it.`,{...cp,music:'sorrow',spawn:[who('cecil_monroe',front('dallas_hotel',2,3))]}),
 pick('Cecil is holding the pen. He wants you to tell him what to do.',[
  ['line','Write that Mr. Loomis left at ten o\'clock, and protect Emmett','line','mys_short_line',{sympathy:2,opinions:{cecil_monroe:10}}],
  ['law','Do not write it. Emmett goes to Sergeant Dunning and tells him everything','law','mys_short_law',{opinions:{walt_dunning:10,cecil_monroe:15}}]]),
 lab('line'),
 st('rescue','Take the body out through the laundry and into the storm drain, before the morning staff comes',{key:'loomis',at:drain('dallas_hotel',10,30),spawn:[ped('loomis','man_town','Mr. Loomis, deceased',cellar('dallas_hotel',2,-2),'scripted',{essential:true})]}),
 end('line','The police looked for Mr. Loomis in Kansas City and never found him. Cecil Monroe\'s book says that two hundred and fourteen people left on Tuesday.'),jump('done'),
 lab('law'),
 st('escort','Go with Emmett Rudge to Police Headquarters',{key:'rudge',at:front('dallas_police',0,4),spawn:[soul('rudge','worker','Emmett Rudge',front('dallas_hotel',0,3)),who('walt_dunning',front('dallas_police',1,3))]}),
 talk('walt_dunning',`walt_dunning: The doors were open, he stepped back, and you did not catch him. Is that what you want to say?
  rudge: Yes. I might have saved him.
  walt_dunning: That isn't a crime, Mr. Rudge. But the coroner will want to hear it. Sit down. Have you had anything to eat?`),
 end('law','The coroner called it an accident. Emmett Rudge runs the elevator again. He always checks the doors.'),
 lab('done')]);

// ============================================================ the lumber mill
const tree=mission('tree','What the Saw Hit',[1934,2,12],'axel_larsen','lumber_mill',
 'The big saw at the Piney Woods mill broke on an iron leg cuff inside a tree. The tree had grown around it for more than twenty years.',{
 setup:{hour:7,weather:'fog',limp:['bonnie']},
 rewards:{money:80,sympathy:6,fame:0,items:{axe:1,compass:1},unlock:{flags:{mys_tree_done:true}}},
 medals:[{id:'rings',text:'Shoot well: accuracy over 60%',test:'accuracy>60'},{id:'peace',text:'Nobody dies in these woods again: no killing',test:'noKills'}],
 epilogue:'Axel Larsen made a table out of the tree. It stands in the mill kitchen, with the iron cuff still inside.'},[
 talk('axel_larsen',`axel_larsen: Look here, inside this tree. My saw broke on it.
  clyde: That's a leg iron, for a prisoner.
   > clyde: That's a leg iron. I've worn one just like it in prison.
   > buck: That's a leg iron. I've worn one just like it in prison.
   > dillinger: That's a leg iron. I've seen plenty of those in prison.
  axel_larsen: Yes. The tree grew over it. I counted the rings, and there are twenty-two. So it has been in there since 1912.
  bonnie: What was here in 1912?
  axel_larsen: A prison camp. The State rented prisoners to the mill, to cut trees. The old overseer, Captain Mallory, says that one man ran away and drowned in the bayou. But this cuff is locked, and there is no foot in it. So what happened to him?
  axel_larsen: I won't cut the rest of this tree until I know. Will you find out for me?`,{...cp,spawn:[who('axel_larsen',open('lumber_mill',6,8)),prop('slab','crate',open('lumber_mill',9,9))]}),
 st('photograph','Photograph the cuff inside the tree',{at:open('lumber_mill',9,10),say:`bonnie: There's a number on the cuff. Thirty-one.
  clyde: And the inside is worn smooth on one side. He filed at it for weeks, with sand, until he could pull his foot out.`}),
 go(open('lumber_mill',-60,-50),10,'Go into the woods to the stump of the tree',{onFoot:true,...cp,spawn:[thing('spoon',open('lumber_mill',-64,-54),'Spoon handle, bent into a hook'),thing('collar',open('lumber_mill',-56,-60),'Dog collar with a brass plate: "Mallory"'),prop('stump','barrel',open('lumber_mill',-62,-52))]}),
 st('collect','Split up and search around the stump',{keys:['spoon','collar'],say:`clyde: Here's a spoon handle, filed into a hook. It was stuck high up in the bark. He must have used it to open the lock, and then he left it for the next man.
  bonnie: And here's the grave of a dog, with stones on top. The collar says "Mallory". That's the overseer's dog.
  clyde: So the dog went after him, and he killed it, and then he took the time to bury it. A drowning man doesn't do that.`}),
 go(front('gibsland_church',0,4),8,'Ask Sister Odessa about the old prison camp',{...cp,hour:11,weather:'clear',spawn:[who('sister_odessa',front('gibsland_church',1,3))]}),
 talk('sister_odessa',`sister_odessa: Number thirty-one? Please speak quietly. There are people here who still remember.
  sister_odessa: There were sixty men in that camp. They were arrested for nothing, for sleeping in a station or for owing four dollars. Number thirty-one was Nathaniel Cross. He was twenty-five, and he could read, and the guards hated him for it.
  bonnie: Did he drown?
   > floyd: Did he drown, ma'am?
  sister_odessa: There is a gravestone in my churchyard with his name on it. I put flowers there every spring.
  clyde: That isn't what I asked.
  sister_odessa: No, it isn't. Go and look at the stone.`),
 use(back('gibsland_church',5,9),'Look at the stone','Find Nathaniel Cross\'s stone in the churchyard',{hold:2,say:`bonnie: "N. Cross, 1912. He is not here." That's from the Bible, from the Easter story.
  clyde: I think it means just what it says. The ground here is flat. Nobody was ever buried under this stone.`}),
 go(front('gibsland_store',0,3),8,'Ask Captain Mallory what he remembers. He sits outside the Mercantile',{spawn:[soul('mallory','man_town','Captain Lucas Mallory',front('gibsland_store',2,2),'sit')]}),
 talk('mallory',`mallory: Number thirty-one? I remember him. He was the best worker in the camp. When I was sick, he read the newspaper to me. The next morning he was gone, and so was my best dog.
  mallory: I told the State that he drowned. If a prisoner ran away, I had to pay two hundred dollars. Why do you ask? Did you find him?
  bonnie: What would you do if we had?
  mallory: Arrest him. I still have the warrant, and it never runs out. I'm old, but I'd still like to catch him.`),
 pick('He opened the cuff, and he left the hook for somebody else. He buried the dog. There is nobody in the grave, but Sister Odessa puts flowers on it. What happened to Number Thirty-one?',[
  ['mallory','Captain Mallory killed him, and lied to the State','mallory','mys_tree_hunted',{sympathy:-2}],
  ['drowned','He got free, but he drowned in the bayou','drowned'],
  ['alive','He escaped. Sister Odessa puts flowers on an empty grave, so that nobody looks for him','alive','mys_tree_solved',{sympathy:3}]],cp),
 lab('mallory'),
 talk('mallory',`mallory: I never killed him! And if his hook was still there, and my dog was buried, then he wasn't dead!
  mallory: So he got away. He may still be alive, and I still have the warrant. Thank you for telling me.
  clyde: What have we done?
   > if party 2
  bonnie: We've told Mallory that he's alive. Now he'll hunt him.
   > any: I've told Mallory that he's alive. Now he'll hunt him.`,{onDone:{opinions:{sister_odessa:-20}}}),
 jump('row'),
 lab('drowned'),
 talk('sister_odessa',`sister_odessa: You think that he drowned? Yes, that is what everybody says. Go home now, and God bless you.
  bonnie: She was glad that we said he drowned.
  clyde: Yes. So he didn't drown. He's alive, and she's protecting him.`,{spawn:[who('sister_odessa',front('gibsland_church',1,3))]}),
 lab('alive'),lab('row'),
 go(open('sharecropper_row',8,6),9,'Sister Odessa sends a newspaper to Sharecropper Row every week. Find out who reads it',{...cp,hour:17,spawn:[who('isaiah_booker',open('sharecropper_row',6,4)),soul('cross','farmer','Mr. Nathan Easter',open('sharecropper_row',10,3),'work')]}),
 talk('cross',`cross: Good evening. Did you come about the water pump?
  isaiah_booker: This is Mr. Easter. He looks after our school. What do you want from him?
  bonnie: Axel Larsen cut down a cypress tree in Piney Woods. There was a leg iron inside it.
  cross: Was there?
  cross: I left that iron there twenty-two years ago. I'm Nathaniel Cross. I put the hook in the bark so that the next man could get out too.
  clyde: The tree has grown twenty-two rings around it.
   > ma_barker: The tree has grown twenty-two rings around it.
  cross: In that time I got married, and we had a boy and two girls. My children don't know about this.`,{music:'sorrow'}),
 ...either('mys_tree_hunted',[
  st('defend','Mallory has followed you with two deputies and the old warrant. Keep them away from the house',{key:'cross',seconds:65,...cp,music:'shootout',failIf:[{dead:'cross'}],waves:[{delay:3,spawn:[foe('mal_a','Mallory\'s nephew',open('sharecropper_row',34,20),'shotgun'),foe('mal_b','Mallory\'s nephew',open('sharecropper_row',38,8),'bat')]},{delay:32,spawn:[foe('mal_c','Mallory\'s nephew',open('sharecropper_row',-20,26),'revolver')]}]}),
  talk('cross',`cross: Twenty-two years, and now he knows where I live. I don't blame you. But I need to sit down.`)],
  [talk('isaiah_booker',`isaiah_booker: Captain Mallory asks for his file at the county office every year. The clerk always tells him that it's lost. The clerk is a friend of ours.`)]),
 pick('Axel Larsen wants to know what happened to the man in the leg iron. But the warrant from 1912 is still valid. What do you tell him?',[
  ['silent','Tell him nothing, except that the man got away. Then steal Mallory\'s warrant and destroy it','silent','mys_tree_silent',{sympathy:3}],
  ['told','Mr. Easter tells Axel himself. Opal Reeves prints the story of the camp, without his name','told','mys_tree_told',{sympathy:3,fame:3}]],cp),
 lab('silent'),
 use(back('gibsland_store',3,4),'Go through the Captain\'s strongbox','Mallory keeps the warrant in his room over the Mercantile. Get it while he is out',{hold:4,hour:20,say:`bonnie: "Number 31, Nathaniel Cross. To be returned to the State."
  clyde: Burn it. Now he has nothing.
   > if party 2`}),
 go(open('lumber_mill',8,10),8,'Go and see Axel Larsen',{hour:7,spawn:[who('axel_larsen',open('lumber_mill',6,8))]}),
 talk('axel_larsen',`axel_larsen: Do you know what happened to the man?
  clyde: Yes. He got away, Axel. He's alive.
  axel_larsen: Good. That is all I wanted to know. I won't ask you where he is.
  axel_larsen: Then I can cut the tree now. I will make a table from it.`),
 end('silent','In the county office, the file of Number 31 says "Drowned". Nobody has asked for it since.'),jump('done'),
 lab('told'),
 st('deliver','Drive Mr. Easter to the mill',{ped:'cross',at:'lumber_mill',failIf:[{dead:'cross'}],spawn:[who('axel_larsen',open('lumber_mill',6,8))]}),
 talk('axel_larsen',`cross: So this is the tree.
  axel_larsen: Yes. I kept the piece with your iron in it.
  cross: Thank you. I wanted to see it once more, now that I can walk away from it.`),
 end('told','The Dispatch printed the story of the prison camp. Many readers wrote in, and forty-four of the sixty men have names again. "One of them is alive and well," the newspaper says.'),
 lab('done')]);

export default [limited,coffins,aboard,vim,pond,ghost,cave,glove,supper,short,tree];
