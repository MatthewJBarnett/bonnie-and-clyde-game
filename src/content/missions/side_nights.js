// Four small nights. Three of them lie between 20 April and 16 June 1932, while Bonnie is in jail (docs/HISTORY.md: arrested at Kaufman, no-billed on 17 June). They have no fight that must be won and no reward to speak of.
// They keep what st_05b_no_bill says later: she had "not heard one word" from him in eight weeks, and he "went to the jail three times" and could not get her out. The courthouse in Dallas stands for the county jail.
// The fourth, sm_law_file, leads to the investigator's desk (docs/LEGEND.md). What lies there is true for this game and no other: `desk:'dallas'` on an interact stage waits until somebody of the crew has read the file and
// chosen, and sets file_took, file_changed, file_planted or file_left, and file_empty when they know nothing. The consequences are those of the information system. Flags: nights_letter_burned _mailed _kept, nights_shoes.
import {F,I,B,R,L,go,talk,pick,use,st,label,jump,branch,cut,shot,ped,who,parked,thing,giver,withCrew} from './_story_kit.js';
const ending=(id,text)=>st('ending',{id,text}),base=(id,title,date,x)=>({id,title,kind:'side',date,...x});

const letter=base('sm_gang_letter','Two Cents','22 April 1932',{theme:'gang',
 giver:giver('Cumie Barrow','woman_town','barrow_station','cumie_barrow'),requires:{missions:['st_04_mule_escape'],flags:{},heatMax:1,afterDay:52,beforeDay:107},
 blurb:'Bonnie is in the county jail. Clyde wants to write to her, and does not know how to begin.',
 setup:{hour:19,weather:'cloudy',solo:true},
 stages:[
  talk(`cumie: You've been sitting there with that pencil for an hour, son.
   clyde: I'm writing to Bonnie, Mama. I don't know how to begin.
   cumie: Begin with her name.
   clyde: I've got that much.`,{with:'cumie',music:'sorrow',spawn:[who('cumie','Cumie Barrow','woman_town',I('barrow_station',1,-1),'cumie_barrow')]}),
  pick('"Dear Bonnie." What do you write next?',[
   ['sorry','"I am sorry that I left you in that ditch."','first_sorry'],
   ['back','"I came back for you, but there were too many of them."','first_back'],
   ['shoes','"I went back to the field and looked for your shoes. I only found one."','first_shoes']]),
  label('first_sorry'),talk(`cumie: That's a good beginning. She'll like that better than an excuse.`,{with:'cumie'}),jump('second'),
  label('first_back'),talk(`cumie: Is that true?
   clyde: Yes, Mama.
   cumie: Then leave it in.`,{with:'cumie'}),jump('second'),
  label('first_shoes'),talk(`cumie: You went back there for her shoes? With all those men looking for you?
   clyde: She only has the one pair.`,{with:'cumie'}),
  label('second'),
  pick('And then?',[
   ['miss','"Nobody reads the map for me now, and I keep getting lost."'],
   ['think','"I think about you all the time."'],
   ['raymond','"Raymond says hello. He is still angry about his shoes."']]),
  pick('How do you sign it?',[
   ['name','"Clyde"','signed'],
   ['friend','"A friend"','signed'],
   ['none','Do not sign it at all','signed']]),
  label('signed'),
  talk(`cumie: They open all the mail in a jail. If the sheriff reads that, he'll know who was with her at the store. Then he'll read it to the jury.
   clyde: So I can't mail it.
   cumie: No. Emma goes to see her on Sundays. But I don't think that she wants to talk to you.
   clyde: I'll ask her.`,{with:'cumie'}),
  st('sneak',{at:B('parker_house',2,4),radius:4,onFoot:true,checkpoint:true,music:'tension',detectors:['watch_man'],failIf:[{detected:true}],failMessage:'The policeman in front of the house has seen you.',
   objective:'A policeman is sitting in a car in front of the Parkers\' house. Go to the back door without him seeing you',spawn:[parked('watch_car','ford_police','parker_house',14),ped('watch_man','deputy',R('parker_house',12,5),{name:'Policeman',behavior:'guard',faction:'civilian'}),who('emma','Emma Parker','woman_town',I('parker_house',0,-3),'emma_parker')]}),
  talk(`emma: You have some nerve to come to this door.
   clyde: Yes, ma'am. Would you give her this on Sunday, Mrs. Parker?
   emma: They search me when I go in. They look in my hat and in my shoes. If they find a letter from you, she'll stay in there, and I'll never be allowed to visit her again.
   clyde: Did she say anything about me?
   emma: She asked if anybody had seen you. I said no.
   clyde: How is she?
   emma: She's cold. She has no shoes, and they gave her a pair of slippers that belong to the county. What do you want me to say, Clyde? She's twenty-one, and she's in jail because of you.`,{with:'emma',music:'sorrow'}),
  pick('Emma will not take the letter. What do you do with it?',[
   ['burn','Burn it in Emma\'s stove','burn',{nights_letter_burned:true}],
   ['mail','Mail it without a name. A stamp costs two cents','mail',{nights_letter_mailed:true},{money:-.02}],
   ['keep','Put it back in your coat','keep',{nights_letter_kept:true}]]),
  label('burn'),use(I('parker_house',-2,-3),'Put the letter in the stove','Burn the letter',{hold:0,say:`emma: What did you write?
   clyde: It doesn't matter now.
   emma: No. Go home, Clyde. Use the back way.`}),
  ending('burned','The letter burned in Emma Parker\'s stove. She did not tell Bonnie about it.'),jump('done'),
  label('mail'),talk(`emma: She'll never get it. They'll keep it, if there's no name on it.
   clyde: Then maybe somebody will read it to her.
   emma: Go home, Clyde. Use the back way.`,{with:'emma'}),
  ending('mailed','The jailer read the letter, found no name in it, and put it in a drawer. He did not tell Bonnie about it.'),jump('done'),
  label('keep'),talk(`emma: Are you going to carry that around with you?
   clyde: Until she can read it herself.
   emma: Go home, Clyde. Use the back way.`,{with:'emma'}),
  ending('kept','He carried the letter in his coat. Whenever it rained, some of the words were lost.'),
  label('done')],
 epilogue:'On Sunday Emma told Bonnie that nobody had seen him.',
 rewards:{money:0,sympathy:1,opinions:{cumie_barrow:4},unlock:{flags:{nights_letter_done:true}}}});

