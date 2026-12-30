// Who comes, with what, and how they behave. aim = cone in radians at rest; nerve = share of health at which they break off.
export const KINDS={
 marshal:{name:'Town marshal',preset:'deputy',faction:'police',weapons:['revolver'],car:['ford_model_a','ford_police'],men:2,health:80,aim:.078,speed:4.6,nerve:.35,drive:.72,local:true,
  halt:['Halt! Town marshal!','Hold it right there!','You there! Stand still!'],lost:['Where in blazes did they go?','They were right here.']},
 deputy:{name:'County deputy',preset:'deputy',faction:'police',weapons:['revolver','shotgun'],car:['ford_police'],men:2,health:95,aim:.062,speed:4.9,nerve:.25,drive:.84,local:true,
  halt:['Sheriff\'s office! Put your hands up!','Drop it! County law!','Get out where I can see you!'],lost:['Spread out. They can\'t be far.','Check them sheds.']},
 state:{name:'State police',preset:'deputy',faction:'police',weapons:['shotgun','colt45','rifle'],car:['hudson_police','ford_police'],men:2,health:110,aim:.05,speed:5.1,nerve:.15,drive:.94,
  halt:['State police! You\'re done running!','Throw down your guns!'],lost:['Hold the road. Nobody leaves.','Work the ditch, both sides.']},
 ranger:{name:'Texas Ranger',preset:'ranger',faction:'ranger',weapons:['bar','rifle','bar'],car:['ford_v8_sedan'],men:2,health:140,aim:.036,speed:5.2,nerve:0,drive:1,plain:true,federal:true,
  halt:['Rangers! Last chance, Barrow!','We aim to take you, standing or not!'],lost:['Quiet. Listen for the motor.','They\'ll go to ground. They always do.']},
 posse:{name:'Posse man',preset:'farmer',faction:'police',weapons:['shotgun','rifle','shotgun'],car:['truck_flatbed'],men:4,health:75,aim:.082,speed:4.5,nerve:.45,drive:.74,plain:true,local:true,
  halt:['There they are! That\'s them!','That\'s the bank\'s money you got!'],lost:['Bring the dogs up!','I seen \'em by the creek!']},
 guard:{name:'National Guard',preset:'guard',faction:'guard',weapons:['rifle','thompson','rifle'],car:['bank_car'],men:3,health:120,aim:.044,speed:4.8,nerve:.05,drive:.8,armour:true,
  halt:['Guard! Lay down your arms!','By order of the Governor, halt!'],lost:['Hold positions!','Sweep by squads!']},
};
// Cars on the road at each star. The first entries go out first.
export const RESPONSE=[[],['marshal'],['deputy','marshal'],['state','deputy','state'],['ranger','state','state','deputy'],['ranger','posse','guard','state','ranger']];
export const STAR_NAMES=['','the town marshal','county deputies','state police','the Rangers','a posse and the National Guard'];
// cap: more of this alone never takes you past that many stars. add: stars when reported, floor: the least it leaves you with, r: how far it is seen or heard, fed: federal interest, k: kidnap, bounty in dollars
export const CRIMES={
 suspicion:{cap:1.5,t:'Suspicious persons',add:.4,r:20},trespass:{cap:1.5,t:'Trespass',add:.3,r:20},speeding:{cap:1.5,t:'Reckless driving',add:.2,r:35},vandalism:{cap:2,t:'Destruction of property',add:.4,r:35},
 brandish:{cap:1.8,t:'Brandishing a weapon',add:.5,r:26},sabotage:{cap:2,t:'Cutting telephone lines',add:.6,r:24},moonshine:{cap:2,t:'Violation of the Volstead Act',add:.6,r:20,fed:1},theft:{cap:1.6,t:'Petty theft',add:.5,r:24},burglary:{cap:2.5,t:'Burglary',add:.9,r:30,bounty:10},
 assault:{cap:2.4,t:'Assault',add:.8,r:32},gunfire:{cap:2.6,t:'Shots fired',add:.6,r:95,loud:true},car_theft:{cap:2.4,t:'Automobile theft',add:.8,r:34,bounty:10,car:true},carjack:{cap:2.8,t:'Automobile taken by force',add:1.1,r:38,bounty:20,car:true},
 hit_and_run:{cap:2.8,t:'Hit and run',add:1,r:42},arson:{cap:3,t:'Arson',add:1.2,r:90,loud:true,bounty:40},explosion:{cap:4.2,t:'Dynamiting',add:1.6,r:220,loud:true,bounty:60},robbery:{cap:3.4,t:'Armed robbery',add:1.6,floor:1.6,r:34,alarm:14,bounty:75},
 bank_robbery:{cap:4.4,t:'Bank robbery',add:2.2,floor:3,r:45,alarm:8,bounty:300,fed:9},train_robbery:{cap:4.6,t:'Train robbery',add:2.4,floor:3,r:60,alarm:30,bounty:350,fed:14},armory:{cap:4.6,t:'Raid on an armoury',add:2.4,floor:3,r:60,alarm:10,bounty:400,fed:12},
 kidnap:{cap:4,t:'Kidnapping',add:1.6,floor:2,r:40,bounty:200,fed:15},resisting:{cap:2.6,t:'Resisting arrest',add:.6,floor:1.5,r:30,bounty:10},murder:{cap:4,t:'Murder',add:1.6,floor:2,r:45,bounty:250,fed:2},
 murder_cop:{cap:5,t:'Killing of an officer',add:1.2,floor:3,r:70,bounty:500,fed:7},assault_cop:{cap:3.2,t:'Assault on an officer',add:.9,floor:2,r:40,bounty:60},jailbreak:{cap:4.5,t:'Prison break',add:2.5,floor:3,r:90,alarm:6,bounty:400,fed:6}};
export const ALIAS={homicide:'murder',kill:'murder',cop_murder:'murder_cop',officer_killed:'murder_cop',store_robbery:'robbery',rob_store:'robbery',holdup:'robbery',hold_up:'robbery',bank:'bank_robbery',train:'train_robbery',shooting:'gunfire',shots:'gunfire',shots_fired:'gunfire',
 weapon:'brandish',threat:'brandish',steal_car:'car_theft',vehicle_theft:'car_theft',hitrun:'hit_and_run',fire:'arson',dynamite:'explosion',armory_robbery:'armory',armoury:'armory',kidnapping:'kidnap',break_in:'burglary',safecrack:'burglary',pickpocket:'theft',shoplifting:'theft',property_damage:'vandalism',cut_phone:'sabotage',bootlegging:'moonshine',escape:'jailbreak',reckless:'speeding'};
