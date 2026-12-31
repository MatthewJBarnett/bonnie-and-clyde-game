// The goals on the screen, clear like in GTA (docs/unreal/DESLOP.md, "Clear like GTA, not with more words"): two to six words, verb first, and between two stars the thing that is painted yellow.
// No key, no place, no second sentence. If a goal then is not clear, the mark or the button is wrong, not the goal.
// steps: the key is the objective as its author wrote it, so nobody's file has to change. An entry that finds nothing is reported and lint-missions.mjs fails on it.
// words: buttons (one to three words), questions, answers and reasons for failing (six words) of the three jobs in Dallas. Those of the bank are in _buttons.js.
// Not the words "any car" in an objective: ABCMissionRun::EnsureCar then brings none.
// news: what the paper prints instead of the author's words.
// unsaid: lines of the author that are left out, word for word or, with ... at the end, by their beginning. The recordings stay, nobody plays them.
// town: what is different in the small game of Grapevine only (UBCMissionsComponent::GetLibrary puts it over the rest). leaveOut: beginnings of lines that are not said there.
// blurb: what stands on the card of the job, eight words at most.
// info: how long the job takes and what it pays, for the page "Jobs".
// Behind The Grapevine Gossip, the newspaper of the town, three metres from its back wall. ref is what counts; x and z are where that is in the Unreal town.
const BEHIND_PAPER={x:-754,z:41.1,ref:['back','grapevine_main_street_008',0,3]};
export const STEPS={
 bk_grapevine:{title:'The Grapevine bank',blurb:'Rob the bank in Grapevine.',unsaid:['Leave your gun in the car. Today we only look around.'],news:{headline:'GRAPEVINE BANK ROBBED',body:'The Home Bank of Grapevine has been robbed. The police ask anybody who saw a strange car in the town to telephone them.'},info:{minutes:15,pays:'$100 to $560'},steps:{
  'Hear about the bank from Knuckles Doyle':'Listen to *Knuckles*',
  'Stop near the bank and look at it':'Go to the *bank*',
  'Go in as a customer and open an account':'Open an *account*',
  'Get a good look at the safe behind the counter':'Look at the *safe*',
  'Find out about the guard':'Talk to the *guard*',
  'Go round the back and see what is there':'Go around *back*',
  'Cut the telephone wire behind the bank':'Cut the *phone wire*',
  'Take the broom salesman\'s Chevrolet and leave it at Dove Road':'Take the *Chevrolet* to Dove Road',
  'Ride back to the bank':'Go back to the *bank*',
  'Drive the hay wagon to the narrow part of the road and leave a gap to get by':'Move the *hay wagon*',
  'Go back to the bank':'Go back to the *bank*',
  'Walk up to the front door':'Go to the *front door*',
  'Aim your gun at the guard before he stands up':'Aim at the *guard*',
  'Take the money out of the lunch pail':'Get the *money*',
  'Open the safe. It sticks':'Kick open the *safe*',
  'Get out of the bank':'Leave the *bank*',
  'Tell Mr. Frye you are from the state':'Talk to *Mr. Frye*',
  'Keep him from thinking about it':'Listen to *Mr. Frye*',
  'Turn around, and do not look back':'Wait for *Mr. Frye*',
  'That was the right answer. Go on':'Listen to *Mrs. Loomis*',
  'That was the wrong answer. Listen':'Listen to *Mrs. Loomis*',
  'Mr. Frye has got it open':'Take the *money*',
  'Sign Mr. Frye\'s receipt':'Sign the *receipt*',
  'Let him read it':'Wait for *Mr. Frye*',
  'Wait for night, down the road with the lamps off':'Park down the *road*',
  'Reach the back door while the guard walks round the front':'Sneak to the *back door*',
  'Open the back door':'Pick the *lock*',
  'Open the safe quietly':'Open the *safe*',
  'Empty the safe':'Empty the *safe*',
  'Close the lid':'Close the *box*',
  'Pick up the box':'Take the *box*',
  'Get to a car':'Get to the *car*',
  'Take the road out of Grapevine. It is the only one':'Drive out of *Grapevine*',
  'Get to the car you left at Dove Road':'Drive to the *Chevrolet*',
  'Change cars':'Switch to the *Chevrolet*',
  'Get past the hay wagon':'Drive past the *hay wagon*',
  'Close the road behind you':'Block the road with the *wagon*',
  'Back in the car':'Get back in the *car*',
  'Mr. Frye has found out you were lying. Hold off the first police car':'Hold off the *police*',
  'Lose the law before you go back to Dallas':'Lose the *police*',
  'Take Knuckles Doyle his ten percent':'Bring *Knuckles* his share',
  'Split the money':'Listen to *Knuckles*'},
  // The small game has a job of its own out of the author's stages: Knuckles, the bank, one question, the robbery, the car, the police, the share.
  // Account, guard, back door, telephone wire, second car and hay wagon are errands and are left out. The wire can be cut at any time (UBCLawProps).
  // The talks of the small game: whole lines are left out, and what stays is heard as a conversation. Whoever adds or drops one reads all of them aloud in this order.
  // He waits on the south-west corner of Main Street and Dooley Street, in the morning sun, and looks east. The bank is across Main Street from there, as he says.
  town:{title:'The Grapevine bank',epilogue:'',info:{minutes:8,pays:'about $390'},giver:{name:'Knuckles Doyle',preset:'gangster',location:{x:-694.7,z:76},resident:'knuckles_doyle',heading:1.81},stages:({S,F,B,label,without})=>{
   const look=S('Go to the *bank*'),rob=S('Get the *money*'),share=S('Bring *Knuckles* his share');
   const here=['frye','askew','loomis'], // Mr. Hobbs stays behind his counter
    free=({failIf,...s},x)=>({...s,...x}); // nobody's death stops it
   // Nobody has heard of the lunch pail in this job, so nobody speaks of it: the money is in the drawers.
   // No question and no page. Whoever draws a gun in the bank before the job asks for it is at the money at once (gun). As examiners and by night: only in the big game.
   const talk=without(S('Listen to *Knuckles*'),'So look at the bank first.');
   // The people of the bank come while he talks: by "Go to the bank" the player looks through its windows.
   return[{...talk,spawn:[...talk.spawn.map(q=>q.key==='knuckles'?{...q,at:{x:-694.7,z:76},heading:1.81}:q),...look.spawn.filter(q=>here.includes(q.key))]},
    {...look,say:undefined,at:F('grapevine_bank',0,3),spawn:undefined,gun:'money'},
    free(S('Aim at the *guard*'),{checkpoint:true}),
    label('money'),free(rob,{say:undefined,till:'Take the money',onDone:{heat:1.5,flags:{bk_grapevine_door:true}}}),
    S('Get to the *car*'),S('Lose the *police*'),
    {...share,objective:'Go back to *Knuckles*',at:B('grapevine_store',0,6),spawn:share.spawn.map(q=>q.key==='knuckles'?{...q,at:B('grapevine_store',1,4)}:q)},
    // He takes nothing: his line about ten percent also names Dallas and is left out, so nobody would know why the money goes.
    ...S.after('Bring *Knuckles* his share').map(s=>s.onDone?.money<0?{...s,onDone:undefined}:s)]}}},
 sm_bounty_dead_only:{blurb:'Prove that innocent men are being shot.',unsaid:['Crisp is driving an old police car...','Teddy and two others are in the back seat...','Why hasn\'t it struck eleven yet?...','We have to wait for the clock...','I\'m not standing here all day...','There\'s a hearse parked across the road...','Then stop the car. Somebody is waiting for us.'],info:{minutes:20},steps:{
  'Walk into the Riverbank Hooverville and find Cap Purdy':'Find *Cap Purdy*',
  'Photograph Mr. Crisp while he hires Teddy Wicks':'Photograph *Mr. Crisp*',
  'Follow Crisp\'s Hudson toward Grapevine, and do not get too close':'Follow the *Hudson*',
  'Photograph the deputies and the men with the soap pistols. Stay on this side of the street':'Photograph the *deputies*',
  'Reach Finn before the clock strikes, without the deputies seeing you':'Sneak to *Finn*',
  'Hold Mr. Crisp at gunpoint':'Aim at *Mr. Crisp*',
  'Get behind the bank to the works of the clock before it strikes':'Sneak to the *clock*',
  'Keep the clock from striking eleven':'Stop the *clock*',
  'Keep holding the clock hand':'Hold the *clock*',
  'Mr. Crisp is under the clock. Jump down and hold him at gunpoint':'Aim at *Mr. Crisp*',
  'The clock is striking':'Wait for the *clock*',
  'Stop the deputies before they kill the three men':'Stop the *deputies*',
  'Catch Crisp before he gets away':'Catch *Mr. Crisp*',
  'Collect the proof: a soap pistol, and a death warrant with no name on it':'Pick up the *proof*',
  'Leave town by Dove Road':'Drive to *Dove Road*',
  'Bring the photograph and the warrant to the Dispatch':'Take the proof to *Opal Reeves*',
  'Meet Captain Teller behind the boxing gym':'Meet *Captain Teller*'},
  words:{
  'You know why he asks. What do you tell the men in the line?':'What do you tell the men?',
  'It is four minutes to eleven. How will you save the three men?':'How do you save the men?',
  'Your photograph proves that policemen work for Crisp. Who will you give it to?':'Who gets the photograph?',
  'Take the soap pistol out of his hand':'Take the pistol','Open the clock box and hold back the wheel':'Stop clock',
  'Nothing yet. He must not be warned':'Say nothing','"Don\'t take any work from him."':'"Don\'t work for him."',
  'Sneak to the bank door and send the men away':'Send the men away','Climb up to the bank clock and stop it before it strikes eleven':'Stop the bank clock',
  'Give it to Opal Reeves, to print in the Dispatch':'The newspaper','Sell it to Captain Teller, whose men are in the picture':'Captain Teller, for money'},
  // Short, like the bank: Opal, the camp, the man who hires, his car, the men with the soap pistols, the deputies, Opal. No question, no sneaking, no clock, and nobody speaks of Mr. Gentry, who is not met.
  // The second job of the town: three goals, all in Main Street. Opal Reeves waits behind the newspaper: from there nobody sees the men come to the bank.
  // Left out whole: the camp, following Crisp, and every line that speaks of the camp, the camera or eleven o'clock. Not played yet.
  town:{title:'The fake deputies',info:{minutes:4,pays:'$100'},rewards:{money:100,sympathy:4,fame:4},epilogue:'',giver:{name:'Opal Reeves',preset:'woman_town',location:BEHIND_PAPER,resident:'opal_reeves'},stages:({S,F,without})=>{
   const opal=S('"The police have shot three men').spawn.map(q=>({...q,at:BEHIND_PAPER,behavior:'scripted'})),bank=(right,out,o)=>({at:F('grapevine_bank',right,out),...o});
   const men=[...S('Find *Cap Purdy*').spawn,...S('"Hold these pistols.').spawn],man=(key,right,out,heading)=>({...men.find(q=>q.key===key),...bank(right,out,{heading}),...(key.startsWith('rent')?{weapon:'revolver',health:40}:key==='finn'?{essential:true}:{})});
   const plan=S('"Hold these pistols.').shots.flatMap(q=>q.lines).find(q=>q[0]==='rent_a'),fight=S('Stop the *deputies*'),dead=[{dead:'finn'},{dead:'teddy'}],goal='Photograph the *men at the bank*';
   // One line instead of three: what is wrong, what she wants, what she pays. Its recording is vo_5da706ca.wav; without it she murmurs.
   return[{...S('"The police have shot three men'),lines:[['opal_reeves',"A man named Crisp takes homeless men to the bank and has fake deputies shoot them as robbers to collect the reward. Photograph the men at the bank for me, and I'll pay you a hundred dollars."]],spawn:opal},
   {type:'goto',at:F('grapevine_bank',4.2,2),radius:20,objective:goal,checkpoint:true,failIf:dead,spawn:[man('crisp',4.2,2.2,Math.PI),man('finn',3.4,1.1,0),man('teddy',5,1.1,0),man('rent_a',-4,1.2,-Math.PI/2),man('rent_b',11,1.2,Math.PI/2),man('rent_c',3,9.5,Math.PI)]},
   {type:'photograph',at:F('grapevine_bank',4.2,2),objective:goal,failIf:dead},
   // The goal stands at once; these two lines are heard while one fights. A first-time player with six rounds has to win: revolvers, and one good hit each (BCMissionRunActors.cpp, FillPerson).
   {...fight,say:[plan,...fight.say],objective:'Stop the *fake deputies*',heat:undefined,failIf:dead},
   {...without(S('"This is what I needed.'),'What will happen to Gentry?','Nothing yet, because'),objective:'Take the picture to *Opal Reeves*',checkpoint:true},
   S('#print')]}}},
 sm_showbiz_hour:{blurb:'A radio play knows where you hide.',unsaid:['And there\'s a map with our route on it...','Now you\'ve frightened him...','She\'s never acted before...'],info:{minutes:15},steps:{
  'Get to the studio on the roof, past the captain\'s men in the lobby':'Sneak to the *studio*',
  'Three people see the script before the show. Search their desks':'Search the *desks*',
  'You are on the air. Read your part':'Read your *part*',
  'You are on the air. Make the sounds of the horses, the rain and the gunfight':'Make the *sounds*',
  'Two policemen heard the voices are different, and they are coming up. Keep them away until the show is over':'Hold off the *police*',
  'Read the ending':'Read the *ending*',
  'Captain Teller is back from Love Field, and he is angry. Leave by the fire escape':'Lose the *police*'},
  words:{
  'Who has been working out where you will go next?':'Who knew where you would hide?',
  'Mackey, the announcer. He owes money, and the police pay informers':'Mackey, the announcer','Bunce, who makes the sound effects':'Bunce, the sound man','Miss Pym, who writes the script. She keeps the receipts':'Miss Pym, the writer',
  'The show starts in eighteen minutes, and Captain Teller has arrested the actors. What do you do?':'The actors are in jail. Who plays?',
  'Change the script and play the parts yourselves. In the show the gang goes to Love Field':'You play the parts','Miss Pym plays all the parts, and you make the sound effects. In the show the gang goes to Love Field':'Miss Pym plays them',
  'Miss Pym wants you to choose the ending.':'How does the show end?',
  '"Use the first one. Maybe somebody will learn from it."':'The gang is caught','"Use the second one. Let us get away."':'The gang gets away',
  'Read the last page':'Read'}},
 sm_showbiz_box:{blurb:'Find the magician\'s missing assistant.',info:{minutes:15},steps:{
  'Go behind the stage and look at the box':'Look at the *box*',
  'Go down through the trap door. Search below the stage, and the seats':'Search the *theater*',
  'Ask Mulvey about the grating':'Aim at *Mulvey*',
  'You are in the box. Find the catch before the music stops':'Get out of the *box*',
  'Go through the trap door and up the back stairs to the balcony. A woman in a black veil is sitting there':'Go up to the *balcony*',
  'Watch from the balcony':'Watch the *show*',
  'Take her through the storm drain to Union Terminal without being seen':'Take *Lottie* to the station'},
  words:{
  'Lottie hung up her dress. The grating was oiled beforehand. And somebody sat in her favorite seat on Tuesday, three days after she disappeared. What happened to her?':'What happened to Lottie?',
  'Orsini killed her. He shouted at her, and he does not know where she is':'Orsini killed her','Mulvey, the stagehand, killed her. He knows the cellar, and he hates Orsini':'Mulvey killed her','Nobody killed her. She left on her own, and came back to watch the show':'She left',
  'On the stage Orsini does not know what to do next. He has opened the empty box and is looking for her inside.':'What should Lottie do?',
  '"Go down there, and make him tell everybody that the tricks are yours."':'"Make him admit it."','"Go down there, and do the show yourself. Put him in the box."':'"Do the show yourself."','"Don\'t go back. There\'s a train tonight. Start over somewhere else."':'"Leave tonight, by train."',
  'The woman in the black veil has left the balcony.':'Lottie has left the balcony'}},
 // The five meetings of the Grapevine game.
 enc_bride_flat:{steps:{'Talk to the woman in the wedding dress':'Talk to the *bride*','Look at the flat tire':'Look at the *tire*','Fit the spare wheel':'Change the *wheel*','Drive Verna to Union Terminal':'Drive *Verna* to the station'},
  words:{'Look at the tire':'Look','Fit the spare':'Change wheel','Verna does not know what to do.':'What should Verna do?','Tell her that every bride is nervous, and repair the car':'Fix the car','Take her to the railroad station':'To the train station','Give her the tire kit and let her decide alone':'Hand her the kit'}},
 enc_sign_painter:{steps:{'Talk to the man who is painting signs along the road':'Talk to the *painter*','Finish the rhyme':'Finish the *rhyme*','Hold the last board while he nails it to the post':'Hold the *board*'},
  words:{'Hold the board':'Hold','The fifth board is still blank.':'The last board is blank.','Write the last line for him':'Write the last line','Tell him to paint what is really in the bottle':'Paint the truth'}},
 enc_sign_after:{steps:{'Talk to Percy Lark, the sign painter':'Talk to *Percy Lark*'}},
 enc_sign_honest:{steps:{'Talk to Percy Lark, the sign painter':'Talk to *Percy Lark*','Take the package from Percy\'s van. It is a present for you':'Take the *package*'},words:{'Take the parcel':'Take'}},
 enc_lunch_pail:{steps:{'Talk to the man beside the steaming Ford':'Talk to *Mr. Frye*','Rob Mr. Frye of the lunch pail':'Take the *lunch pail*','Drive Mr. Frye to the Grapevine bank':'Drive *Mr. Frye* to the bank'},
  words:{'He is holding the lunch pail with both arms.':'The money is in his lunch pail.','Drive him to the bank with his money':'Drive him there','Tell him that the word LUNCH on his pail gives him away':'Warn him'}}
};
