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
// Vehicles stand at the curb, d metres along the road from the door, facing along it.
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
 finch:['doctor','Doc Hollis Finch','hollis_finch'],rosa:['waitress','Rosa Pomeroy','rosa_canfield'],kern:['deputy','Sheriff Amos Kern','amos_kern'],remy:['hobo','Remy Thibodeaux','remy_thibodeaux'],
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
  blurb:'Raymond Hamilton wrote to a newspaper to complain that it never prints his name. Now somebody has answered him.',
  setup:{hour:15},
  stages:[
   talk(L(`ray: The Dispatch wrote about our robbery again. "Clyde Barrow, Bonnie Parker, and an unidentified youth." The unidentified youth is me!
    clyde: Be glad they don't know your name, Ray. The police don't know it either.
    > any
    > nelson: You want a name in the paper? They call me "Baby Face" in there. You can have it.
     > dillinger: Be glad they don't know your name, Ray. I'm in the papers every day, and I can't walk down a street any more.
     > kelly: I know how you feel, Raymond. I'd hate it if they left my name out. But the police don't know who you are, and that's worth something.
    ray: I want people to know it. So I wrote to the Dispatch, and a reporter named Opal Reeves answered. "Interveiw. Palace Movie House, six o'clock, third row. Wear something we will know you by."
    bonnie: You told a newspaper who you are and where to write to you?
    > any
     > kelly: You wrote to them yourself? My wife does that for me. Did you send a photograph?
     > st_clair: I write to newspapers, too, Raymond. But I never tell them where I am going to be.
    ray: She only wants an interview. I've ordered a new suit for it at Worsted's, thirty-five dollars. Come with me while I pick it up.`),{with:'ray',spawn:[ped('ray','raymond','Raymond Hamilton',near('wd_camp',5,4),'idle',{faction:'gang',essential:true})]}),
   { type:'escort', key:'ray', at:'dallas_tailor', checkpoint:true, objective:'Take Raymond to Worsted & Sons downtown',
     spawn:[ped('tailor','man_town','Anton Lindqvist',inside('dallas_tailor',2,-3),'work',{essential:true,resident:'anton_lindqvist'})],
     say:L(`ray: When I was a kid there were five of us, and we had one overcoat. Whoever went to school that day wore it. My day was Thursday.
      clyde: You only went to school on Thursdays?
      > any
     > ma_barker: You only went to school on Thursdays? What did you do on the other days?
      ray: In winter, yes. That's why I like to have a good suit.`) },
   talk(L(`tailor: Your suit is ready, Mr. Hamilton. A policeman came in this morning and asked me what color it was.
    ray: You see? Even the police know who I am! It's ten to six. I'm going to the Palace.
    bonnie: Clyde, look at this letter. "Interview" is spelled wrong. I don't think a newspaper reporter wrote it. Let's ask Opal Reeves.
    > any: Look at this letter. "Interview" is spelled wrong. I don't think a newspaper reporter wrote it. We should ask Opal Reeves.
    > bonnie: Look at this letter, {other}. "Interview" is spelled wrong. I don't think a newspaper reporter wrote it. Let's ask Opal Reeves.
    > blanche: This letter spells "interview" wrong. A newspaper reporter wouldn't do that. We should ask Opal Reeves if she wrote it.
    > st_clair: I have had letters from Miss Reeves, and she can spell "interview". We should ask her if she wrote this one.
    `),{with:'tailor'}),
   { type:'goto', at:'dallas_paper', radius:9, onFoot:true, checkpoint:true, timeLimit:300, failMessage:'Opal Reeves has gone home.',objective:'Ask Opal Reeves at the Dallas Dispatch if she wrote that letter',
     spawn:[who('opal',inside('dallas_paper',2,-4),'work')] },
   talk(L(`opal: I never wrote to Raymond Hamilton, and I never got a letter from him. My mail has been arriving already opened. Captain Teller of the Dallas police has a cousin at the post office.
    clyde: Then the police wrote that answer, and they're waiting for Ray at the movie house.
    > any
     > nelson: Then it's a trap! The cops wrote that answer, and they're waiting for Ray at the movie house.
    opal: Yes. Get him out of there. If you manage it, bring him to me, and I'll give him a real interview.`),{with:'opal'}),
   { type:'interact', key:'plain_0', prompt:'"Peppermint, sir?"', hold:1.5, checkpoint:true, objective:"Three of Captain Teller's men are in the lobby, dressed as moviegoers. Put on the usher's cap, take his tray, and offer the man at the stairs a peppermint. You have to get past him to the projection room",
     spawn:[ped('plain','deputy','Man reading a program',near('dallas_theatre',4,2),'wander',{count:3,spread:7,weapon:'revolver',faction:'police'}),
      ped('ray','raymond','Raymond Hamilton',inside('dallas_theatre',0,3),'sit',{faction:'gang',essential:true}),ped('alvin','man_town','Alvin Stubb',roof('dallas_theatre',3,-7),'work',{essential:true})], say:L(`plain_0: How much are the peppermints?
      bonnie: Five cents, sir. You're holding your program upside down.
      > any
      plain_1: Quiet. Is Hamilton still in the third row?
      plain_0: Yes. We take him when the picture ends.`) },
   talk(L(`alvin: You can't come in here! This film catches fire very easily. Who are you?
    bonnie: We're friends of the man in the third row. The police are here to arrest him. Who are you?
    > any
    alvin: Alvin Stubb. I take the tickets and I run the projector. So that's why there are twelve policemen in the house. One of them came in on a child's ticket.
    clyde: Can you help us get him out?
    > any
    alvin: I could stop the picture, and then it's dark in there. I'm his size, so I could put on his suit and lead them away. Or you can ring the fire bell and take him out with the crowd.`),{with:'alvin'}),
   { type:'choice', prompt:'The police are watching Raymond\'s new suit. How will you get him out?', options:[
     {id:'alvin',text:'Stop the picture. Alvin puts on the suit and leads the police away',goto:'swap',effects:{flags:{gang_alvin_suit:true},sympathy:1}},
     {id:'bell',text:'Ring the fire bell and take Raymond out with the crowd',goto:'bell',effects:{sympathy:-1}} ]},
   label('swap'),
   { type:'interact', at:roof('dallas_theatre',3,-7), prompt:'Stop the projector', hold:2, checkpoint:true, objective:'Stop the projector, so that Raymond and Alvin can change clothes in the dark',
     say:L(`ray: I'm not giving him my suit. I only got it an hour ago!
      bonnie: The police know the suit, Ray. Take it off, or they'll arrest you.
      > any
     > ma_barker: The police know the suit, Raymond. Arms up, and take it off, or they'll arrest you.
      alvin: It fits me! I'll go out by the front door. You go out at the back.`) },
   { type:'photograph', key:'plain_0', checkpoint:true, objective:"The police are arresting Alvin across the street, because they think he is Raymond. Photograph it from the stage door",
     say:L(`alvin: (Across the street.) I'm Raymond Hamilton! You'll never hold me!
      ray: He's enjoying that. Will they lock him up?
      clyde: They'll let him go when they see he isn't you.
      > any`) },
   jump('car'),
   label('bell'),
   { type:'interact', at:inside('dallas_theatre',4,5), prompt:'Pull the fire bell', hold:1, checkpoint:true, heat:2, objective:'Ring the fire bell',
     say:L(`ray: They're all running! Did they hear I was in here?
      clyde: They think the building's on fire, Ray. Come on!
      > any
     > nelson: They think the building's on fire! Move, Ray!`) },
   label('car'),
   { type:'enter', vehicle:'coupe', music:'chase', heat:1.5, objective:'Get Raymond to the car around the corner', spawn:[car('coupe','ford_model_a','dallas_theatre',40,{color:'#2c3a2e'})] },
   { type:'escape', heatBelow:1, checkpoint:true, objective:"Lose Captain Teller's men" },
   { type:'escort', key:'ray', at:'dallas_paper', checkpoint:true, objective:'Take Raymond to Opal Reeves for a real interview' },
   talk(L(`opal: Sit down, Mr. Hamilton. Why do you want your name in the paper so badly?
    ray: So people know who I am when I walk in.
    opal: Why does that matter to you?
    ray: I went to school in a coat that was my sister's. Her name was sewn in the collar, and I sat on it so the others wouldn't see. Don't print that.
    opal: That's the part I would like to print.`),{with:'opal'}),
   { type:'choice', prompt:'Opal has room for one thing in tomorrow\'s paper. What should she print?', options:[
     {id:'name',text:'Raymond\'s name and photograph, as he asked',goto:'name',effects:{flags:{gang_ray_named:true},heat:1}},
     {id:'coat',text:'The story of the overcoat, without his name',goto:'coat',effects:{flags:{gang_ray_coat:true},sympathy:5}} ]},
   label('name'),
   { type:'photograph', key:'ray', objective:"Take Raymond's portrait for the front page" },
   talk(L(`opal: This will be on the front page tomorrow, with your name under it.
    ray: Good! Now everybody will know me.
    clyde: So will every policeman in Texas, Ray.
    > any
     > dillinger: So will every policeman in Texas, Ray. I know what that's like.`),{with:'opal'}),
   jump('end'),
   label('coat'),
   talk(L(`ray: "A boy in West Dallas went to school on Thursdays, when it was his turn to wear the coat." She doesn't say that it's me.
    bonnie: That's why it's safe to print, Ray.
    > any
    ray: I know. I still wish it had my name on it.`),{with:'ray'}),
   label('end'),
   { type:'goto', at:'wd_camp', radius:18, objective:'Go back to the Trinity River Camp',
     say:L(`ray: Nobody ever asked me about that coat before.
      clyde: Next time you want to write to a newspaper, Ray, ask us first.
      > any
      ray: All right. I will.`) },
  ],
  rewards:{money:45,sympathy:2,fame:4,items:{cigar:2},unlock:{flags:{loyal_raymond:true,gang_met_opal:true}}},
  medals:[unseen,clean,quick(14)],
  news:{headline:'POLICE STOP PICTURE AT PALACE; TWELVE ASK FOR THEIR MONEY BACK',body:'The six o\'clock showing at the Palace was stopped in the second reel last night while police searched the house. Capt. Roy Teller says that nobody was arrested. The management will not refund twelve policemen, one of whom came in on a child\'s ticket.'},
  epilogue:'Raymond\'s own letter turned up at the Dispatch a week later. It is nine pages long, and he confesses in it to four robberies he had nothing to do with.' },