const wheel=base('sm_gang_wheel','Nobody at the Wheel','May 1932',{theme:'gang',
 giver:giver('Tully Banks','worker','west_dallas_scrap','tully_banks'),requires:{missions:['st_05_guitar_strings'],flags:{},heatMax:1,afterDay:61,beforeDay:107},
 blurb:'At night a man at the Farmers Market counts the money of the day, alone. It is a job for two people. Clyde goes by himself.',
 setup:{hour:21,weather:'rain',solo:true,weapons:{revolver:12}},
 stages:[
  talk(`tully: There's a man at the Farmers Market who counts the money every night. He's alone, and he's old.
   clyde: How many people do I need?
   tully: Two. One goes in, and the other one stays at the wheel with the engine running. Where's your girl?
   clyde: She's away.
   tully: Then wait until she's back.
   clyde: I can drive a car and rob a store, Tully. I'll just do one after the other.`,{with:'tully',spawn:[who('tully','Tully Banks','worker',F('west_dallas_scrap',2,3),'tully_banks')]}),
  go(R('dallas_market',-14),'Drive to the Farmers Market and stop in front of the office',{inVehicle:true,checkpoint:true,say:`clyde: Left here, or straight ahead? Bonnie always... Straight ahead.`}),
  go(F('dallas_market',2,3),'Go to the office door',{onFoot:true,music:'tension',say:`clyde: Keep the engine running, honey. I'll be quick. Oh. There's nobody there.`,
   spawn:[ped('counter','banker',I('dallas_market',0,-2),{name:'Man with a cash box',behavior:'work',essential:true})]}),
  st('hold_up',{key:'counter',checkpoint:true,objective:'Hold up the man with the cash box',say:`counter: Don't shoot! It's only eleven dollars! It rained all week!
   clyde: Hold the sack open, Bonnie.
   counter: Who are you talking to, mister?
   clyde: Nobody. Put it in my hat.`}),
  st('enter',{vehicle:'any',timeLimit:45,onFail:{heat:1},heat:1,music:'chase',objective:'The man is shouting for the police. Run to the car',say:`clyde: Drive, Bonnie! Go!`}),
  st('minigame',{game:'hotwire',opts:{difficulty:1,label:'Cold engine'},objective:'Nobody has kept the engine running. Start it'}),
  go(R('cement_works',-20),'Drive home by the short way. You think that it is the short way',{inVehicle:true,checkpoint:true,say:`clyde: Which way now? You had the map. I had the wheel, and you had the map.`}),
  talk(`clyde: This is the cement works. The road ends here. She would have said, "Left, Clyde. I told you so a mile ago."`),
  st('lose',{key:'market_cops',distance:180,heat:1.5,music:'chase',objective:'The road ends at the cement works, and a police car has followed you. Turn the car around and lose it',spawn:[parked('market_cops','ford_police','cement_works',-90,{driver:'market_cop'}),ped('market_cop','deputy',R('cement_works',-92,4),{behavior:'drive',faction:'police'})]}),
  go(B('parker_house',2,4),'Go to the back door of the Parkers\' house',{onFoot:true,checkpoint:true,music:'sorrow',spawn:[who('emma','Emma Parker','woman_town',B('parker_house',1,2),'emma_parker')]}),
  talk(`emma: You're wet. What do you want?
   clyde: How is she, Mrs. Parker?
   emma: She writes poems on the backs of old court papers. She's thin.`,{with:'emma'}),
  pick('You have eleven dollars in your hat.',[
   ['give','Give all of it to Emma, for Bonnie','give',{nights_shoes:true},{money:-11,opinions:{emma_parker:6}}],
   ['keep','Say good night and keep it for gasoline','keep']]),
  label('give'),talk(`clyde: This is for her. For a lawyer.
   emma: Is it stolen?
   clyde: Yes, ma'am.
   emma: Then I won't take it to a lawyer. I'll buy her a pair of shoes with it. She can't stand before a jury in slippers.
   clyde: She likes red ones.
   emma: They'll be brown, Clyde.`,{with:'emma'}),
  ending('shoes','Bonnie got a pair of brown shoes on Sunday. Emma said that they were from an aunt.'),jump('done'),
  label('keep'),talk(`clyde: Good night, Mrs. Parker.
   emma: Good night. Don't come back until she's home.`,{with:'emma'}),
  ending('gasoline','Eleven dollars buy sixty gallons of gasoline. He used some of it to get lost again.'),
  label('done')],
 epilogue:'The man at the market told the police that the robber had been talking to somebody who was not there.',
 rewards:{money:11,fame:1,opinions:{tully_banks:2},unlock:{flags:{nights_wheel_done:true}}},
 medals:[{id:'nobody',text:'Hurt nobody',test:'noKills'}]});

