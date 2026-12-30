// Side missions for W.D., Buck, Blanche, Raymond and Henry. Eleven stories, 1932-1934, told through the people who live on the map.
// Flags written here (booleans in state.flags) and read again by later missions:
//  gang_alvin_suit gang_ray_named gang_ray_coat            the usher who kept the suit; what Opal Reeves printed
//  gang_moses_knows gang_wd_paid gang_wd_took              Moses Tate and Sol Adler remember W.D.'s watch
//  gang_mine_open gang_slocum_jailed gang_josie_safe       the mine tunnel, the man-hunter, the night operator
//  gang_maddox_square                                      Chief Maddox was told the truth once
//  gang_dog_home gang_dog_ada                              where Snowball lives
//  gang_otis_free gang_sutter_book                         Otis Lamb, and the warden's list of informers
//  gang_letter_read gang_vail_fooled                       the tabernacle at Boise City
//  gang_last_dance gang_ray_kept gang_ray_gone gang_saw_hamer gang_henry_asked gang_henry_wrote
//  gang_mama_heard gang_dunning_cat                        W.D. walked behind his mother, all the way home
//  gang_blanche_screamed gang_tablecloth                   what Blanche did with the word "hysterical"
//  gang_porch gang_hamer_nod                               the picture from the farmer's porch; Hamer has seen the car, and does not hurry
//  loyal_wd_jones loyal_buck loyal_blanche loyal_raymond loyal_henry_methvin
// Positions are taken in the frame of each building (right, out to the street) through the story kit, so they follow the lots and roads of the live map.
// Hints for the runner: level ('cellar'|'drain'|'tunnel'|'back'|'top') is the floor meant; snap:'road' is a point on the carriageway; quest:true keeps a
// story object out of the inventory. Spawning a key that already exists moves that actor: it never makes a second one.
import {LOC} from '../../data/locations.js';
import {F as front,I as middle,B as behind,R as onRoad,RH as roadHeading,withCrew,L} from './_story_kit.js';

const YARD=new Set(['camp','mine','house','roadside','ranch','ruin','cave']); // open ground: measured from the middle of the lot
const cap=(v,m)=>Math.max(-m,Math.min(m,v));
// Beside a place. In a street: along the pavement in front (out>0) or in the alley behind (out<0), never inside a wall or across the road.
const near=(loc,right,out)=>YARD.has(LOC[loc].type)?bare(middle(loc,right,out)):out<0?bare(behind(loc,cap(right,8),4)):bare(front(loc,right,Math.max(1,Math.min(3,out))));
const bare=({x,z})=>({x,z});
const inside=(loc,right=0,out=0)=>({...bare(middle(loc,cap(right,5),cap(out,8))),indoor:true});
const level=name=>(loc,right=0,out=0)=>({...bare(middle(loc,right,out)),level:name});
const cellar=level('cellar'),roof=level('top'),drain=level('drain'),mine=level('tunnel'),back=level('back');
const ped=(key,preset,name,at,behavior='idle',more)=>({key,type:'ped',preset,name,at,behavior,...more});
// Vehicles stand at the kerb, d metres along the road from the door, facing along it.
const car=(key,model,loc,d,more)=>({key,type:'vehicle',model,at:onRoad(loc,d,3),heading:roadHeading(loc,d),...more});
const road=(loc,d,side=0)=>onRoad(loc,d,side);
const talk=(lines,more)=>({type:'dialogue',lines,...more});
const label=name=>({type:'label',name});
const jump=(to,flag)=>flag?{type:'jump',to,if:{flag}}:{type:'jump',to};
const tail=(key,preset,name,loc,d,more)=>ped(key,preset,name,onRoad(loc,d,4),'idle',more);
const medal=(id,text,test)=>({id,text,test});
const quick=(min)=>medal('quick',`Finish inside ${min} minutes`,`time<${min*60}`);
const clean=medal('clean','Nobody is killed','noKills');
const unseen=medal('unseen','Never be noticed where you should not be','stealth');
const whole=medal('whole','Take no wounds','noDamage');
const tidy=medal('tidy','Keep the car above 70% health','vehicleHealth>70');
const dies=(...keys)=>keys.map(dead=>({dead}));

// The people who carry these stories from one mission to the next.
const WHO={
 marco:['man_town','Marco Bellini','marco_bellini'],opal:['woman_town','Opal Reeves','opal_reeves'],dunning:['deputy','Sgt. Walt Dunning','walt_dunning'],
 moses:['man_town','Moses Tate','moses_tate'],sol:['man_town','Sol Adler','sol_adler'],lila:['woman_town','Lila Fontaine','lila_fontaine'],doyle:['gangster','Knuckles Doyle','knuckles_doyle'],
 voss:['doctor','Dr. Irene Voss','irene_voss'],nell:['woman_town','Nell Ortega','nell_ortega'],tully:['worker','Tully Banks','tully_banks'],greer:['preacher','Pastor Eli Greer','eli_greer'],
 ada:['woman_town','Ada Pruitt','ada_pruitt'],stan:['worker','Big Stan Kowalski','stan_kowalski'],maddox:['deputy','Chief Orrin Maddox','orrin_maddox'],ruby:['woman_town','Ruby Lamar','ruby_lamar'],
 finch:['doctor','Doc Hollis Finch','hollis_finch'],rosa:['waitress','Rosa Canfield','rosa_canfield'],kern:['deputy','Sheriff Amos Kern','amos_kern'],remy:['hobo','Remy Thibodeaux','remy_thibodeaux'],
 ivy:['farmer','Ivy Methvin','ivy_methvin'],pike:['preacher','Brother Josiah Pike','josiah_pike'],june:['woman_town','June Hadley','june_hadley'],sutter:['guard','Warden Cole Sutter','cole_sutter'],cumie:['woman_town','Cumie Barrow','cumie_barrow'],
};
const who=(k,at,behavior='idle',more)=>{const[preset,name,resident]=WHO[k];return ped(k,preset,name,at,behavior,{resident,essential:true,...more})};
const giver=(k,location)=>{const[preset,name,resident]=WHO[k];return{name,preset,resident,location}};