// 2 -------------------------------------------------------------------------------------------------------------- W.D., JANUARY 1933
{ id:'sm_gang_wd_nickel', title:'A Nickel a Month', kind:'side', theme:'gang', chapter:2, date:'Deep Ellum, January 1933',
  giver:giver('moses','dallas_barber'),
  requires:{flags:{gang_wd_jones:true},afterDay:305,beforeDay:540,heatMax:2},
  blurb:"W.D. Jones climbed into a pawn shop through the coal chute and has not come out. A policeman is sitting in the shop.",
  setup:{hour:20,weather:'cloudy'},
  stages:[
   talk(L(`moses: Sit in my chair, Mr. Barrow, and look out of the window. That is Sol Adler's pawn shop across the street. Your friend W.D. is inside it.
    > any: Sit in my chair, {name}, and look out of the window. That is Sol Adler's pawn shop across the street. Your friend W.D. is inside it.
    > bonnie: Sit in my chair, Miss Parker, and look out of the window. That is Sol Adler's pawn shop across the street. Your friend W.D. is inside it.
    clyde: W.D.? What's he doing in there?
    > any
    moses: I don't know. He went down the coal chute at six o'clock, and he hasn't come out. Sergeant Dunning is in the shop, too. He drinks coffee with Mr. Adler every Tuesday.
    bonnie: Does the sergeant know W.D. is in the cellar?
    > any
    moses: Not yet. Please get the boy out before he does. I don't want anybody shot on this street.`),{with:'moses',spawn:[who('moses',inside('dallas_barber',2,-2),'work'),who('sol',inside('dallas_pawn',2,-4),'sit'),who('dunning',inside('dallas_pawn',-2,2),'sit',{weapon:'revolver',faction:'police'})]}),
  { type:'choice', prompt:'W.D. is in the cellar. Sol Adler and Sergeant Dunning are in the shop above him. How do you get to him?', options:[
    {id:'hatch',text:'Through the coal hatch in the alley, the way he went in',goto:'hatch'},
    {id:'shop',text:'Through the front door, as a customer with something to pawn',goto:'shop'} ]},
  label('hatch'),
   { type:'sneak', at:near('dallas_pawn',4,-14), detectors:['dunning','sol','beat'], checkpoint:true, objective:"Reach the coal hatch in the alley behind Sol Adler's pawn shop", failIf:[{detected:true}],failMessage:'The patrolman has seen you in the alley.',
     spawn:[ped('beat','deputy','Beat patrolman',near('dallas_pawn',-8,-14),'wander',{weapon:'revolver',faction:'police'})],
     say:[['moses','There is a patrolman in the alley, too. Keep away from the ash cans. They are loud if you knock them.']] },
   { type:'minigame', game:'lockpick', opts:{difficulty:2,at:near('dallas_pawn',4,-14)}, objective:'Pick the padlock on the coal hatch' },
  jump('below'),
  label('shop'),
  { type:'goto', at:'dallas_pawn', radius:6, onFoot:true, checkpoint:true, objective:"Go into Sol Adler's shop by the front door",
    spawn:[ped('beat','deputy','Beat patrolman',near('dallas_pawn',-8,-14),'wander',{weapon:'revolver',faction:'police'})] },
  talk(L(`sol: I am closing. What do you want to pawn?
clyde: This watch. It was my uncle's.
> any
     > dillinger: This watch. A man gave it to me in a bank.
sol: It doesn't run. I can't give you anything for it. But I will give you a quarter if you bring up some coal. My stove is going out, and I have a bad back.
clyde: Where's the coal?
> any
sol: In the cellar. The stairs are behind you. Take your time.
dunning: Shut the cellar door after you. There's a draft.`),{with:'sol'}),
  label('below'),
   { type:'goto', at:cellar('dallas_pawn',0,3), radius:5, onFoot:true, stealth:true, objective:'Go down into the cellar and find W.D.',
     spawn:[ped('wd_jones','wd_jones','W.D. Jones',cellar('dallas_pawn',-2,-2),'cower',{faction:'gang',essential:true})] },
   talk(L(`wd_jones: Don't be mad at me. I'm not stealing. I came to look for my daddy's watch.
    clyde: Why would your daddy's watch be in here?
    > any
     > ma_barker: Look at you, you're black with coal. Why would your daddy's watch be in here?
    wd_jones: He died when I was seven. We were living in a tent camp under the viaduct. Mama pawned his watch to Mr. Adler to pay for the coffin.
    bonnie: That was nine years ago, W.D. He's probably sold it.
    > any
    wd_jones: I know. I wanted to make sure. His old account books are on those shelves, but I can't read them.`),{with:'wd_jones'}),
   { type:'interact', at:cellar('dallas_pawn',3,-3), prompt:"Look for the name Jones in Sol's account books", hold:3, checkpoint:true, objective:"Search the shelves for the account book from 1923" },
  talk(L(`bonnie: Here it is. "December 1923. Mrs. Jones. One silver watch, not running. Loan, six dollars."
> any
bonnie: "January, paid five cents. February, paid five cents." Your mother is paying the loan back, W.D. She's come in every month for nine years.
> any
     > st_clair: "January, paid five cents. February, paid five cents." Your mother is paying the loan back, W.D. She's come in every month for nine years. I kept accounts for years, and I never saw anybody pay like that.
wd_jones: She told me she went to see a lady about some sewing.
clyde: So he can't have sold the watch. He's keeping it until she's paid for it.
> any`),{with:'wd_jones'}),
  { type:'survive', seconds:44, checkpoint:true, music:null, weather:'rain', objective:'Somebody has come into the shop above you. Keep still, and stay close to W.D.', failIf:[{distance:{key:'wd_jones',m:9}}],
    spawn:[ped('mama','woman_town','Mrs. Jones',inside('dallas_pawn',0,0),'idle',{essential:true})],
    say:L(`sol: Mrs. Jones! You walked here in this rain?
mama: It is the last Tuesday of the month, Mr. Adler. I always pay on the last Tuesday.
wd_jones: (Whispers.) That's my mama up there!
sol: Sit down by the stove and get warm.
mama: No, thank you. I have to walk home. Here is this month's five cents.
sol: That makes a hundred and eight payments. You owe me sixty cents more, and then the watch is yours.
mama: I know, Mr. Adler. Good night.`) },
  { type:'sneak', at:cellar('dallas_pawn',-4,4), radius:2.5, detectors:['dunning'], timeLimit:24, checkpoint:true, music:'tension', objective:'Sergeant Dunning is coming down for coal. Hide with W.D. behind the coal heap', failIf:[{detected:true}], onFail:{flags:{gang_dunning_cat:true}},
    spawn:[who('dunning',cellar('dallas_pawn',4,-1),'wander',{weapon:'revolver',faction:'police'})],
     say:[['dunning','(On the stairs.) That poor woman has holes in her shoes, Sol. I\'ll get your coal, and then I\'m going home.']] },
  jump('cat','gang_dunning_cat'),
  jump('ours'),
  label('cat'),
  talk(L(`dunning: I can see your boots, son. Stay where you are.
sol: (From above.) Walt? Who are you talking to?
dunning: Nobody, Sol. There's a cat in your cellar.
dunning: You're Mrs. Jones's boy. I'm off duty, and I didn't see you. But your mother walks four miles to pay a nickel. Don't you steal from this man.`),{with:'dunning',spawn:[who('dunning',cellar('dallas_pawn',1,1),'idle',{weapon:'revolver',faction:'civilian'})]}),
  label('ours'),
  talk(L(`bonnie: Here's the watch, W.D., wrapped up behind the book. Mr. Adler has had it repaired. It runs.
> any
wd_jones: And she only owes sixty cents.`),{with:'wd_jones',spawn:[who('dunning',inside('dallas_pawn',-2,2),'sit',{weapon:'revolver',faction:'police'})]}),
   { type:'choice', prompt:'W.D.\'s mother still owes sixty cents on the watch. The sergeant is back upstairs. What do you do?', options:[
     {id:'leave',text:'Put sixty cents in the account book and leave the watch for his mother to collect',goto:'leave',effects:{flags:{gang_wd_paid:true},money:-1,sympathy:4}},
     {id:'front',text:'Send W.D. upstairs to pay the sixty cents himself',goto:'front',effects:{flags:{gang_wd_paid:true},money:-1,sympathy:4}},
     {id:'take',text:'Take the watch without paying',goto:'take',effects:{flags:{gang_wd_took:true},sympathy:-2}} ]},

   label('leave'),
   { type:'sneak', at:near('dallas_pawn',-26,2), detectors:['dunning','sol','beat'], checkpoint:true, objective:'Get W.D. back up the coal chute without the patrolman seeing you', failMessage:'The patrolman has seen W.D.', failIf:[{detected:true},...dies('wd_jones')],
     say:[['wd_jones','I put the sixty cents in the book, and Miss Bonnie wrote "paid in full" next to it.',{any:'I put the sixty cents in the book, by Mama\'s name. Mr. Adler will see that it\'s paid.'}]] },
   jump('drain'),

   label('front'),
   { type:'interact', key:'sol', prompt:'Stand beside W.D. at the counter', hold:1, checkpoint:true, objective:'Go up into the shop with W.D.' },
   talk(L(`wd_jones: Mr. Adler, sir? I'm W.D. Jones. I want to pay the last sixty cents on my mama's watch.
    sol: You are her son. Five years ago I told her to take the watch and forget the rest. She was so angry that she did not speak to me for a month. I will send my boy after her to tell her that it is paid, and keep the watch here for her.
    dunning: Good evening, Mr. Barrow. I know who you are.
    > any: Good evening, {name}. I know who you are.
    clyde: Are you going to arrest us, Sergeant?
    > any
    dunning: I ought to. But that boy came up here to pay a debt. I'm going to finish my coffee, and that takes me four minutes. Then I'll come looking for you.`),{with:'sol'}),
   { type:'goto', at:'dallas_market', radius:30, timeLimit:240, checkpoint:true, onDone:{heat:.5}, failMessage:'The sergeant has finished his coffee and has seen you.',objective:'Get away from the pawn shop before the sergeant finishes his coffee', failIf:dies('wd_jones') },
   jump('drain'),

   label('take'),
   { type:'lose', key:'beat', distance:90, checkpoint:true, heat:1, music:'chase', objective:'The patrolman heard the hatch slam. Lose him', failIf:dies('wd_jones'),
     say:[['wd_jones','I\'ve got Daddy\'s watch, Mr. Clyde! It\'s running!',{any:'I\'ve got Daddy\'s watch! It\'s running!'}]] },

  label('drain'),
  { type:'escort', key:'wd_jones', at:onRoad('barrow_station',40,3), checkpoint:true, music:null, objective:'W.D. wants to see his mother home. Take him across the viaduct to catch up with her', failIf:dies('wd_jones'),
     say:L(`wd_jones: Mama's walking home by herself in the dark. Can we go after her?
      clyde: Yes. We'll catch up with her on the other side of the viaduct.
      > any
     > floyd: Yes. My mother walked everywhere, too. We'll catch up with her on the other side of the viaduct.`) },
  { type:'follow', key:'mama', path:[onRoad('barrow_station',-30,4),near('wd_camp',24,14),near('wd_camp',6,-5)], min:6, max:48, checkpoint:true, weather:'rain', objective:'Follow W.D.\'s mother home without letting her hear you', onFail:{flags:{gang_mama_heard:true}},
    spawn:[tail('mama','woman_town','Mrs. Jones','barrow_station',14,{essential:true})],
    say:L(`wd_jones: She always told me that somebody gave her a ride.
clyde: How far is it from here to the pawn shop?
> any
wd_jones: Two miles. So she walks four miles every time, just to pay five cents.
bonnie: Do you want to go and walk with her?
> any
wd_jones: No. She'd be ashamed if she knew I'd found out. I just want to see that she gets home.`) },
  jump('heard','gang_mama_heard'),
  jump('lamp'),
  label('heard'),
  talk(L(`mama: I can hear you, W.D. You drag your left foot when you walk.
mama: Come here and walk beside me. Your friends can come too.`),{with:'mama'}),
  { type:'escort', key:'mama', at:near('wd_camp',6,-5), objective:'Walk home with W.D.\'s mother' },
  label('lamp'),
  jump('mama_took','gang_wd_took'),
   talk(L(`mama: Mr. Adler's boy ran after me. He says that the watch is paid for, and that I can fetch it on Friday. Did you do that, W.D.?
    wd_jones: Yes, Mama. I found out about it today.
    mama: I wanted to pay the last sixty cents myself. But I'm glad you did it honestly.
    mama: The watch is yours now. Wind it every night, and don't wind it too tight.`),{with:'mama'}),
   jump('end'),
   label('mama_took'),
   talk(L(`wd_jones: Look, Mama. I got Daddy's watch back.
    mama: I still owe Mr. Adler sixty cents for it. Did you pay him?
    wd_jones: No, ma'am.
    mama: Then you stole it. I walked there a hundred and eight times so that nobody could say we stole it.
    mama: Give it to me. I'll take it back to Mr. Adler on Friday and finish paying.`),{with:'mama'}),
   label('end'),
  ],
  rewards:{money:20,sympathy:3,fame:1,items:{lockpick:1,coffee:1},unlock:{flags:{loyal_wd_jones:true,gang_moses_knows:true}}},
  medals:[unseen,clean,quick(12)],
  epilogue:'Mrs. Jones paid Sol Adler five cents a month for nine years, for a watch that he had lent six dollars on.' },

// 3 -------------------------------------------------------------------------------------------------------------- W.D., SPRING 1933
{ id:'sm_gang_wd_thursday', title:'They Are Coming Tomorrow', kind:'side', theme:'gang', chapter:3, date:'Joplin, first week of April 1933',
  giver:{name:'W.D. Jones',preset:'wd_jones',location:'joplin_hideout'},
  requires:{missions:['st_13_full_pardon'],flags:{st_joplin:false},afterDay:386,beforeDay:408,heatMax:2},
  blurb:'Somebody pushed a note under the door for W.D. four days ago. He cannot read, and he has only now asked for help.',
  setup:{hour:19,weather:'rain',companions:['wd_jones']},
  stages:[
   talk(L(`wd_jones: Miss Bonnie? Somebody pushed this note under our door. Would you read it to me?
    > any: Somebody pushed this note under our door. Would you read it to me?
    > bonnie: Miss Bonnie? Somebody pushed this note under our door. Would you read it to me?
    bonnie: "They know about the garage. They are coming for you in five days. Do not use the telephone. Burn this." When did this come, W.D.?
    > any
     > ma_barker: Give it here, and stand up straight. "They know about the garage. They are coming for you in five days. Do not use the telephone. Burn this." When did this come, W.D.?
    wd_jones: Four days ago. I can't read, and I didn't like to say so.
    clyde: Four days ago? So they're coming tomorrow, and we don't know who they are.
    > any
     > nelson: Four days ago, kid? They're coming tomorrow, and we don't know who they are!`),{with:'wd_jones'}),
   { type:'interact', at:near('joplin_hideout',2,3), prompt:'Hold the note up to the light', hold:2, checkpoint:true, objective:'Look at the note under the street lamp to find out who sent it',
     say:L(`bonnie: It's written on paper from a drug store. "H. Finch, Main Street." Doc Finch might know who wrote it.
      > any
     > blanche: It's written on paper from a drug store. "H. Finch, Main Street." I bought cough drops there last week. Doc Finch might know who wrote it.`) },
   { type:'goto', at:'platte_doctor', radius:8, onFoot:true, checkpoint:true, objective:'Show the note to Doc Finch at Main Street Drugs',
     spawn:[who('finch',inside('platte_doctor',2,-3),'work')],
     say:[['wd_jones','I can write my name, and I can read "Ford". I never learned the rest.']] },
   talk(L(`finch: Yes, this is my paper. I wrapped some cough drops in it for Josie Kemp. She works nights at the telephone exchange, upstairs at the railroad depot.
    bonnie: Then she must have heard something on the telephone. We'll go and ask her.
    > any`),{with:'finch'}),
   { type:'dialogue', with:'super', checkpoint:true, objective:'Get past the supervisor at the foot of the exchange stairs. W.D. has an idea', spawn:[ped('super','woman_town','Mrs. Hatch, supervisor',near('joplin_station',5,2),'wander'),ped('josie','woman_town','Josie Kemp',inside('joplin_station',4,-7),'work',{essential:true,resident:'josie_kemp'})], lines:[
     ...L(`super: Stop there. Visitors aren't allowed in the telephone exchange.
      wd_jones: I'm not a visitor, ma'am. I've come to catch the mouse. Don't move! It's by your foot!
      super: (From the top of a chair.) Go up, then! Catch it, and be quick!`)] },
   talk(L(`josie: I wrote that note four days ago! Why did you take so long to come?
    wd_jones: I'm sorry, miss. I can't read. I only found out today what it said.
    josie: A man keeps telephoning the sheriff in the next county. He says that he's Chief Maddox of the Joplin police, and he asks for six deputies to raid your garage. But I know the chief's voice, and it isn't him.
    bonnie: So somebody is pretending to be the police. Do you know where he calls from?
    > any
    josie: From line nine. That line is supposed to be out of use. Look, he's calling now! Take the earpiece and listen.`),{with:'josie'}),
   { type:'wait', seconds:16, checkpoint:true, objective:'Listen in on line nine',
     say:L(`Voice on line nine: We're not waiting until tomorrow. We go to the garage tonight. I have six men, and police badges for all of them. The reward is eighteen hundred dollars, and we keep it all.
      Voice on line nine: And the girl at the telephone exchange is listening to us. Two of you go to the depot and stop her.
      josie: That's me! They're coming here!`) },
   { type:'defend', key:'josie', seconds:40, checkpoint:true, music:'shootout', objective:'Two of his men are on the stairs. Protect Josie', failIf:dies('josie'),
     waves:[{delay:3,spawn:[ped('stair','gangster','Man with a borrowed badge',near('joplin_station',-4,2),'hostile',{count:2,spread:3,weapon:'bat',faction:'criminal'})]}],
     say:[['josie','This is the Joplin exchange! We need help at the depot!']] },
   { type:'goto', at:near('commerce_mine',-20,-14), radius:7, onFoot:true, checkpoint:true, objective:'Line nine runs to the old mine office. Find out who is using the telephone there. Two of his men are on guard outside', spawn:[ped('badge','gangster','Man with a borrowed badge',near('commerce_mine',-6,-4),'guard',{count:2,spread:12,weapon:'shotgun',faction:'criminal'}),ped('slocum','drifter','Vern Slocum',near('commerce_mine',-24,-18),'idle',{weapon:'rifle',faction:'criminal',essential:true})] },
   { type:'photograph', key:'slocum', objective:"Photograph the man at the telephone",
     say:L(`clyde: I know him. That's Vern Slocum. He hunts wanted men for the reward money.
      > any
     > st_clair: I know him. That's Vern Slocum. He hunts people for the reward money. He once tried to sell me a woman who had run away from her husband.
      wd_jones: He's got a drawing of our apartment on the wall. It shows where we all sleep.`) },
   { type:'choice', prompt:'Slocum and his men will raid the garage in an hour, dressed as police. How do you stop them?', options:[
     {id:'law',text:'Ask Josie to connect you to the real Chief Maddox, and tell him',goto:'law',effects:{flags:{gang_slocum_jailed:true},sympathy:2,opinions:{orrin_maddox:4}}},
     {id:'mine',text:'Lead them into the Number Four mine tunnel and blow up the entrance behind them',goto:'mine',effects:{flags:{gang_mine_open:true}}} ]},

   label('law'),
   { type:'interact', key:'josie', prompt:'Telephone the Joplin police', hold:3, checkpoint:true, objective:'Go back to Josie at the exchange' },
   talk(L(`Chief Orrin Maddox: This is Chief Maddox. Who's calling?
    clyde: I won't give my name, Chief. Seven men are on their way to rob a garage apartment on the south side. They're wearing police badges, and one of them is using your name.
    > any
     > kelly: I'd love to tell you my name, Chief, but I can't. Seven men are on their way to rob a garage apartment on the south side. They're wearing police badges, and one of them is using your name.
    Chief Orrin Maddox: Using my name? I'll have every man I've got down there in ten minutes. Who lives in that apartment?
    clyde: I couldn't tell you, Chief.
    > any`),{with:'josie'}),
   { type:'survive', seconds:40, checkpoint:true, music:'tension', objective:"Turn out the lamps and keep still in the garage apartment while Chief Maddox arrests Slocum's men",
     say:L(`wd_jones: The real police are out in the yard, arresting the false ones.
      clyde: Keep away from the window. If Maddox sees us, he'll arrest us too.
      > any
     > ma_barker: Keep away from the window, W.D., and be quiet. If Maddox sees us, he'll arrest us too.`) },
   jump('school'),

   label('mine'),
   { type:'collect', keys:['stick'], checkpoint:true, objective:'Take a stick of dynamite from the box by the mine office', spawn:[{key:'stick',type:'pickup',item:'dynamite',at:near('commerce_mine',22,-20),label:'Stick of mine dynamite'}] },
   { type:'goto', at:mine('commerce_mine',0,14), radius:6, onFoot:true, heat:0, objective:'Let Slocum see you, and run into the tunnel',
     say:L(`clyde: Vern Slocum! Here I am! Come and get your reward!
      > any
      Vern Slocum: That's them! That's eighteen hundred dollars! After them!`) },
   { type:'plant', item:'dynamite', at:mine('commerce_mine',0,40), fuse:12, checkpoint:true, objective:'Set the dynamite at the tunnel props, then run for the far end' },
   { type:'goto', at:mine('commerce_mine',0,72), radius:8, timeLimit:14, failMessage:'The men have closed the way out.',objective:'Get out at the far side of the hill' },
   talk(L(`wd_jones: Are they dead?
    clyde: No. I can hear Slocum shouting. The entrance is blocked, so they can't get out.
    > any
    wd_jones: Will they have enough air?
    clyde: Plenty. The miners come to work at six, and they'll dig them out. We'll be safe until then.
    > any
     > floyd: Plenty. I've known a lot of miners. They come to work at six, and they'll dig them out. We'll be safe until then.`),{with:'wd_jones'}),

   label('school'),
   { type:'escort', key:'josie', at:'joplin_hideout', checkpoint:true, objective:'Slocum\'s men know Josie, so she cannot go back to work. Take her to the apartment until the morning train', failIf:dies('josie') },
   talk(L(`josie: I listen to people's calls every night, and I never told anybody what I heard until this week. I used to see you carrying the milk up for the lady downstairs. I didn't want you to be shot.
    wd_jones: I'm sorry you've lost your job because of us.
    josie: I'll find another one in Kansas City. They need telephone girls there. My train doesn't leave until morning. Would you like me to teach you some letters?
    wd_jones: Yes, please.
    josie: Sit here. We'll use the note. This is a B. It's the first letter in "burn this".`),{with:'josie'}),
  ],
  rewards:{money:40,sympathy:3,fame:2,items:{wire_cutters:1,coffee:1},unlock:{flags:{loyal_wd_jones:true,gang_josie_safe:true,gang_met_slocum:true}}},
  medals:[unseen,clean,quick(17)],
  news:{headline:'FALSE POLICE USED OLD MINE TELEPHONE',body:'The telephone company at Joplin has found an unlawful telephone wired into the old mine office, and six tin police badges beside it. Chief Orrin Maddox says that the man who used his name on the line sounded nothing like him.'},
  epilogue:'W.D. can write a B now. He is learning the next letters from road signs.' },