const window_=base('sm_gang_third_floor','The Third Floor','May 1932',{theme:'gang',
 giver:giver('Nell Ortega','woman_town','west_dallas_store','nell_ortega'),requires:{missions:['st_05_guitar_strings'],flags:{},heatMax:1,afterDay:61,beforeDay:107},
 blurb:'On June 17 a jury decides about Bonnie. Clyde has been at the jail twice to find a way in. Tonight he goes again.',
 setup:{hour:23,weather:'clear',solo:true},
 stages:[
  talk(`nell_ortega: Emma was here. The jury meets on June seventeenth.
   clyde: I know. I'm going to look at that jail again tonight.
   nell_ortega: You have been there twice, Clyde. It has not changed.
   clyde: Maybe I missed something.
   nell_ortega: And if you find a door? She would have to run for the rest of her life. In June they may simply let her go home.`,{with:'nell_ortega',spawn:[who('nell_ortega','Nell Ortega','woman_town',I('west_dallas_store',0,-2),'nell_ortega')]}),
  go(R('dallas_court',-30),'Drive to the county jail, and stop across the street with your lamps off',{inVehicle:true,checkpoint:true,music:null}),
  st('photograph',{at:F('dallas_court',0,6),objective:'Look at the front of the jail, and count the guards',spawn:[ped('jail_front','guard',F('dallas_court',4,3),{name:'Guard',behavior:'guard',count:2,spread:6}),ped('jail_back','guard',B('dallas_court',5,7),{name:'Guard',behavior:'wander'})],
   say:`clyde: Two at the front. One on the stairs, and one on every floor. It was the same the last time, and the time before.`}),
  st('sneak',{at:B('dallas_court',-6,9),radius:4,onFoot:true,checkpoint:true,detectors:['jail_front_0','jail_front_1','jail_back'],failIf:[{detected:true}],failMessage:'A guard has seen you.',music:'tension',objective:'Go into the alley behind the jail without the guards seeing you, and look at the back door',
   say:`clyde: That door was wood when I got out of here. Now it's steel. They changed it because of me.`}),
  st('wait',{seconds:13,music:null,objective:'Stand still. Somebody is singing behind a window on the third floor',say:`clyde: That's her. That's the song she sings when she's washing dishes.
   A guard inside: Quiet up there! It's midnight!
   A voice from the third floor: It's only a song.`}),
  pick('The window is open a hand wide. The guard in the alley would hear you as well.',[
   ['call','Call her name','call'],
   ['quiet','Say nothing, and stay until the light goes out','quiet']]),
  label('call'),talk(`clyde: Bonnie!
   Guard in the alley: Who's there? Come out of there with your hands up!
   A voice from the third floor: What was that?
   A guard inside: Some drunk, Parker. Go to sleep.`,{music:'chase'}),
  st('escape',{heatBelow:1,heat:1.5,checkpoint:true,objective:'Get away from the jail'}),
  ending('called','She heard somebody shout in the alley. Nobody told her who it was.'),jump('done'),
  label('quiet'),st('wait',{seconds:9,objective:'Stay until the light on the third floor goes out',say:`clyde: There isn't any way in. There never was one.
   clyde: Good night, honey.`}),
  go(R('dallas_court',-30),'Go back to the car',{radius:9}),
  ending('quiet','The light on the third floor went out at twenty to one. He told nobody where he had been.'),
  label('done')],
 epilogue:'The guards at the county jail changed at one o\'clock. Nobody had seen anything.',
 rewards:{money:0,unlock:{flags:{nights_window_done:true}}}});