// Which crews may play, Bonnie's limp after the burn, and what other crews read. See "Any crew" in docs/ARCHITECTURE.md.
export default withCrew([

// 1 -------------------------------------------------------------------------------------------------------------- RAYMOND, 1932
{ id:'sm_gang_ray_suit', title:'An Unidentified Youth', kind:'side', theme:'gang', chapter:1, date:'Dallas, August 1932',
  giver:{name:'Raymond Hamilton',preset:'raymond',location:'wd_camp'},
  requires:{flags:{st_eastham_plan:false},afterDay:153,beforeDay:245,heatMax:2},
  blurb:'The papers keep leaving Raymond out. So he has written to one, and it has written back.',
  setup:{hour:15},
  stages:[
   talk([
    ['ray','"Clyde Barrow, Bonnie Parker, and an unidentified youth." That\'s three times now. I was right there! I was the one doing the talking!'],
    ['clyde','I\'d take that as a kindness, Ray. I\'d give my name away with a set of dishes.',{any:'That\'s a kindness, Ray. Some of us would give our names away with a set of dishes.',dillinger:'Enjoy it, sport. "Unidentified" sleeps till noon.',nelson:'You want a name in the paper? Take mine. They gave me "Baby Face".',kelly:'"Unidentified"! Oh, Raymond. Oh, you poor boy. I felt that.'}],
    ['ray','Well, I wrote to the Dispatch. I set them straight. And look, she answered. "Interveiw. Palace Movie House, six o\'clock, third row. Wear something we will know you by. O. Reeves."'],
    ['bonnie','You wrote to a newspaper. With a stamp.',{any:true,kelly:'What did you say? Did you put your good side?',st_clair:'I write to newspapers. I don\'t write to them where I\'ll be sitting.'}],
    ['ray','I have a suit waiting at Titche\'s. Thirty-five dollars, chalk stripe, two pair of trousers. Come and tell me I don\'t look like somebody.'],
   ],{with:'ray',spawn:[ped('ray','raymond','Raymond Hamilton',near('wd_camp',5,4),'idle',{faction:'gang',essential:true})]}),
   { type:'escort', key:'ray', at:'dallas_tailor', checkpoint:true, objective:'Take Raymond to Titche Tailors downtown',
     spawn:[ped('tailor','man_town','Anton Lindqvist',inside('dallas_tailor',2,-3),'work',{essential:true,resident:'anton_lindqvist'})],
     say:[['ray','When I was a kid we lived back of the grocery, five of us, and one overcoat. Whoever had school wore it. I had school on Thursdays.'],['clyde','That why you quit going?',{any:true,ma_barker:'And what did you do the other days?'}],['ray','That\'s why I like a suit.']] },
   talk([
    ['tailor','The shoulder is a triumph. Sir will be noticed.'],
    ['ray','Sir had better be.'],
    ['tailor','And sir is the second gentleman today to be so particular about this suit. A policeman came to ask what color it was.'],
    ['ray','See? They know who I am at the police!'],
    ['ray','It\'s ten to six. Don\'t wait up.'],
    ['bonnie','Clyde. She\'s a newspaperwoman. Would she spell "interview" with the E first?',{any:'She\'s a newspaperwoman. Would she spell "interview" with the E first?',bonnie:'{other}. She\'s a newspaperwoman. Would she spell "interview" with the E first?',blanche:'"Interview" has the I first. I\'d have thought that a newspaper would know.',st_clair:'I\'ve had letters from that paper. Miss Reeves doesn\'t spell "interview" with the E first.'}],
   ],{with:'tailor'}),
   { type:'goto', at:'dallas_paper', radius:9, onFoot:true, checkpoint:true, timeLimit:300, objective:'Ask Opal Reeves at the Dallas Dispatch if she wrote that letter',
     spawn:[who('opal',inside('dallas_paper',2,-4),'work')] },
   talk([
    ['opal','I never answered him, because I never got him. My post has come already opened since the spring. Captain Teller has a cousin in the sorting room.'],
    ['clyde','Then who\'s in the third row?',{any:true,nelson:'Then who\'s in the third row?'}],
    ['opal','I should think everybody is in the third row. And the fourth, and the lobby.'],
    ['opal','Go. No, wait. If you do get him out, bring him here. I\'d like to know what was in that letter. Nobody ever writes to me to confess to more.'],
   ],{with:'opal'}),
   { type:'interact', key:'plain_0', prompt:'"Peppermint, sir?"', hold:1.5, checkpoint:true, objective:"Three of Teller's men are in the lobby, pretending to read programs. The usher's tray is on the counter, and his cap. Go down the aisle selling peppermints, and up the little stair at the end of it",
     spawn:[ped('plain','deputy','Man reading a program',near('dallas_theatre',4,2),'wander',{count:3,spread:7,weapon:'revolver',faction:'police'}),
      ped('ray','raymond','Raymond Hamilton',inside('dallas_theatre',0,3),'sit',{faction:'gang',essential:true}),ped('alvin','man_town','Alvin Stubb',roof('dallas_theatre',3,-7),'work',{essential:true})], say:[['plain_0','How much?'],['bonnie','Five cents. Your program\'s upside down.',{any:true}],['plain_0','...Thanks.'],['plain_1','Give me two. Is he in there?'],['bonnie','Who, sir?',{any:true}],['plain_1','Nobody.']] },
   talk([
    ['alvin','You cannot be in here. The film is nitrate. If you smoke, we all go to heaven.'],
    ['bonnie','What\'s your name?',{any:true,floyd:'What do they call you, son?'}],
    ['alvin','Alvin Stubb. Nobody asks. I tear the tickets, and I run the second reel. Are you here for the gentleman in the third row? He tipped me a dollar. He said, "Remember this face."'],
    ['clyde','Half the police in Dallas are remembering it right now.',{any:true,dillinger:'Half the cops in Dallas are remembering it right now.'}],
    ['alvin','Twelve. I counted. One came in on a child\'s ticket.'],
    ['alvin','I have been in this box nine years. I can stop the picture. I can ring the fire bell. And I am just about his size, if that is any use to anybody.'],
   ],{with:'alvin'}),
   { type:'choice', prompt:'Raymond has crossed his legs so the lobby can see the trousers. How does he leave?', options:[
     {id:'alvin',text:'In the dark, swap coats. Let Alvin stroll out by the front in chalk stripe.',goto:'swap',effects:{flags:{gang_alvin_suit:true},sympathy:1}},
     {id:'bell',text:'Ring the fire bell, and take him out in a crowd of four hundred.',goto:'bell',effects:{sympathy:-1}} ]},
   label('swap'),
   { type:'interact', at:roof('dallas_theatre',3,-7), prompt:'Stop the projector', hold:2, checkpoint:true, objective:'Put the house in the dark',
     say:[['ray','Not the suit.'],['bonnie','The suit, Ray.',{any:true,ma_barker:'The suit, Raymond. Arms up.'}],['alvin','It fits me! Oh, it hangs beautifully. How do you walk, sir?'],['ray','Like I\'m late, and it\'s your fault.']] },
   { type:'photograph', key:'plain_0', checkpoint:true, objective:"From the stage door you can see the street. Alvin is being arrested, by three men, in the chalk stripe, and he is magnificent. Raymond will want to see this",
     say:[['alvin','(Across the street.) You\'ll never hold ME! Mind the lapel.'],['ray','He\'s doing my chin. Is that what I do with my chin?']] },
   jump('car'),
   label('bell'),
   { type:'interact', at:inside('dallas_theatre',4,5), prompt:'Pull the fire bell', hold:1, checkpoint:true, heat:2, objective:'Ring the fire bell',
     say:[['ray','They\'re running! They heard I was in here!'],['clyde','They think it\'s on fire, Ray.',{any:true,nelson:'They think it\'s on FIRE, dummy! Move!'}]] },
   label('car'),
   { type:'enter', vehicle:'coupe', music:'chase', heat:1.5, objective:'Get Raymond to the coupe round the corner', spawn:[car('coupe','ford_model_a','dallas_theatre',40,{color:'#2c3a2e'})] },
   { type:'escape', heatBelow:1, checkpoint:true, objective:"Lose Captain Teller's men" },
   { type:'escort', key:'ray', at:'dallas_paper', checkpoint:true, objective:'Bring Raymond to Opal Reeves for the real thing' },
   talk([
    ['opal','Mr. Hamilton. Sit. What is it you want people to do when you come into a room?'],
    ['ray','...Stand up, I guess.'],
    ['opal','Why?'],
    ['ray','You ever go to school in somebody else\'s coat? It had my sister\'s name in the collar. I\'d sit on it so nobody saw. That\'s all. That\'s a stupid thing to put in a newspaper.'],
    ['opal','It\'s the only thing you have said that I\'ve written down.'],
   ],{with:'opal'}),
   { type:'choice', prompt:'Opal has room for one picture or one story. The deadline is seven.', options:[
     {id:'name',text:'Print the name and the face. He asked for it.',goto:'name',effects:{flags:{gang_ray_named:true},heat:1}},
     {id:'coat',text:'Print the overcoat, and leave the name off.',goto:'coat',effects:{flags:{gang_ray_coat:true},sympathy:5}} ]},
   label('name'),
   { type:'photograph', key:'ray', objective:"Take Raymond's portrait for the front page" },
   talk([['opal','There. By morning every barber in Texas will have you on the mirror.'],['ray','Which side did you get?'],['clyde','The outside, Ray.',{any:true,dillinger:'The outside, Ray. It\'s the only side they\'ve got a screen for.'}]],{with:'opal'}),
   jump('end'),
   label('coat'),
   talk([['ray','"A boy in West Dallas had school on Thursdays." She doesn\'t say it\'s me.'],['bonnie','You\'ll know it is.',{any:true,blanche:'You\'ll know it\'s you.'}],['ray','That\'s the whole trouble, Bonnie. I already knew.',{any:'That\'s the whole trouble, {other}. I already knew.'}]],{with:'ray'}),
   label('end'),
   { type:'goto', at:'wd_camp', radius:18, objective:'Go back to the Trinity River Camp',
     say:[['ray','You know what I liked? She asked me why. Nobody ever asked me why.'],['clyde','What did you tell her?',{any:true}],['ray','You were standing right there.'],['clyde','I was watching the door, Ray. One of us has to.',{any:'Somebody has to watch the door, Ray.',clyde:'I was watching the door, Ray. One of us has to.',nelson:'I was watching the door. You think doors watch themselves?'}]] },
  ],
  rewards:{money:45,sympathy:2,fame:4,items:{cigar:2},unlock:{flags:{loyal_raymond:true,gang_met_opal:true}}},
  medals:[unseen,clean,quick(14)],
  news:{headline:'PICTURE HALTED AT PALACE; TWELVE POLICE REQUEST REFUND',body:'The six o\'clock showing at the Palace broke off in the second reel on Tuesday. Capt. Roy Teller states that no arrest was made because none was intended. The management regrets that a child\'s ticket is not valid for a detective.'},
  epilogue:'In a drawer at the Dispatch there is a letter of nine pages, confessing to four robberies he had nothing to do with.' },

// 2 -------------------------------------------------------------------------------------------------------------- W.D., JANUARY 1933
{ id:'sm_gang_wd_nickel', title:'A Nickel a Month', kind:'side', theme:'gang', chapter:2, date:'Deep Ellum, January 1933',
  giver:giver('moses','dallas_barber'),
  requires:{flags:{gang_wd_jones:true},afterDay:305,beforeDay:540,heatMax:2},
  blurb:"W.D. went down the pawnbroker's coal chute at closing time and has not come up. A policeman is drinking coffee on top of him.",
  setup:{hour:20,weather:'cloudy'},
  stages:[
   talk([
    ['moses','Take the chair, Mr. Barrow. I will not shave you, I only want you facing the window. You see Mr. Adler\'s shop?',{any:'Take the chair, {name}. I will not shave you, I only want you facing the window. You see Mr. Adler\'s shop?',bonnie:'Come in, Miss Parker. It is an odd place for a lady, but I want you facing the window. You see Mr. Adler\'s shop?'}],
    ['clyde','I see a light on.',{any:true,nelson:'There\'s a light on. So?'}],
    ['moses','That light is Sergeant Dunning. Tuesdays he takes his coffee with Sol. Now, at six o\'clock a boy about as wide as a broom went down the coal chute round the back. Big ears. He called me sir.'],
    ['bonnie','W.D.',{any:true}],
    ['moses','I have been sweeping this same floor for two hours so I could watch that alley. I am a barber. I hear things. I would prefer not to hear a shot.'],
   ],{with:'moses',spawn:[who('moses',inside('dallas_barber',2,-2),'work'),who('sol',inside('dallas_pawn',2,-4),'sit'),who('dunning',inside('dallas_pawn',-2,2),'sit',{weapon:'revolver',faction:'police'})]}),
  { type:'choice', prompt:'Sol Adler, a sergeant and a coffee pot are sitting on top of W.D. How do you get to him?', options:[
    {id:'hatch',text:'By the alley and the coal hatch, the way he went',goto:'hatch'},
    {id:'shop',text:'By the front door, with something to pawn and an honest face',goto:'shop'} ]},
  label('hatch'),
   { type:'sneak', at:near('dallas_pawn',4,-14), detectors:['dunning','sol','beat'], checkpoint:true, objective:"Reach the coal hatch in the alley behind Sol Adler's pawn shop",
     spawn:[ped('beat','deputy','Beat patrolman',near('dallas_pawn',-8,-14),'wander',{weapon:'revolver',faction:'police'})],
     say:[['moses','Mind the third ash can. It talks.']] },
   { type:'minigame', game:'lockpick', opts:{difficulty:2,at:near('dallas_pawn',4,-14)}, objective:'Pick the padlock on the coal hatch, quietly' },
  jump('below'),
  label('shop'),
  { type:'goto', at:'dallas_pawn', radius:6, onFoot:true, checkpoint:true, objective:"Go in at the front of Sol Adler's shop, and be a customer",
    spawn:[ped('beat','deputy','Beat patrolman',near('dallas_pawn',-8,-14),'wander',{weapon:'revolver',faction:'police'})] },
  talk(L(`sol: We are closed. What have you got?
clyde: A watch. It was my uncle's.
> any
> dillinger: A watch. A fellow gave it to me. He didn't know he did.
sol: This is a very bad watch. Your uncle should be ashamed. Walt, don't look at my board, I know where the pieces are.
> any: This is a very bad watch. Somebody ought to be ashamed. Walt, don't look at my board, I know where the pieces are.
dunning: I was looking at the customer.
sol: He is a strong young man, and my stove is going out. You. The coal is in the cellar, the stairs are there. Take your time. It is very dark, and I would not want anybody to be frightened.
> any: And my stove is going out. You look strong. The coal is in the cellar, the stairs are there. Take your time. It is very dark, and I would not want anybody to be frightened.`),{with:'sol'}),
  label('below'),
   { type:'goto', at:cellar('dallas_pawn',0,3), radius:5, onFoot:true, stealth:true, objective:'Climb down into the cellar',
     spawn:[ped('wd_jones','wd_jones','W.D. Jones',cellar('dallas_pawn',-2,-2),'cower',{faction:'gang',essential:true})] },
   talk([
    ['wd_jones','Don\'t be sore. I was only going to be a minute.'],
    ['clyde','You\'re sixteen years old and you smell like a furnace. What did you take?',{any:true,ma_barker:'Look at the state of you. Sixteen years old, and you smell like a furnace. What did you take?'}],
    ['wd_jones','Nothing. I can\'t find it. My daddy\'s watch. When we come in off the farm we lived under the viaduct, all of us, no tent even. The fever got him there. Mama hocked the watch for the box to put him in.'],
    ['wd_jones','I was seven. Mr. Adler said it was a good watch. I remember he said it like he was sorry.'],
    ['bonnie','That\'s nine years, honey. He\'ll have sold it.',{any:'That\'s nine years. He\'ll have sold it.',ma_barker:'That\'s nine years, honey. He\'ll have sold it.'}],
    ['wd_jones','I know it. I just wanted to see it wasn\'t here.'],
   ],{with:'wd_jones'}),
   { type:'interact', at:cellar('dallas_pawn',3,-3), prompt:"Look up Jones in Sol's ledger", hold:3, checkpoint:true, objective:"Search the shelves for Sol's old ledgers" },
  talk([
    ['bonnie','"December, 1923. Jones, Mrs. One silver watch, not running. Loan, six dollars."',{any:true,st_clair:'Here. "December, 1923. Jones, Mrs. One silver watch, not running. Loan, six dollars." He writes a fair hand.'}],
    ['bonnie','"January. Five cents. February. Five cents." Oh, Clyde. It goes on. There\'s one every month.',{any:'"January. Five cents. February. Five cents." It goes on. There\'s one every month.',bonnie:'"January. Five cents. February. Five cents." Oh, {other}. It goes on. There\'s one every month.',st_clair:'"January. Five cents. February. Five cents." It goes on down the page. One every month. I took pennies off people for ten years. I never saw a column like that.'}],
    ['clyde','How many?',{any:true,floyd:'How many of them is there?',if:{party:2}}],
   ['bonnie','A hundred and seven. She\'s been walking across that viaduct for nine years with a nickel in her glove.',{any:true}],
    ['wd_jones','She told me she went to see a lady about sewing.'],
  ],{with:'wd_jones'}),
  { type:'survive', seconds:44, checkpoint:true, music:null, weather:'rain', objective:'The shop bell. Somebody has come in, over your heads. Keep still, and keep W.D. still', failIf:[{distance:{key:'wd_jones',m:9}}],
    spawn:[ped('mama','woman_town','Mrs. Jones',inside('dallas_pawn',0,0),'idle',{essential:true})],
    say:L(`sol: Mrs. Jones! In this rain. The month has four Tuesdays, you could pick a dry one.
mama: I said the last Tuesday, Mr. Adler.
wd_jones: (Whispers.) That's Mama. That's my mama up there.
sol: Sit. Get warm. Walt will move his feet.
mama: I will stand, thank you. I am wet, and it is a clean chair. There.
sol: Five cents. A hundred and eight.
mama: I can count, Mr. Adler. It gets lighter to carry, every time. Good night to you both.`) },
  { type:'sneak', at:cellar('dallas_pawn',-4,4), radius:2.5, detectors:['dunning'], timeLimit:24, checkpoint:true, music:'tension', objective:'The sergeant is coming down for the coal. Get W.D. behind the heap', failIf:[{detected:true}], onFail:{flags:{gang_dunning_cat:true}},
    spawn:[who('dunning',cellar('dallas_pawn',4,-1),'wander',{weapon:'revolver',faction:'police'})],
    say:[['dunning','(On the stairs.) That lady has no soles on her shoes, Sol. I could hear it.']] },
  jump('cat','gang_dunning_cat'),
  jump('ours'),
  label('cat'),
  talk(L(`dunning: ...
sol: (From above.) Walt? Did you find the coal?
dunning: I found a cat, Sol.
sol: I have no cat.
dunning: Then I did not find one.
dunning: Son. That was four miles, there and back, with a nickel. I would think about that, if I were a cat.`),{with:'dunning',spawn:[who('dunning',cellar('dallas_pawn',1,1),'idle',{weapon:'revolver',faction:'civilian'})]}),
  label('ours'),
  talk([
   ['bonnie','She owes him sixty cents. And the watch is right here behind the book, wrapped up. He has it running.',{any:true,st_clair:'She owes him sixty cents. And here\'s the watch behind the book, wrapped in flannel. He\'s had it mended.'}],
  ],{with:'wd_jones',spawn:[who('dunning',inside('dallas_pawn',-2,2),'sit',{weapon:'revolver',faction:'police'})]}),
   { type:'choice', prompt:'Twelve nickels are left to pay. Upstairs, the sergeant has gone back to his coffee.', options:[
     {id:'leave',text:'Put sixty cents in the ledger and leave the watch for his mother to collect.',goto:'leave',effects:{flags:{gang_wd_paid:true},money:-1,sympathy:4}},
     {id:'front',text:'Send W.D. up the stairs to pay it himself, like a customer.',goto:'front',effects:{flags:{gang_wd_paid:true},money:-1,sympathy:4}},
     {id:'take',text:'It is his father\'s watch. Take it and go.',goto:'take',effects:{flags:{gang_wd_took:true},sympathy:-2}} ]},

   label('leave'),
   { type:'sneak', at:near('dallas_pawn',-26,2), detectors:['dunning','sol','beat'], checkpoint:true, objective:'Get W.D. back up the coal chute unseen', failIf:dies('wd_jones'),
     say:[['wd_jones','I wrote "paid in full" for her. I hope I spelled it right.']] },
   jump('drain'),

   label('front'),
   { type:'interact', key:'sol', prompt:'Go up and stand beside W.D. at the counter', hold:1, checkpoint:true, objective:'Climb the cellar stairs into the shop' },
   talk([
    ['sol','We are closed. Also, I have only the one staircase, and nobody went down it.'],
    ['wd_jones','I come to pay on a watch, sir. Jones. Sixty cents.'],
    ['sol','Jones. You have her chin. She went out by that door two minutes ago. You know, five years ago I told her, take it, Mrs. Jones, enough. She would not speak to me for a month. She said it was a debt, not a favor.'],
    ['dunning','Evening, Mr. Barrow. I thought that was your hat.',{any:'Evening, {name}. I thought that was your hat.'}],
    ['clyde','Sergeant.',{any:true,dillinger:'Sergeant. Nice night for it.'}],
    ['dunning','I am off duty and I have half a cup of coffee. I am a slow drinker. I would say four minutes. After that I will notice I am a policeman.'],
    ['sol','Walt, have a cookie. Make it five.'],
   ],{with:'sol'}),
   { type:'goto', at:'dallas_market', radius:30, timeLimit:240, checkpoint:true, onDone:{heat:.5}, objective:'Be out of Deep Ellum before the sergeant finishes his coffee', failIf:dies('wd_jones') },
   jump('drain'),

   label('take'),
   { type:'lose', key:'beat', distance:90, checkpoint:true, heat:1, music:'chase', objective:'The hatch slammed. Shake off the patrolman', failIf:dies('wd_jones'),
     say:[['wd_jones','It\'s ticking, Mr. Clyde. I can feel it ticking.',{any:'It\'s ticking, {name}. I can feel it ticking.'}]] },

  label('drain'),
  { type:'escort', key:'wd_jones', at:onRoad('barrow_station',40,3), checkpoint:true, music:null, objective:'W.D. wants to catch up with her. She will be over the viaduct by now', failIf:dies('wd_jones'),
     say:[['wd_jones','You reckon a man can be from under a bridge?'],['bonnie','A man can be from anywhere. It\'s where he gets to.',{any:true,floyd:'You can be from anyplace, son. I\'m from a ditch in Georgia, if you go back.'}],['wd_jones','We haven\'t got to anywhere yet.'],['clyde','Watch your feet, Deacon.',{any:true}]] },
  { type:'follow', key:'mama', path:[onRoad('barrow_station',-30,4),near('wd_camp',24,14),near('wd_camp',6,-5)], min:6, max:48, checkpoint:true, weather:'rain', objective:'She will not take a ride from anybody. Walk behind her, the way she has walked it for nine years', onFail:{flags:{gang_mama_heard:true}},
    spawn:[tail('mama','woman_town','Mrs. Jones','barrow_station',14,{essential:true})],
    say:L(`wd_jones: She told me she got a ride.
clyde: How far is it?
> any
wd_jones: Two miles there. I never thought about the back.
bonnie: Four miles, a hundred and eight times. That's Oklahoma City and back, W.D. On foot.
> any
wd_jones: For a watch that don't run.
clyde: It runs now.
> any
wd_jones: I keep going to carry something for her. She isn't carrying anything.`) },
  jump('heard','gang_mama_heard'),
  jump('lamp'),
  label('heard'),
  talk(L(`mama: I can hear you, W.D. You drag the left one. You have since you were three.
mama: Come up here and walk beside me like a person. Your friends may come too. They walk like people who owe money.`),{with:'mama'}),
  { type:'escort', key:'mama', at:near('wd_camp',6,-5), objective:'Walk her home' },
  label('lamp'),
  jump('mama_took','gang_wd_took'),
   talk([
    ['mama','Mr. Adler\'s boy ran past me on the bridge. He says come Friday and bring no nickel. What did you do, W.D.?'],
    ['wd_jones','Nothing, Mama. Somebody paid it.'],
    ['mama','Then somebody has robbed me of the last twelve. I had wanted to put them down myself.'],
    ['mama','Come here. You have coal to the ears. You can wear it Sundays. You wind it at night and you do not overwind it.'],
   ],{with:'mama'}),
   jump('end'),
   label('mama_took'),
   talk([
    ['wd_jones','I got it, Mama. I got Daddy\'s watch.'],
    ['mama','That is not ours yet. There is sixty cents on that.'],
    ['wd_jones','It doesn\'t matter now.'],
    ['mama','I crossed that bridge a hundred and eight times so it would matter.'],
    ['mama','Put it on the crate. I will take it back Friday, and I will tell Mr. Adler my son is sorry. You can decide by then if he is.'],
   ],{with:'mama'}),
   label('end'),
  ],
  rewards:{money:20,sympathy:3,fame:1,items:{lockpick:1,coffee:1},unlock:{flags:{loyal_wd_jones:true,gang_moses_knows:true}}},
  medals:[unseen,clean,quick(12)],
  epilogue:'Sol Adler closed the page and ruled a line under it. He left the next page blank for a day, out of respect.' },

// 3 -------------------------------------------------------------------------------------------------------------- W.D., SPRING 1933
{ id:'sm_gang_wd_thursday', title:'Thursday', kind:'side', theme:'gang', chapter:3, date:'Joplin, first week of April 1933',
  giver:{name:'W.D. Jones',preset:'wd_jones',location:'joplin_hideout'},
  requires:{missions:['st_13_full_pardon'],flags:{st_joplin:false},afterDay:386,beforeDay:408,heatMax:2},
  blurb:'W.D. has carried a note in his shoe for four days. He would like somebody to say what it says, without making a thing of it.',
  setup:{hour:19,weather:'rain',companions:['wd_jones']},
  stages:[
   talk([
    ['wd_jones','Miss Bonnie? If a fella had a letter, and he had lost his glasses...',{any:'Say, if a fella had a letter, and he had lost his glasses...',bonnie:'Miss Bonnie? If a fella had a letter, and he had lost his glasses...'}],
    ['bonnie','You don\'t wear glasses, W.D.',{any:true}],
    ['wd_jones','No, ma\'am. That\'s how lost they are.',{any:'No, {sir|ma\'am}. That\'s how lost they are.'}],
    ['bonnie','Oh, honey. Give it here. "They know about the garage. They are coming for you Thursday. Do not use the telephone. Burn this."',{any:'Give it here. "They know about the garage. They are coming for you Thursday. Do not use the telephone. Burn this."',blanche:'Oh, honey. Give it to me. "They know about the garage. They are coming for you Thursday. Do not use the telephone. Burn this."',ma_barker:'Give it here, and stand up straight. "They know about the garage. They are coming for you Thursday. Do not use the telephone. Burn this."'}],
    ['clyde','When did you get that?',{any:true,nelson:'When\'d you get this? WHEN?'}],
    ['wd_jones','Saturday. It come under the door. I figured it was the milk.'],
    ['clyde','Son, this is Wednesday.',{any:true,nelson:'Kid. It\'s WEDNESDAY.'}],
   ],{with:'wd_jones'}),
   { type:'interact', at:near('joplin_hideout',2,3), prompt:'Hold the note up to the street lamp', hold:2, checkpoint:true, objective:'Look at the note under the lamp',
     say:[['bonnie','It\'s on the back of a druggist\'s blank. "H. Finch, Main Street." And smell it. Cough drops.',{any:true,blanche:'It\'s on the back of a druggist\'s blank. "H. Finch, Main Street." And it smells of horehound. I\'ve had a week of that smell.'}]] },
   { type:'goto', at:'platte_doctor', radius:8, onFoot:true, checkpoint:true, objective:'Show the paper to Doc Finch at Main Street Drugs',
     spawn:[who('finch',inside('platte_doctor',2,-3),'work')],
     say:[['wd_jones','I can write my name. And "Ford." I got as far as F with everything.']] },
   talk([
    ['finch','That\'s one of mine. Horehound and codeine, for a throat. I have one patient who ruins her throat for a living, and she sits up all night at the telephone exchange, over the depot.'],
    ['finch','Josie Kemp. She hears this whole town talk in its sleep. I hope you\'re not about to make me sorry I said so.'],
   ],{with:'finch'}),
   { type:'dialogue', with:'super', checkpoint:true, objective:'There is a supervisor at the foot of the stairs to the exchange. W.D. says to leave her to him', spawn:[ped('super','woman_town','Mrs. Hatch, supervisor',near('joplin_station',5,2),'wander'),ped('josie','woman_town','Josie Kemp',inside('joplin_station',4,-7),'work',{essential:true,resident:'josie_kemp'})], lines:[
     ['super','No visitors on the exchange.'],['wd_jones','No, ma\'am. I\'ve come about the mouse.'],['super','What mouse?'],['wd_jones','There\'s always a mouse, ma\'am. It\'s when there\'s two you\'ve got to... don\'t move your foot.'],['super','(From the top of a chair.) Go up! Go UP! Take your time!']] },
   talk([
    ['josie','Number please. Thank you. Number please. You took your time! Number please. I wrote it as plain as I could.'],
    ['wd_jones','It was plain. It was me that wasn\'t.'],
    ['josie','Three times a man rings the sheriff of the next county, and he says, "Chief Maddox here, I want six deputies for a private matter." Only I\'ve put through Orrin Maddox for four years, and he says "anyways." This man never says anyways.'],
    ['bonnie','Then it\'s not the police.',{any:true}],
    ['josie','It\'s somebody being the police. Line nine. It\'s supposed to be dead. Hush, it\'s lit. Take the earpiece.'],
   ],{with:'josie'}),
   { type:'wait', seconds:16, checkpoint:true, objective:'Listen in on line nine',
     say:[['Voice on line nine','Not Thursday. Tonight. Six men, and I have badges for all of them. Eighteen hundred dollars, and I don\'t split it with a police force.'],['Voice on line nine','There\'s a girl on this board who breathes. Two of you go round to the depot and stop her.'],['josie','...I don\'t breathe that loud.']] },
   { type:'defend', key:'josie', seconds:40, checkpoint:true, music:'shootout', objective:'Two men are on the stairs. Keep them off Josie', failIf:dies('josie'),
     waves:[{delay:3,spawn:[ped('stair','gangster','Man with a borrowed badge',near('joplin_station',-4,2),'hostile',{count:2,spread:3,weapon:'bat',faction:'criminal'})]}],
     say:[['josie','Joplin exchange, I shall have to call you back.']] },
   { type:'goto', at:near('commerce_mine',-20,-14), radius:7, onFoot:true, checkpoint:true, objective:'Line nine ends at the old mine office. Two men with tin badges are pitching pennies against the wall of it, and arguing. Go and see who is on the telephone', spawn:[ped('badge','gangster','Man with a borrowed badge',near('commerce_mine',-6,-4),'guard',{count:2,spread:12,weapon:'shotgun',faction:'criminal'}),ped('slocum','drifter','Vern Slocum',near('commerce_mine',-24,-18),'idle',{weapon:'rifle',faction:'criminal',essential:true})] },
   { type:'photograph', key:'slocum', objective:"Get a picture of the man on the lineman's telephone",
     say:[['clyde','I know that hat. Vern Slocum. He sells people. He sold a cousin once.',{any:true,st_clair:'Vern Slocum. He sells people. He tried to sell me one once, and I asked to see her first.'}],['wd_jones','There\'s a plan of our house on that wall. He\'s got my bed on it.']] },
   { type:'choice', prompt:'Slocum has six men, six tin badges and tonight. You have an hour, and Josie on the exchange.', options:[
     {id:'law',text:'Have Josie put you through to the real Chief Maddox.',goto:'law',effects:{flags:{gang_slocum_jailed:true},sympathy:2,opinions:{orrin_maddox:4}}},
     {id:'mine',text:'Lead them into the Number Four tunnel, and shut the door behind them.',goto:'mine',effects:{flags:{gang_mine_open:true}}} ]},

   label('law'),
   { type:'interact', key:'josie', prompt:'Ring the Joplin police', hold:3, checkpoint:true, objective:'Go back to Josie at the exchange' },
   talk([
    ['Chief Orrin Maddox','Maddox. Who\'s this?'],
    ['clyde','A citizen. There are seven men on their way to a garage on the south side, and they\'re all you.',{any:true,dillinger:'Just a citizen, Chief. There\'s seven fellows on their way to a garage on the south side, and they\'re all you.',kelly:'I\'d rather not say, and you don\'t know what that costs me. There are seven men on their way to a garage on the south side, and they\'re all you.'}],
    ['Chief Orrin Maddox','Come again?'],
    ['clyde','They have your badge on. One of them has your voice.',{any:true}],
    ['Chief Orrin Maddox','Well, I\'ll be. Anyways, whose garage?'],
    ['clyde','That\'s a very good question, Chief, and I\'d sooner you didn\'t think about it.',{any:true,dillinger:'Now, that\'s a good question, Chief. I\'d leave it alone if I were you.'}],
   ],{with:'josie'}),
   { type:'survive', seconds:40, checkpoint:true, music:'tension', objective:"Lamps out. Keep still at the garage apartment while Maddox collects Slocum's men",
     say:[['wd_jones','Mr. Clyde? There\'s police fighting police in the yard.',{any:'Say. There\'s police fighting police in the yard.',clyde:'Mr. Clyde? There\'s police fighting police in the yard.'}],['clyde','Don\'t laugh. Bite your sleeve.',{any:true,ma_barker:'Don\'t you laugh. Bite on this.'}]] },
   jump('school'),

   label('mine'),
   { type:'collect', keys:['stick'], checkpoint:true, objective:'Take a stick from the powder box by the mine office', spawn:[{key:'stick',type:'pickup',item:'dynamite',at:near('commerce_mine',22,-20),label:'Stick of mine dynamite'}] },
   { type:'goto', at:mine('commerce_mine',0,14), radius:6, onFoot:true, heat:0, objective:'Whistle, and run into the tunnel',
     say:[['clyde','VERN! You\'ve got my bed in the wrong corner!',{any:'VERN! You\'ve got the beds in the wrong corner!',nelson:'VERN! HEY, VERN! You can\'t draw!'}],['Vern Slocum','That\'s him! That\'s eighteen hundred dollars, on foot!']] },
   { type:'plant', item:'dynamite', at:mine('commerce_mine',0,40), fuse:12, checkpoint:true, objective:'Set the charge at the props, and keep running for the far end' },
   { type:'goto', at:mine('commerce_mine',0,72), radius:8, timeLimit:14, objective:'Get out on the far side of the hill' },
   talk([
    ['wd_jones','Are they dead?'],
    ['clyde','Listen.',{any:true}],
    ['Vern Slocum','BARROW! IT IS DARK IN HERE!',{any:'HEY! IT IS DARK IN HERE!'}],
    ['clyde','There\'s air, and there\'s a day shift at six. They can explain the badges to it.',{any:true,floyd:'They got air, and there\'s a day shift at six. I\'d like to hear them tell it to miners.'}],
    ['wd_jones','We just walked clean through a hill.'],
   ],{with:'wd_jones'}),

   label('school'),
   { type:'escort', key:'josie', at:'joplin_hideout', checkpoint:true, objective:'Josie cannot go back to the exchange. Bring her to the apartment until the morning train', failIf:dies('josie') },
   talk([
    ['josie','Four years. I never once told anybody anything. And then I saw him carrying the milk up for the lady downstairs, and I thought, somebody ought to ring that boy.'],
    ['wd_jones','I\'m sorry about your job.'],
    ['josie','They have telephones in Kansas City. Why did you not answer? I put it right under your door.'],
    ['wd_jones','I can read some. I can read "Ford."'],
    ['josie','Scoot over. This is a B. It comes in "burn this." It\'s a good word to start on.'],
    ['bonnie','Clyde. Come away from the door. Let them be.',{any:'Come away from the door. Let them be.',bonnie:'{other}. Come away from the door. Let them be.',ma_barker:'Come away from that door, and leave them be. That\'s the first lesson that boy\'s sat still for.'}],
   ],{with:'josie'}),
  ],
  rewards:{money:40,sympathy:3,fame:2,items:{wire_cutters:1,coffee:1},unlock:{flags:{loyal_wd_jones:true,gang_josie_safe:true,gang_met_slocum:true}}},
  medals:[unseen,clean,quick(17)],
  news:{headline:'LINE NINE WAS NOT DEAD, COMPANY ADMITS',body:'The telephone company at Joplin has discovered a lineman\'s set wired into the old mine office, and six tin badges beside it. Chief Orrin Maddox says that he rang nobody. Anyways, he adds, he would have remembered.'},
  epilogue:'The real police came to the garage apartment on 13 April 1933. It was a Thursday. Nobody rang.' },

// 4 -------------------------------------------------------------------------------------------------------------- BUCK, MARCH 1933
{ id:'sm_gang_buck_honest', title:'Honest Work', kind:'side', theme:'gang', chapter:3, date:'Joplin, late March 1933',
  giver:{name:'Buck Barrow',preset:'buck',location:'joplin_hideout'},
  requires:{missions:['st_13_full_pardon'],flags:{st_joplin:false},afterDay:386,beforeDay:408,heatMax:1},
  blurb:'Six days out of prison, Buck has bought his first legal automobile. It belongs to the chief of police.',
  setup:{hour:21,companions:['buck']},
  stages:[
   talk([
    ['buck','Come look. Ninety dollars, and here\'s the bill of sale. Signed, dated. I even read it.'],
    ['clyde','You bought a car.',{any:true,nelson:'You BOUGHT a car?'}],
    ['buck','Bought! Walked up, paid, shook hands. You know what that feels like? The fella said, "Thank you, sir." I like to have wept.'],
    ['bonnie','Buck, it\'s a lovely car. Why is there a siren under the hood?',{any:true,nelson:'Buck. Look at me. Why\'s there a siren under the hood?'}],
    ['buck','A what?'],
   ],{with:'buck',spawn:[car('maddox_car','plymouth','joplin_hideout',12,{color:'#1c2430',locked:false})]}),
   { type:'interact', at:{spawn:'maddox_car'}, prompt:'Look in the glove box', hold:2, checkpoint:true, objective:'Search the Plymouth' },
   talk([
    ['clyde','One pair of handcuffs. One box of cough drops. One letter to Chief Orrin Maddox from his sister.',{any:true,kelly:'One pair of handcuffs. One box of cough drops. One letter to Chief Orrin Maddox from his sister. Oh, no. Oh, she\'s coming to stay.'}],
    ['buck','No.'],
    ['bonnie','Who sold it to you?',{any:true,st_clair:'Who was the vendor?'}],
    ['buck','Royal Crabb, in back of the House of Lords. He said it was his aunt\'s. He said she only drove it Sundays!'],
    ['clyde','Leave it in a ditch. I\'ll steal you another one.',{any:'Leave it in a ditch. Somebody will steal you another one.',nelson:'Dump it. I\'ll get you another one. I\'ll get you two. What color?'}],
    ['buck','I promised Blanche. I put my hand on her Bible, Clyde. If that car is found in a ditch, then I\'m a car thief who paid ninety dollars. I\'m taking it back.',{any:'I promised Blanche. I put my hand on her Bible, {other}. If that car is found in a ditch, then I\'m a car thief who paid ninety dollars. I\'m taking it back.'}],
    ['bonnie','To the police station.',{any:true,dillinger:'You want to break INTO the police station. Well, I\'ve only done it the other way.',floyd:'To the police. With the police\'s car.'}],
    ['buck','He plays cards till eleven. Maybe he hasn\'t missed it yet.'],
   ],{with:'buck'}),
   { type:'enter', vehicle:'maddox_car', objective:"Get in the chief's car" },
   { type:'deliver', vehicle:'maddox_car', at:'commerce_garage', checkpoint:true, objective:'Crabb painted over the police shield. Take it to Commerce Motor Co. first', failIf:[{vehicleDestroyed:'maddox_car'},{heatAbove:2.5}],
     spawn:[ped('mechanic','worker','Night mechanic',inside('commerce_garage',2,-2),'work',{essential:true})],
     say:[['buck','I walked back in, you know. Christmas before last. I had been out near two years and she looked at me across the table, and I drove back to the prison and knocked on the gate.'],['clyde','I never understood it.',{any:'It never made much sense, from outside.',clyde:'I never understood it.',dillinger:'You knocked. On a prison. I\'m not saying a word. I\'m only going to think about it for the rest of my life.'}],['buck','The guard didn\'t either. He asked me what I had forgot.']] },
   { type:'interact', key:'mechanic', prompt:'Have the paint wiped off the door', hold:4, objective:'Speak to the mechanic',
     say:[['mechanic','Whoever did this used barn paint. You want I should fill the tank?'],['buck','Yes. And check the oil. I want it better than it was.']] },
   { type:'deliver', vehicle:'maddox_car', at:road('joplin_police',14,3), checkpoint:true, timeLimit:300, objective:'Put the car back in the yard beside the police station before eleven', failIf:[{vehicleDestroyed:'maddox_car'},{heatAbove:2.5}],
     spawn:[who('maddox',near('joplin_police',13,2),'sit',{weapon:'revolver',faction:'police'})],
     say:[['clyde','I\'ve broken out of better places than I have ever broken into.',{any:'There are easier places to break out of.',clyde:'I\'ve broken out of better places than I have ever broken into.',dillinger:'I\'ve broken out of better places than I ever broke into.'}]] },
   talk([
    ['maddox','Set the brake. She rolls.'],
    ['buck','Oh, Lord.'],
    ['maddox','I\'ve been sat on this step since nine o\'clock, thinking who I\'d shoot. Nineteen years I\'ve been a policeman. I\'ve had cars burned, I\'ve had cars sunk. I never once had one brought back washed.'],
    ['maddox','So before I do anything hasty, I believe I\'d like to hear it.'],
   ],{with:'maddox'}),
   { type:'choice', prompt:'Buck has his bill of sale in one hand and his hat in the other.', options:[
     {id:'truth',text:'Tell him all of it, Royal Crabb and the ninety dollars too.',goto:'truth',effects:{flags:{gang_maddox_square:true},sympathy:3}},
     {id:'found',text:'"We found it, Chief. Just doing our duty."',goto:'found',effects:{sympathy:0}},
     {id:'run',text:'Run.',goto:'run',effects:{heat:2,sympathy:-1}} ]},

   label('truth'),
   talk([
    ['maddox','Crabb. He sold my deputy a horse once that belonged to the fire department.'],
    ['maddox','I can\'t arrest him on the word of a man whose name I\'m taking care not to ask. But I could be looking the other way, if somebody was to bring me his keys.'],
    ['buck','You mean it? I\'d be helping the police?'],
    ['clyde','I\'m going to be sick.',{any:'Somebody hold on to something. He\'s helping the police.',clyde:'I\'m going to be sick.',nelson:'I\'m going to be sick.'}],
   ],{with:'maddox'}),
   { type:'chase', key:'crabb_car', distance:12, path:['joplin_saloon','joplin_station','commerce_garage','red_crown'], checkpoint:true, music:'chase', objective:'Run down Royal Crabb before he gets out of Joplin',
     spawn:[ped('crabb','gangster','Royal Crabb','joplin_saloon','drive',{essential:true}),car('crabb_car','buick_roadster','joplin_saloon',10,{driver:'crabb',color:'#6b2f22'}),car('spare','ford_v8_sedan','joplin_police',-14,{locked:false})], failIf:dies('crabb') },
   { type:'hold_up', key:'crabb', objective:'Get the ninety dollars and the keys', say:[['crabb','Fellas! Fellas. There\'s a perfectly good aunt.']], onDone:{money:90} },
   { type:'goto', at:'joplin_police', radius:12, objective:'Drop the keys with Chief Maddox' },
   talk([['maddox','Ninety dollars, a horse and a fire engine\'s worth of trouble. You boys have done me a turn. I\'ll remember it exactly once. Spend it carefully.',{any:'Ninety dollars, a horse and a fire engine\'s worth of trouble. You people have done me a turn. I\'ll remember it exactly once. Spend it carefully.'}],['buck','He shook my hand, Clyde. Did you see that?',{any:'He shook my hand. Did you see that?'}]],{with:'maddox'}),
   jump('home'),

   label('found'),
   talk([
    ['maddox','Found it. With the tank full.'],['buck','Yes, sir.'],['maddox','Then I thank you, citizen. Whoever sold it to you, I expect he\'s at the House of Lords right now, playing with your money.'],
   ],{with:'maddox'}),
   { type:'goto', at:'joplin_saloon', radius:8, checkpoint:true, objective:'Find Royal Crabb in the back room of the House of Lords',
     spawn:[who('ruby',inside('joplin_saloon',3,-4),'work'),ped('crabb2','gangster','Royal Crabb',inside('joplin_saloon',-3,-5),'sit',{essential:true})] },
   talk([['ruby','No guns over the felt, honey. If you want it back off him, you sit down and take it like a Christian.'],['crabb2','How is the automobile?']],{with:'ruby'}),
   { type:'minigame', game:'poker', opts:{stake:90,opponent:'crabb2'}, objective:"Win back Buck's ninety dollars", onDone:{money:90} },
   jump('home'),

   label('run'),
   { type:'enter', vehicle:'maddox_car', timeLimit:30, checkpoint:true, music:'chase', objective:'A car! Any car! The nearest one! ...Oh, no. It is that one', onFail:{heat:1}, say:[['buck','I brought it back! I BROUGHT IT BACK!'],['maddox','Then what in creation are you running for?'],['maddox','That\'s my CAR! He\'s doing it AGAIN!']] },
   { type:'deliver', vehicle:'maddox_car', at:road('joplin_station',10), timeLimit:150, checkpoint:true, objective:'Leave the chief\'s Plymouth somewhere he will find it. For the second time tonight. Buck would like to leave a note', failIf:[{vehicleDestroyed:'maddox_car'}], onFail:{heat:1},
     say:[['buck','"Dear Chief. Sorry again."'],['clyde','Don\'t SIGN it.',{any:true}],['buck','...I signed it.']] },

   label('home'),
   { type:'goto', at:'joplin_hideout', radius:12, checkpoint:true, objective:'Take Buck home to Blanche',
     spawn:[ped('blanche','blanche','Blanche Barrow',inside('joplin_hideout',3,2),'idle',{faction:'gang',essential:true})] },
   talk([
    ['blanche','It\'s past midnight. Where\'s this car I\'ve been hearing about?'],
    ['buck','I gave it back, baby. It wasn\'t ours.'],
    ['blanche','You gave it back.'],
    ['buck','I washed it first.'],
    ['blanche','Marvin Barrow, that\'s the stupidest thing you ever did, and I\'m going to tell people about it when I\'m eighty.'],
   ],{with:'blanche'}),
  ],
  rewards:{money:20,sympathy:3,fame:1,items:{tyre_kit:1,coffee:2},unlock:{flags:{loyal_buck:true}}},
  medals:[tidy,clean,quick(14)],
  news:{headline:"CHIEF'S AUTOMOBILE NEVER STOLEN, SAYS CHIEF",body:'Chief Orrin Maddox denies a report that his Plymouth was missing for nine hours on Tuesday. Asked why it had been polished, the Chief said that he did not see how that was a police matter.'},
  epilogue:'He kept the bill of sale. It was in his wallet that summer, folded small.' },

// 5 -------------------------------------------------------------------------------------------------------------- BLANCHE, LATE APRIL 1933
{ id:'sm_gang_blanche_snowball', title:'Snowball', kind:'side', theme:'gang', chapter:3, date:'After Joplin, late April 1933',
  giver:{name:'Blanche Barrow',preset:'blanche',location:'drive_diner'},
  requires:{missions:['st_16_thirteenth_of_april'],flags:{st_buck_wounded:false},afterDay:412,beforeDay:503,heatMax:2},
  blurb:'The papers say Blanche ran screaming from the shooting at Joplin. She was calling the dog.',
  setup:{hour:20,weather:'fog',companions:['blanche']},
  stages:[
   talk([
    ['blanche','Read that. "A hysterical woman fled down the hill." I wasn\'t hysterical. I was calling Snowball.'],
    ['bonnie','I know you were.',{any:true,ma_barker:'Of course you were. You don\'t leave a dog.'}],
    ['blanche','He doesn\'t like noise. The guns started and he went out between my feet, and I went after him, and everybody has made it a joke. Buck too. He does the voice.'],
    ['blanche','I left my good tablecloth in that apartment. I left my shoes. I don\'t want them. I want to know if he\'s alive.'],
    ['clyde','There will be police on that street, Blanche.',{any:true}],
    ['blanche','Then you can wait here with your coffee.'],
   ],{with:'blanche'}),
   { type:'goto', at:road('joplin_hideout',45), radius:12, checkpoint:true, objective:'Go back to the street below the Joplin garage apartment',
     spawn:[ped('post','deputy','Officer on watch',near('joplin_hideout',4,2),'guard',{weapon:'shotgun',faction:'police'}),ped('gawker','man_town','Sightseer',near('joplin_hideout',14,2),'wander',{count:2,spread:10})],
     say:[['blanche','They\'re selling the bullets. That man is selling bullets out of my kitchen wall at a dime apiece.']] },
   { type:'sneak', at:near('joplin_hideout',-19,-3), detectors:['post'], checkpoint:true, objective:'Slip round to the back step without being seen' },
   { type:'collect', keys:['red_collar'], objective:'Look around the back step', spawn:[{key:'red_collar',type:'pickup',item:'bandana',label:'A little red collar',at:near('joplin_hideout',-20,-4),quest:true}], say:[['blanche','It\'s not broken. Somebody unbuckled it. You don\'t unbuckle a dead dog.']] },
  { type:'interact', key:'gawker_0', prompt:'"How much for the tablecloth?"', hold:1, optional:true, timeLimit:60, objective:"One of the sightseers is selling Blanche's good tablecloth", onDone:{flags:{gang_tablecloth:true},money:-1}, onFail:{flags:{gang_no_tablecloth:true}},
    say:L(`gawker_0: One dollar, lady. Off the bandits' own table. See that? Genuine forty-five.
blanche: That's a cigarette. That's my husband, and a pair of eights. Give it here.`) },
  jump('maddox','gang_maddox_square'),
   { type:'sneak', at:inside('joplin_police',2,4), detectors:['desk','night'], checkpoint:true, objective:'Get into the evidence room at the Joplin Police Station',
     spawn:[ped('desk','deputy','Desk sergeant',inside('joplin_police',-3,-3),'sit',{weapon:'revolver',faction:'police'}),ped('night','deputy','Night officer',near('joplin_police',18,6),'wander',{weapon:'revolver',faction:'police'})] },
   { type:'interact', at:inside('joplin_police',3,5), prompt:'Read the evidence cards', hold:3, objective:'Find the card for the garage apartment',
     say:[['bonnie','"One guitar. Two rolls of film." Clyde, they have every picture we ever took. Never mind. Here. "Dog, white, small. Bites. Released to A. Pruitt, landlady."',{any:'"One guitar. Two rolls of film." They have every picture that was ever took of us. Never mind. Here. "Dog, white, small. Bites. Released to A. Pruitt, landlady."',bonnie:'"One guitar. Two rolls of film." They have every picture we ever took. Never mind. Here. "Dog, white, small. Bites. Released to A. Pruitt, landlady."'}],['blanche','He bit one! Good boy.']] },
   jump('ada'),
   label('maddox'),
   talk([
    ['maddox','I\'d know that Plymouth-stealing hat anywhere. Don\'t turn round. Officially, I\'m looking at the moon.'],
    ['blanche','Where\'s my dog?'],
    ['maddox','Ma\'am, two of my men are dead and you want the dog.'],
    ['blanche','I know they are. I hear it every night. I can\'t do one thing about them. I might do one thing about the dog.'],
    ['maddox','The landlady signed for him. She\'s boarding over the drugstore. That was the turn I owed your husband. There\'s not another one, not after this.'],
   ],{with:'maddox',checkpoint:true,objective:'Someone is on the back step',spawn:[who('maddox',near('joplin_hideout',-21,-9),'idle',{weapon:'revolver',faction:'police'})]}),
   label('ada'),
   { type:'goto', at:'platte_doctor', radius:9, onFoot:true, checkpoint:true, objective:'Find Ada Pruitt in the rooms over Main Street Drugs',
     spawn:[who('ada',inside('platte_doctor',-3,-4),'sit'),ped('slocum','drifter','Vern Slocum',near('platte_doctor',26,2),'drive',{weapon:'rifle',faction:'criminal'}),car('slocum_car','ford_v8_sedan','platte_doctor',45,{color:'#54483a',driver:'slocum'})] },
   talk([
    ['ada','I know who it is. You always knocked with one knuckle, like you were sorry.'],
    ['blanche','Mrs. Pruitt, is he there?'],
    ['ada','I had three tenants. I have none. I had glass in the windows. I had a blue dish my mother carried from Ohio in her lap, and one of your friends shot it off the shelf.'],
    ['ada','And that animal sleeps on my feet. He came up the steps after you had all gone. He was shaking, and so was I. We sat in the bathtub till morning.'],
    ['blanche','He likes to be read to.'],
    ['ada','I know he does. We\'re on the Book of Ruth.'],
    ['bonnie','Blanche. He\'s heard you. He\'s scratching at the door.',{any:true}],
   ],{with:'ada'}),
  jump('cloth','gang_tablecloth'),
  jump('door'),
  label('cloth'),
  talk(L(`ada: That's my tablecloth you're holding. No. It's yours. It was on my table.
blanche: It's for you. I ironed it on my knee. There's a burn in it.
ada: ...I had a dish that stood on that burn.`),{with:'ada'}),
  label('door'),
   { type:'choice', prompt:'He is on the other side of the door. So is Mrs. Pruitt.', options:[
     {id:'take',text:'He is Blanche\'s dog. Ask Mrs. Pruitt to open the door.',goto:'take',effects:{flags:{gang_dog_home:true},sympathy:-1}},
     {id:'leave',text:'Pass the collar under the door, and go.',goto:'leave',effects:{flags:{gang_dog_ada:true},sympathy:3}},
     {id:'glass',text:'Leave the collar, and sixty dollars for the windows and the dish.',goto:'leave',effects:{flags:{gang_dog_ada:true,gang_ada_paid:true},money:-60,sympathy:6}} ]},
   label('take'),
   { type:'interact', key:'ada', prompt:'Take the covered basket', hold:2, checkpoint:true, objective:'Take Snowball from Ada Pruitt' },
   talk([
    ['ada','He\'s had his supper. He doesn\'t care for the liver, whatever he tells you.'],
    ['blanche','Mrs. Pruitt, I\'m sorry.'],
    ['ada','Yes. You always knocked like that.'],
   ],{with:'ada'}),
   jump('road'),
   label('leave'),
   talk([
    ['blanche','Mrs. Pruitt? This is his. It goes on the third hole. If it\'s on the second, he can slip it.'],
    ['ada','You\'re not going to ask to see him?'],
    ['blanche','If I see him I\'ll take him. And next month somebody would be shooting at the car he was in.'],
    ['ada','What was it he liked read? Before Ruth?'],
    ['blanche','The movie magazines. Do the voices.'],
   ],{with:'ada',checkpoint:true}),
   label('road'),
  { type:'dialogue', lines:[
    ['clyde','Man in the brown Ford. He\'s been reading the same newspaper since we parked, and it\'s dark.',{any:true,dillinger:'Fellow in the brown Ford. Same page of the same paper since we parked, and it\'s dark out.'}],
    ['blanche','He followed me. Everybody knew I\'d come back for the dog. Everybody but you three.',{any:'He followed me. Everybody knew I\'d come back for the dog. Everybody but you.'}],
    ['slocum','Mrs. Barrow! Vern Slocum. There\'s a man in Kansas City paying two hundred dollars for you, and he said you\'d be the easy one!'],
  ], spawn:[ped('slocum','drifter','Vern Slocum',near('platte_doctor',12,2),'idle',{weapon:'rifle',faction:'criminal',essential:true}),ped('corner','deputy','Joplin officer',near('platte_doctor',34,2),'guard',{count:2,spread:3,weapon:'revolver',faction:'police'})]},
  { type:'choice', prompt:'Slocum has a rifle under his newspaper. There are two policemen on the corner. Blanche is looking at them, and then at Slocum, and breathing in.', checkpoint:true, options:[
    {id:'scream',text:'"Hold my purse," says Blanche.',goto:'scream',effects:{flags:{gang_blanche_screamed:true}}},
    {id:'run',text:'Get her to the car, quick',goto:'run'} ]},
  label('scream'),
  talk(L(`blanche: HELP! POLICE! Oh, help! He's got a GUN! He says he's CLYDE BARROW!
slocum: What? No! No, I'm not him, I'm... ma'am! I COLLECT them!
corner_0: Drop it, Barrow! Drop it! Hands up!
clyde: ...He doesn't look a thing like me.
> any: He doesn't look a thing like him.
blanche: Hush. I'm hysterical.`)),
  { type:'sneak', at:road('platte_doctor',-46), radius:7, detectors:['corner_0','corner_1'], timeLimit:70, checkpoint:true, music:'tension', objective:'All the police on Main Street are sitting on Vern Slocum. Walk away. Do not run, and do not look pleased', failIf:[{detected:true}], onFail:{flags:{gang_blanche_chased:true},heat:1.5} },
  jump('hot','gang_blanche_chased'),
  { type:'enter', vehicle:'any', objective:'Get to a car' },
  jump('diner'),
  label('hot'),
  { type:'goto', at:road('platte_doctor',-120), radius:8, onFoot:true, timeLimit:50, onFail:{heat:1}, checkpoint:true, music:'chase', objective:'One of them has counted again. Down the hill, on foot, behind the coal wagon Blanche used to walk the dog by', say:L(`corner_1: Sarge! If that's Barrow, who's THAT?`) },
  jump('diner'),
  label('run'),
  jump('old_friend','gang_met_slocum'),
   jump('drive'),
   label('old_friend'),
   talk([['slocum','And Barrow! I owe you for April! I had six badges made!',{any:'And you! I owe you for April! I had six badges made!'}],['clyde','You\'re holding up traffic, Vern.',{any:true}]],{with:'blanche'}),
   label('drive'),
  { type:'enter', vehicle:'any', objective:'Get to a car', music:'chase', spawn:[ped('slocum','drifter','Vern Slocum',near('platte_doctor',26,2),'drive',{weapon:'rifle',faction:'criminal'}),car('slocum_car','ford_v8_sedan','platte_doctor',45,{color:'#54483a',driver:'slocum'})] },
   { type:'lose', key:'slocum_car', distance:220, checkpoint:true, objective:'Lose the bounty man on the Joplin hills',
     say:[['clyde','Blanche, get your head down.',{any:true}],['blanche','I won\'t. Left, Clyde. LEFT. There\'s a coal wagon across the bottom of this one, I used to walk him here.',{any:'I won\'t. Left, {other}. LEFT. There\'s a coal wagon across the bottom of this one, I used to walk him here.'}],['bonnie','She\'s good at this.',{any:true,nelson:'Who taught HER? She\'s good!'}],['blanche','The easy one! Did you hear him?']] },
  label('diner'),
   { type:'goto', at:'drive_diner', radius:16, objective:'Drive back to the Sixty-Six Diner' },
  jump('loud','gang_blanche_screamed'),
  jump('who'),
  label('loud'),
  talk(L(`clyde: I've been shot at in six states, and I was never that scared.
> any: I have been shot at in a good many places, and I was never that scared.
blanche: They wrote that I screamed. So I thought, well, they have paid for it. They may as well hear it.
bonnie: Where did you learn to do that?
> any
blanche: Calling the dog.`),{with:'blanche'}),
  label('who'),
  jump('withdog','gang_dog_home'),
   talk([
    ['blanche','He knew my voice. That\'s all I wanted, was if he knew my voice.'],
    ['bonnie','You want a piece of pie, honey?',{any:true,floyd:'You want a piece of pie? I generally find it helps some.'}],
    ['blanche','I want you to write something down, since you\'re the one who writes. Write that I was calling the dog.',{any:'I want somebody to write something down. Write that I was calling the dog.',bonnie:'I want you to write something down, since you\'re the one who writes. Write that I was calling the dog.'}],
   ],{with:'blanche'}),
   jump('end'),
   label('withdog'),
   talk([
    ['blanche','Look at him. He\'s looking out the back window. He thinks she\'s coming.'],
    ['clyde','He\'ll settle.',{any:true}],
    ['blanche','That\'s what Buck says about me.'],
   ],{with:'blanche'}),
   label('end'),
  ],
  rewards:{money:25,sympathy:2,fame:1,items:{pie:2,camera_film:1},unlock:{flags:{loyal_blanche:true}}},
  medals:[unseen,clean,quick(14)],
  epilogue:'When she came to write it all down herself, long afterward, she put the dog in.' },

// 6 -------------------------------------------------------------------------------------------------------------- BUCK, MAY 1933
{ id:'sm_gang_buck_supper', title:'Supper for Otis', kind:'side', theme:'gang', chapter:3, date:'Dallas, May 1933',
  giver:giver('cumie','barrow_station'),
  requires:{missions:['st_16_thirteenth_of_april'],flags:{st_buck_wounded:false},afterDay:425,beforeDay:503,heatMax:2},
  blurb:'A letter on prison paper: "You owe me a supper." Buck does. The man who wrote it hates peaches.',
  setup:{hour:17,companions:['buck']},
  stages:[
   talk([
    ['cumie','This came to the station with no stamp. It has prison lines on the paper. I didn\'t open it. I held it up to the lamp, which is different.'],
    ['buck','"Buck. I am out. You owe me a supper. I am by the river with the tin people. Otis Lamb. Bring peaches if they have them."'],
    ['clyde','Who\'s Otis Lamb?',{any:true,nelson:'Who\'s Otis Lamb?'}],
    ['buck','He cooked on the farm. When I ran in \'30, he put dinner late by a half hour so they\'d count late. They gave him sixty days in the box for burnt cornbread. He never burned cornbread in his life.'],
    ['cumie','Then you\'ll take the man a decent meal. Nell will put it on the bill. And Marvin, wear the other shirt.'],
   ],{with:'cumie',spawn:[who('cumie',near('barrow_station',4,2),'idle')]}),
   { type:'buy', item:'groceries', checkpoint:true, objective:"Buy a basket of groceries at Nell Ortega's Eagle Ford Grocery",
     spawn:[who('nell',inside('west_dallas_store',2,-3),'work')],
     say:[['nell','Peaches I have. You are the third one this week to ask after that man, you know. The other two had good boots.']] },
   { type:'goto', at:'hoover_camp', radius:15, onFoot:true, checkpoint:true, objective:'Carry supper to the Riverbank Hooverville',
     spawn:[ped('otis','drifter','Otis Lamb',near('hoover_camp',5,-4),'sit',{essential:true}),ped('folk','hobo','Camp resident',near('hoover_camp',-7,6),'idle',{count:4,spread:12}),ped('boots','drifter','Man with good boots',near('hoover_camp',-22,-20),'idle',{count:2,spread:5,weapon:'shotgun',faction:'guard'})],
     say:[['buck','I asked him once why he did it. He said he didn\'t care for how they counted.']] },
   talk([
    ['otis','There he is. You got fat, Buck. It\'s a pleasure. Did you bring the peaches?'],
    ['buck','I brought them, Otis. Two cans.'],
    ['otis','That\'s fine. I\'ve been thinking about peaches. I do love a peach.'],
    ['buck','...I remember you did.'],
    ['bonnie','Buck, what is it?',{any:true,floyd:'What\'s the matter, Buck? What\'s wrong with peaches?'}],
    ['buck','He\'d sooner eat the can. In the kitchen, if a guard was coming, you\'d say, "Pass the peaches."'],
   ],{with:'otis'}),
   { type:'choice', prompt:'Otis goes on eating. His hand is shaking. There are two men up the bank with good boots.', options:[
     {id:'quiet',text:'Finish the supper. Then walk him into the storm drain as if to wash the plates.',goto:'quiet',effects:{}},
     {id:'fight',text:'Turn the table over and make a stand with the camp behind you.',goto:'fight',effects:{heat:1}} ]},
   label('quiet'),
   { type:'sneak', at:drain('hoover_camp',46,-24), detectors:['boots_0','boots_1'], checkpoint:true, objective:'Stroll to the mouth of the storm drain without alarming the watchers', failIf:[{detected:true}], onFail:{flags:{gang_otis_rumbled:true},heat:1},
     say:[['otis','Talk about something. Talk like we\'re talking.'],['buck','That\'s a fine drain, Otis.'],['otis','You always were a poor liar. That\'s why I liked you.']] },
  jump('fight','gang_otis_rumbled'),
  jump('drain'),
   label('fight'),
   { type:'defend', key:'otis', seconds:60, checkpoint:true, music:'shootout', objective:"Protect Otis from the warden's men", failIf:dies('otis'),
     waves:[{delay:1,spawn:[ped('farm_a','guard','Prison farm guard',near('hoover_camp',-34,-26),'hostile',{count:3,spread:8,weapon:'revolver',faction:'guard'})]},{delay:28,spawn:[ped('farm_b','guard','Prison farm guard',near('hoover_camp',30,34),'hostile',{count:3,spread:8,weapon:'shotgun',faction:'guard'})]}],
     say:[['folk_0','They\'ve come to burn us out again! Get the kids to the water!'],['buck','Not you, mister! They only want us! Stay down!']] },
   label('drain'),
   { type:'escort', key:'otis', at:'dallas_hospital', checkpoint:true, objective:'Otis is coughing blood. Bring him to Dr. Voss at Parkland, by the drain or the streets', failIf:dies('otis'),
     spawn:[who('voss',inside('dallas_hospital',3,-5),'work')],
     say:[['otis','Warden Sutter has my parole in his pocket. Not signed. He said, sit by the river and write to Barrow, and it gets signed.'],['clyde','And you warned us.',{any:true,floyd:'And you warned us off. With a can of peaches.'}],['otis','I tried to think how to do it for three days. All I could come up with was fruit.']] },
   talk([
    ['voss','It is his lungs. It was his lungs last year too, by the sound, and the year before. Where has he been?'],
    ['otis','State employment.'],
    ['voss','I can put him in a bed under any name you like. But if he has no papers they will take him back, and if he goes back he will die there before the cotton is in.'],
    ['buck','Then we\'ll get him the paper. Where\'s Sutter tonight?'],
    ['otis','Friday? Trinity Bottoms Diner. He has the chicken. He makes the girl cut it for him. And he signs the bill, because he will not carry money among thieves.'],
    ['buck','He signs it?'],
    ['otis','Without looking, if the bread is right. Two years he ate my cornbread, and he never once looked up from it. Buck. You will have to cook.'],
    ['buck','I can\'t cook, Otis.'],
    ['otis','I know you can\'t. I ate next to you. Now listen, and do just what I say.'],
   ],{with:'voss'}),
   { type:'goto', at:'huntsville_diner', radius:18, checkpoint:true, objective:'Drive south to the Trinity Bottoms Diner',
     spawn:[who('sutter',inside('huntsville_diner',-2,-3),'sit',{weapon:'colt45',faction:'guard'}),ped('escort','guard',"Warden's driver",near('huntsville_diner',9,2),'guard',{count:2,spread:7,weapon:'shotgun',faction:'guard'}),ped('girl','waitress','Waitress',inside('huntsville_diner',2,-4),'work',{essential:true})],
     say:[['buck','Hot skillet. Hot BEFORE you pour. Don\'t open the door on it. Don\'t whistle.'],['buck','Blanche thinks I\'m at your mama\'s, eating beans. Let her think it.']] },
   { type:'sneak', at:near('huntsville_diner',-5,-14), detectors:['escort_0','escort_1'], objective:"Come in by the kitchen, away from the warden's driver" },
   talk([
    ['girl','You can\'t be back here. ...Is that an apron? Why have you got my apron?'],
    ['buck','Miss, how do you feel about the gentleman at table two?'],
    ['girl','I cut his meat for him. He says, "Smaller."'],
    ['buck','Then I wonder if you\'d let me cook him his bread.'],
   ],{with:'girl'}),
   { type:'collect', keys:['ot_meal','ot_milk','ot_skillet','ot_lard'], timeLimit:75, checkpoint:true, music:'speakeasy', objective:'Otis Lamb\'s cornbread, by Buck Barrow. Meal from the bin, buttermilk from the back step, lard, and the black skillet off the wall. Anybody with hands. He has begun to look at his watch', onFail:{flags:{gang_burnt_bread:true}},
     spawn:[['ot_meal','cornmeal','Yellow meal, not the white',3,-6],['ot_milk','buttermilk','Buttermilk. Smell it first',-5,-7],['ot_skillet','stew_pot','The black skillet. Never washed, only wiped',5,-3],['ot_lard','lard_pail','Lard. More than you would think',0,-7]].map(([k,i,l,r,o])=>({key:k,type:'pickup',item:i,label:l,at:inside('huntsville_diner',r,o),quest:true})),
     say:[['buck','He said a pinch. How big\'s a pinch? Whose FINGERS?'],['bonnie','Like that. Stop stirring it, Buck, it\'s not cement.',{any:true,ma_barker:'Give me that spoon. You\'re murdering it.',blanche:'Marvin, stop stirring. It\'s bread. It\'s not a grudge.'}]] },
   jump('burnt','gang_burnt_bread'),
   { type:'sneak', at:inside('huntsville_diner',-4,1), radius:3, detectors:['sutter'], checkpoint:true, objective:'His coat is on the hook behind his chair. He has the first piece in his mouth, and his eyes are shut. Now', failIf:[{detected:true}], onFail:{flags:{gang_coat_seen:true}},
     say:[['sutter','...I know this. Miss. Who made this?'],['girl','The cook, Warden.'],['sutter','I had a man who made this.']] },
   jump('burnt','gang_coat_seen'),
   { type:'choice', prompt:'One parole, filled in and not signed. In the same pocket is a small black book: names, dates, dollars. Every man who ever talked to him.', options:[
     {id:'paper',text:'The parole is what we came for. Leave him his book.',goto:'paper',effects:{sympathy:2}},
     {id:'book',text:'Take the book as well.',goto:'paper',effects:{flags:{gang_sutter_book:true},sympathy:1}} ]},
   label('burnt'),
   talk([
    ['sutter','This is Lamb\'s bread. Lamb is at the river. Who is in that kitchen? BARROW!'],
    ['buck','Well. It was nearly right.'],
   ]),
   { type:'hold_up', key:'sutter', checkpoint:true, objective:'There is a man with a skillet, and there is you. Persuade Warden Sutter to stay in his chair', failIf:dies('sutter'),
     say:[['sutter','I had your brother two years, and I had you two years. You both cried at night. Did he tell you that?'],['buck','Yes, sir. We tell each other most things. Get out your pen.']] },
   { type:'choice', prompt:'Sutter signs. In the same pocket is a small black book: names, dates, dollars. Every man who ever talked to him.', options:[
     {id:'paper2',text:'The parole is what we came for. Leave him his book and his chicken.',goto:'loud',effects:{sympathy:2}},
     {id:'book2',text:'Take the book as well.',goto:'loud',effects:{flags:{gang_sutter_book:true},heat:1,sympathy:1}} ]},
   label('loud'),
   { type:'lose', key:'warden_car', distance:170, checkpoint:true, music:'chase', heat:1, objective:'His drivers have dropped their pie. Lose the warden\'s car in the bottoms', spawn:[ped('wdriver','guard',"Warden's driver",near('huntsville_diner',9,2),'drive',{faction:'guard'}),car('warden_car','plymouth','huntsville_diner',16,{driver:'wdriver'})] },
   jump('home'),
   label('paper'),
   { type:'interact', key:'girl', prompt:'Parole under the bill, bill under the pie, pen on top', hold:2, checkpoint:true, objective:'Give the tray to the girl. She has been waiting for something like this since she was hired',
     say:[['girl','Sign here, Warden, please. And here. We\'ve got new forms.'],['sutter','Mm. ...Is there more of this?'],['girl','There\'s one more piece. The cook says it\'s for you, particular.']] },
   { type:'goto', at:inside('huntsville_diner',5,-7), radius:3, onFoot:true, timeLimit:14, music:'tension', objective:'"PASS THE PEACHES," says the girl, very loudly, at nobody. The driver is coming through to the kitchen for his pie. Get behind the flour', onFail:{flags:{gang_kitchen_seen:true}} },
   ...[jump('seen_k','gang_kitchen_seen'),talk([
    ['escort_0','Who\'s cooking tonight? Smells like the farm in here.'],
    ['girl','My uncle. He\'s shy.'],
    ['escort_0','...Tell him that\'s the first thing ever smelled right in this place.'],
    ['buck','(From behind the flour.) Thank you.'],
   ]),jump('home'),label('seen_k'),talk([
    ['escort_0','You\'re not the cook. You\'ve got the apron on back to front.'],
    ['buck','I\'m new.'],
    ['escort_0','Buck Barrow. I turned the key on you two years. ...That your bread?'],
    ['buck','It\'s Otis\'s.'],
    ['escort_0','Then I\'ll have my pie, and I never came in here. They gave him sixty days for that bread, and it wasn\'t even burnt.'],
   ])],
   label('home'),
   { type:'goto', at:'dallas_hospital', radius:14, objective:'Bring Otis his parole' },
   talk([
    ['otis','That\'s my name. That is it spelled right and everything. ...How was the bread?'],
    ['buck','He shut his eyes, Otis.'],
    ['otis','He always did. What did you do about the skillet?'],
    ['buck','What will you do now?'],
    ['otis','Pearl has a juke joint down past the bottoms, and I hear her cook drinks. You come by, I\'ll make you cornbread.'],
    ['buck','Burnt?'],
    ['otis','Not one time in my life.'],
   ],{with:'otis'}),
  ],
  rewards:{money:30,sympathy:4,fame:2,items:{bandage:2,red_beans:1},unlock:{flags:{loyal_buck:true,gang_otis_free:true}}},
  medals:[clean,unseen,quick(18)],
  news:{headline:'WARDEN SUTTER SIGNS PAROLE OVER SUPPER',body:'Warden Cole Sutter of Eastham signed the release of one O. Lamb, a cook, at a roadside diner on Friday. The Warden calls it an act of mercy. A waitress who was present says that he had two helpings.'},
  epilogue:"There is cornbread at Pearl's now. It comes out exactly on time." },

// 7 -------------------------------------------------------------------------------------------------------------- BLANCHE, MAY 1933
{ id:'sm_gang_blanche_testimony', title:'The Light Is On', kind:'side', theme:'gang', chapter:3, date:'Boise City, May 1933',
  giver:{name:'Blanche Barrow',preset:'blanche',location:'boise_hotel'},
  requires:{missions:['st_16_thirteenth_of_april'],flags:{st_buck_wounded:false},afterDay:435,beforeDay:503,heatMax:2},
  blurb:"The tabernacle is reading out a letter from Blanche's father. It is a beautiful letter. Her father could not have written it.",
  setup:{hour:18,weather:'clear',companions:['blanche']},
  stages:[
   talk([
    ['blanche','There\'s a handbill on the hotel desk. "Hear a Father\'s Letter to his Outlaw Daughter. Prairie Tabernacle, tonight."'],
    ['bonnie','Oh, Blanche.',{any:true}],
    ['blanche','My daddy raised me by himself. He farms, and he preaches when they ask him, and he\'s the best man I know. If he wants to call me lost, he has the right. I want to hear it from the back.'],
   ],{with:'blanche'}),
   { type:'goto', at:'boise_church', radius:14, onFoot:true, checkpoint:true, objective:'Go to the evening meeting at the Prairie Tabernacle',
     spawn:[who('pike',inside('boise_church',0,-7),'idle'),ped('flock','farmer','Worshipper',inside('boise_church',0,3),'sit',{count:6,spread:8}),ped('vail','banker','Mr. Preston Vail',inside('boise_church',4,5),'sit',{essential:true})] },
   { type:'cutscene', title:"A Father's Letter", shots:[
     {cam:{at:'boise_church',from:[24,9,26],look:'boise_church',fov:42,move:[-6,-3,-6]},dur:6,lines:[['pike','I do not like reading another man\'s post. But I was told it might bring her home, so I will read it.']]},
     {cam:{at:{spawn:'pike'},from:[2.2,1.9,4.2],look:{spawn:'pike'},fov:34,move:[-.8,0,-.6]},dur:9,lines:[['pike','"Blanche, my child; you are a brand plucked for the burning; I have struck your name from the family Bible. Come weeping to the altar, and I may yet relent."']]},
     {cam:{at:{spawn:'blanche'},from:[.9,1.7,1.9],look:{spawn:'blanche'},fov:30,move:[0,0,-.3]},dur:7,lines:[['blanche','My daddy can\'t spell Wednesday. That letter had two semicolons in it.']]} ]},
   { type:'follow', key:'vail', path:['boise_church','boise_store','boise_bank','boise_hotel'], min:6, max:42, checkpoint:true, objective:'A man in the back row wrote down who cried. Follow him', failIf:[{distance:{key:'vail',m:75}}],
     say:[['clyde','City shoes. He walked round that puddle twice.',{any:true,dillinger:'City shoes. He\'s gone round that puddle twice.'}],['blanche','He looked at every woman in the room. He looked at her face, and then at her hands, and then he looked at the next one.'],['bonnie','He\'s wiring somebody. "No bride yet. Hold page one."',{any:true,kelly:'He\'s wiring somebody. "No bride yet. Hold page one." PAGE ONE!'}]] },
   talk([
    ['blanche','He\'s a newspaper syndicate. The clerk says he has the front room on the top floor, and a camera, and two deputies playing cards in the bath.'],
    ['bonnie','So he writes a letter to break your heart, and he waits to take a picture of it.',{any:true}],
    ['blanche','He signed it with my daddy\'s whole name. He got that from somewhere. I want to see what\'s in that room.'],
    ['bonnie','Then somebody had better keep him sitting in the church. Leave that to me. I\'ve never testified in my life.',{any:'Then somebody had better keep him sitting in the church. There\'s always the testimony.',bonnie:'Then somebody had better keep him sitting in the church. Leave that to me. I\'ve never testified in my life.',kelly:'Then somebody had better keep him in his seat. Leave that to a professional.'}],
   ],{with:'blanche'}),
   { type:'switch', to:'bonnie' },
   { type:'minigame', game:'poem', opts:{theme:'sinner',at:'boise_church'}, checkpoint:true, objective:'Hold the second service, and Mr. Vail, with a testimony in verse',
     spawn:[ped('vail','banker','Mr. Preston Vail',inside('boise_church',4,5),'sit',{essential:true})],
     say:[['pike','There is a stranger at the rail. Speak, sister. Take your time, we have only got weather to go home to.',{any:'There is a stranger at the rail. Speak, friend. Take your time, we have only got weather to go home to.'}],['bonnie','I was raised on Sunday morning and I fell on Monday night...',{any:true,nelson:'Uh. I was raised on Sunday morning, and I... who wrote this? ...and I fell on Monday night...',kelly:'I was raised on Sunday MORNING! And I FELL! On MONDAY! Night!'}]] },
   { type:'collect', keys:['ln_a','ln_b','ln_c'], checkpoint:true, objective:"Two deputies are sharing a bath on the landing, with cigars. The linen cupboard is open. Put on an apron and do the whole floor, room by room, until you come to Vail's",
     spawn:[ped('bath','deputy','Deputy off duty',inside('boise_hotel',-3,-4),'sit',{count:2,spread:2,weapon:'revolver',faction:'police'}),{key:'ln_a',type:'pickup',item:'laundry_bag',label:'Sheets for number one',at:inside('boise_hotel',3,3),quest:true},{key:'ln_b',type:'pickup',item:'laundry_bag',label:'Towels for the bath. Do not look',at:inside('boise_hotel',-2,-3),quest:true},{key:'ln_c',type:'pickup',item:'laundry_bag',label:'Sheets for Mr. Vail',at:roof('boise_hotel',4,-5),quest:true}], say:[['bath_0','Is that the towels?'],['blanche','I\'m leaving them outside. I am NOT coming in.'],['bath_1','She sounds like a church girl.'],['blanche','I am one.']] },
   { type:'minigame', game:'lockpick', opts:{difficulty:2}, objective:"Open Vail's leather valise" },
   talk([
    ['blanche','Seven envelopes. All slit. That\'s Daddy\'s hand. That\'s how he makes a B.'],
    ['blanche','"Dear Blanch. I seen your pitcher in the paper. You look thin. I do not no what you done and I aint asking. The porch lite is on. I put a dollar in for the bus."'],
    ['clyde','A dollar in every one?',{any:true,ma_barker:'A dollar in every one of them?'}],
    ['blanche','"Wensday. Dear Blanch. The newspaper man says he can find you and he will carry this. He seems a nice man. The lite is on."'],
    ['blanche','He trusted him. He\'s been writing to me since April, and that man has been correcting the spelling.'],
   ],{with:'blanche'}),
   { type:'choice', prompt:'The last hymn has started across the street. The sky in the north window has gone the color of a stove.', options:[
     {id:'pulpit',text:'Let Blanche read them the real letter.',goto:'pulpit',effects:{flags:{gang_letter_read:true},sympathy:5,opinions:{josiah_pike:15}}},
     {id:'picture',text:'Sell Vail his picture. A weeping bride, face in her hands, two hundred dollars. It need not be Blanche.',goto:'picture',effects:{flags:{gang_vail_fooled:true},money:200,sympathy:1}},
     {id:'camera',text:'Take the camera, the plates and the valise, and leave him one dollar for the bus.',goto:'camera',effects:{money:-1,heat:1.5,sympathy:1}} ]},

   label('pulpit'),
   { type:'interact', at:inside('boise_church',0,-6), prompt:'Stand beside Blanche at the pulpit', hold:2, checkpoint:true, objective:'Take Blanche up to the pulpit' },
   talk([
    ['blanche','My name is Blanche Barrow. I\'m the daughter. This is what he wrote.'],
    ['blanche','"The lite is on." That\'s all it says, really. All seven of them.'],
    ['vail','That is her! That is her, will nobody hold her there? Where is my camera?'],
    ['flock_0','Sit down, mister. That is a poor man\'s spelling. I would know it anywhere. It is mine.'],
    ['pike','Mr. Vail, you had me read a lie from this rail. I have only the one rail. Sister Barrow, is there a tune you would like?'],
   ],{with:'pike'}),
   jump('storm'),

   label('picture'),
   { type:'goto', at:near('boise_hotel',6,2), radius:8, checkpoint:true, objective:'Meet Vail outside the Crystal Hotel' },
   talk([
    ['clyde','She\'ll do it, but not her face. She\'s ashamed. You can understand that.',{any:true,dillinger:'She\'ll do it, chief, but not the face. She\'s ashamed. You understand shame, a man in your line.'}],
    ['vail','Perfectly. Shame is what I came for. Could she kneel?'],
    ['bonnie','For two hundred dollars, Mr. Vail, I can sob.',{any:'For two hundred dollars, Mr. Vail, you\'ll get sobbing.',bonnie:'For two hundred dollars, Mr. Vail, I can sob.',ma_barker:'For two hundred dollars, young man, I\'ll sob till Tuesday. Give me that hat.'}],
    ['blanche','That\'s my hat she has on. I want that understood. I never wore it like that.',{any:'That\'s my hat out there. I want that understood. I never wore it like that.'}],
   ],{with:'vail',spawn:[ped('vail','banker','Mr. Preston Vail',near('boise_hotel',6,2),'idle',{essential:true})]}),
   jump('storm'),

   label('camera'),
   { type:'collect', keys:['camera'], checkpoint:true, objective:"Take Vail's camera", spawn:[{key:'camera',type:'pickup',item:'camera_film',at:roof('boise_hotel',5,-6),label:"Vail's press camera",quest:true}] },
   { type:'eliminate', keys:['bath_0','bath_1'], objective:'The card players have heard you. Put them down', say:[['blanche','Fists, Clyde! They\'re only playing gin!',{any:'Fists! They\'re only playing gin!'}]] },

   label('storm'),
   { type:'survive', seconds:45, weather:'duststorm', checkpoint:true, music:'tension', objective:'A black blizzard has hit the town. Take shelter until the worst has passed',
     spawn:[who('june',near('boise_church',16,2),'idle')],
     say:[['june','Is anybody there? I have a truck of milk and I can\'t see my own hands! The camp won\'t last the night without it!'],['blanche','We can. Clyde drives by the fence posts. I have seen him do it.',{any:'We can. You drive by the fence posts. I have seen it done.'}]] },
   { type:'enter', vehicle:'milk', checkpoint:true, objective:"Take the wheel of June Hadley's relief truck", spawn:[car('milk','truck_flatbed','boise_church',18,{color:'#8c8f86'})] },
   { type:'deliver', vehicle:'milk', at:'relief_camp', objective:'Bring the milk to the Migrant Relief Camp through the dust', failIf:[{vehicleDestroyed:'milk'}],
     say:[['june','You\'re Blanche Barrow. I\'ve read about you. They didn\'t say you could count fence posts.'],['blanche','Nineteen. Twenty. Bear right, there\'s a cow.']], onDone:{sympathy:2} },
   talk([
    ['june','There\'s a telephone at the hotel, when the line is up. If you wanted to call anyone.'],
    ['blanche','He doesn\'t have a telephone. He has a porch.'],
    ['blanche','Bonnie, will you help me write back? You spell it, and then I\'ll spell it how he does, so he\'ll know it\'s me.',{any:'Will somebody help me write back? You spell it, and then I\'ll spell it how he does, so he\'ll know it\'s me.',bonnie:'Bonnie, will you help me write back? You spell it, and then I\'ll spell it how he does, so he\'ll know it\'s me.'}],
   ],{with:'june',weather:'clear',spawn:[who('june',near('relief_camp',4,3),'idle')]}),
  ],
  rewards:{money:15,sympathy:3,fame:3,items:{canned_beans:4,groceries:1},unlock:{flags:{loyal_blanche:true}}},
  medals:[clean,unseen,quick(17)],
  news:{headline:'MILK REACHES CAMP THROUGH BLACK BLIZZARD',body:'Wind and dust closed every road at Boise City on Sunday evening. Nurse June Hadley reports that the relief milk came through in the worst of it, by the kindness of a couple and a friend who gave no names and drove without headlamps.'},
  epilogue:'One dollar and a letter went east by post. The porch light stayed on.' },

// 8 -------------------------------------------------------------------------------------------------------------- BUCK, BLANCHE, W.D., JULY 1933
{ id:'sm_gang_third_july', title:'The Third of July', kind:'side', theme:'gang', chapter:4, date:'Dallas, 3 July 1933',
  giver:{name:'Buck Barrow',preset:'buck',location:'wd_camp'},
  requires:{missions:['sm_gang_blanche_snowball','st_19_wellington'],flags:{st_buck_wounded:false},afterDay:480,beforeDay:503,heatMax:2},
  blurb:'Buck and Blanche have been married two years today. He wants to dance with his wife, on a floor, to a band.',
  setup:{hour:18,companions:['buck','wd_jones']},
  stages:[
   talk([
    ['buck','Two years. You know what we had for a wedding? Five dollars and her cousin\'s shoes. And I said, "Next year, baby, I will take you dancing."'],
    ['wd_jones','Where were you all last year?'],
    ['buck','I was in Huntsville, making shoes.'],
    ['buck','The boathouse at White Rock is shut Mondays. I want flowers, and I want Lila Fontaine to sing one song. Blanche thinks we\'re changing a tire.'],
    ['clyde','Every policeman in Dallas wants our heads, and you want Lila Fontaine.',{any:true,nelson:'Every cop in Dallas is out for us, and you want a SONG?'}],
    ['buck','Yes. I do.'],
    ['clyde','...I\'ll bring the horn.',{any:'...I\'ll find a horn somewhere.',clyde:'...I\'ll bring the horn.',floyd:'...I\'ll carry chairs.',nelson:'...Fine. I\'m not dancing.'}],
   ],{with:'buck'}),
   { type:'buy', item:'flowers', checkpoint:true, objective:'Buy flowers for Blanche',
     say:[['wd_jones','I put in a quarter. It was going to be for fireworks. She\'d only jump.']] },
   { type:'goto', at:'dallas_jazz', radius:9, onFoot:true, checkpoint:true, objective:'Ask Lila Fontaine at the Elm Street Jazz Hall',
     spawn:[who('lila',inside('dallas_jazz',2,-7),'idle')] },
   talk([
    ['lila','A song at White Rock. You know they don\'t let me in the front of White Rock? I have sung for people out there from behind a fern.'],
    ['buck','There\'s not going to be any front, Miss Fontaine. Nor any fern. It\'s just us.'],
    ['lila','That\'s the best offer I\'ve had from that side of town. But I don\'t sing without Eddie Poole, and Eddie doesn\'t play without his piano, and Captain Teller has the piano.'],
    ['eddie','He came for his money, and I was short. So he padlocked her. Evidence, he said. Evidence of what? "Chopin," he said. He thinks it is a brand of gin.'],
    ['lila','She\'s on the back of a truck outside headquarters, under a sheet, waiting to go to his sister\'s parlor.'],
    ['buck','What does a piano weigh?'],
    ['clyde','No.',{any:true,buck:'I only asked.',nelson:'No. NO.'}],
   ],{with:'lila',spawn:[ped('eddie','man_town','Eddie Poole',inside('dallas_jazz',-2,-6),'sit',{essential:true})]}),
   { type:'goto', at:road('dallas_police',34), radius:12, checkpoint:true, objective:'Find the piano outside Dallas Police Headquarters',
     spawn:[who('dunning',inside('dallas_police',2,3),'work',{weapon:'revolver',faction:'police'}),car('piano','truck_flatbed','dallas_police',14,{color:'#5a2a22',locked:true}),ped('minder','deputy','Officer minding a piano',near('dallas_police',9,2),'guard',{weapon:'revolver',faction:'police'})] },
   { type:'choice', prompt:'One officer is guarding one piano. Sergeant Dunning has the desk inside.', options:[
     {id:'pay',text:'Bonnie\'s leg is bad, but her manners are not. Pay the fine to the one honest man in the building.',goto:'pay',effects:{money:-25,opinions:{walt_dunning:5}}},
     {id:'steal',text:'Drive off with it.',goto:'steal',effects:{heat:.5}} ]},
   label('pay'),
   { type:'interact', key:'dunning', prompt:'Pay the fine at the desk', hold:2, checkpoint:true, objective:'Pay Sergeant Dunning' },
   talk([
    ['bonnie','Twenty-five dollars for Mr. Poole\'s piano. And I should like a receipt.',{any:true,st_clair:'Twenty-five dollars for Mr. Poole\'s piano. And I\'ll have a receipt, Sergeant. Itemised.'}],
    ['dunning','A receipt. Nobody has ever asked for one. The captain will not know what to do with it.'],
    ['dunning','There. Dated and stamped, and here are the keys. It is a warm night, miss. If I were young, I would be at the lake. If I were the captain, I would be there by ten o\'clock, because somebody at the florist talks.',{any:'There. Dated and stamped, and here are the keys. It is a warm night. If I were young, I would be at the lake. If I were the captain, I would be there by ten o\'clock, because somebody at the florist talks.'}],
   ],{with:'dunning'}),
   jump('piano'),
   label('steal'),
   { type:'dialogue', with:'minder', checkpoint:true, objective:'There is a policeman sitting guard on a piano. He has been on it for nine hours, and would like to talk to somebody', lines:[
     ['minder','It\'s evidence. I\'m not to let anybody near it.'],['clyde','We\'re the tuners.',{any:true}],['minder','At this time of night?'],['bonnie','You can\'t tune in the daytime. There\'s too much noise about.',{any:true}],['minder','...That makes sense. Say, does it need me? Only there\'s a pie in the canteen.']] },
   { type:'minigame', game:'hotwire', opts:{difficulty:2}, objective:'Start the truck' },
   label('piano'),
   { type:'steal', vehicle:'piano', deliver:'white_rock', checkpoint:true, objective:'Drive the piano to the White Rock Lake Boathouse. Gently', failIf:[{vehicleDestroyed:'piano'}],
     spawn:[ped('blanche','blanche','Blanche Barrow',near('white_rock',5,2),'idle',{faction:'gang',essential:true}),who('lila',near('white_rock',-5,2),'idle'),ped('eddie','man_town','Eddie Poole',near('white_rock',-8,2),'idle',{essential:true})],
     say:[['wd_jones','I\'m in the back! I\'m holding on to her! Somebody has wrote "Property of E. Poole, NOT GIN" on the lid!'],['buck','Mind the bump.'],['clyde','That was B flat.',{any:true,floyd:'That was a B flat. Or it was the axle.'}],['buck','She likes "Star Dust." She hums it when she thinks I\'m asleep.']] },
   talk([
    ['blanche','This isn\'t a tire.'],
    ['buck','No, ma\'am.'],
    ['blanche','Buck, is that Lila Fontaine?'],
    ['lila','Happy anniversary, honey. Do you know this is the first time I ever came in by that door?'],
    ['buck','I said next year. I was a year late.'],
   ],{with:'blanche'}),
   jump('dog','gang_dog_home'),
   jump('photo','gang_dog_ada'),
   jump('band'),
   label('dog'),
   talk([['wd_jones','I tied a bow on Snowball. He ate it. So I tied him another one, and he\'s thinking about it.'],['blanche','Come here, you handsome thing. No, W.D., the dog. All right. Both of you.']],{with:'wd_jones'}),
   jump('band'),
   label('photo'),
   talk([['wd_jones','This came to the grocery for you. It has a Joplin mark and no name.'],['blanche','It\'s a snapshot. He\'s on a cushion. He\'s wearing the collar.'],['blanche','It\'s on the third hole. She put it on the third hole.']],{with:'wd_jones'}),
   label('band'),
   { type:'minigame', game:'sax', opts:{song:'slow_waltz',at:'white_rock'}, checkpoint:true, music:'romance', objective:'Play for Buck and Blanche',
     say:[['lila','You\'re flat, baby, but you mean it. Keep on.']] },
   talk([
    ['buck','Step outside with me, little brother. I want to say a thing, and I want you not to be funny.',{any:'Step outside with me a minute. I want to say a thing, and I want you not to be funny.',clyde:'Step outside with me, little brother. I want to say a thing, and I want you not to be funny.'}],
    ['buck','If it goes bad, you get her out. Not me. You hear? You don\'t come back for me. You put her in the car, and you go.'],
    ['clyde','It\'s not going to go bad.',{any:true}],
    ['buck','That\'s being funny.'],
   ],{with:'buck'}),
   talk([
    ['blanche','Bonnie, I have to ask you something while he\'s out of the room. If anything happens, they must get him away first. Not me. They\'d only put me in jail. Promise me.',{any:'I have to ask you something while he\'s out of the room. If anything happens, they must get him away first. Not me. They\'d only put me in jail. Promise me.'}],
    ['bonnie','Did he talk to you?',{any:true}],
    ['blanche','No. Why? What did he say?'],
    ['bonnie','Nothing, honey. He said you look beautiful.',{any:'Nothing. He said you look beautiful.',ma_barker:'Nothing, honey. He said that you look beautiful. Fix your collar.'}],
   ],{with:'blanche'}),
   { type:'choice', prompt:'Headlights are turning in along the far side of the lake. Eddie looks up from the keys, and does not stop.', options:[
     {id:'dance',text:'Let them have the rest of the song.',goto:'dance',effects:{flags:{gang_last_dance:true},heat:2.5}},
     {id:'go',text:'Everybody out by the boats, now.',goto:'go',effects:{heat:1.5}} ]},
   label('dance'),
   { type:'deliver', vehicle:'piano', at:'wd_camp', radius:18, checkpoint:true, music:'romance', objective:'The song is not finished. So take the floor with you. Eddie at the keys, Buck and Blanche on the back of the truck, dancing. Drive as if it were full of eggs, and lose nobody', failIf:[{vehicleDestroyed:'piano'}],
     spawn:[ped('teller_drv','deputy',"Teller's man",road('white_rock',-70),'drive',{faction:'police'}),car('teller_car','ford_police','white_rock',-72,{driver:'teller_drv'})],
     say:[['Eddie Poole','Is that a SIREN? What key is it in?'],['lila','E flat, baby. Go with it.'],['clyde','Hold on, there\'s a corner.',{any:true}],['blanche','He dipped me! Did you see? He did it on the CORNER!']] },
   { type:'dialogue', with:'buck', spawn:[ped('blanche','blanche','Blanche Barrow',near('wd_camp',5,4),'idle',{faction:'gang',essential:true})], lines:[['buck','Is it over?'],['Eddie Poole','I\'ve been going round the last eight bars since the viaduct, mister. I can go round them again.'],['buck','Then go round them again.']] },
   jump('danced'),
   label('go'),
   { type:'enter', vehicle:'any', checkpoint:true, objective:'Get everyone to the cars', say:[['blanche','We didn\'t finish it.'],['buck','I\'ll owe you the last verse.']] },
   { type:'goto', at:'wd_camp', radius:20, objective:'Meet the others at the Trinity River Camp',
     spawn:[ped('blanche','blanche','Blanche Barrow',near('wd_camp',5,4),'idle',{faction:'gang',essential:true})] },
   talk([['blanche','You know what? I shall hum it. Come here. There\'s a floor under us, is there not? Dirt is a floor.'],['wd_jones','Are they always like that?'],['bonnie','I hope so.',{any:true,buck:'Pretty near.',blanche:'Mostly.'}]],{with:'buck'}),
   jump('end'),
   label('danced'),
   talk([['blanche','There were policemen behind us the whole way, and he never missed a step.'],['buck','I missed plenty. You weren\'t looking at my feet.'],['wd_jones','I\'m going to get me a girl who likes "Star Dust."']],{with:'buck'}),
   label('end'),
  ],
  rewards:{money:20,sympathy:3,fame:3,items:{flowers:1,chocolates:1},unlock:{flags:{loyal_buck:true,loyal_blanche:true,loyal_wd_jones:true,gang_met_lila:true}}},
  medals:[tidy,clean,quick(20)],
  news:{headline:'LIGHTS OUT AT WHITE ROCK BOATHOUSE',body:'Neighbors complained of a piano, a saxophone and police at the lake on Monday night, and later of a piano on the viaduct. The first two were said to be quite good. Capt. Roy Teller asks for the public\'s help. Sgt. W. Dunning had no comment, but was heard to whistle.'},
  epilogue:'Marvin "Buck" Barrow died of his wounds on 29 July 1933, twenty-six days later. Neither brother nor wife got the other out. Blanche kept the flowers in a book.' },

// 9 -------------------------------------------------------------------------------------------------------------- RAYMOND, FEBRUARY 1934
{ id:'sm_gang_ray_marker', title:'Short Count', kind:'side', theme:'gang', chapter:5, date:'Dallas, mid-February 1934',
  giver:giver('moses','dallas_barber'),
  requires:{missions:['st_26_the_door'],flags:{gang_raymond:true},afterDay:706,heatMax:3},
  blurb:'The last take was two hundred and forty dollars light. Moses Tate knows where it went, and who has bought the debt.',
  setup:{hour:9},
  stages:[
   jump('knows','gang_moses_knows'),
   talk([['moses','You do not know me, Mr. Barrow. I cut hair. But I know your friend Mr. Hamilton, because he does not look at his change.',{any:'You do not know me. I cut hair. But I know your friend Mr. Hamilton, because he does not look at his change.'}]],{with:'moses',spawn:[who('moses',inside('dallas_barber',2,-2),'work')]}),
   jump('brief'),
   label('knows'),
   talk([['moses','How is that boy? The one who called me sir.'],['bonnie','He got picked up in Houston. He\'s alive. He\'s wearing his daddy\'s watch, or they have let him keep it.',{any:true}],['moses','Then I will tell you a thing for his sake, and you did not hear it in this chair.']],{with:'moses',spawn:[who('moses',inside('dallas_barber',2,-2),'work')]}),
   label('brief'),
   talk([
    ['moses','Mr. Hamilton has been playing cards behind Doyle\'s gym. He plays like a man who wants to be looked at. He has lost two hundred and forty dollars.'],
    ['clyde','That\'s a funny number. That\'s just what we were short.',{any:'That\'s a funny number. That\'s just what was short.',st_clair:'Two hundred and forty. That\'s to the dollar what I made the shortage.'}],
    ['moses','Losing is not the news. He signed a marker. And a captain of police has been in to ask Mr. Doyle what he would take for it.'],
    ['bonnie','Teller wants to buy Ray\'s debt.',{any:true,st_clair:'Captain Teller is buying paper. I\'ve seen that done. You don\'t buy a man\'s debt for the money.'}],
    ['moses','He is at the hotel now, having his shoes done. I should follow him, if I were a friend. I should follow him if I were not.'],
   ],{with:'moses'}),
   { type:'goto', at:near('dallas_hotel',26,2), radius:14, checkpoint:true, objective:'Wait for Raymond across from the Hotel Adolphus Annex',
     spawn:[ped('ray','raymond','Raymond Hamilton','dallas_hotel','idle',{faction:'gang',essential:true})] },
   { type:'follow', key:'ray', path:['dallas_hotel','dallas_paper','dallas_station','dallas_boxing'], min:9, max:50, checkpoint:true, objective:'Follow Raymond and see where he goes', failIf:[{distance:{key:'ray',m:90}}],
     say:[['bonnie','He\'s stopped at a window. He\'s not looking in, he\'s looking at himself.',{any:true,kelly:'He\'s stopped at a window. He\'s not looking in. He\'s looking at himself. ...I do that.'}],['clyde','He bought that girl of his a coat last week. I asked him where he got it. He said, "Neiman\'s."',{any:'He bought that girl of his a coat last week. Somebody asked where he got it. He said, "Neiman\'s."'}],['bonnie','Now he\'s gone round the station twice. He\'s making up his mind.',{any:true}]] },
   { type:'sneak', at:roof('dallas_boxing',-4,6), detectors:['door_man','boxer'], checkpoint:true, objective:'Climb to the skylight of the Trinity Boxing Gym and listen',
     spawn:[who('doyle',inside('dallas_boxing',2,-4),'sit'),ped('door_man','gangster',"Doyle's doorman",near('dallas_boxing',4,2),'guard',{weapon:'bat',faction:'criminal'}),ped('boxer','gangster','Kid Slattery',near('dallas_boxing',-6,-5),'wander',{faction:'criminal'}),ped('third','gangster',"Doyle's cashier",inside('dallas_boxing',-3,-3),'guard',{weapon:'bat',faction:'criminal'})] },
   talk([
    ['doyle','It\'s a simple proposition, Raymond. The captain gives me my two-forty. The captain tears up your paper. And today you ask Clyde Barrow to meet you at the Farmers Market, at noon.',{any:'It\'s a simple proposition, Raymond. The captain gives me my two-forty. The captain tears up your paper. And on Friday you ask your friends to meet you at the Farmers Market, at noon.'}],
    ['ray','And I walk away?'],
    ['doyle','You walk away, you ride away, you take a boat.'],
    ['ray','I have to think.'],
    ['doyle','You\'re doing an awful lot of thinking for a man who draws to an inside straight.'],
    ['bonnie','He didn\'t say yes, Clyde.',{any:'He didn\'t say yes.',bonnie:'He didn\'t say yes, {other}.'}],
    ['clyde','I didn\'t hear a no.',{any:true,nelson:'I didn\'t hear him say NO.',if:{party:2}}],
   ],{with:'ray'}),
   jump('book_way','gang_sutter_book'),
   { type:'choice', prompt:'Doyle has a marker, a strongbox and three men. Raymond has gone out by the front.', options:[
     {id:'cards',text:"Sit down at Doyle's table and win the marker.",goto:'cards'},
     {id:'rob',text:'Empty the cash box, marker and all.',goto:'rob',effects:{heat:1}},
     {id:'pay',text:'Pay the debt. Raymond can carry it on his conscience instead.',goto:'pay',effects:{money:-240}} ]},
   label('book_way'),
   { type:'choice', prompt:"Doyle has the marker. You have Warden Sutter's little black book, and Doyle's name is on page nine.", options:[
     {id:'book',text:'Read page nine to him. Quietly.',goto:'book'},
     {id:'cards',text:"Sit down at Doyle's table and win the marker.",goto:'cards'},
     {id:'rob',text:'Empty the cash box, marker and all.',goto:'rob',effects:{heat:1}} ]},

   label('book'),
   { type:'interact', key:'doyle', prompt:'Show Doyle page nine', hold:2, checkpoint:true, objective:'Talk to Knuckles Doyle' },
   talk([
    ['clyde','"March, 1931. K. Doyle, twenty dollars, for the whereabouts of..." I won\'t say the name. His brother boxes here, I believe.',{any:true}],
    ['doyle','Where did you get that?'],
    ['bonnie','You\'d be amazed what falls out of a warden.',{any:true,st_clair:'It came from a warden. You\'d be surprised how poorly they file.'}],
    ['doyle','Here. Here\'s the marker. Take it. Take your hat. Take my hat.'],
   ],{with:'doyle'}),
   jump('ray'),
   label('cards'),
   { type:'goto', at:'dallas_boxing', radius:8, onFoot:true, checkpoint:true, objective:"Walk in the front of Doyle's gym" },
   talk([['doyle','Clyde Barrow, in person, with money. Kid, get the man a chair. The marker against your watch and your word.',{any:'In person, with money. Kid, get a chair for my friend here. The marker against your watch and your word.'}],['clyde','I wouldn\'t take my word. But deal.',{any:'That word\'s not worth much. But deal.',dillinger:'I wouldn\'t take my word, sport. But deal.'}]],{with:'doyle'}),
   { type:'minigame', game:'poker', opts:{stake:60,opponent:'doyle',difficulty:3}, objective:"Win Raymond's marker" },
   jump('ray'),
   label('rob'),
   { type:'rob', at:'dallas_boxing', min:40, checkpoint:true, objective:"Take Doyle's cash box" },
   { type:'eliminate', keys:['door_man','boxer','third'], objective:"Put Doyle's men on the canvas", music:'shootout', say:[['doyle','That\'s my doorman! That\'s my OTHER doorman!']] },
   jump('ray'),
   label('pay'),
   { type:'interact', key:'doyle', prompt:'Count out $240', hold:3, checkpoint:true, objective:'Pay Knuckles Doyle' },
   talk([['doyle','Cash. From Clyde Barrow. To pay a debt. I should have it framed.',{any:'Cash. In person. To pay a debt. I should have it framed.'}],['bonnie','You should have it hidden. Good morning, Mr. Doyle.',{any:true}]],{with:'doyle'}),

   label('ray'),
   { type:'goto', at:'dallas_market', radius:14, checkpoint:true, objective:'Find Raymond at the Farmers Market',
     spawn:[ped('ray','raymond','Raymond Hamilton',near('dallas_market',6,2),'idle',{faction:'gang',essential:true})] },
   talk([
    ['ray','I came to look at the place. I was working out where they\'d stand.'],
    ['clyde','And where I would.',{any:'And where we would.'}],
    ['ray','And where you would. Yes. I\'m not going to tell you I had decided, Clyde. I\'d like to say I had.',{any:'And where you would. Yes. I\'m not going to tell you I had decided. I\'d like to say I had.'}],
    ['bonnie','Is that the suit, Ray?',{any:true}],
    ['ray','It\'s the same trousers. You know, all I ever wanted was for folks to stand up when I came in. They do. Then you sit down with them, and they take every cent.'],
   ],{with:'ray'}),
   jump('double','gang_alvin_suit'),
   jump('verdict'),
   label('double'),
   talk([
    ['alvin','Good morning! Mr. Tate wrote to me. I have come from Tulsa. I have been arrested in four towns on account of this jacket, Mr. Hamilton. It has been the best year of my life.'],
    ['ray','Alvin?'],
    ['alvin','I thought that I might stand here. In the suit, at noon. The captain would come, and there I would be, and I am very good at being arrested.'],
    ['clyde','Ray, that boy is worth any two of us.',{any:true,kelly:'Raymond, that boy has STAGE PRESENCE.'}],
   ],{with:'ray',spawn:[ped('alvin','man_town','Alvin Stubb',near('dallas_market',-6,2),'idle',{essential:true})]}),
   label('verdict'),
   { type:'choice', prompt:'You hold the marker. Raymond looks at it, and then at you.', options:[
     {id:'burn',text:'Burn it. "You\'re short two hundred and forty dollars, Ray. You\'re not short a friend."',goto:'burn',effects:{flags:{gang_ray_kept:true},sympathy:1}},
     {id:'split',text:'Give it to him, with his share, and tell him the door is open.',goto:'split',effects:{flags:{gang_ray_gone:true}}} ]},
   label('burn'),
   talk([
    ['ray','You ought not to trust me. I wouldn\'t.'],
    ['clyde','I don\'t. I\'m asking you to supper.',{any:'Nobody does. You\'re being asked to supper.',clyde:'I don\'t. I\'m asking you to supper.',ma_barker:'I don\'t. Wash your hands, there\'s supper.'}],
    ['ray','I won\'t stay, you know. It won\'t be over money. I just can\'t be the third name.'],
    ['bonnie','Then stay till Sunday.',{any:true,ma_barker:'Then stay till Sunday. You\'re thin.'}],
   ],{with:'ray'}),
   jump('teller'),
   label('split'),
   talk([
    ['ray','I had my chin all ready.'],
    ['clyde','You\'d only have had it photographed.',{any:true,nelson:'You\'d have liked it. Somebody\'d have taken a PICTURE of it.'}],
    ['ray','I didn\'t come to that market for Doyle, Clyde. I came to see if I could. I couldn\'t. I wish you\'d put that in your poem, Bonnie.',{any:'I didn\'t come to that market for Doyle. I came to see if I could. I couldn\'t. I wish somebody\'d put that in a poem.',bonnie:'I didn\'t come to that market for Doyle. I came to see if I could. I couldn\'t. I wish you\'d put that in your poem, Bonnie.'}],
    ['bonnie','It doesn\'t rhyme with anything, Ray.',{any:true}],
   ],{with:'ray'}),
  label('teller'),
  talk(L(`ray: He'll still come, you know. Teller. At noon. Him and nine men, behind the cabbages.
clyde: Then we'll be someplace else at noon.
> any
ray: That's what a wanted man does. I want to see his face.
bonnie: What does Captain Teller love best in this world?
> any
ray: That automobile. He washes it himself. He won't let the city boys touch it.
clyde: ...Where does he park?
> any
> nelson: Oh, I like this. Where's he park it?`),{with:'ray'}),
  { type:'goto', at:road('dallas_market',-80), radius:16, checkpoint:true, music:'tension', objective:'They are taking up their positions among the vegetables. Come to the Farmers Market by the back way',
    spawn:[ped('cabbage','deputy','Man with a cabbage',near('dallas_market',4,3),'guard',{count:5,spread:11,weapon:'revolver',faction:'police'}),ped('teller','deputy','Capt. Roy Teller',near('dallas_market',0,2),'guard',{weapon:'revolver',faction:'police',resident:'roy_teller',essential:true}),
     car('wiretap','hudson_police','dallas_market',-45,{color:'#15181c',locked:true})],
    say:L(`ray: Look at them. That one's bought four cabbages.
bonnie: That one's bought the same one twice.
> any`) },
  { type:'sneak', at:{spawn:'wiretap'}, radius:4, detectors:['cabbage','teller'], checkpoint:true, objective:"They are all watching the front. Captain Teller's own car is at the kerb behind them. Get to it", failIf:[{detected:true}], onFail:{flags:{gang_market_loud:true},heat:2} },
  { type:'minigame', game:'hotwire', opts:{difficulty:2,vehicle:'wiretap'}, objective:'Start it, quietly' },
  { type:'steal', vehicle:'wiretap', deliver:road('dallas_station',12), checkpoint:true, heat:1, music:'chase', objective:'Park it across the fire hydrant outside Union Terminal, where Sergeant Dunning has his beat', failIf:[{vehicleDestroyed:'wiretap'}],
    spawn:[ped('dunning','deputy','Sgt. Walt Dunning',near('dallas_station',6,2),'idle',{weapon:'revolver',faction:'civilian',resident:'walt_dunning',essential:true})],
    say:L(`ray: Can I blow the siren?
clyde: No.
> any
ray: Once.
clyde: ...Once.
> any
teller: That's my CAR! That is my own CAR! Put down those cabbages!`) },
  { type:'interact', at:{spawn:'wiretap'}, prompt:'Leave a note on the seat', hold:2, checkpoint:true, objective:'Leave him a note',
    say:L(`ray: What'll I put?
bonnie: "Waited till noon. Where were you?"
> any
ray: And I'll sign it. "Raymond Hamilton." There. That's the first time I ever signed my name to a thing I really did.
dunning: Obstructing a hydrant. That is one dollar. I do not care whose it is, I only write down the number.`) },
  { type:'race', checkpoints:[road('dallas_paper',0),road('dallas_bank',0),road('dallas_speakeasy',0),road('hoover_camp',0)], laps:1, rivals:[], inVehicle:true, timeLimit:170, heat:1.5, checkpoint:true, music:'chase', objective:'Out over the bridge, by way of every newspaper office, bank and barber in Dallas, with Raymond on the running board, waving. Let him have it till the bridge',
     say:[['ray','You see that? Three police cars! For me!'],['bonnie','For us, Ray.',{any:true,kelly:'For US, Raymond! ...Oh, let him have it.'}],['ray','...Let me have it till the bridge.']] },
  ],
  rewards:{money:120,sympathy:1,fame:4,items:{whiskey:1,cigar:2},unlock:{flags:{loyal_raymond:true}}},
  medals:[clean,unseen,quick(18)],
  news:{headline:"CAPTAIN'S NOON APPOINTMENT GOES UNKEPT",body:'Capt. Roy Teller and nine officers spent Friday at the Farmers Market, where a tip had promised them Clyde Barrow. They came away with a parking summons, issued by Sgt. W. Dunning.'},
  epilogue:'Raymond Hamilton left the gang before the winter was out, over money, or a girl, or his name. He wrote to the newspapers to say that he was nobody\'s partner.' },

// 10 ------------------------------------------------------------------------------------------------------------- HENRY, FEBRUARY 1934
{ id:'sm_gang_henry_fish', title:'Fish for Friday', kind:'side', theme:'gang', chapter:5, date:'Gibsland, late March 1934',
  giver:{name:'Henry Methvin',preset:'henry_methvin',location:'cole_house'},
  requires:{missions:['st_28_the_quiet_man'],afterDay:745,heatMax:2},
  blurb:'Henry wants to carry money home to his folks without the sheriff noticing. The best disguise in Bienville Parish is a string of fish.',
  setup:{hour:6,weather:'fog',companions:['henry_methvin']},
  stages:[
   talk([
    ['henry_methvin','I got a hundred and ten dollars. It\'s for the note on the place. I can\'t just walk up to it. Everybody down here sees everybody.'],
    ['clyde','So how do we get in?',{any:true,dillinger:'So what\'s the play? How do we walk in?'}],
    ['henry_methvin','With fish. Folks see a man with a bucket, they look at the bucket. That\'s how Daddy moves his liquor.'],
    ['bonnie','That\'s the most I ever heard you say at one time, Henry.',{any:'That\'s the most you ever said at one time, Henry.'}],
    ['henry_methvin','Yes, ma\'am. I was working up to it.',{any:'Yes, {sir|ma\'am}. I was working up to it.'}],
   ],{with:'henry_methvin'}),
   { type:'goto', at:'bayou_camp', radius:16, checkpoint:true, objective:'Find Remy Thibodeaux at the Trapper Camp',
     spawn:[who('remy',near('bayou_camp',7,-6),'sit')] },
   talk([
    ['remy','Henry Methvin. Your mama said you were in Texas, in the jail. Your papa said Kansas, in the wheat. I said to myself, one day they must agree on a story.'],
    ['henry_methvin','We need fish, Remy.'],
    ['remy','And I need you to look like you need fish. Sit. The sheriff comes by at seven, for his bass. Don\'t wave at him. Nobody waves at Amos.'],
   ],{with:'remy'}),
   { type:'minigame', game:'fishing', opts:{at:'bayou_camp',species:'catfish',count:3}, checkpoint:true, objective:'Catch supper on Black Lake Bayou, and look innocent' },
   talk([
    ['kern','Morning, Remy. Morning, folks. Anything biting?'],
    ['bonnie','Only the mosquitoes, Sheriff.',{any:true,floyd:'Just the bugs, Sheriff.',kelly:'Not a nibble. No, sir. We\'re nobody. Fishing.'}],
    ['kern','This early? You must be from away.'],
    ['kern','I grew up on this water. It\'s a funny thing about a bayou. It looks like it goes everywhere. But there\'s only the one road in to most any place, and it\'s the same road out.'],
    ['kern','You all enjoy your fish. Henry, put your hat on, son. Your ears are cold.'],
    ['henry_methvin','...He knew me.'],
    ['remy','Of course he knew you. The question is why he said so.'],
   ],{with:'kern',spawn:[who('kern',near('bayou_camp',-14,8),'idle',{weapon:'revolver',faction:'police'})]}),
   { type:'interact', key:'watcher_0', prompt:'Give him the second biggest fish', hold:1.5, checkpoint:true, objective:'Two parish deputies are watching the Methvin farm from the road, and have had no breakfast. You cannot hide nine pounds of catfish. So do not',
     spawn:[ped('watcher','deputy','Parish deputy',near('methvin_farm',34,-24),'guard',{count:2,spread:14,weapon:'shotgun',faction:'police'}),who('ivy',near('methvin_farm',18,5),'idle')], say:[['watcher_0','Who are you folks?'],['bonnie','Hungry. Same as you. That one\'s got a good cheek on it.',{any:true}],['watcher_1','We\'re supposed to write down who comes by.'],['watcher_0','Write down "fish".']] },
   talk([
    ['ivy','Is that catfish? Well, come in off the porch, all of you, before the whole parish eats it with us.'],
    ['ivy','Henry, a word. In the back. You folks sit. There\'s coffee. The stove wants wood, if anybody is cold.'],
   ],{with:'ivy'}),
   { type:'interact', at:inside('methvin_farm',2,3), prompt:'Take a stick from the wood box', hold:2, checkpoint:true, objective:'Put a stick of wood in the stove' },
   talk([
    ['bonnie','Clyde. This was under the kindling. It\'s typed.',{any:'This was under the kindling. It\'s typed.',bonnie:'{other}. This was under the kindling. It\'s typed.',st_clair:'This was under the kindling. It\'s typed. Nobody types to a farmer unless they want something.'}],
    ['bonnie','"...in consideration of which, the said Henry Methvin shall receive from the State of Texas a full pardon..." And then there\'s a line for a name. And another line.',{any:true,st_clair:'"...in consideration of which, the said Henry Methvin shall receive from the State of Texas a full pardon..." That\'s a contract. And there\'s a line for a name. And another line.'}],
    ['clyde','In consideration of what?',{any:true,nelson:'In consideration of WHAT?',if:{party:2}}],
    ['bonnie','The page before isn\'t here.',{any:true,if:{party:2}}],
   ],{with:'henry_methvin'}),
   { type:'choice', prompt:'The voices in the back room have stopped.', options:[
     {id:'ask',text:'Put it on the table, and ask Henry.',goto:'ask',effects:{flags:{gang_henry_asked:true}}},
     {id:'burn',text:'Put it in the stove.',goto:'burn',effects:{flags:{gang_henry_burned:true}}},
     {id:'back',text:'Put it back under the kindling, and say nothing.',goto:'back',effects:{flags:{gang_henry_silent:true}}} ]},
   label('ask'),
   talk([
    ['henry_methvin','That\'s Daddy\'s. That\'s just talk. A man came. Folks come and say things.'],
    ['clyde','What did you say back?',{any:true,nelson:'And what\'d YOU say?'}],
    ['henry_methvin','I said I owed you. You got me out of Eastham. I said that.',{any:'I said I owed you. You got me out of Eastham, you folks. I said that.'}],
    ['bonnie','Look at me, Henry. Did you sign anything?',{any:true,ma_barker:'You look at me, Henry. Did you put your name to anything?'}],
    ['henry_methvin','No, ma\'am. I can\'t hardly write.',{any:'No, {sir|ma\'am}. I can\'t hardly write.'}],
   ],{with:'henry_methvin'}),
   jump('visitor'),
   label('burn'),
   talk([
    ['ivy','That stove is drawing well.'],
    ['clyde','You had some damp paper in the box, Mr. Methvin. I got rid of it for you.',{any:'You had some damp paper in the box, Mr. Methvin. It\'s gone now.',clyde:'You had some damp paper in the box, Mr. Methvin. I got rid of it for you.',nelson:'You had some paper in with your wood, mister. Now you don\'t.'}],
    ['ivy','Did you. Well. Paper is easy come by.'],
   ],{with:'ivy'}),
   jump('visitor'),
   label('back'),
   talk([
    ['bonnie','You\'re not going to say anything?',{any:true,nelson:'You\'re not going to SAY anything? I\'ll say something!',if:{party:2}}],
    ['clyde','If he\'s going to do it, he\'ll do it. If he\'s not, I\'d have called him a Judas over his mother\'s table.',{any:'If he\'s going to do it, he\'ll do it. If he\'s not, somebody would have called him a Judas over his mother\'s table.'}],
    ['bonnie','That\'s not a reason. That\'s being tired.',{any:true,st_clair:'That isn\'t a reason. That\'s being tired. I\'d not do business tired.',if:{party:2}}],
   ],{with:'henry_methvin'}),
   label('visitor'),
   { type:'interact', key:'remy', prompt:'Speak to Remy', hold:1, checkpoint:true, objective:'Remy is waiting at the tree line',
     spawn:[who('remy',near('methvin_farm',-28,24),'idle')] },
   talk([
    ['remy','I didn\'t like to say it in front of the boy. There\'s a man at Rosa\'s. Tall, gray hat, quiet as a church. Three mornings he\'s had the pie. He doesn\'t ask about people. He asks about roads.'],
    ['remy','Now, a man who asks about people, he wants people. A man who asks about roads already knows which people.'],
   ],{with:'remy'}),
   { type:'goto', at:near('gibsland_cafe',28,2), radius:12, stealth:true, checkpoint:true, objective:"Get a look at Rosa's Cafe, from a distance",
     spawn:[ped('gray','hamer','Man in the gray hat',near('gibsland_cafe',3,2),'idle',{weapon:'rifle',faction:'ranger',essential:true}),who('rosa',inside('gibsland_cafe',2,-3),'work')] },
   { type:'photograph', key:'gray', objective:'Photograph the man in the gray hat', failIf:[{detected:true}],
     say:[['rosa','More coffee, Captain?'],['bonnie','That\'s the hat, Clyde. That\'s him. He ought to be chasing our lettuce across two states.',{any:'That\'s the hat. That\'s him. He ought to be chasing our lettuce across two states.',bonnie:'That\'s the hat, {other}. That\'s him. He ought to be chasing our lettuce across two states.'}]], onDone:{flags:{gang_saw_hamer:true}} },
   { type:'follow', key:'gray_car', min:30, max:150, spawn:[ped('gray','hamer','Man in the gray hat',road('gibsland_cafe',14,3),'drive',{weapon:'rifle',faction:'ranger',essential:true}),car('gray_car','ford_v8_sedan','gibsland_cafe',14,{color:'#2b2d30',driver:'gray'})], path:['gibsland_cafe','gibsland_church','methvin_farm','ambush_site'], checkpoint:true, music:'tension', objective:'He is leaving. Keep his car in sight and see which road he likes', failIf:[{heatAbove:2.5},{distance:{key:'gray_car',m:260}}], onFail:{flags:{gang_hamer_nod:true}},
     say:[['clyde','He\'s not hurrying. He\'s stopped at that rise. He\'s getting out. He\'s just standing there.',{any:true,nelson:'He\'s not hurrying. He\'s stopped on that rise. He\'s getting out. What\'s he DOING? He\'s just standing there.'}],['bonnie','What is he looking at?',{any:true,if:{party:2}}],['clyde','Nothing. Pine trees. It\'s only a road.',{any:true}]] },
  jump('nod','gang_hamer_nod'),
  jump('back_home'),
  label('nod'),
  { type:'dialogue', checkpoint:true, music:null, lines:L(`clyde: He's stopped. He's looking at us in his mirror.
> any
bonnie: What's he doing?
> any
> if party 2
clyde: He touched his hat.
> any
bonnie: Why isn't he turning round? Why wouldn't he chase us?
> any: Why isn't he turning round? He could chase us. Why wouldn't he?
clyde: Because he's not in any hurry.
> any`) },
  label('back_home'),
   { type:'goto', at:'cole_house', radius:16, checkpoint:true, objective:'Go back to the empty Cole house' },
   talk([
    ['henry_methvin','Mama said to thank you for the fish.'],
    ['henry_methvin','She asked was I eating. She asked was I sleeping. She didn\'t ask was I coming home. I kept waiting on it.'],
    ['bonnie','What would you have said?',{any:true,ma_barker:'And what would you have said to her?'}],
    ['henry_methvin','I was working up to it.'],
   ],{with:'henry_methvin'}),
  ],
  rewards:{money:35,sympathy:1,fame:1,items:{jerky:2,moonshine:2},unlock:{flags:{loyal_henry_methvin:true}}},
  medals:[unseen,clean,quick(18)],
  epilogue:'The rise on the Sailes road gives a clear view for half a mile in both directions. A man could stand there a good while, choosing a tree.' },

// 11 ------------------------------------------------------------------------------------------------------------- HENRY, APRIL 1934
{ id:'sm_gang_henry_dove', title:'Dove Road, Afterward', kind:'side', theme:'gang', chapter:6, date:'Grapevine, mid-April 1934',
  giver:giver('greer','west_dallas_church'),
  requires:{missions:['sm_gang_henry_fish','st_29_easter'],afterDay:771,heatMax:3},
  blurb:'Two young officers were shot on Dove Road at Easter. The papers say Bonnie did it, and laughed. Henry has been sitting in the back pew for three nights.',
  setup:{hour:16,weather:'cloudy'},
  stages:[
   talk([
    ['greer','He comes in after dark and he sits by the door. I asked him was he praying. He said, no sir, he was only sitting. I have been a pastor a long time. That is generally where it starts.'],
    ['bonnie','What does he want, Pastor?',{any:true,blanche:'What is it that he wants, Pastor?'}],
    ['greer','He wants to go back out to that road. I told him that a man may lay down flowers anywhere. He said it had to be there. I think you had better take him, before he walks.'],
    ['greer','I will say one thing to you, Clyde Barrow. I christened half this street. Those two boys were christened too.',{any:'I will say one thing, and I would say it to Clyde Barrow in this room or out of it. I christened half this street. Those two boys were christened too.'}],
   ],{with:'greer',spawn:[who('greer',inside('west_dallas_church',0,-7),'idle'),ped('henry','henry_methvin','Henry Methvin',inside('west_dallas_church',3,7),'sit',{faction:'gang',essential:true})]}),
   { type:'escort', key:'henry', at:near('grapevine_road',-26,24), checkpoint:true, music:'sorrow', objective:'Take Henry to Dove Road',
     spawn:[ped('watch','deputy','Highway patrolman',near('grapevine_road',28,-20),'guard',{weapon:'rifle',faction:'police'})],
     say:[['henry','You said, "Let\'s take them." You said it, sir.',{any:'It was only a word. "Let\'s take them." That\'s all I heard, sir. "Let\'s take them."',clyde:'You said, "Let\'s take them." You said it, sir.'}],['clyde','I meant take them for a ride. Like the others. Let them off in the next county, with their hats.'],['henry','I know that now.',{if:{cast:'clyde'}}],['bonnie','Hush, both of you. Please.',{any:'Hush, now. Please.'}]] },
   { type:'dialogue', with:'watch', checkpoint:true, music:'sorrow', objective:'There is a patrolman beside the place, with his cap under his arm. There is no other way to it but past him', lines:[
     ['watch','Family?'],['henry','No, sir. I only... no, sir.'],['watch','There\'s been a lot come who aren\'t. I had the locker next to Howard\'s. He was to be married on the thirteenth.'],['henry','Yes, sir. I read that.'],['watch','Go ahead, son. Take your hat off. ...You did already.']] },
   { type:'interact', at:near('grapevine_road',-3,3), prompt:'Wait while Henry lays down the flowers', hold:5, objective:'Stay with Henry',
     say:[['henry','Patrolman Tom Weldon. Patrolman Howard Lusk. I learned them off the paper. I had Mama\'s cousin read it me till I had them right.']] },
   talk([
    ['clara','You need not get up. I come every day. There is generally someone.'],
    ['henry','Ma\'am.'],
    ['clara','Did you know Howard?'],
    ['henry','No, ma\'am. I only met him the once.'],
    ['clara','He was like that. People met him once and came all this way. We were to be married on the thirteenth. I have the dress. I wore it to the funeral instead, because I could not think what else it was for.'],
    ['clara','They say she laughed. That Parker girl. I lie awake trying to think what could have been funny.'],
    ['bonnie','Nobody laughed.',{any:true,blanche:'Nobody laughed, honey.'}],
    ['clara','How would you know?'],
   ],{with:'clara',checkpoint:true,spawn:[ped('clara','woman_town','Marie Tolland',near('grapevine_road',6,9),'idle',{essential:true})]}),
   { type:'chase', key:'henry', distance:4, path:['grapevine_road','grapevine_store','grapevine_bank'], checkpoint:true, objective:'Henry has bolted. Catch up with him' },
   talk([
    ['henry','She was talking to me nice. She was being nice to me!',{any:'Miss Bonnie was talking to me nice. She was being nice to me!'}],
    ['clyde','I know it.',{any:'We know it.',clyde:'I know it.'}],
    ['henry','She told me I was in the good part. That was the last thing anybody said. Then there was motorcycles, and you said that, and I had the rifle. That\'s all. That\'s all it was. It was as long as it takes to say it.',{any:'She told me I was in the good part. That was the last thing anybody said. Then there was motorcycles, and somebody said that, and I had the rifle. That\'s all. That\'s all it was. It was as long as it takes to say it.'}],
    ['bonnie','The farmer up the hill told the newspapers it was me.',{any:'The farmer up the hill told the newspapers it was Bonnie.',bonnie:'The farmer up the hill told the newspapers it was me.'}],
    ['henry','I know. I seen it. I seen it and I was glad, Miss Bonnie. God forgive me. I thought, well, then it\'s not me.',{any:'I know. I seen it. I seen it and I was glad. God forgive me. I thought, well, then it\'s not me.'}],
   ],{with:'henry'}),
  { type:'choice', prompt:'Opal Reeves would print a signed statement. It would clear Bonnie of this one, and hang Henry. The farmer who says he saw her laugh lives up that hill.', options:[
     {id:'write',text:'Ask him to write it down.',goto:'write',effects:{flags:{gang_henry_wrote:true},sympathy:3}},
   {id:'porch',text:'Go up and stand on the farmer\'s porch, and see what he saw.',goto:'porch',effects:{flags:{gang_porch:true},sympathy:4}},
     {id:'leave',text:'"They\'ll hang whichever of us they catch, Henry. Get in the car."',goto:'leave',effects:{flags:{gang_henry_spared:true}}} ]},

  label('porch'),
  { type:'goto', at:near('pritchard_farm',4,7), radius:7, onFoot:true, checkpoint:true, objective:'Climb the hill to the farmhouse porch', music:'tension',
    spawn:[ped('witness','farmer','The farmer on the hill',near('pritchard_farm',3,5),'sit',{essential:true})],
    say:[['henry','What\'ll I say to him?'],['clyde','Nothing. You\'re good at that.',{any:true}]] },
  talk(L(`witness: You'll be from the papers. You are the ninth this week. There's a chair.
bonnie: We'd like to hear about the girl.
> any
witness: Well. She stood over them. And then she... They had me show how she laughed, with a man holding up the lamp. They gave me two dollars, and I did it again.
henry: Did she laugh, mister?
witness: I heard motorcycles. Then I heard it. I was shelling peas. My wife says I never got up till after.
witness: You go and tell that to a man with a camera, when he's come all the way from Kansas City.`),{with:'witness',checkpoint:true}),
  { type:'photograph', at:{x:-812,z:-46}, checkpoint:true, objective:"Stand by his chair, and photograph Dove Road from the porch",
    say:L(`henry: That's trees.
bonnie: That's trees, and a barn, and a hill.
> any
clyde: You couldn't see that road from here if you were stood on the chimney.
> any
witness: ...No. I never said that you could. Nobody asked me that one.`) },
  { type:'goto', at:'dallas_paper', radius:8, checkpoint:true, heat:2, objective:'Take the plate to Opal Reeves. Every road into Dallas is being watched', music:'chase',
    spawn:[who('opal',inside('dallas_paper',2,-4),'work')] },
  talk(L(`opal: It's a picture of some trees.
bonnie: It's what he saw.
> any
opal: Oh. ...Oh, that's good. That's worse than anything I could write. That clears her of the laughing. It doesn't say who did it.
henry: It was me did it, ma'am.
opal: I have a very poor left ear, son. I'm going to print the trees. Page nine, under the hog prices, if my editor's drunk enough. Miss Tolland takes the Dispatch. I looked.`),{with:'opal'}),
  jump('away'),

   label('write'),
   { type:'interact', at:'grapevine_store', prompt:'Buy a pencil and hold the paper flat', hold:4, checkpoint:true, objective:"Go to the step of Grapevine General Store" },
   talk([
    ['henry','How do you spell "sorry"?'],
    ['bonnie','Two Rs.',{any:true}],
    ['henry','It doesn\'t look like enough, does it? Written down.'],
   ],{with:'henry'}),
   { type:'collect', keys:['statement'], checkpoint:true, objective:"Take Henry's statement", spawn:[{key:'statement',type:'pickup',item:'registered_mail',at:'grapevine_store',label:"Henry's statement, sealed",quest:true}] },
   { type:'deliver', item:'statement', at:'dallas_paper', checkpoint:true, heat:2, objective:'Take the statement to Opal Reeves. Every road into Dallas is being watched', failIf:[{heatAbove:4.5}],
     spawn:[who('opal',inside('dallas_paper',2,-4),'work')] },
   jump('opal_knows','gang_met_opal'),
   talk([['opal','Miss Parker. I expected you to be taller, or on fire.',{any:'You will be one of them. I expected somebody taller, or on fire.'}]],{with:'opal'}),
   jump('opal'),
   label('opal_knows'),
   talk([['opal','You brought me the boy with the overcoat. I hoped I\'d see you again. I didn\'t hope it\'d be about this.']],{with:'opal'}),
   label('opal'),
   talk([
    ['opal','This is real? He signed it?'],
    ['bonnie','He pressed so hard it went through.',{any:true}],
    ['opal','I\'ll take it to my editor tonight, and I\'ll tell you what he\'ll say. He\'s sold sixty thousand papers with you laughing. He has a cartoon.',{any:'I\'ll take it to my editor tonight, and I\'ll tell you what he\'ll say. He\'s sold sixty thousand papers with Bonnie Parker laughing. He has a cartoon.'}],
    ['opal','I\'ll get it in. Page nine, under the hog prices, perhaps. But I\'ll get it in. Miss Tolland takes the Dispatch. I looked.'],
   ],{with:'opal'}),
   jump('away'),

   label('leave'),
   { type:'enter', vehicle:'any', checkpoint:true, objective:'Get Henry back to the car' },
   { type:'race', checkpoints:['grapevine_store','west_dallas_church','west_dallas_store'], laps:1, timeLimit:240, heat:2, music:'chase', objective:'A patrolman has seen the car. Reach West Dallas before the roads are closed',
     say:[['henry','She\'ll keep on lying awake.'],['clyde','Yes.',{any:true}],['henry','And you\'ll let them say it was Miss Bonnie.',{any:'And we\'ll let them say it was Miss Bonnie.',clyde:'And you\'ll let them say it was Miss Bonnie.'}],['bonnie','They were going to say something, Henry.',{any:true}]] },

   label('away'),
   { type:'escape', heatBelow:1, checkpoint:true, music:'tension', objective:'Lose the police' },
   { type:'escort', key:'henry', at:'west_dallas_church', checkpoint:true, music:'sorrow', objective:'Take Henry back to Eagle Ford Chapel' },
   jump('ivy_end','gang_henry_asked'),
   talk([
    ['greer','Did he do what he went for?'],
    ['bonnie','I don\'t know what he went for.',{any:true,floyd:'I don\'t know as he knew himself, Pastor.'}],
    ['greer','I left the lamp on by the back pew. You might tell him so. It is on for all of you, if it comes to that. There is no charge, and I would have to ask for the guns.'],
   ],{with:'greer'}),
   jump('end'),
   label('ivy_end'),
   talk([
    ['henry','Miss Bonnie? That paper you found at Daddy\'s. If a man signed one of those, it\'d be so it was finished. It wouldn\'t be that he hated anybody.',{any:'That paper you found at Daddy\'s. If a man signed one of those, it\'d be so it was finished. It wouldn\'t be that he hated anybody.'}],
    ['bonnie','Did you sign it, Henry?',{any:true}],
    ['henry','I only said, if a man did.'],
    ['greer','The lamp is on by the back pew, children. It is on for all of you.'],
   ],{with:'henry'}),
   label('end'),
  ],
  rewards:{money:0,sympathy:2,fame:0,items:{coffee:1},unlock:{flags:{loyal_henry_methvin:true}}},
  medals:[clean,unseen,quick(16)],
  news:{headline:'FLOWERS ON DOVE ROAD',body:'A bunch of wildflowers with no card was found on Dove Road near Grapevine, where Patrolmen Tom Weldon and Howard Lusk fell on Easter Sunday. Miss Marie Tolland, who was to have married Patrolman Lusk, has asked that they be left where they are.'},
  epilogue:'The officers, and Miss Tolland, are given other names here. The men they stand for were twenty-six and twenty-two. The farmer\'s story was printed everywhere. In time it was found that he could not have seen it.' },

],{
 sm_gang_ray_suit:{cast:['clyde','bonnie']},
 sm_gang_wd_nickel:{cast:['clyde','bonnie']},
 sm_gang_wd_thursday:{cast:['clyde','bonnie']},
 sm_gang_buck_honest:{cast:['clyde','bonnie']},
 sm_gang_blanche_snowball:{cast:['clyde','bonnie']},
 sm_gang_buck_supper:{cast:['clyde','bonnie']},
 sm_gang_blanche_testimony:{cast:['clyde','bonnie'],text:{
  'Wind and dust closed':'Wind and dust closed every road at Boise City on Sunday evening. Nurse June Hadley reports that the relief milk came through in the worst of it, by the kindness of some people who gave no names and drove without headlamps.'}},
 sm_gang_third_july:{cast:['clyde','bonnie'],limp:true,text:{
  'Bonnie\'s leg is bad':'Somebody here has good manners. Pay the fine to the one honest man in the building.'}},
 sm_gang_ray_marker:{cast:['clyde','bonnie'],limp:true},
 sm_gang_henry_fish:{cast:['clyde','bonnie'],limp:true},
 sm_gang_henry_dove:{cast:['clyde','bonnie'],limp:true},
});