// 4 -------------------------------------------------------------------------------------------------------------- BUCK, MARCH 1933
{ id:'sm_gang_buck_honest', title:'Honest Work', kind:'side', theme:'gang', chapter:3, date:'Joplin, late March 1933',
  giver:{name:'Buck Barrow',preset:'buck',location:'joplin_hideout'},
  requires:{missions:['st_13_full_pardon'],flags:{st_joplin:false},afterDay:386,beforeDay:408,heatMax:1},
  blurb:'Buck has just come out of prison and has bought a car with honest money. The man who sold it to him had stolen it from the chief of police.',
  setup:{hour:21,companions:['buck']},
  stages:[
   talk(L(`buck: Come and look at my new car! I paid ninety dollars for it, and I have a signed bill of sale. It's the first car I ever bought instead of stole.
    clyde: You paid for a car?
    > any
     > nelson: You paid for a car? Why?
    buck: Yes. I promised Blanche that I'd never steal again, and I meant it.
    bonnie: Buck, there's a police siren under the hood. Who did this car belong to?
    > any
    buck: A siren? I don't know. Let's look in the glove box.`),{with:'buck',spawn:[car('maddox_car','plymouth','joplin_hideout',12,{color:'#1c2430',locked:false})]}),
   { type:'interact', at:{spawn:'maddox_car'}, prompt:'Look in the glove box', hold:2, checkpoint:true, objective:'Search the car to find out who owns it' },
   talk(L(`clyde: There's a pair of handcuffs in here, and a letter addressed to Chief Orrin Maddox. Buck, this car was stolen from the chief of police.
    > any
     > kelly: There's a pair of handcuffs in here, and a letter to Chief Orrin Maddox from his sister. She's coming to stay with him. Buck, this car was stolen from the chief of police.
    buck: Stolen? But I paid for it!
    bonnie: Who sold it to you?
    > any
    buck: A man named Royal Crabb, at the House of Lords saloon. He told me it was his aunt's car.
    clyde: Leave it in a ditch, and I'll steal you another one.
    > any: Leave it in a ditch, and we'll get you another one.
     > nelson: Leave it in a ditch. I'll get you two better ones tonight.
    buck: No. If the police find it in a ditch, they'll think I stole it, and I'll go back to prison. I'm taking it back to the police station.
    bonnie: Won't the chief see you?
    > any
     > dillinger: I've broken out of jails, but I never drove up to one on purpose. Won't the chief see you?
     > floyd: You're taking the police their own car? Won't the chief see you?
    buck: He plays cards until eleven. If we hurry, he'll never know that it was gone.`),{with:'buck'}),
   { type:'enter', vehicle:'maddox_car', objective:"Get in the chief's car" },
   { type:'deliver', vehicle:'maddox_car', at:'commerce_garage', checkpoint:true, objective:'Crabb painted over the police shield on the door. Drive to Commerce Motor Co. to have it cleaned', failIf:[{vehicleDestroyed:'maddox_car'},{heatAbove:2.5}],
     spawn:[ped('mechanic','worker','Night mechanic',inside('commerce_garage',2,-2),'work',{essential:true})],
     say:L(`buck: You know I broke out of prison once. Blanche asked me to go back and finish my time. So two days after Christmas I drove to the gate and knocked.
      clyde: I never understood why you did that, Buck.
      > any
     > dillinger: You knocked on the door of a prison? I spent years trying to get out of one. Why did you do that, Buck?
      buck: I wanted to live with her and not have to hide. That's why I can't be caught with this car.`) },
   { type:'interact', key:'mechanic', prompt:'Ask him to clean the paint off the door', hold:4, objective:'Speak to the mechanic',
     say:L(`mechanic: Somebody used barn paint on this. It'll come off. Do you want me to fill the tank, too?
      buck: Yes, please. And check the oil.`) },
   { type:'deliver', vehicle:'maddox_car', at:road('joplin_police',14,3), checkpoint:true, timeLimit:300, failMessage:'It is eleven, and the chief wants his car.',objective:'Leave the car in the yard beside the police station before eleven', failIf:[{vehicleDestroyed:'maddox_car'},{heatAbove:2.5}],
     spawn:[who('maddox',near('joplin_police',13,2),'sit',{weapon:'revolver',faction:'police'})],
     say:L(`clyde: Park it in the yard, leave the key in it, and walk away. Don't run.
      > any`) },
   talk(L(`maddox: Stop right there. I'm Chief Maddox, and that's my car. I've been sitting on this step since nine o'clock, waiting for it.
    buck: I'm bringing it back, sir.
    maddox: I can see that. You've washed it, too. In nineteen years, no thief ever brought me back a car. Tell me how you came to have it.`),{with:'maddox'}),
   { type:'choice', prompt:'Chief Maddox wants to know how Buck got the car.', options:[
     {id:'truth',text:'Tell him the truth: Royal Crabb sold it to Buck for ninety dollars',goto:'truth',effects:{flags:{gang_maddox_square:true},sympathy:3}},
     {id:'found',text:'"We found it on the road, Chief."',goto:'found',effects:{sympathy:0}},
     {id:'run',text:'Run',goto:'run',effects:{heat:2,sympathy:-1}} ]},

   label('truth'),
   talk(L(`maddox: Royal Crabb. He's sold stolen cars in this town for years, and I've never been able to prove it. He'll have heard by now that I'm looking for him.
    maddox: I won't ask who you are, because then I might have to arrest you. But if you catch Crabb and bring me his keys, I'll let you go.
    buck: You want me to help the police? Yes, sir!`),{with:'maddox'}),
   { type:'chase', key:'crabb_car', distance:12, path:['joplin_saloon','joplin_station','commerce_garage','red_crown'], checkpoint:true, music:'chase', objective:'Catch Royal Crabb before he drives out of Joplin',
     spawn:[ped('crabb','gangster','Royal Crabb','joplin_saloon','drive',{essential:true}),car('crabb_car','buick_roadster','joplin_saloon',10,{driver:'crabb',color:'#6b2f22'}),car('spare','ford_v8_sedan','joplin_police',-14,{locked:false})], failIf:dies('crabb') },
   { type:'hold_up', key:'crabb', objective:'Make Crabb give back the ninety dollars and hand over his keys', say:[['crabb','Don\'t shoot! I\'ll give you the money back! The keys are in the car!']], onDone:{money:90} },
   { type:'goto', at:'joplin_police', radius:12, objective:'Take the keys to Chief Maddox' },
   talk(L(`maddox: These keys fit three stolen cars in Crabb's shed. Now I can arrest him. I owe you people one favor, and only one.
    buck: Thank you, Chief.`),{with:'maddox'}),
   jump('home'),

   label('found'),
   talk(L(`maddox: You found it on the road, with a full tank. I don't believe you. But I've got my car back, so I'll let you go.
    maddox: The man who stole it is probably Royal Crabb. If he took money from you, he's at the House of Lords saloon right now, playing cards with it.`),{with:'maddox'}),
   { type:'goto', at:'joplin_saloon', radius:8, checkpoint:true, objective:'Find Royal Crabb in the back room of the House of Lords',
     spawn:[who('ruby',inside('joplin_saloon',3,-4),'work'),ped('crabb2','gangster','Royal Crabb',inside('joplin_saloon',-3,-5),'sit',{essential:true})] },
   talk(L(`buck: That's him! Crabb, you sold me a stolen car! I want my ninety dollars back.
    crabb2: I've put it on this table. If you want it, sit down and win it.
    ruby: Play cards or leave. I don't allow fighting in here.`),{with:'ruby'}),
   { type:'minigame', game:'poker', opts:{stake:90,opponent:'crabb2'}, objective:"Win back Buck's ninety dollars", onDone:{money:90} },
   jump('home'),

   label('run'),
   { type:'enter', vehicle:'maddox_car', timeLimit:30, checkpoint:true, music:'chase', objective:'The chief\'s own car is the nearest one. Get in and drive', onFail:{heat:1}, say:[['buck','I\'m sorry, Chief! I did bring it back!'],['maddox','Stop! That\'s my car! He\'s stealing it again!']] },
   { type:'deliver', vehicle:'maddox_car', at:road('joplin_station',10), arriveLate:true,timeLimit:150, checkpoint:true, objective:'Leave the chief\'s car at the railroad depot, where he will find it', failIf:[{vehicleDestroyed:'maddox_car'}], onFail:{heat:1},
     say:L(`buck: I'm going to leave him a note. "Dear Chief. I am sorry I took your car again."
      clyde: Don't sign it, Buck.
      > any`) },

   label('home'),
   { type:'goto', at:'joplin_hideout', radius:12, checkpoint:true, objective:'Take Buck home to Blanche',
     spawn:[ped('blanche','blanche','Blanche Barrow',inside('joplin_hideout',3,2),'idle',{faction:'gang',essential:true})] },
   talk(L(`blanche: It's past midnight, Buck. Where's the car you bought?
    buck: It was stolen, so I took it back to the man it belonged to.
    blanche: Did you know it was stolen when you bought it?
    buck: No, baby. I swear I didn't.
    blanche: Then you did right. Next time you buy a car, take me with you.`),{with:'blanche'}),
  ],
  rewards:{money:20,sympathy:3,fame:1,items:{tyre_kit:1,coffee:2},unlock:{flags:{loyal_buck:true}}},
  medals:[tidy,clean,quick(14)],
  news:{headline:"CHIEF'S AUTOMOBILE NEVER STOLEN, SAYS CHIEF",body:'Chief Orrin Maddox denies a report that his Plymouth was missing for nine hours yesterday. He would not say who had washed it.'},
  epilogue:'Buck kept the bill of sale in his wallet.' },