const file=base('sm_law_file','What They Have on You','October 1932',{theme:'law',
 giver:giver('Mabel Dunning','woman_town','dallas_hotel','mabel_dunning'),requires:{missions:['st_08_birthday'],flags:{},heatMax:1,afterDay:215},
 blurb:'Mabel Dunning, a telephone operator, connects the calls of the Dallas police at night. She has heard them read aloud from a file, and she says that the file is about you.',
 setup:{hour:1,weather:'clear'},
 stages:[
  talk(`mabel: Close the door, dear. I'm going to do something that I've never done in thirty years. I'm going to repeat what I heard on the line.
   clyde: What did you hear?
    > any
   mabel: Every night a man at Police Headquarters calls the other towns and reads to them from a file. It's a file on you.
   bonnie: What does it say?
    > any
   mabel: I won't tell you that. But I know a mistake when I hear one, and there are mistakes in it. Last week my brother's men stopped a man on Elm Street because he drove the wrong car. He had two children with him, and they nearly shot him.
   clyde: And you want us to correct it?
    > any: And you want me to correct it?
   mabel: I want you to see it. The night officer types his report between one and two. He types with two fingers, and while he types he hears nothing. The file lies in the room behind him.`,{with:'mabel',spawn:[who('mabel','Mabel Dunning','woman_town',I('dallas_hotel',-3,-3),'mabel_dunning')]}),
  go(B('dallas_police',4,9),'Go to the yard behind Police Headquarters',{checkpoint:true}),
  st('sneak',{at:I('dallas_police',3,-3),radius:3,onFoot:true,checkpoint:true,music:null,detectors:['typist','night_cop'],noise:{loud:8,quiet:5},failIf:[{detected:true},{kills:1}],failMessage:'The night officer has heard you.',
   objective:'The night officer is typing. Go past him while he types, and stand still while he looks for a letter',
   spawn:[ped('typist','deputy',I('dallas_police',-3,3),{name:'Night officer',behavior:'work',faction:'police',essential:true}),ped('night_cop','deputy',F('dallas_police',3,3),{name:'Policeman at the door',behavior:'guard',faction:'police'})],
   say:`typist: "The... sus... pect..." Where is the P? Who has moved the P?`}),
  st('interact',{at:I('dallas_police',3,-4),desk:'dallas',prompt:'Read the file',hold:2.5,checkpoint:true,music:'tension',objective:'Read the file on you. You can take one page, change it, leave a false one, or leave everything as it is'}),
  ...branch([
   ['file_empty',talk(`bonnie: Is that all? There's hardly anything about us in here.
     > any: Is that all? There's hardly anything in here.
    clyde: Then he reads them the same half page every night.
     > any
     > if party 2`)],
   ['file_took',talk(`bonnie: They'll miss that page.
     > any
    clyde: Tomorrow or the day after. Then they'll have to ask everybody who had a copy.
     > any
     > if party 2`)],
   ['file_changed',talk(`clyde: Now they'll look for a car that we've never driven.
     > any: Now they'll look for a car that I've never driven.
    bonnie: I hope that nobody drives one like it.
     > any
     > if party 2`)],
   ['file_planted',talk(`clyde: By breakfast they'll all be driving to the wrong town.
     > any
    bonnie: And whoever looks like us there will have a bad day.
     > any: And whoever looks like me there will have a bad day.`)]],
   [talk(`bonnie: You're putting it all back?
     > any
     > if party 2
    clyde: I only wanted to know.
     > any`)]),
  go(I('dallas_police',6,-4),'Somebody is coming down the corridor. Get behind the filing cabinets',{onFoot:true,radius:2.5,timeLimit:14,failMessage:'Captain Teller has found you at his desk.',spawn:[who('teller_night','Captain Roy Teller','deputy',I('dallas_police',0,3),'roy_teller',{faction:'civilian'})]}),
  st('survive',{seconds:24,checkpoint:true,objective:'Stay behind the cabinets until Captain Teller has gone',say:`teller_night: Write this down. "The robbery on Worth Street on Tuesday was the work of the Barrow gang."
   typist: But the storekeeper didn't describe anybody from the Barrow gang, Captain.
   teller_night: Then leave out the storekeeper.
   typist: Were there any other witnesses on Worth Street, sir?
   teller_night: Two of my men. They were there first. Type it, Plumb, and put it in the file.`}),
  use(I('dallas_police',-1,4),'Take a police hat from the rack','The late shift is going home. Take a police hat from the rack beside the door',{hold:0}),
  st('sneak',{at:R('dallas_police',26,5),radius:5,onFoot:true,amongPeople:true,checkpoint:true,music:'town',detectors:['typist','night_cop'],failIf:[{detected:true},{kills:1}],failMessage:'Policemen who are going home do not run. They have looked at your face.',
   objective:'Walk out by the front door among the policemen who are going home, and do not hurry',spawn:[ped('shift','deputy',F('dallas_police',-2,1),{name:'Policeman going home',behavior:'wander',faction:'civilian',count:4,spread:5})],
   say:`shift_0: Good night, Plumb. Who's the new one?
   typist: No idea. Nobody tells me anything.`}),
  go(F('dallas_hotel',0,3),'Go back to Mabel Dunning at the hotel',{checkpoint:true}),
  talk(`mabel: Well? Did you find the mistakes?
   bonnie: Yes. Captain Teller was putting in a new one while we stood there.
    > any: Yes. Captain Teller was putting in a new one while I stood there.`,{with:'mabel',spawn:[who('mabel','Mabel Dunning','woman_town',F('dallas_hotel',1,2),'mabel_dunning')]}),
  jump('lied','file_changed'),jump('lied','file_planted'),jump('took','file_took'),
  talk(`mabel: And you left it all as it was?
   clyde: Yes, ma'am. If I change it, they stop somebody else.
    > any
   mabel: Then you're better than your file, dear. When I hear your names on the line again, I'll have some trouble with the connection.`,{with:'mabel',onDone:{opinions:{mabel_dunning:12},sympathy:2}}),
  ending('left','For a week the Dallas police complained about the telephone line. It was worst whenever they read from a certain file.'),jump('done'),
  label('took'),talk(`mabel: You took a page. They'll call the other towns tomorrow and ask for it.
   clyde: Will they get it?
    > any
   mabel: Not every town keeps things as well as I do. I'll be slow, but I can't be deaf.`,{with:'mabel',onDone:{opinions:{mabel_dunning:4}}}),
  ending('took','The police missed the page after a day. Some of the other towns had kept their copy, and some had not.'),jump('done'),
  label('lied'),talk(`mabel: You put something in it that isn't true, didn't you? I can hear it in your voice. That's my work.
   clyde: They'll leave us alone for a few days.
    > any: They'll leave me alone for a few days.
   mabel: Yes. And they'll stop somebody else. I connect those calls, too.`,{with:'mabel',onDone:{opinions:{mabel_dunning:-10},sympathy:-2}}),
  ending('lied','The police believed the false page until somebody went to look. Mabel Dunning connected all the calls.'),
  label('done')],
 rewards:{money:0,fame:1,unlock:{flags:{law_file_done:true}}},
 news:{headline:'POLICE HAT MISSING AT HEADQUARTERS',body:'A hat was taken from the rack at Dallas Police Headquarters on the night shift. Captain Roy Teller says that nobody can walk into that building without being noticed.'},
 medals:[{id:'quiet',text:'Not seen by anybody',test:'stealth'},{id:'nobody',text:'Hurt nobody',test:'noKills'}]});

export default withCrew([letter,wheel,window_,file],{sm_gang_letter:{cast:['clyde']},sm_gang_wheel:{cast:['clyde']},sm_gang_third_floor:{cast:['clyde']}});