// 5 -------------------------------------------------------------------------------------------------------------- BLANCHE, LATE APRIL 1933
{ id:'sm_gang_blanche_snowball', title:'Snowball', kind:'side', theme:'gang', chapter:3, date:'After Joplin, late April 1933',
  giver:{name:'Blanche Barrow',preset:'blanche',location:'drive_diner'},
  requires:{missions:['st_16_thirteenth_of_april'],flags:{st_buck_wounded:false},afterDay:412,beforeDay:503,heatMax:2},
  blurb:'The papers say that Blanche ran screaming from the shooting at Joplin. She was running after her dog, and she wants to find him.',
  setup:{hour:20,weather:'fog',companions:['blanche']},
  stages:[
   talk(L(`blanche: Look at this newspaper. "A hysterical woman fled down the hill." I wasn't hysterical. When the police started shooting at us in Joplin, my dog Snowball ran out, and I ran after him.
    bonnie: Did you ever find him?
    > any
     > ma_barker: Of course you ran after him. Nobody should leave a dog behind. Did you ever find him?
    blanche: No. Buck pulled me into the car, and we had to leave him behind. I want to go back and find out if he's alive.
    clyde: The police will be watching that street, Blanche.
    > any
    blanche: I know. I'm going anyway. Will you come with me?`),{with:'blanche'}),
   { type:'goto', at:road('joplin_hideout',45), radius:12, checkpoint:true, objective:'Go back to the street below the garage apartment in Joplin',
     spawn:[ped('post','deputy','Officer on watch',near('joplin_hideout',4,2),'guard',{weapon:'shotgun',faction:'police'}),ped('gawker','man_town','Sightseer',near('joplin_hideout',14,2),'wander',{count:2,spread:10})],
     say:[['blanche','There\'s one policeman at the door. Those other people have come to look at the bullet holes. That man is selling things out of our apartment!']] },
   { type:'sneak', at:near('joplin_hideout',-19,-3), detectors:['post'], checkpoint:true, failIf:[{detected:true}],failMessage:'Somebody in the house has seen you.',objective:'Get to the back step without being seen' },
   { type:'collect', keys:['red_collar'], objective:'Look for signs of Snowball around the back step', spawn:[{key:'red_collar',type:'pickup',item:'bandana',label:'A little red collar',at:near('joplin_hideout',-20,-4),quest:true}], say:[['blanche','This is Snowball\'s collar. It isn\'t torn. Somebody unbuckled it, so somebody took him in. The police would know who.']] },
  { type:'interact', key:'gawker_0', prompt:'Buy the tablecloth', hold:1, optional:true, timeLimit:60, objective:"One of the sightseers is selling Blanche's tablecloth. Buy it back", onDone:{flags:{gang_tablecloth:true},money:-1}, onFail:{flags:{gang_no_tablecloth:true}},
    say:L(`gawker_0: This tablecloth is one dollar, lady. It belonged to the bandits. You can see a bullet hole.
blanche: That's a cigarette burn. Here's your dollar.`) },
  jump('maddox','gang_maddox_square'),
   { type:'sneak', at:inside('joplin_police',2,4), detectors:['desk','night'], checkpoint:true, objective:'The police keep a list of what they took from the apartment. Get into the evidence room at the Joplin Police Station', failIf:[{detected:true}],failMessage:'A policeman has seen you.',
     spawn:[ped('desk','deputy','Desk sergeant',inside('joplin_police',-3,-3),'sit',{weapon:'revolver',faction:'police'}),ped('night','deputy','Night officer',near('joplin_police',18,6),'wander',{weapon:'revolver',faction:'police'})] },
   { type:'interact', at:inside('joplin_police',3,5), prompt:'Read the evidence cards', hold:3, objective:'Find the card for the garage apartment',
     say:L(`bonnie: Here's the list for our apartment. "One guitar. Two rolls of film." And this: "Dog, white, small. Given to Mrs. A. Pruitt, landlady, now living over Main Street Drugs."
      > any
      blanche: He's alive! Mrs. Pruitt has him!`) },
   jump('ada'),
   label('maddox'),
   talk(L(`maddox: Stay where you are, and don't turn around. It's Chief Maddox. You brought me back my car in March.
    blanche: Chief, I'm only looking for my dog.
    maddox: Two of my men were killed here, ma'am, and you're asking me about a dog?
    blanche: I'm sorry about your men. I think about them every night. I can't help them now. But I could still help the dog.
    maddox: Your landlady, Mrs. Pruitt, took him. She's living over Main Street Drugs. I owed your husband a favor for the car, and this is it. If I see any of you again, I'll arrest you.`),{with:'maddox',checkpoint:true,objective:'Someone is on the back step',spawn:[who('maddox',near('joplin_hideout',-21,-9),'idle',{weapon:'revolver',faction:'police'})]}),
   label('ada'),
   { type:'goto', at:'platte_doctor', radius:9, onFoot:true, checkpoint:true, objective:'Find Ada Pruitt in the rooms over Main Street Drugs',
     spawn:[who('ada',inside('platte_doctor',-3,-4),'sit'),ped('slocum','drifter','Vern Slocum',near('platte_doctor',26,2),'drive',{weapon:'rifle',faction:'criminal'}),car('slocum_car','ford_v8_sedan','platte_doctor',45,{color:'#54483a',driver:'slocum'})] },
   talk(L(`ada: Don't come in. I know your voice, Mrs. Barrow.
    blanche: Mrs. Pruitt, have you got Snowball?
    ada: Yes, he's here. After you all drove away he came up my steps, shaking. We sat in the bathtub together until morning, in case the shooting started again.
    ada: My windows are broken, and my tenants have left. One of your friends shot my mother's blue dish off the shelf. That dog is the only good thing I have from it.
    bonnie: Blanche, he's heard you. He's scratching at the door.
    > any`),{with:'ada'}),
  jump('cloth','gang_tablecloth'),
  jump('door'),
  label('cloth'),
  talk(L(`blanche: I have a tablecloth here from the apartment. I'd like you to have it, for the damage we did.
ada: Thank you. I'll use it. It doesn't pay for my windows.`),{with:'ada'}),
  label('door'),
   { type:'choice', prompt:'Snowball is behind Mrs. Pruitt\'s door. Who should keep him?', options:[
     {id:'take',text:'Blanche. Ask Mrs. Pruitt to give him back',goto:'take',effects:{flags:{gang_dog_home:true},sympathy:-1}},
     {id:'leave',text:'Mrs. Pruitt. Give her the collar and go',goto:'leave',effects:{flags:{gang_dog_ada:true},sympathy:3}},
     {id:'glass',text:'Mrs. Pruitt. Give her the collar, and sixty dollars for the windows and the dish',goto:'leave',effects:{flags:{gang_dog_ada:true,gang_ada_paid:true},money:-60,sympathy:6}} ]},
   label('take'),
   { type:'interact', key:'ada', prompt:'Take the basket with the dog', hold:2, checkpoint:true, objective:'Take Snowball from Ada Pruitt' },
   talk(L(`ada: Here he is. He's had his supper. I'd have liked to keep him.
    blanche: I'm sorry, Mrs. Pruitt. I'm sorry about all of it.
    ada: Then don't ever come back here.`),{with:'ada'}),
   jump('road'),
   label('leave'),
   talk(L(`blanche: Mrs. Pruitt? This is Snowball's collar. Fasten it on the third hole, or he'll slip out of it. I want you to keep him.
    ada: Don't you want to see him first?
    blanche: If I see him, I'll take him with me. People shoot at the cars I ride in. He's safer with you.
    ada: I'll take good care of him, Mrs. Barrow.`),{with:'ada',checkpoint:true}),
   label('road'),
  { type:'dialogue', lines:[
    ...L(`clyde: There's a man in that brown Ford, watching us. He's pretending to read a newspaper, but it's too dark to read.
    > any
    blanche: He must have waited here for me. He guessed that I'd come back for the dog.
    slocum: Mrs. Barrow! My name is Vern Slocum. There's a two hundred dollar reward for you, and I'm going to collect it!`)
  ], spawn:[ped('slocum','drifter','Vern Slocum',near('platte_doctor',12,2),'idle',{weapon:'rifle',faction:'criminal',essential:true}),ped('corner','deputy','Joplin officer',near('platte_doctor',34,2),'guard',{count:2,spread:3,weapon:'revolver',faction:'police'})]},
  { type:'choice', prompt:'Slocum has a rifle under his newspaper. There are two policemen on the corner. What does Blanche do?', checkpoint:true, options:[
    {id:'scream',text:'Scream, and make the policemen think that Slocum is Clyde Barrow',goto:'scream',effects:{flags:{gang_blanche_screamed:true}}},
    {id:'run',text:'Get her to the car',goto:'run'} ]},
  label('scream'),
  talk(L(`blanche: HELP! POLICE! That man has a gun! He says he's CLYDE BARROW!
slocum: What? No! I'm not Barrow! I'm trying to catch the Barrows!
corner_0: Drop the rifle, Barrow! Hands up!
clyde: That was quick thinking, Blanche. Let's go before they look at him closely.
> any`)),
  { type:'sneak', at:road('platte_doctor',-46), radius:7, detectors:['corner_0','corner_1'], timeLimit:70, checkpoint:true, music:'tension', objective:'The police are arresting Slocum. Walk away without being noticed. Do not run', amongPeople:true,failIf:[{detected:true}], onFail:{flags:{gang_blanche_chased:true},heat:1.5} },
  jump('hot','gang_blanche_chased'),
  { type:'enter', vehicle:'any', objective:'Get to a car' },
  jump('diner'),
  label('hot'),
  { type:'goto', at:road('platte_doctor',-120), radius:8, onFoot:true, timeLimit:50, onFail:{heat:1}, checkpoint:true, music:'chase', objective:'The police have noticed you. Run down the hill', say:L(`corner_1: Sergeant! That's not Barrow! Barrow's over there!`) },
  jump('diner'),
  label('run'),
  jump('old_friend','gang_met_slocum'),
   jump('drive'),
   label('old_friend'),
   talk(L(`slocum: And you're the ones who beat me at the mine office! This time I'll get the reward for all of you!
    clyde: Get in the car, Blanche!
    > any`),{with:'blanche'}),
   label('drive'),
  { type:'enter', vehicle:'any', objective:'Get to a car', music:'chase', spawn:[ped('slocum','drifter','Vern Slocum',near('platte_doctor',26,2),'drive',{weapon:'rifle',faction:'criminal'}),car('slocum_car','ford_v8_sedan','platte_doctor',45,{color:'#54483a',driver:'slocum'})] },
   { type:'lose', key:'slocum_car', distance:220, checkpoint:true, objective:'Lose Slocum on the Joplin hills',
     say:L(`clyde: Blanche, get your head down!
      > any
      blanche: No, I know these streets. I used to walk Snowball here. Turn left! There's always a coal wagon at the bottom of the other one!`) },
  label('diner'),
   { type:'goto', at:'drive_diner', radius:16, objective:'Drive back to the Sixty-Six Diner' },
  jump('loud','gang_blanche_screamed'),
  jump('who'),
  label('loud'),
  talk(L(`bonnie: I didn't know you could scream like that, Blanche.
> any
blanche: The newspapers wrote that I screamed, and I hadn't. So this time I did it on purpose.`),{with:'blanche'}),
  label('who'),
  jump('withdog','gang_dog_home'),
   talk(L(`blanche: Snowball knew my voice. He came to the door when he heard me.
    bonnie: Do you wish you'd taken him?
    > any
     > floyd: Let me buy you a piece of pie. Do you wish you'd taken him?
    blanche: Yes. But he has a warm room and nobody shoots at him there. Would you write down what really happened that day? I wasn't running away. I was calling my dog.`),{with:'blanche'}),
   jump('end'),
   label('withdog'),
   talk(L(`blanche: He keeps looking out of the back window. I think he misses Mrs. Pruitt.
    clyde: He'll get used to us again.
    > any
    blanche: I hope so. I'm so glad I have him back.`),{with:'blanche'}),
   label('end'),
  ],
  rewards:{money:25,sympathy:2,fame:1,items:{pie:2,camera_film:1},unlock:{flags:{loyal_blanche:true}}},
  medals:[unseen,clean,quick(14)],
  epilogue:'The next newspaper wrote again that Blanche had run away screaming. Nobody had asked her.' },

// 6 -------------------------------------------------------------------------------------------------------------- BUCK, MAY 1933
{ id:'sm_gang_buck_supper', title:'Supper for Otis', kind:'side', theme:'gang', chapter:3, date:'Dallas, May 1933',
  giver:giver('cumie','barrow_station'),
  requires:{missions:['st_16_thirteenth_of_april'],flags:{st_buck_wounded:false},afterDay:425,beforeDay:503,heatMax:2},
  blurb:'A letter has come for Buck from Otis Lamb, a cook who helped him escape from prison. Otis wants to see him by the river.',
  setup:{hour:17,companions:['buck']},
  stages:[
   talk(L(`cumie: Buck, a letter came for you. It's written on prison paper.
    buck: "Buck. I am out of prison. You owe me a supper. I am living by the river in the Hooverville. Bring peaches if you have them. Otis Lamb."
    clyde: Who's Otis Lamb?
    > any
    buck: He was the cook on the prison farm. When I escaped in 1930, he served dinner half an hour late, so the guards counted us late and didn't miss me. They locked him in the punishment box for sixty days for it.
    cumie: Then take him a good supper. You can buy it at Nell Ortega's store and put it on my bill.`),{with:'cumie',spawn:[who('cumie',near('barrow_station',4,2),'idle')]}),
   { type:'buy', item:'groceries', checkpoint:true, objective:"Buy a basket of groceries at Nell Ortega's Eagle Ford Grocery",
     spawn:[who('nell',inside('west_dallas_store',2,-3),'work')],
     say:[['nell','Yes, I have canned peaches. Is this for Otis Lamb? Two other men were in here asking about him. They looked like guards to me.']] },
   { type:'goto', at:'hoover_camp', radius:15, onFoot:true, checkpoint:true, objective:'Take the supper to Otis at the Riverbank Hooverville',
     spawn:[ped('otis','drifter','Otis Lamb',near('hoover_camp',5,-4),'sit',{essential:true}),ped('folk','hobo','Camp resident',near('hoover_camp',-7,6),'idle',{count:4,spread:12}),ped('boots','drifter','Man with good boots',near('hoover_camp',-22,-20),'idle',{count:2,spread:5,weapon:'shotgun',faction:'guard'})],
     say:[['buck','I asked Otis once why he took that risk for me. He said the guards beat the men who came in last, and he was sick of watching it.']] },
   talk(L(`otis: Hello, Buck. It's good to see you. Did you bring the peaches? I love peaches.
    buck: I brought two cans, Otis.
    otis: Good. Pass the peaches, Buck.
    bonnie: Buck, you've gone pale. What's wrong?
    > any
    buck: (Quietly.) Otis hates peaches. In the prison kitchen, "pass the peaches" meant that a guard was coming. He's warning us. This is a trap.`),{with:'otis'}),
   { type:'choice', prompt:'Two prison guards are watching from the river bank. How do you get Otis out?', options:[
     {id:'quiet',text:'Finish the supper, then walk him quietly into the storm drain',goto:'quiet',effects:{}},
     {id:'fight',text:'Stay and fight the guards here in the camp',goto:'fight',effects:{heat:1}} ]},
   label('quiet'),
   { type:'sneak', at:drain('hoover_camp',46,-24), detectors:['boots_0','boots_1'], checkpoint:true, objective:'Walk to the storm drain with Otis without alarming the guards', failIf:[{detected:true}], onFail:{flags:{gang_otis_rumbled:true},heat:1},
     say:L(`otis: Keep talking to me, Buck, so they think nothing's wrong.
      buck: We're only going to wash the plates, Otis. Walk slowly.`) },
  jump('fight','gang_otis_rumbled'),
  jump('drain'),
   label('fight'),
   { type:'defend', key:'otis', seconds:60, checkpoint:true, music:'shootout', objective:"Protect Otis from the prison guards", failIf:dies('otis'),
     waves:[{delay:1,spawn:[ped('farm_a','guard','Prison farm guard',near('hoover_camp',-34,-26),'hostile',{count:3,spread:8,weapon:'revolver',faction:'guard'})]},{delay:28,spawn:[ped('farm_b','guard','Prison farm guard',near('hoover_camp',30,34),'hostile',{count:3,spread:8,weapon:'shotgun',faction:'guard'})]}],
     say:L(`folk_0: Those men have guns! Get the children down to the water!
      buck: They're only after us! Stay down, everybody!`) },
   label('drain'),
   { type:'escort', key:'otis', at:'dallas_hospital', checkpoint:true, objective:'Otis is coughing blood. Take him to Dr. Voss at Parkland Hospital, through the drain or by the streets', failIf:dies('otis'),
     spawn:[who('voss',inside('dallas_hospital',3,-5),'work')],
     say:L(`otis: Warden Sutter made me write that letter. He has my parole paper, but he won't sign it until he's caught you, Buck.
      clyde: So you warned us, and now he won't sign it at all.
      > any
     > floyd: You warned us, sick as you are, and now he won't sign it at all. I won't forget that.
      otis: No. Without that signature they can put me back in prison any day.`) },
   talk(L(`voss: His lungs are very bad. I can give him a bed here under another name. But if the prison takes him back, he will be dead by the fall.
    buck: Then we need Sutter to sign that parole. Where is he tonight, Otis?
    otis: He's here for the night, so he's having supper at the Trinity Bottoms Diner. The parole will be in his coat. He never carries money. He signs the bill, and he doesn't read what he signs if he's enjoying his food.
    buck: So we could slip the parole in with the bill.
    otis: Yes. He ate my cornbread every day for two years, and he loved it. You'll have to bake it for him, Buck. I'll tell you how.
    buck: I can't cook, Otis.
    otis: I know. Listen, and do exactly what I say.`),{with:'voss'}),
   { type:'goto', at:'huntsville_diner', radius:18, checkpoint:true, objective:'Drive south to the Trinity Bottoms Diner, where the warden is having supper',
     spawn:[who('sutter',inside('huntsville_diner',-2,-3),'sit',{weapon:'colt45',faction:'guard'}),ped('escort','guard',"Warden's driver",near('huntsville_diner',9,2),'guard',{count:2,spread:7,weapon:'shotgun',faction:'guard'}),ped('girl','waitress','Waitress',inside('huntsville_diner',2,-4),'work',{essential:true})],
     say:[['buck','Heat the skillet first. Then pour the batter in. Don\'t open the oven door until it\'s done. I hope I remember all that.']] },
   { type:'sneak', at:near('huntsville_diner',-5,-14), detectors:['escort_0','escort_1'], checkpoint:true,failIf:[{detected:true}],failMessage:'The guards have seen you.',objective:"Get into the kitchen by the back door without the warden's guards seeing you" },
   talk(L(`girl: You can't come in here! Who are you?
    buck: Miss, a sick man will go back to prison unless Warden Sutter signs a paper tonight. I need to bake him some cornbread, so he'll sign it without looking.
    girl: Warden Sutter? He makes me cut up his meat for him, and he's never once said thank you. The stove's over there.`),{with:'girl'}),
   { type:'collect', keys:['ot_meal','ot_milk','ot_skillet','ot_lard'], timeLimit:75, checkpoint:true, music:'speakeasy', objective:'Help Buck make the cornbread. Get cornmeal, buttermilk, lard and the black skillet before the warden gives up waiting and leaves', onFail:{flags:{gang_burnt_bread:true}},
     spawn:[['ot_meal','cornmeal','Yellow cornmeal',3,-6],['ot_milk','buttermilk','Buttermilk',-5,-7],['ot_skillet','stew_pot','Black skillet',5,-3],['ot_lard','lard_pail','Lard',0,-7]].map(([k,i,l,r,o])=>({key:k,type:'pickup',item:i,label:l,at:inside('huntsville_diner',r,o),quest:true})),
     say:L(`buck: He told me a pinch of salt. How much is a pinch?
      bonnie: That's enough, Buck. Now stop stirring, or it won't rise.
      > any
     > ma_barker: Give me that spoon, Buck. If you stir it so much, it won't rise.
     > blanche: That's enough, Marvin. Now stop stirring, or it won't rise. You've never watched me do this, have you?`) },
   jump('burnt','gang_burnt_bread'),
   { type:'sneak', at:inside('huntsville_diner',-4,1), radius:3, detectors:['sutter'], checkpoint:true, objective:'The warden is busy eating. Take the parole from his coat, on the hook behind his chair', failIf:[{detected:true}], onFail:{flags:{gang_coat_seen:true}},
     say:L(`sutter: This is very good cornbread. Who made it?
      girl: Our cook did, Warden.
      sutter: I had a cook at the prison farm who made it just like this.`) },
   jump('burnt','gang_coat_seen'),
   { type:'choice', prompt:'You have the parole, but it is not signed yet. In the same pocket is the warden\'s list of prisoners who inform for him. Do you take the list?', options:[
     {id:'paper',text:'Leave the list. Take only the parole',goto:'paper',effects:{sympathy:2}},
     {id:'book',text:'Take the list as well',goto:'paper',effects:{flags:{gang_sutter_book:true},sympathy:1}} ]},
   label('burnt'),
   talk(L(`sutter: This is Otis Lamb's recipe, but he never burned it. Who's in that kitchen? Is that Buck Barrow?
    buck: Now we'll have to make him sign it.`)),
   { type:'hold_up', key:'sutter', checkpoint:true, objective:'Hold up Warden Sutter and make him sign Otis\'s parole', failIf:dies('sutter'),
     say:L(`sutter: Barrow! You'll go back to my prison for this!
      buck: Take out Otis Lamb's parole and your pen, Warden. Sign it.`) },
   { type:'choice', prompt:'Sutter has signed. In the same pocket is his list of prisoners who inform for him. Do you take the list?', options:[
     {id:'paper2',text:'Leave the list. Take only the parole',goto:'loud',effects:{sympathy:2}},
     {id:'book2',text:'Take the list as well',goto:'loud',effects:{flags:{gang_sutter_book:true},heat:1,sympathy:1}} ]},
   label('loud'),
   { type:'lose', key:'warden_car', distance:170, checkpoint:true, music:'chase', heat:1, objective:'The warden\'s driver is after you. Lose his car in the bottoms', spawn:[ped('wdriver','guard',"Warden's driver",near('huntsville_diner',9,2),'drive',{faction:'guard'}),car('warden_car','plymouth','huntsville_diner',16,{driver:'wdriver'})] },
   jump('home'),
   label('paper'),
   { type:'interact', key:'girl', prompt:'Put the parole under the bill', hold:2, checkpoint:true, objective:'Hide the parole under the bill, so that the warden signs both. Give them to the waitress',
     say:L(`girl: Here's your bill, Warden. Please sign here, and on the next page, too.
      sutter: There. Is there any more of that cornbread?
      girl: One more piece, sir. I'll fetch it.`) },
   { type:'goto', at:inside('huntsville_diner',5,-7), radius:3, onFoot:true, timeLimit:14, music:'tension', objective:'A guard is coming into the kitchen. Hide behind the flour sacks', onFail:{flags:{gang_kitchen_seen:true}} },
   ...[jump('seen_k','gang_kitchen_seen'),talk(L(`escort_0: That bread smells like the bread we had on the prison farm. Who's cooking tonight?
    girl: My uncle. He's too shy to come out.
    escort_0: Tell him it's good. I'll take my pie outside.`)),jump('home'),label('seen_k'),talk(L(`escort_0: Stay where you are. I know you. You're Buck Barrow. I was your guard for two years.
    buck: I'm only here to get Otis Lamb's parole signed. He's sick.
    escort_0: Otis? They locked him up for sixty days for one late dinner. It wasn't right. Go on, get out by the back door. I'll say the kitchen was empty.`))],
   label('home'),
   { type:'goto', at:'dallas_hospital', radius:14, objective:'Take the signed parole to Otis at Parkland Hospital' },
   talk(L(`buck: Here's your parole, Otis. Sutter signed it. They can't take you back now.
    otis: That's my name on it. I'm a free man. Did he like the bread?
    buck: He knew it was your recipe as soon as he tasted it.
    otis: When I'm well, I'll look for work. I hear Pearl needs a cook for her place down past the bottoms. Come by, and I'll make you some that's better than yours.`),{with:'otis'}),
  ],
  rewards:{money:30,sympathy:4,fame:2,items:{bandage:2,red_beans:1},unlock:{flags:{loyal_buck:true,gang_otis_free:true}}},
  medals:[clean,unseen,quick(18)],
  news:{headline:'WARDEN SUTTER SIGNS PAROLE OVER SUPPER',body:'Warden Cole Sutter of Eastham signed the release of one O. Lamb, a cook, at a roadside diner last night. The Warden calls it an act of mercy. A waitress says that he was eating cornbread at the time.'},
  epilogue:"Otis Lamb cooks at Pearl's now. Cornbread is on the menu every day." },

// 7 -------------------------------------------------------------------------------------------------------------- BLANCHE, MAY 1933
{ id:'sm_gang_blanche_testimony', title:'The Light Is On', kind:'side', theme:'gang', chapter:3, date:'Boise City, May 1933',
  giver:{name:'Blanche Barrow',preset:'blanche',location:'boise_hotel'},
  requires:{missions:['st_16_thirteenth_of_april'],flags:{st_buck_wounded:false},afterDay:435,beforeDay:503,heatMax:2},
  blurb:"A preacher in Boise City is reading out a letter from Blanche's father. Blanche does not believe that her father wrote it.",
  setup:{hour:18,weather:'clear',companions:['blanche']},
  stages:[
   talk(L(`blanche: Look at this handbill from the hotel desk. "Hear a Father's Letter to his Outlaw Daughter. Prairie Tabernacle, tonight." The daughter is me.
    bonnie: Would your father write a letter for a preacher to read out?
    > any
     > ma_barker: No decent father would let a preacher read out his letter. Would yours?
    blanche: I don't think so. But if he's ashamed of me, I want to know. Let's sit at the back, where nobody will see me.`),{with:'blanche'}),
   { type:'goto', at:'boise_church', radius:14, onFoot:true, checkpoint:true, objective:'Go to the evening meeting at the Prairie Tabernacle',
     spawn:[who('pike',inside('boise_church',0,-7),'idle'),ped('flock','farmer','Worshipper',inside('boise_church',0,3),'sit',{count:6,spread:8}),ped('vail','banker','Mr. Preston Vail',inside('boise_church',4,5),'sit',{essential:true})] },
   { type:'cutscene', title:"A Father's Letter", shots:[
     {cam:{at:'boise_church',from:[24,9,26],look:'boise_church',fov:42,move:[-6,-3,-6]},dur:6,lines:[['pike','This letter is from the father of Blanche Barrow. I was asked to read it aloud, because she may be near enough to hear it.']]},
     {cam:{at:{spawn:'pike'},from:[2.2,1.9,4.2],look:{spawn:'pike'},fov:34,move:[-.8,0,-.6]},dur:9,lines:[['pike','"Blanche, my child; you have brought shame upon our house; I have struck your name from the family Bible. Come to the altar and repent, and I may yet forgive you."']]},
     {cam:{at:{spawn:'blanche'},from:[.9,1.7,1.9],look:{spawn:'blanche'},fov:30,move:[0,0,-.3]},dur:7,lines:[['blanche','My father didn\'t write that. He never learned to spell, and he\'d never talk to me that way.']]} ]},
   { type:'follow', key:'vail', path:['boise_church','boise_store','boise_bank','boise_hotel'], min:6, max:42, checkpoint:true, objective:'A man in the back row is writing down what happens. Follow him and find out who he is', failIf:[{distance:{key:'vail',m:75}}],
     say:L(`blanche: He looked at the face of every woman in there. I think he's looking for me.
      clyde: He isn't police. He's going into the hotel. We'll ask the desk clerk about him.
      > any`) },
   talk(L(`blanche: The clerk says that he's Preston Vail, and he works for the newspapers. He has a camera in his room on the top floor, and he's paying two deputies to help him.
    bonnie: So he wrote that letter himself. He wants you to come to the altar crying, so he can take your picture.
    > any
    blanche: But he knows my father's full name. I want to search his room and see how he got it.
    bonnie: He's going back for the second service. I'll stand up and testify, and make it last, so he stays in the church while you look.
    > any
     > kelly: He's going back for the second service. I'll stand up and testify, and make it last, so he stays in the church while you look. I'm good in front of a crowd.`),{with:'blanche'}),
   { type:'switch', to:'bonnie' },
   { type:'minigame', game:'poem', opts:{theme:'sinner',at:'boise_church'}, checkpoint:true, objective:'Recite a testimony in verse at the second service, to keep Mr. Vail in the church',
     spawn:[ped('vail','banker','Mr. Preston Vail',inside('boise_church',4,5),'sit',{essential:true})],
     say:L(`pike: There is a stranger here who wishes to testify. Come up to the front, sister.
      > any: There is a stranger here who wishes to testify. Come up to the front, friend.
      bonnie: I was raised on Sunday morning, and I fell on Monday night...
      > any
     > nelson: I was raised on Sunday morning, and I... I hate this. And I fell on Monday night...`) },
   { type:'collect', keys:['ln_a','ln_b','ln_c'], checkpoint:true, objective:"Vail's two deputies are in the bathroom on the landing. Put on an apron from the linen cupboard and deliver the laundry, room by room, until you reach Vail's room",
     spawn:[ped('bath','deputy','Deputy off duty',inside('boise_hotel',-3,-4),'sit',{count:2,spread:2,weapon:'revolver',faction:'police'}),{key:'ln_a',type:'pickup',item:'laundry_bag',label:'Sheets for number one',at:inside('boise_hotel',3,3),quest:true},{key:'ln_b',type:'pickup',item:'laundry_bag',label:'Towels for the bathroom',at:inside('boise_hotel',-2,-3),quest:true},{key:'ln_c',type:'pickup',item:'laundry_bag',label:'Sheets for Mr. Vail',at:roof('boise_hotel',4,-5),quest:true}], say:L(`bath_0: Who's out there?
      blanche: The maid, sir. I've brought your towels.
      bath_1: Bring them in!
      blanche: No, sir! I'm leaving them outside the door.`) },
   { type:'minigame', game:'lockpick', opts:{difficulty:2}, objective:"Open the lock on Vail's bag" },
   talk(L(`blanche: Here are seven letters addressed to me, and he's opened them all. This is my father's real writing.
    blanche: "Dear Blanch. I seen your pitcher in the paper. You look thin. I do not no what you done and I aint asking. The porch lite is on. I put a dollar in for the bus."
    clyde: How did Vail get your letters?
    > any
    blanche: It says here. "The newspaper man says he can find you and he will carry this. He seems a nice man." My father trusted him, and he kept every one of them from me.`),{with:'blanche'}),
   { type:'choice', prompt:'The service is nearly over, and a dust storm is coming. What do you do about Vail?', options:[
     {id:'pulpit',text:'Blanche reads the real letter aloud in the church',goto:'pulpit',effects:{flags:{gang_letter_read:true},sympathy:5,opinions:{josiah_pike:15}}},
     {id:'picture',text:'Sell Vail a false picture for two hundred dollars. Somebody else wears Blanche\'s hat and hides her face',goto:'picture',effects:{flags:{gang_vail_fooled:true},money:200,sympathy:1}},
     {id:'camera',text:'Take Vail\'s camera and the letters',goto:'camera',effects:{money:-1,heat:1.5,sympathy:1}} ]},

   label('pulpit'),
   { type:'interact', at:inside('boise_church',0,-6), prompt:'Stand beside Blanche at the pulpit', hold:2, checkpoint:true, objective:'Take Blanche up to the pulpit' },
   talk(L(`blanche: My name is Blanche Barrow. The letter you heard tonight was a lie. This is what my father really wrote to me.
    blanche: "I do not no what you done and I aint asking. The porch lite is on."
    vail: That's her! Hold her there! Where's my camera?
    pike: Mr. Vail, you told me that her father wrote that letter. You made me read a lie in my own church. Leave this house.
    flock_0: Let the lady go home, mister. We won't help you catch her.`),{with:'pike'}),
   jump('storm'),

   label('picture'),
   { type:'goto', at:near('boise_hotel',6,2), radius:8, checkpoint:true, objective:'Meet Vail outside the Crystal Hotel' },
   talk(L(`clyde: Blanche Barrow will let you take her picture, Mr. Vail. She wants two hundred dollars, and she won't show her face.
    > any
     > dillinger: Blanche Barrow will let you take her picture, Mr. Vail. She's ashamed, so she won't show her face. She wants two hundred dollars.
    vail: Two hundred, then. I don't need the face. Have her kneel and cry into her hands.
    bonnie: I'm ready, Mr. Vail. Tell me when to cry.
    > any: She's ready, Mr. Vail. Tell her when to cry.
    > bonnie: I'm ready, Mr. Vail. Tell me when to cry.
    blanche: (Quietly.) He believes it. He's never seen me close up, and all he's looking at is my hat.`),{with:'vail',spawn:[ped('vail','banker','Mr. Preston Vail',near('boise_hotel',6,2),'idle',{essential:true})]}),
   jump('storm'),

   label('camera'),
   { type:'collect', keys:['camera'], checkpoint:true, objective:"Take Vail's camera", spawn:[{key:'camera',type:'pickup',item:'camera_film',at:roof('boise_hotel',5,-6),label:"Vail's press camera",quest:true}] },
   { type:'eliminate', keys:['bath_0','bath_1'], objective:'Vail\'s deputies have heard you. Knock them out', say:[['blanche','Don\'t shoot them, Clyde! Use your fists!',{any:'Don\'t shoot them! Use your fists!'}]] },

   label('storm'),
   { type:'survive', seconds:45, weather:'duststorm', checkpoint:true, music:'tension', objective:'A dust storm has hit the town. Take shelter until the worst has passed',
     spawn:[who('june',near('boise_church',16,2),'idle')],
     say:L(`june: Help! I'm a nurse! I have a truck full of milk for the children at the relief camp, and I can't see to drive!
      blanche: We'll drive it for you. Clyde can follow the fence posts, and I'll count them for him.
      > any: We'll drive it for you. We can follow the fence posts, and I'll count them.`) },
   { type:'enter', vehicle:'milk', checkpoint:true, objective:"Get into June Hadley's milk truck and drive", spawn:[car('milk','truck_flatbed','boise_church',18,{color:'#8c8f86'})] },
   { type:'deliver', vehicle:'milk', at:'relief_camp', objective:'Bring the milk to the Migrant Relief Camp through the dust', failIf:[{vehicleDestroyed:'milk'}],
     say:L(`june: I know your face from the newspapers. You're Blanche Barrow.
      blanche: Yes. Nineteen posts, twenty. Keep to the right, there's a cow in the road!`), onDone:{sympathy:2} },
   talk(L(`june: Thank you. The children will have milk tonight. Is there anything I can do for you?
    blanche: Would you mail a letter for me? My father wrote to me seven times, and I never answered, because I never got his letters.
    june: Of course. I'll put it on the train myself.
    blanche: Bonnie, please help me write it. I want to send his dollar back, and tell him I'm all right.
    > any: Please help me write it. I want to send his dollar back, and tell him I'm all right.
    > bonnie: Bonnie, please help me write it. I want to send his dollar back, and tell him I'm all right.`),{with:'june',weather:'clear',spawn:[who('june',near('relief_camp',4,3),'idle')]}),
  ],
  rewards:{money:15,sympathy:3,fame:3,items:{canned_beans:4,groceries:1},unlock:{flags:{loyal_blanche:true}}},
  medals:[clean,unseen,quick(17)],
  news:{headline:'MILK REACHES CAMP THROUGH BLACK BLIZZARD',body:'Wind and dust closed every road at Boise City last night. Nurse June Hadley reports that a couple and a friend, who gave no names, drove the relief milk through to the camp in the worst of it.'},
  epilogue:'Blanche\'s father got her letter, with the dollar in it. He kept the porch light on.' },

// 8 -------------------------------------------------------------------------------------------------------------- BUCK, BLANCHE, W.D., JULY 1933
{ id:'sm_gang_third_july', title:'The Third of July', kind:'side', theme:'gang', chapter:4, date:'Dallas, 3 July 1933',
  giver:{name:'Buck Barrow',preset:'buck',location:'wd_camp'},
  requires:{missions:['sm_gang_blanche_snowball','st_19_wellington'],flags:{st_buck_wounded:false},afterDay:480,beforeDay:503,heatMax:2},
  blurb:'Buck and Blanche have been married for two years today. Buck wants to surprise her with a dance and a real singer.',
  setup:{hour:18,companions:['buck','wd_jones']},
  stages:[
   talk(L(`buck: Blanche and I have been married two years today. We had no money for a party at the wedding, and last year I was in prison. I promised to take her dancing.
    wd_jones: Where can you dance? The police know your faces everywhere.
    buck: At the boathouse on White Rock Lake. It's closed today. I want flowers, and I want Lila Fontaine to sing. Blanche thinks we've gone to change a tire.
    clyde: Lila Fontaine sings at the Elm Street Jazz Hall. That's right in the middle of Dallas, Buck.
    > any
     > nelson: The cops are looking for us all over Dallas, and you want to go downtown for a song?
    buck: I know it's dangerous. Will you help me anyway?
    clyde: Yes. I'll bring my saxophone.
    > any: Yes. We'll find a saxophone, too.
    > clyde: Yes. I'll bring my saxophone.
     > floyd: Yes. I'll carry the chairs.
     > nelson: All right, I'll help. But I'm not dancing.`),{with:'buck'}),
   { type:'buy', item:'flowers', checkpoint:true, objective:'Buy flowers for Blanche',
     say:[['wd_jones','Here\'s a quarter toward the flowers. I was saving it for firecrackers.']] },
   { type:'goto', at:'dallas_jazz', radius:9, onFoot:true, checkpoint:true, objective:'Ask Lila Fontaine to sing. She is at the Elm Street Jazz Hall',
     spawn:[who('lila',inside('dallas_jazz',2,-7),'idle')] },
   talk(L(`buck: Miss Fontaine, it's my wedding anniversary. Would you come and sing for my wife at the White Rock boathouse tonight?
    lila: White Rock only lets white people in by the front door, you know.
    buck: Nobody will be there but us. You can come in by any door you like.
    lila: Then I'll come. But I need Eddie here to play for me, and Captain Teller has taken Eddie's piano.
    eddie: He wanted money from me so I could keep playing here, and I couldn't pay. He called the piano evidence. It's on a truck outside police headquarters. Tomorrow it goes to his sister's house.
    buck: Then we'll get your piano back first.`),{with:'lila',spawn:[ped('eddie','man_town','Eddie Poole',inside('dallas_jazz',-2,-6),'sit',{essential:true})]}),
   { type:'goto', at:road('dallas_police',34), radius:12, checkpoint:true, objective:'Find the truck with Eddie\'s piano outside Dallas Police Headquarters',
     spawn:[who('dunning',inside('dallas_police',2,3),'work',{weapon:'revolver',faction:'police'}),car('piano','truck_flatbed','dallas_police',14,{color:'#5a2a22',locked:true}),ped('minder','deputy','Officer minding a piano',near('dallas_police',9,2),'guard',{weapon:'revolver',faction:'police'})] },
   { type:'choice', prompt:'One officer is guarding the truck with the piano. Sergeant Dunning is at the desk inside. How do you get it?', options:[
     {id:'pay',text:'Bonnie goes in and pays the fine to Sergeant Dunning, who is honest. Twenty-five dollars',goto:'pay',effects:{money:-25,opinions:{walt_dunning:5}}},
     {id:'steal',text:'Steal the truck',goto:'steal',effects:{heat:.5}} ]},
   label('pay'),
   { type:'interact', key:'dunning', prompt:'Pay the fine at the desk', hold:2, checkpoint:true, objective:'Pay Sergeant Dunning at the desk inside headquarters' },
   talk(L(`bonnie: I'd like to pay the fine for Mr. Poole's piano, please. Here's twenty-five dollars. May I have a receipt?
    > any
     > st_clair: I'd like to pay the fine for Mr. Poole's piano, please. Here's twenty-five dollars. I want a receipt, Sergeant, with the date on it.
    dunning: Yes, miss. Captain Teller never writes receipts for the money he takes. I do. Here are the keys to the truck.
    > any: Yes. Captain Teller never writes receipts for the money he takes. I do. Here are the keys to the truck.
    dunning: I'll tell you something else. The florist told the captain about a party at White Rock Lake. He'll be there by ten o'clock.`),{with:'dunning'}),
   jump('piano'),
   label('steal'),
   { type:'dialogue', with:'minder', checkpoint:true, objective:'Talk the policeman into leaving the piano', lines:[
     ...L(`minder: Stay back. Nobody is allowed near this piano. It's evidence.
      clyde: We're the piano tuners. Captain Teller's sister wants it tuned before she gets it.
      > any
      minder: At this time of night?
      bonnie: He told us it had to be done by morning. It'll take an hour. You could go in and get some supper.
      > any
      minder: I haven't eaten since noon. All right. Don't let anybody else touch it.`)] },
   { type:'minigame', game:'hotwire', opts:{difficulty:2}, objective:'Start the truck' },
   label('piano'),
   { type:'steal', vehicle:'piano', deliver:'white_rock', checkpoint:true, objective:'Drive the piano to the White Rock Lake Boathouse. Drive gently', failIf:[{fragile:'piano'},{vehicleDestroyed:'piano'}],
     spawn:[ped('blanche','blanche','Blanche Barrow',near('white_rock',5,2),'idle',{faction:'gang',essential:true}),who('lila',near('white_rock',-5,2),'idle'),ped('eddie','man_town','Eddie Poole',near('white_rock',-8,2),'idle',{essential:true})],
     say:L(`wd_jones: I'm in the back, holding on to the piano! Go easy on the bumps!
      buck: Ask Eddie to play "Star Dust" first. That's Blanche's favorite.`) },
   talk(L(`blanche: You said you had a flat tire. Buck, why is there a piano in here? Is that Lila Fontaine?
    buck: Happy anniversary, baby. I promised I'd take you dancing.
    lila: Happy anniversary, Mrs. Barrow. Your husband says you like "Star Dust".`),{with:'blanche'}),
   jump('dog','gang_dog_home'),
   jump('photo','gang_dog_ada'),
   jump('band'),
   label('dog'),
   talk(L(`wd_jones: I brought Snowball, Miss Blanche. I tied a bow on him, but he ate it.
    blanche: Oh, W.D. Thank you. Come here, Snowball!`),{with:'wd_jones'}),
   jump('band'),
   label('photo'),
   talk(L(`wd_jones: This letter came to the grocery for you, Miss Blanche. It was mailed in Joplin.
    blanche: It's a photograph of Snowball, on a cushion. Mrs. Pruitt sent it. She's put his collar on the third hole, just as I told her.`),{with:'wd_jones'}),
   label('band'),
   { type:'minigame', game:'sax', opts:{song:'slow_waltz',at:'white_rock'}, checkpoint:true, music:'romance', objective:'Play the saxophone for Buck and Blanche',
     say:[['lila','You\'re a little flat, honey. Listen to the piano and follow me.']] },
   talk(L(`buck: Come outside with me a minute, Clyde. I need to ask you something, and I don't want Blanche to hear it.
    > any: Come outside with me a minute. I need to ask you something, and I don't want Blanche to hear it.
    buck: If the police catch up with us and I'm hurt, don't come back for me. Put Blanche in the car and get her away.
    clyde: I'm not going to leave you behind, Buck.
    > any
    buck: Yes, you are. Promise me that you'll save her first.`),{with:'buck'}),
   talk(L(`blanche: Bonnie, I need to ask you something while Buck's outside. If the police find us, get him away first, and leave me.
    > any: I need to ask you something while Buck's outside. If the police find us, get him away first, and leave me.
    bonnie: Why would we leave you?
    > any
    blanche: They'd only put me in jail. They'd kill him. Please promise me. And don't tell him I asked.
    bonnie: I promise I won't tell him.
    > any
     > ma_barker: I promise I won't tell him, honey. Now fix your collar and go and dance with him.`),{with:'blanche'}),
   { type:'choice', prompt:'Police cars are coming along the far side of the lake. The song is not finished yet. What do you do?', options:[
     {id:'dance',text:'Put the piano on the truck and let Buck and Blanche finish their dance while you drive away',goto:'dance',effects:{flags:{gang_last_dance:true},heat:2.5}},
     {id:'go',text:'Stop the music and get everybody out at once',goto:'go',effects:{heat:1.5}} ]},
   label('dance'),
   { type:'deliver', vehicle:'piano', at:'wd_camp', radius:18, checkpoint:true, music:'romance', objective:'Drive to the Trinity River Camp with the band playing on the back of the truck. Buck and Blanche are dancing, so drive gently', failIf:[{fragile:'piano'},{vehicleDestroyed:'piano'}],
     spawn:[ped('teller_drv','deputy',"Teller's man",road('white_rock',-70),'drive',{faction:'police'}),car('teller_car','ford_police','white_rock',-72,{driver:'teller_drv'})],
     say:L(`Eddie Poole: There's a police car right behind us!
      lila: Keep playing, Eddie!
      clyde: Hold on, there's a corner coming!
      > any
      blanche: Don't let go of me, Buck!`) },
   { type:'dialogue', with:'buck', spawn:[ped('blanche','blanche','Blanche Barrow',near('wd_camp',5,4),'idle',{faction:'gang',essential:true})], lines:L(`Eddie Poole: We're here, and the police are gone. Do you want me to stop playing?
    buck: No. Please play it once more.`) },
   jump('danced'),
   label('go'),
   { type:'enter', vehicle:'any', checkpoint:true, objective:'Get everyone to the cars', say:L(`blanche: We didn't get to finish our dance.
    buck: We'll finish it at the camp. Get in the car!`) },
   { type:'goto', at:'wd_camp', radius:20, objective:'Meet the others at the Trinity River Camp',
     spawn:[ped('blanche','blanche','Blanche Barrow',near('wd_camp',5,4),'idle',{faction:'gang',essential:true})] },
   talk(L(`buck: I'm sorry, baby. I wanted you to have the whole evening.
    blanche: We can still dance. There's nobody here to stop us. I'll hum "Star Dust".`),{with:'buck'}),
   jump('end'),
   label('danced'),
   talk(L(`blanche: The police were behind us the whole way, and we danced the whole song.
    buck: That was two years late, but I kept my promise.`),{with:'buck'}),
   label('end'),
  ],
  rewards:{money:20,sympathy:3,fame:3,items:{flowers:1,chocolates:1},unlock:{flags:{loyal_buck:true,loyal_blanche:true,loyal_wd_jones:true,gang_met_lila:true}}},
  medals:[tidy,clean,quick(20)],
  news:{headline:'LIGHTS OUT AT WHITE ROCK BOATHOUSE',body:'Neighbors complained of a piano, a saxophone and police cars at the lake last night. Capt. Roy Teller asks anybody who knows where the piano is to call headquarters.'},
  epilogue:'The dance came two years late, but Buck had kept his promise.' },

// 9 -------------------------------------------------------------------------------------------------------------- RAYMOND, FEBRUARY 1934
{ id:'sm_gang_ray_marker', title:'Short Count', kind:'side', theme:'gang', chapter:5, date:'Dallas, mid-February 1934',
  giver:giver('moses','dallas_barber'),
  requires:{missions:['st_26_the_door'],flags:{gang_raymond:true},afterDay:706,heatMax:3},
  blurb:'Two hundred and forty dollars is missing from the last robbery. Moses Tate knows that Raymond lost it at cards, and who wants to buy his debt.',
  setup:{hour:9},
  stages:[
   jump('knows','gang_moses_knows'),
   talk(L(`moses: Mr. Barrow, my name is Moses Tate, and this is my barber shop. I have heard something about your friend Mr. Hamilton that you ought to know.
    > any: My name is Moses Tate, and this is my barber shop. I have heard something about your friend Mr. Hamilton that you ought to know.`),{with:'moses',spawn:[who('moses',inside('dallas_barber',2,-2),'work')]}),
   jump('brief'),
   label('knows'),
   talk(L(`moses: How is W.D., the boy who was in Mr. Adler's cellar?
    bonnie: He was arrested in Houston. He's in jail, but he's alive.
    > any
    moses: I am sorry. He was a polite boy. I asked you here because of your friend Mr. Hamilton.`),{with:'moses',spawn:[who('moses',inside('dallas_barber',2,-2),'work')]}),
   label('brief'),
   talk(L(`moses: Mr. Hamilton plays cards at Doyle's boxing gym. Last week he lost two hundred and forty dollars there.
    clyde: Two hundred and forty dollars is missing from our last robbery. So Ray took it.
    > any
     > st_clair: Two hundred and forty dollars is missing from our last robbery. I counted it twice. So Ray took it.
    moses: He lost more than that. He owes Mr. Doyle another two hundred and forty, and he signed a paper for it. Now Captain Teller of the police wants to buy that paper.
    bonnie: Why would Teller pay Ray's debt?
    > any
     > st_clair: Captain Teller doesn't want his money back. When somebody buys a debt like that, he wants to own the man. Why Raymond?
    moses: So that Mr. Hamilton will have to do what he says. I think he wants Mr. Hamilton to lead you into a trap. He is at the Hotel Adolphus this morning. You could follow him.`),{with:'moses'}),
   { type:'goto', at:near('dallas_hotel',26,2), radius:14, checkpoint:true, objective:'Wait for Raymond across the street from the Hotel Adolphus Annex',
     spawn:[ped('ray','raymond','Raymond Hamilton','dallas_hotel','idle',{faction:'gang',essential:true})] },
   { type:'follow', key:'ray', path:['dallas_hotel','dallas_paper','dallas_station','dallas_boxing'], min:9, max:50, checkpoint:true, objective:'Follow Raymond and see where he goes', failIf:[{distance:{key:'ray',m:90}}],
     say:L(`clyde: He told me that he'd saved up for that new coat. Now I know where the money came from.
      > any: He said that he'd saved up for that new coat. Now we know where the money came from.
      bonnie: He's walked around the station twice. I think he's scared to go where he's going.
      > any
      > if party 2
     > kelly: He looked at himself in every shop window, and I do that too. But now he's walked around the station twice. I think he's scared to go where he's going.`) },
   { type:'sneak', at:roof('dallas_boxing',-4,6), detectors:['door_man','boxer'], checkpoint:true, objective:'Raymond has gone into the boxing gym. Climb to the skylight and listen', failIf:[{detected:true}],failMessage:'Somebody at the gym has seen you.',
     spawn:[who('doyle',inside('dallas_boxing',2,-4),'sit'),ped('door_man','gangster',"Doyle's doorman",near('dallas_boxing',4,2),'guard',{weapon:'bat',faction:'criminal'}),ped('boxer','gangster','Kid Slattery',near('dallas_boxing',-6,-5),'wander',{faction:'criminal'}),ped('third','gangster',"Doyle's cashier",inside('dallas_boxing',-3,-3),'guard',{weapon:'bat',faction:'criminal'})] },
   talk(L(`doyle: You owe me two hundred and forty dollars, Raymond. Captain Teller will pay it for you. All you have to do is ask Clyde Barrow to meet you at the Farmers Market at noon today.
    > any: You owe me two hundred and forty dollars, Raymond. Captain Teller will pay it for you. All you have to do is ask your friends to meet you at the Farmers Market at noon.
    ray: And the police will be waiting there for him.
    > any: And the police will be waiting there for them.
    doyle: Yes. They'll let you go free, and you won't owe me anything.
    ray: I need time to think about it.
    bonnie: He didn't say yes, Clyde, but he didn't say no, either. We have to get that paper away from Doyle.
    > any: He didn't say yes, but he didn't say no, either. We have to get that paper away from Doyle.
    > bonnie: He didn't say yes, {other}, but he didn't say no, either. We have to get that paper away from Doyle.`),{with:'ray'}),
   jump('book_way','gang_sutter_book'),
   { type:'choice', prompt:'Doyle has the paper that Raymond signed, and three men to guard it. How do you get it?', options:[
     {id:'cards',text:"Play cards with Doyle for it",goto:'cards'},
     {id:'rob',text:'Rob Doyle\'s cash box and take the paper with it',goto:'rob',effects:{heat:1}},
     {id:'pay',text:'Pay the two hundred and forty dollars',goto:'pay',effects:{money:-240}} ]},
   label('book_way'),
   { type:'choice', prompt:"Doyle has the paper that Raymond signed. You have Warden Sutter's list of informers, and Doyle's name is on it. How do you get the paper?", options:[
     {id:'book',text:'Show Doyle his name on the warden\'s list',goto:'book'},
     {id:'cards',text:"Play cards with Doyle for it",goto:'cards'},
     {id:'rob',text:'Rob Doyle\'s cash box and take the paper with it',goto:'rob',effects:{heat:1}} ]},

   label('book'),
   { type:'interact', key:'doyle', prompt:'Show Doyle the list', hold:2, checkpoint:true, objective:'Talk to Knuckles Doyle' },
   talk(L(`clyde: This is Warden Sutter's list of the men who sell him information. "March 1931. K. Doyle, twenty dollars, for telling where an escaped prisoner was hiding."
    > any
    doyle: Where did you get that?
    bonnie: From the warden's coat. That prisoner's brother boxes in your gym, Mr. Doyle. We won't tell him, if you give us the paper that Raymond signed.
    > any
     > st_clair: From the warden's coat. He should lock up his papers better. That prisoner's brother boxes in your gym, Mr. Doyle. We won't tell him, if you give us the paper that Raymond signed.
    doyle: Take it! Here! Don't you ever show that list to anybody.`),{with:'doyle'}),
   jump('ray'),
   label('cards'),
   { type:'goto', at:'dallas_boxing', radius:8, onFoot:true, checkpoint:true, objective:"Go into Doyle's gym by the front door" },
   talk(L(`clyde: I want to buy back the paper that Raymond Hamilton signed. I'll play you for it.
    > any
     > dillinger: I want to buy back the paper that Raymond Hamilton signed. I'll play you for it. I like cards.
    doyle: All right. If you win, you get the paper. If you lose, you owe me sixty dollars.`),{with:'doyle'}),
   { type:'minigame', game:'poker', opts:{stake:60,opponent:'doyle',difficulty:3}, objective:"Win back Raymond's paper" },
   jump('ray'),
   label('rob'),
   { type:'rob', at:'dallas_boxing', min:40, checkpoint:true, objective:"Take Doyle's cash box, with Raymond's paper in it" },
   { type:'eliminate', keys:['door_man','boxer','third'], objective:"Knock out Doyle's three men", music:'shootout', say:[['doyle','Stop them! They\'re robbing me!']] },
   jump('ray'),
   label('pay'),
   { type:'interact', key:'doyle', prompt:'Pay $240', hold:3, checkpoint:true, objective:'Pay Raymond\'s debt to Knuckles Doyle' },
   talk(L(`clyde: Here's two hundred and forty dollars. Give me the paper that Raymond Hamilton signed.
    > any
    doyle: Here it is. Captain Teller will be sorry that he was too slow.`),{with:'doyle'}),

   label('ray'),
   { type:'goto', at:'dallas_market', radius:14, checkpoint:true, objective:'Find Raymond at the Farmers Market',
     spawn:[ped('ray','raymond','Raymond Hamilton',near('dallas_market',6,2),'idle',{faction:'gang',essential:true})] },
   talk(L(`ray: I haven't told anybody to come here. I only came to look at the place where Teller wants me to bring you.
    clyde: We heard you with Doyle, Ray. Here's the paper you signed. You don't owe him anything now.
    > any
    ray: You heard all that? Then you know that I didn't say yes.
    bonnie: You didn't say no. And you took two hundred and forty dollars from us.
    > any
    ray: I know. I kept thinking that I'd win it back before you noticed. I'm sorry.`),{with:'ray'}),
   jump('double','gang_alvin_suit'),
   jump('verdict'),
   label('double'),
   talk(L(`alvin: Good morning, Mr. Hamilton! It's Alvin Stubb, from the Palace. I still have your suit. Mr. Tate wrote to me that you were in trouble.
    ray: Alvin? What are you doing here?
    alvin: The police are coming at noon to catch you. I could stand here in your suit and let them arrest me again, as I did last time.
    clyde: No, Alvin. This time they have orders to shoot. Go home, and take off that suit.
    > any
     > kelly: You're a fine actor, Alvin. But this time they have orders to shoot. Go home, and take off that suit.`),{with:'ray',spawn:[ped('alvin','man_town','Alvin Stubb',near('dallas_market',-6,2),'idle',{essential:true})]}),
   label('verdict'),
   { type:'choice', prompt:'You have the paper that Raymond signed. What do you do with Raymond?', options:[
     {id:'burn',text:'Burn the paper and let Raymond stay with you',goto:'burn',effects:{flags:{gang_ray_kept:true},sympathy:1}},
     {id:'split',text:'Give him the paper and his share of the money, and tell him to leave',goto:'split',effects:{flags:{gang_ray_gone:true}}} ]},
   label('burn'),
   talk(L(`ray: You're letting me stay, after I stole from you?
    clyde: Yes. But if you ever need money again, you ask me for it.
    > any: Yes. But if you ever need money again, you ask us for it.
     > ma_barker: Yes. Now come and eat something. But if you ever need money again, you ask us for it.
    ray: All right. I'll tell you honestly, though, I won't stay forever. I want to run a gang of my own.
    bonnie: Then tell us before you go, Ray. Don't just disappear.
    > any`),{with:'ray'}),
   jump('teller'),
   label('split'),
   talk(L(`ray: You're throwing me out?
    clyde: You stole from us, Ray, and you listened when Doyle asked you to sell us. I can't trust you any more. Here's your share.
    > any: You stole from us, Ray, and you listened when Doyle asked you to sell us. We can't trust you any more. Here's your share.
    ray: I wouldn't have done it. I came down here this morning and I knew that I couldn't.
    bonnie: I hope that's true, Ray.
    > any`),{with:'ray'}),
  label('teller'),
  talk(L(`ray: One more thing. Teller is still coming here at noon with nine men.
clyde: Then we'll leave before noon.
> any
ray: I want to get back at him first. He was going to use me. Let's steal his car while he's waiting here. He loves that car. He won't even let anybody else wash it.
bonnie: We could leave it by a fire hydrant, where Sergeant Dunning will have to give it a ticket.
> any
ray: Yes! He parks it on the street behind the market.
clyde: All right. We'll wait until they're all watching the front of the market.
> any
     > nelson: I like that! He'll be so mad! We'll wait until they're all watching the front of the market.`),{with:'ray'}),
  { type:'goto', at:road('dallas_market',-80), radius:16, checkpoint:true, music:'tension', objective:'Captain Teller\'s men are taking their places in the market. Come to it by the back way',
    spawn:[ped('cabbage','deputy','Man with a cabbage',near('dallas_market',4,3),'guard',{count:5,spread:11,weapon:'revolver',faction:'police'}),ped('teller','deputy','Capt. Roy Teller',near('dallas_market',0,2),'guard',{weapon:'revolver',faction:'police',resident:'roy_teller',essential:true}),
     car('wiretap','hudson_police','dallas_market',-45,{color:'#15181c',locked:true})],
    say:L(`ray: That's them, pretending to shop. That one has bought four cabbages already.
bonnie: And Teller's by the front gate. His car's behind him, at the curb.
> any`) },
  { type:'sneak', at:{spawn:'wiretap'}, radius:4, detectors:['cabbage','teller'], checkpoint:true, objective:"The police are all watching the front. Get to Captain Teller's car behind them", failIf:[{detected:true}], onFail:{flags:{gang_market_loud:true},heat:2} },
  { type:'minigame', game:'hotwire', opts:{difficulty:2,vehicle:'wiretap'}, objective:'Start the car' },
  { type:'steal', vehicle:'wiretap', deliver:road('dallas_station',12), checkpoint:true, heat:1, music:'chase', objective:'Leave the car in front of the fire hydrant at Union Terminal, where Sergeant Dunning is on duty', failIf:[{vehicleDestroyed:'wiretap'}],
    spawn:[ped('dunning','deputy','Sgt. Walt Dunning',near('dallas_station',6,2),'idle',{weapon:'revolver',faction:'civilian',resident:'walt_dunning',essential:true})],
    say:L(`teller: That's my car! Stop them! That is my own car!
ray: Can I turn the siren on?
clyde: Once, Ray. Then turn it off.
> any`) },
  { type:'interact', at:{spawn:'wiretap'}, prompt:'Leave a note on the seat', hold:2, checkpoint:true, objective:'Leave Captain Teller a note',
    say:L(`ray: I'm writing, "We waited for you until noon, Captain." And I'm signing it Raymond Hamilton.
dunning: This car is in front of a hydrant. The fine is one dollar. I don't care who owns it.`) },
  { type:'race', checkpoints:[road('dallas_paper',0),road('dallas_bank',0),road('dallas_speakeasy',0),road('hoover_camp',0)], laps:1, rivals:[], inVehicle:true, timeLimit:170, heat:1.5, checkpoint:true, music:'chase', failMessage:'The police have closed the bridge.',objective:'Drive out of Dallas over the bridge. Raymond is standing on the running board, waving at everybody',
     say:L(`ray: Look at that! Three police cars are chasing me!
      bonnie: They're chasing all of us, Ray! Get back in the car!
      > any`) },
  ],
  rewards:{money:120,sympathy:1,fame:4,items:{whiskey:1,cigar:2},unlock:{flags:{loyal_raymond:true}}},
  medals:[clean,unseen,quick(18)],
  news:{headline:"CAPTAIN'S OWN CAR TAKEN FROM MARKET",body:'Capt. Roy Teller and nine officers waited yesterday at the Farmers Market, where they had been told to expect Clyde Barrow. The captain\'s car was stolen while they waited. It was found at Union Terminal with a parking ticket, issued by Sgt. W. Dunning.'},
  epilogue:'Captain Teller paid the parking fine. It was one dollar.' },

// 10 ------------------------------------------------------------------------------------------------------------- HENRY, FEBRUARY 1934
{ id:'sm_gang_henry_fish', title:'Fish for Friday', kind:'side', theme:'gang', chapter:5, date:'Gibsland, late March 1934',
  giver:{name:'Henry Methvin',preset:'henry_methvin',location:'cole_house'},
  requires:{missions:['st_28_the_quiet_man'],flags:{st_black_lake:false},afterDay:745,heatMax:2},
  blurb:'Henry wants to take money to his parents, but deputies are watching their farm. He plans to go in as a fisherman.',
  setup:{hour:6,weather:'fog',companions:['henry_methvin']},
  stages:[
   talk(L(`henry_methvin: I've got a hundred and ten dollars for my folks. They owe it to the bank for the farm. But the sheriff's men are watching the house.
    clyde: So how can we get in there?
    > any
     > dillinger: So what's the plan? How can we get in there?
    henry_methvin: As fishermen. Everybody around here takes fish to their neighbors. My daddy carries his moonshine that way, under the fish.
    bonnie: And where do we get the fish?
    > any
    henry_methvin: From Remy Thibodeaux, ma'am. He's a trapper on the bayou. He's a friend of ours.
    > any: From Remy Thibodeaux, {sir|ma'am}. He's a trapper on the bayou. He's a friend of ours.`),{with:'henry_methvin'}),
   { type:'goto', at:'bayou_camp', radius:16, checkpoint:true, objective:'Find Remy Thibodeaux at the Trapper Camp',
     spawn:[who('remy',near('bayou_camp',7,-6),'sit')] },
   talk(L(`remy: Henry Methvin! Your mama told me that you are in jail in Texas. Your papa told me that you are working in Kansas. Which one is it?
    henry_methvin: Neither one, Remy. We need some catfish, so we can get past the deputies at the farm.
    remy: Then sit down and catch them. Sheriff Kern comes by here at seven for his bass. If you are fishing when he comes, he will think that you are my customers.`),{with:'remy'}),
   { type:'minigame', game:'fishing', opts:{at:'bayou_camp',species:'catfish',count:3}, checkpoint:true, objective:'Catch three catfish on Black Lake Bayou before the sheriff comes by' },
   talk(L(`kern: Morning, Remy. Morning, folks. I'm Sheriff Kern. Are they biting?
    bonnie: Not much, Sheriff.
    > any
     > floyd: Not much, Sheriff. Back home in Oklahoma they bite better than this.
     > kelly: Not much, Sheriff. We're nobody special. We're only fishing.
    kern: You're not from around here. Be careful on these back roads. Most places have only one road in, and you have to come out the same way.
    kern: Put your hat on, Henry. It's cold.
    henry_methvin: He called me by my name! He knows who I am!
    remy: Yes. He knew you, and he did not arrest you. I would like to know why.`),{with:'kern',spawn:[who('kern',near('bayou_camp',-14,8),'idle',{weapon:'revolver',faction:'police'})]}),
   { type:'interact', key:'watcher_0', prompt:'Offer him a catfish', hold:1.5, checkpoint:true, objective:'Two deputies are watching the Methvin farm from the road. Walk up to them and offer them a fish',
     spawn:[ped('watcher','deputy','Parish deputy',near('methvin_farm',34,-24),'guard',{count:2,spread:14,weapon:'shotgun',faction:'police'}),who('ivy',near('methvin_farm',18,5),'idle')], say:L(`watcher_0: Stop there. What's your business at the Methvin place?
      bonnie: We've brought them some catfish. We've got more than they can eat. Would you like one for your breakfast?
      > any
      watcher_0: I would. We've been out here since four. Go on in.`) },
   talk(L(`ivy: Henry! Come in, son. Come in, all of you, before those deputies take a second look.
    ivy: I need to talk to Henry alone, in the back room. Sit down and have some coffee. If you're cold, put some wood in the stove.`),{with:'ivy'}),
   { type:'interact', at:inside('methvin_farm',2,3), prompt:'Take wood from the wood box', hold:2, checkpoint:true, objective:'Put some wood in the stove' },
   talk(L(`bonnie: Clyde, look what was under the wood. It's part of a typed letter.
    > any: Look what was under the wood. It's part of a typed letter.
    > bonnie: Look what was under the wood, {other}. It's part of a typed letter.
    bonnie: "In return for this, the said Henry Methvin shall receive a full pardon from the State of Texas." There's a line for somebody to sign, and nobody has signed it yet.
    > any
     > st_clair: "In return for this, the said Henry Methvin shall receive a full pardon from the State of Texas." This is a contract. There's a line for somebody to sign, and nobody has signed it yet.
    clyde: A pardon in return for what?
    > any
    > if party 2
     > nelson: A pardon? In return for what? What do they want him to do?
    bonnie: It doesn't say. The first page is missing.
    > any`),{with:'henry_methvin'}),
   { type:'choice', prompt:'Henry and his father are coming back. What do you do with the letter?', options:[
     {id:'ask',text:'Show it to Henry and ask him about it',goto:'ask',effects:{flags:{gang_henry_asked:true}}},
     {id:'burn',text:'Burn it in the stove',goto:'burn',effects:{flags:{gang_henry_burned:true}}},
     {id:'back',text:'Put it back under the wood and say nothing',goto:'back',effects:{flags:{gang_henry_silent:true}}} ]},
   label('ask'),
   talk(L(`clyde: This was in your father's wood box, Henry. What does Texas want from you in return for a pardon?
    > any
    henry_methvin: That's Daddy's letter. A man came here to talk to him about you. Daddy hasn't agreed to anything.
    > any: That's Daddy's letter. A man came here to talk to him about Clyde and Bonnie. Daddy hasn't agreed to anything.
    bonnie: Did you sign anything, Henry?
    > any
     > ma_barker: You look at me, Henry. Did you sign anything?
    henry_methvin: No, ma'am. You got me out of Eastham prison. I told Daddy that I owe you for that.
    > any: No, {sir|ma'am}. You folks got me out of Eastham prison. I told Daddy that I owe you for that.`),{with:'henry_methvin'}),
   jump('visitor'),
   label('burn'),
   talk(L(`ivy: Did somebody take a letter out of my wood box?
    clyde: I burned it, Mr. Methvin. If somebody offers you a pardon for Henry, I'd like you to tell me about it.
    > any: It's burned, Mr. Methvin. If somebody offers you a pardon for Henry, we'd like you to tell us about it.
    > clyde: I burned it, Mr. Methvin. If somebody offers you a pardon for Henry, I'd like you to tell me about it.
     > nelson: I burned it, mister. If somebody offers you a pardon for Henry, you'd better tell us about it.
    ivy: I don't know what you mean.`),{with:'ivy'}),
   jump('visitor'),
   label('back'),
   talk(L(`bonnie: Why don't you want to ask Henry about it?
    > any
    > if party 2
     > nelson: Why don't you want to ask Henry about it? I'll ask him, if you won't!
    clyde: Because if I'm wrong, I've called him a traitor in front of his parents. And if I'm right, he'll lie to me.
    > any: Because if we're wrong, we've called him a traitor in front of his parents. And if we're right, he'll lie to us.
    bonnie: Then we'll have to watch him from now on.
    > any
    > if party 2`),{with:'henry_methvin'}),
   label('visitor'),
   { type:'interact', key:'remy', prompt:'Speak to Remy', hold:1, checkpoint:true, objective:'Remy is waiting at the tree line. Find out what he wants',
     spawn:[who('remy',near('methvin_farm',-28,24),'idle')] },
   talk(L(`remy: I did not want to say this in front of Henry. A stranger has been at Rosa's Cafe for three mornings. He is tall, he wears a gray hat, and he hardly talks.
    remy: He asks Rosa which roads people use to get to the Methvin farm. I think that he is a lawman, and that he is looking for you.`),{with:'remy'}),
   { type:'goto', at:near('gibsland_cafe',28,2), radius:12, stealth:true, checkpoint:true, objective:"Go to Rosa's Cafe and look for the stranger from a distance",
     spawn:[ped('gray','hamer','Man in the gray hat',near('gibsland_cafe',3,2),'idle',{weapon:'rifle',faction:'ranger',essential:true}),who('rosa',inside('gibsland_cafe',2,-3),'work')] },
   { type:'photograph', key:'gray', objective:'Photograph the man in the gray hat', failIf:[{detected:true}],
     say:L(`rosa: More coffee, Captain Hamer?
      bonnie: That's Frank Hamer, Clyde. That's the man who's been following us. We left him a false trail, and he came here anyway.
      > any: That's Frank Hamer, the man who's been following us. We left him a false trail, and he came here anyway.
      > bonnie: That's Frank Hamer, {other}. That's the man who's been following us. We left him a false trail, and he came here anyway.`), onDone:{flags:{gang_saw_hamer:true}} },
   { type:'follow', key:'gray_car', min:30, max:150, spawn:[ped('gray','hamer','Man in the gray hat',road('gibsland_cafe',14,3),'drive',{weapon:'rifle',faction:'ranger',essential:true}),car('gray_car','ford_v8_sedan','gibsland_cafe',14,{color:'#2b2d30',driver:'gray'})], path:['gibsland_cafe','gibsland_church','methvin_farm','ambush_site'], checkpoint:true, music:'tension', objective:'Hamer is leaving. Follow his car and see which road he takes, but do not let him see you', failIf:[{heatAbove:2.5},{distance:{key:'gray_car',m:260}}], onFail:{flags:{gang_hamer_nod:true}},
     say:L(`clyde: He's stopped on that rise and gotten out. He's looking up and down the road.
      > any
      bonnie: There's nothing there but pine trees. What does he want with that place?
      > any
      > if party 2
      clyde: I don't know. It's the road to the Methvin farm.
      > any`) },
  jump('nod','gang_hamer_nod'),
  jump('back_home'),
  label('nod'),
  { type:'dialogue', checkpoint:true, music:null, lines:L(`clyde: He's seen us. He's looking at us in his mirror.
> any
bonnie: Then why isn't he chasing us?
> any
> if party 2
clyde: He touched his hat to us and drove on. I don't know why he let us go. Let's get out of here.
> any`) },
  label('back_home'),
   { type:'goto', at:'cole_house', radius:16, checkpoint:true, objective:'Go back to the empty Averill house' },
   talk(L(`henry_methvin: Mama asked if I'm eating and if I'm sleeping. She didn't ask if I'm coming home.
    bonnie: Do you want to go home, Henry?
    > any
     > ma_barker: A mother always hopes for that. Do you want to go home, Henry?
    henry_methvin: Yes, ma'am. But I can't. The sheriff would send me back to prison.
    > any: Yes, {sir|ma'am}. But I can't. The sheriff would send me back to prison.`),{with:'henry_methvin'}),
  ],
  rewards:{money:35,sympathy:1,fame:1,items:{jerky:2,moonshine:2},unlock:{flags:{loyal_henry_methvin:true}}},
  medals:[unseen,clean,quick(18)],
  epilogue:'From the rise on the Sailes road a man can see half a mile in both directions.' },

// 11 ------------------------------------------------------------------------------------------------------------- HENRY, APRIL 1934
{ id:'sm_gang_henry_dove', title:'Dove Road, Afterward', kind:'side', theme:'gang', chapter:6, date:'Grapevine, mid-April 1934',
  giver:giver('greer','west_dallas_church'),
  requires:{missions:['sm_gang_henry_fish','st_29_easter'],flags:{st_black_lake:false},afterDay:771,heatMax:3},
  blurb:'Two young policemen were shot on Dove Road at Easter. The papers say that Bonnie did it. It was Henry who fired first, and he wants to go back there.',
  setup:{hour:16,weather:'cloudy'},
  stages:[
   talk(L(`greer: Your friend Henry has been here three nights. He sits by the door and does not speak. Tonight he told me that he wants to go to Dove Road, where the two policemen were killed.
    bonnie: Why does he want to go back there, Pastor?
    > any
    greer: He wants to lay flowers for them. I am afraid that he will walk there by himself and be caught. Will you drive him?
    clyde: Yes. We'll take him.
    > any
    greer: Those two men were twenty-six and twenty-two, Clyde Barrow. One of them was going to be married this month. I want you to know that.
    > any: Those two men were twenty-six and twenty-two. One of them was going to be married this month. I want you to know that.`),{with:'greer',spawn:[who('greer',inside('west_dallas_church',0,-7),'idle'),ped('henry','henry_methvin','Henry Methvin',inside('west_dallas_church',3,7),'sit',{faction:'gang',essential:true})]}),
   { type:'escort', key:'henry', at:near('grapevine_road',-26,24), checkpoint:true, music:'sorrow', objective:'Take Henry to Dove Road',
     spawn:[ped('watch','deputy','Highway patrolman',near('grapevine_road',28,-20),'guard',{weapon:'rifle',faction:'police'})],
     say:L(`henry: You said, "Let's take them." So I shot. I thought that's what you meant, sir.
      > any: Clyde said, "Let's take them." So I shot. I thought that's what he meant.
      > clyde: You said, "Let's take them." So I shot. I thought that's what you meant, sir.
      clyde: I meant we should take them prisoner, and let them go in the next county, as we did with the others.
      henry: I know that now.
      > if cast clyde
      bonnie: It's too late to argue about it. Let's take him there.
      > any`) },
   { type:'dialogue', with:'watch', checkpoint:true, music:'sorrow', objective:'A patrolman is standing guard at the place. Henry has to walk past him with the flowers', lines:[
     ...L(`watch: Are you family, son?
      henry: No, sir. I just brought some flowers.
      watch: A lot of people have. Howard Lusk was a friend of mine. He was going to be married on the thirteenth. Go ahead.`)] },
   { type:'interact', at:near('grapevine_road',-3,3), prompt:'Wait while Henry lays down the flowers', hold:5, objective:'Stay with Henry',
     say:[['henry','Patrolman Tom Weldon. Patrolman Howard Lusk. I can\'t read much, so I had somebody read me the newspaper until I knew their names.']] },
   talk(L(`clara: Thank you for the flowers. I'm Ellen Tolland. Howard Lusk and I were going to be married on the thirteenth. Did you know him?
    henry: No, ma'am. I only met him once.
    clara: The paper says that the Parker girl laughed when she shot him. I lie awake at night and think about that. How could anybody laugh?
    bonnie: Nobody laughed, Miss Tolland.
    > any
     > blanche: Nobody laughed, honey. I promise you that.
    clara: How would you know that?`),{with:'clara',checkpoint:true,spawn:[ped('clara','woman_town','Ellen Tolland',near('grapevine_road',6,9),'idle',{essential:true})]}),
   { type:'chase', key:'henry', distance:4, path:['grapevine_road','grapevine_store','grapevine_bank'], checkpoint:true, objective:'Henry is running away. Catch up with him' },
   talk(L(`henry: I fired first! That man is dead because of me, and she thanked me for the flowers!
    clyde: I know, Henry. Get your breath.
    > any
    henry: They were only coming to see if our car had broken down. It was over in a second.
    bonnie: The farmer on the hill told the newspapers that I did it, and that I laughed.
    > any: The farmer on the hill told the newspapers that Bonnie did it, and that she laughed.
    > bonnie: The farmer on the hill told the newspapers that I did it, and that I laughed.
    henry: I know. When I heard that, I was glad, because then nobody would look for me. I'm sorry, Miss Bonnie.
    > any: I know. When I heard that, I was glad, because then nobody would look for me. I'm sorry.`),{with:'henry'}),
  { type:'choice', prompt:'The papers blame Bonnie. A signed confession in Opal Reeves\'s newspaper would clear her, but Henry could be sent to the electric chair for it. The farmer who says that he saw Bonnie lives up the hill. What do you do?', options:[
     {id:'write',text:'Ask Henry to write a confession',goto:'write',effects:{flags:{gang_henry_wrote:true},sympathy:3}},
   {id:'porch',text:'Visit the farmer and find out what he could really see from his porch',goto:'porch',effects:{flags:{gang_porch:true},sympathy:4}},
     {id:'leave',text:'Do nothing. Take Henry back to the car',goto:'leave',effects:{flags:{gang_henry_spared:true}}} ]},

  label('porch'),
  { type:'goto', at:near('pritchard_farm',4,7), radius:7, onFoot:true, checkpoint:true, objective:'Climb the hill to the farmhouse porch', music:'tension',
    spawn:[ped('witness','farmer','The farmer on the hill',near('pritchard_farm',3,5),'sit',{essential:true})],
     say:L(`henry: What if he recognizes me?
      clyde: If he does, then he really saw it. I don't think he did.
      > any`) },
  talk(L(`witness: Are you from a newspaper? You're the ninth this week. Sit down.
bonnie: Yes, we are. Tell us what the girl did.
> any
witness: She stood over those two policemen and laughed. The last newspaper paid me two dollars to tell it.
henry: Did you see her laugh, mister?
witness: I heard the shots. I was sitting right here, shelling peas. By the time I got up, it was over.
bonnie: So you didn't see it. May we take a picture of the road from your chair?
> any`),{with:'witness',checkpoint:true}),
  { type:'photograph', at:{x:-812,z:-46}, checkpoint:true, objective:"Stand by the farmer's chair and photograph the view toward Dove Road",
    say:L(`henry: You can't see the road from here. There are trees and a barn in the way.
bonnie: So he couldn't have seen anybody laugh. The picture will prove it.
> any
witness: I never told them I could see the road. They never asked me.`) },
  { type:'goto', at:'dallas_paper', radius:8, checkpoint:true, heat:2, objective:'Take the photograph to Opal Reeves. The police are watching every road into Dallas', music:'chase',
    spawn:[who('opal',inside('dallas_paper',2,-4),'work')] },
  talk(L(`bonnie: This is the view from the farmer's porch, Miss Reeves. He told the papers that he saw Bonnie Parker laugh, but you can't see the road from there.
> any
opal: Then the whole story is false. I can print this. It doesn't show who did shoot them, though.
henry: I was there, ma'am, and I shot.
opal: I'm going to act as if I didn't hear that, son. I'll get the picture into tomorrow's paper. Miss Tolland reads the Dispatch, so she'll see it.`),{with:'opal'}),
  jump('away'),

   label('write'),
   { type:'interact', at:'grapevine_store', prompt:'Buy a pencil and paper, and hold the paper for Henry', hold:4, checkpoint:true, objective:"Go to the Grapevine General Store, where Henry can write his confession" },
   talk(L(`henry: I can't write much more than my name. Will you tell me how to spell it?
    bonnie: Yes. Tell me what you want to say.
    > any
    henry: That I was there, and that I fired first. Miss Bonnie didn't shoot anybody. And that I'm sorry.`),{with:'henry'}),
   { type:'collect', keys:['statement'], checkpoint:true, objective:"Take Henry's confession", spawn:[{key:'statement',type:'pickup',item:'registered_mail',at:'grapevine_store',label:"Henry's confession, sealed",quest:true}] },
   { type:'deliver', item:'statement', at:'dallas_paper', checkpoint:true, heat:2, objective:'Take the confession to Opal Reeves. The police are watching every road into Dallas', failIf:[{heatAbove:4.5}],
     spawn:[who('opal',inside('dallas_paper',2,-4),'work')] },
   jump('opal_knows','gang_met_opal'),
   talk([['opal','I\'m Opal Reeves. I know who you are, so talk quickly. What do you want from me?']],{with:'opal'}),
   jump('opal'),
   label('opal_knows'),
   talk([['opal','I remember you. You brought me Raymond Hamilton. What have you got for me now?']],{with:'opal'}),
   label('opal'),
   talk(L(`bonnie: This is a confession, signed by the man who fired first on Dove Road. Bonnie Parker didn't shoot anybody, and nobody laughed.
    > any
    > bonnie: This is a confession, signed by the man who fired first on Dove Road. I didn't shoot anybody, and nobody laughed.
    opal: My editor won't like it. He's sold sixty thousand papers with the story of the girl who laughed. He'll put this on page nine.
    bonnie: Will Miss Tolland see it there?
    > any
    opal: Yes. She reads the Dispatch every day. I'll make sure that it's printed.`),{with:'opal'}),
   jump('away'),

   label('leave'),
   { type:'enter', vehicle:'any', checkpoint:true, objective:'Take Henry back to the car' },
   { type:'race', checkpoints:['grapevine_store','west_dallas_church','west_dallas_store'], laps:1, timeLimit:240, heat:2, music:'chase', failMessage:'The police have closed the roads.',objective:'A patrolman has recognized the car. Reach West Dallas before the roads are closed',
     say:L(`henry: Miss Tolland still thinks that Miss Bonnie laughed. We ought to tell her it isn't true.
      clyde: If we tell her, they'll send you to the electric chair, Henry.
      > any
      henry: So everybody will go on blaming Miss Bonnie.
      bonnie: Yes. I know.
      > any: Yes. We know.
      > bonnie: Yes. I know.`) },

   label('away'),
   { type:'escape', heatBelow:1, checkpoint:true, music:'tension', objective:'Lose the police' },
   { type:'escort', key:'henry', at:'west_dallas_church', checkpoint:true, music:'sorrow', objective:'Take Henry back to Eagle Ford Chapel' },
   jump('ivy_end','gang_henry_asked'),
   talk(L(`greer: Did he lay the flowers?
    bonnie: Yes. And he met the girl one of them was going to marry.
    > any
     > floyd: Yes. And he met the girl one of them was going to marry. I don't think he'll sleep tonight, Pastor.
    greer: Then he'll need company tonight. He may sleep here. So may all of you, if you leave your guns outside.`),{with:'greer'}),
   jump('end'),
   label('ivy_end'),
   talk(L(`henry: That letter you found at Daddy's, about the pardon. If a man signed one of those, would he be doing wrong?
    bonnie: Did you sign it, Henry?
    > any
    henry: No, ma'am. I only wondered.
    > any: No, {sir|ma'am}. I only wondered.
    greer: You may all sleep here tonight, if you leave your guns outside.`),{with:'henry'}),
   label('end'),
  ],
  rewards:{money:0,sympathy:2,fame:0,items:{coffee:1},unlock:{flags:{loyal_henry_methvin:true}}},
  medals:[clean,unseen,quick(16)],
  news:{headline:'FLOWERS ON DOVE ROAD',body:'A bunch of wildflowers with no card was left on Dove Road near Grapevine, where Patrolmen Tom Weldon and Howard Lusk were killed on Easter Sunday. Miss Ellen Tolland, who was to have married Patrolman Lusk, asks that nobody move them.'},
  epilogue:'The officers and Miss Tolland have invented names here. The two men who really died were twenty-six and twenty-two. The farmer\'s story was printed everywhere, and later it was shown that he could not have seen it.' },

],{
 sm_gang_ray_suit:{cast:['clyde','bonnie']},
 sm_gang_wd_nickel:{cast:['clyde','bonnie']},
 sm_gang_wd_thursday:{cast:['clyde','bonnie']},
 sm_gang_buck_honest:{cast:['clyde','bonnie']},
 sm_gang_blanche_snowball:{cast:['clyde','bonnie']},
 sm_gang_buck_supper:{cast:['clyde','bonnie']},
 sm_gang_blanche_testimony:{cast:['clyde','bonnie'],text:{
  'Wind and dust closed':'Wind and dust closed every road at Boise City last night. Nurse June Hadley reports that some people who gave no names drove the relief milk through to the camp in the worst of it.'}},
 sm_gang_third_july:{cast:['clyde','bonnie'],limp:true,text:{
  'Bonnie goes in':'Go in and pay the fine to Sergeant Dunning, who is honest. Twenty-five dollars'}},
 sm_gang_ray_marker:{cast:['clyde','bonnie'],limp:true},
 sm_gang_henry_fish:{cast:['clyde','bonnie'],limp:true},
 sm_gang_henry_dove:{cast:['clyde','bonnie'],limp:true},
});
