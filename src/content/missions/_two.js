// What is different when friends come along on the side missions that are offered first (docs/unreal/missions.md, "Side missions with friends"). Used by withCrew in _story_kit.js.
// tasks: second tasks as in _friends.js: [how the objective begins, task, ...]. A task that is done can set a flag, and only friends can do it: so whatever hangs on such a flag is only there with two or more players.
// then:  [before which stage, flag, line, question, options]: one line, and one thing to agree on. All see it, one decides, the others advise. Nothing here is needed to finish the mission.
// The lines are new and have a list of their own in docs/VOICES.md ("Lines for two"). The lines of the missions themselves are not touched.
export default ({F,I,B})=>{
const at=p=>typeof p==='string'?{spawn:p}:p;
const watch=(task,p,radius=4)=>({task,watch:true,radius,steps:[{at:at(p)}]});
const noise=(task,p,prompt)=>({task,distract:9,steps:[{at:at(p),prompt,hold:1}]});
const job=(flag,task,...a)=>({task,steps:a.map(([p,prompt,hold=1.5])=>({at:at(p),prompt,hold})),onDone:{flags:{[flag]:true}}});
return {
sm_driving_01:{tasks:[
 ['Go to the Blue Lantern',job('two_dr_bouncer','While the others see to the car, keep the bouncer at the door talking',['bouncer','Ask what is on the menu tonight',2],['bouncer','Tell him a long joke',4])],
 ['Get in the Packard']],
 then:[['Get in the Packard','two_dr_bouncer',`bouncer: That was a terrible joke. Tell me the end of it again, and I'll get you a free drink.`,'The bouncer likes your friend. What now?',[
  ['Take the drink, and tip him two dollars',{money:-2,fame:1}],['Leave in the middle of the joke',{fame:2}]]]]},
sm_robbery_paste:{tasks:[
 ['Go to the far mirror',watch('Look at the clocks beside the door, and warn the others',I('joplin_jeweler',3,3)),job('two_paste_ring','Keep Mr. Fenn at the counter',['fenn','Ask to see a wedding ring',2],['fenn','Say it is too big',2])],
 ['Mr. Fenn has broken'],
 ['Wait for the shop'],
 ['Get in through',watch('Stay at the coal chute, and listen for the guard',B('joplin_jeweler',0,4))]],
 then:[['Go back to Sol Adler','two_paste_ring',`clyde: He let me keep the ring to show it to the family. It says "Forever" on the inside.
   > any: He let me keep the ring to show it to the family. It says "Forever" on the inside.`,'One of you still has the wedding ring. It is brass.',[
  ['Give it to Sol for his window',{opinions:{sol_adler:3}}],['Send it back to Mr. Fenn, with a piece of coal',{fame:1}]]]]},
sm_dustbowl_lion:{tasks:[
 ['Look at Duchess',job('two_lion_brush','Make friends with the lion',['cage','Hold your hand still in front of the bars',4],['cage','Scratch her behind the ear',3])],
 ['Go to the Double R'],
 ['Get in the truck',job('two_lion_sing','Somebody has to calm Duchess before the drive',['lion_crate','Sing to her through the bars',5])]],
 then:[['Go to the Double R','two_lion_brush',`augusta: She doesn't let strangers do that. The last one lost his hat, and he was lucky.`,'Augusta gives you a cold chicken for the search. Duchess will follow whoever carries it.',[
  ['Keep the chicken for the lion',{sympathy:1}],['Eat the chicken. It is a long way',{fame:1}]]]]},
sm_robbery_yoder:{tasks:[
 ['Open the safe yourself',job('two_yoder_door','Keep the dust out while the others open the safe',[I('boise_store',0,3),'Push flour sacks against the door',3],['clem','Tie a wet cloth over Clem\'s mouth',2])],
 ['Now Rooker'],
 ['Clem is having']],
 then:[['Clem is having','two_yoder_door',`clem: One of you robs me, and the other one takes care of me. I never had such good customers.`,'Clem\'s hands are cold. What does he need?',[
  ['Loosen his collar, and give him water',{sympathy:1,opinions:{clem_yoder:3}}],['Give him a sip of his own whiskey',{opinions:{clem_yoder:5,hattie_yoder:-2}}]]]]},
sm_moonshine_corn:{tasks:[
 ['Examine the broken barrel',job('two_corn_bell','Get ready for the man with the axe',['mash_0','Take the cowbell that hangs beside the barrels',1.5],[{x:1764,z:-772},'Tie the bell to a string across the path',3])],
 ['Follow the limping',watch('Stay on the slope, and show the others where he goes',{x:1748,z:-784},6)],
 ['Follow his tracks']],
 then:[['Follow the limping','two_corn_bell',`bonnie: The bell rang. He's on the path, and he hasn't seen us.
   > any: The bell rang. He's on the path, and he hasn't seen us.`,'He limps, and he is carrying a heavy axe.',[
  ['Take the bell away before you follow him, so he does not get frightened',{sympathy:1}],['Leave the bell. It may ring again',{fame:1}]]]]},
sm_people_burial:{tasks:[
 ['Everybody is bringing',job('two_burial_hymn','Keep the sheriff busy at the gate',['amos_kern','Ask him to hold your hymn book',1.5],['amos_kern','Ask him which hymn he likes best',2])],
 ['Put the catfish'],
 ['Take Ennis',watch('Stand between the sheriff and the veil',F('gibsland_church',-3,5))]],
 then:[['Sit through the service','two_burial_hymn',`odessa: You two have hymn books, so you will sing for us. Choose something Ennis liked.`,'Ennis is sitting beside you under a veil. What do you sing at his funeral?',[
  ['"Shall We Gather at the River"',{sympathy:1,opinions:{sister_odessa:2}}],['"Bringing In the Sheaves", because it is short',{opinions:{sister_odessa:-1}}]]]]},
sm_bounty_dead_only:{tasks:[
 ['Walk into the Riverbank',job('two_dead_soup','Stand in the soup line and listen',['soup_0','Hold out a bowl',2],['soup_1','Ask who the man in the good coat is',2])],
 ['Photograph Mr. Crisp'],
 ['Reach Finn before',watch('Stand across the street, and watch the deputies',F('grapevine_bank',-14,18),5)],
 ['Get behind the bank to the works',watch('Stand across the street, and watch the deputies',F('grapevine_bank',-14,18),5)]],
 then:[['Photograph Mr. Crisp','two_dead_soup',`soup_0: He offered me five dollars a day, and he asked if I had any family. Why would he ask me that?`,'You know why he asks. What do you tell the men in the line?',[
  ['"Don\'t take any work from him."',{sympathy:2}],['Nothing yet. He must not be warned',{fame:1}]]]]},
sm_robbery_manna:{tasks:[
 ['It is ten to four',job('two_manna_wood','Get the second fire ready',[{x:876,z:576},'Pick up dry branches',2],[{x:871,z:582},'Pile them up',3])],
 ['Light the second'],
 ['Find Jack Rusk',job('two_manna_doors','Walk around the dance hall and count the doors',[B('kilgore_saloon',0,4),'Look at the alley door',2],[F('kilgore_saloon',-3,3),'Look at the front door',2])],
 ['Win the payroll'],['Knock out Rusk'],
 ['Rusk has called',noise('Get the constable to look the other way',F('kilgore_saloon',16,16),'Roll an empty barrel down the street')]],
 then:[['Light the second','two_manna_wood',`clyde: The wood is ready over there! Stay at the cross and wave your arms!
   > any: The wood is ready over there! Stay at the cross and wave your arms!`,'The airplane is turning. The pilot is looking for one sign that nobody else would give.',[
  ['Wave a bedsheet together',{fame:1}],['Lie down beside the cross, and make it longer',{sympathy:1}]]]]},
sm_dustbowl_sins:{tasks:[
 ['Make the false',job('two_sins_dog','Make a false confession of your own',[I('revival_tent',2,-2),'Confess that you stole the governor\'s dog',4])],
 ['The letters are put',watch('Sit in the back row, and watch the hats from there',I('revival_tent',-3,4))],
 ['Hold up Miss Tull']],
 then:[['Find out if Miss Tull','two_sins_dog',`bonnie: I've got a letter as well. "We know about the governor's dog. Two dollars."
   > any: I've got a letter as well. "We know about the governor's dog. Two dollars."`,'They want two dollars, for a dog that never existed.',[
  ['Pay with two brass buttons',{fame:1}],['Pay two real dollars, so they feel safe',{money:-2,sympathy:1}]]]]},
sm_driving_02:{tasks:[
 ['The car needs gasoline',job('two_dr_map','Look at the map with Hattie',['hattie','Ask Hattie which road is dry',2],[F('grapevine_store',3,6),'Clean the windshield',2])],
 ['Cross the Red River'],
 ['The big clock over',job('two_dr_ladder','Hold the ladder',[F('boise_bank',1,3),'Hold the ladder',2.5])]],
 then:[['Cross the Red River','two_dr_map',`hattie: One of you says left, and the other one says right. Clem and I have done that for thirty years.`,'Two roads go north, and each of you is sure.',[
  ['Listen to the one with the map',{opinions:{hattie_yoder:3}}],['Listen to the one at the wheel',{fame:1}]]]]},
sm_law_alibi:{tasks:[
 ['Go to the Farmers Market',job('two_alibi_porter','Talk to the porters while the others talk to Mr. Sprague',['porters_0','Help them lift a crate',3],['porters_0','Ask about the watchman',2])],
 ['Find the watchman'],
 ['Get to the ninth',watch('Stand at the corner of the dock, and watch the loaders',F('dallas_market',-16,10),5),noise('Get the loaders to look the other way',F('dallas_market',16,14),'Tip over a crate of apples')],
 ['Photograph the crates'],
 ['Get to the back door of Police',watch('Stand at the corner of the yard, and watch the policemen',B('dallas_police',-14,12),5)]],
 then:[['Find the watchman','two_alibi_porter',`porters_0: He always whistled on his round. That night he stopped whistling at the north dock.`,'The porter could lose his job if Sprague hears who said that.',[
  ['Write it down, without his name',{sympathy:2}],['Write it down with his name, because Opal needs a witness',{opinions:{opal_reeves:4}}]]]]},
sm_driving_04:{tasks:[
 ['Qualify for the race',job('two_race_bet','Only one of you can drive. Go into the crowd',['crowd_0','Ask who the favorite is',2],['crowd_0','Say that you know one of the drivers',2])],
 ['You can hear a saw',watch('Stand at the grandstand, and see who comes',F('kansas_racetrack',-8,8),5)],
 ['Beat the Magpie',job('two_race_flag','Count the laps for the driver',[F('kansas_racetrack',4,14),'Hold up one finger',2],[F('kansas_racetrack',4,14),'Hold up two fingers',2])],
 ['The Magpie has lost']],
 then:[['You can hear a saw','two_race_bet',`crowd_0: If that's your friend at the wheel, I'll take your bet. Two dollars says the Magpie wins.`,'A man in the crowd is holding out two dollars. The one who bets and the one who drives both have to want it.',[
  ['Take the bet: two dollars on your friend',{money:-2,fame:2}],['"I\'ve seen my friend drive. Keep your money."',{sympathy:1}]]]]},
sm_gang_ray_suit:{tasks:[
 ['Take Raymond to',job('two_ray_mirror','Raymond wants to see himself from behind',['tailor','Take the second mirror from the tailor',1],['ray','Hold the mirror behind Raymond',4])],
 ['Ask Opal Reeves'],
 ['Three of Captain',job('two_ray_seat','Sit down behind one of the policemen',['plain_1','Ask if the seat is free',1.5],['plain_1','Eat peanuts as loudly as you can',5])],
 ['Get Raymond to']],
 then:[['Ask Opal Reeves','two_ray_mirror',`tailor: One of you is shaking your head, and the other one is nodding. What should I sew?`,'Raymond wants a purple lining. Nobody would see it, unless he ran.',[
  ['Purple. It is his suit',{sympathy:1}],['Gray. He will have to run',{fame:1}]]]]},
sm_dustbowl_rain:{tasks:[
 ['Set the first charge',job('two_rain_box','Look into the professor\'s wagon',['vane','Ask him to explain his barometer',2],['vane','Ask what is in the small box',2])],
 ['Shoot the eight balloons',job('two_rain_count','Count the balloons for the others',[F('kansas_grain',8,16),'Point at the next balloon',4])],
 ['You missed a balloon'],
 ['Catch Professor'],
 ['The rain will not']],
 then:[['Shoot the eight balloons','two_rain_box',`vane: Don't open that box, please. It contains last Tuesday's weather, and it is still very angry.`,'The professor has turned his back. The box is not locked.',[
  ['Open it. There is a sandwich inside',{fame:1}],['Leave it closed, and never find out',{sympathy:1}]]]]},
sm_people_general_delivery:{tasks:[
 ['Go to the Hooverville',job('two_mail_checkers','Play a game of checkers with Slats',['slats','Sit down and move first',4],['slats','Let Slats win',2])],
 ['Put your guns away',watch('Stay at the fire, and see that nobody comes too close to Luther',F('hoover_camp',-6,10),5)],
 ['The levee patrol'],
 ['The man in the gray hat has',watch('Stay on the corner, and watch which way he goes',F('dallas_jazz',-14,14),6)]],
 then:[['Put your guns away','two_mail_checkers',`slats: Luther won't talk to one stranger. Two strangers who share a cup of coffee, that's different.`,'One cup of coffee costs a nickel.',[
  ['Buy a cup for everybody, and one for Luther',{money:-.15,sympathy:2}],['Share one cup, so he sees you do it',{money:-.05,sympathy:1}]]]]},
sm_moonshine_jake:{tasks:[
 ['Ask at the Riverbank',job('two_jake_read','Help the men in the camp',[F('hoover_camp',5,8),'Read a letter aloud for a man who lost his glasses',4])],
 ['Follow the gray'],
 ['The ginger is mixed',job('two_jake_quill','Ask the chemist for work, so he does not look at the others',['quill','Ask what he pays',2],['quill','Say that you can read and write',2])],
 ['Make the chemist talk']],
 then:[['Find the five bottles','two_jake_read',`harp: Your friend reads well. Read them what is on this bottle, and tell them what it does to a man's legs.`,'Somebody has to tell the camp. The other one looks for the bottles.',[
  ['Say it loudly, to everybody at once',{sympathy:2}],['Say it quietly, from tent to tent, so nobody is ashamed',{sympathy:2,opinions:{irene_voss:3}}]]]]},
sm_robbery_payday:{tasks:[
 ['Get to the pay shack',watch('Stay behind the ore cars, and watch the guards',F('commerce_mine',-18,16),5),noise('Get the guards to look the other way',F('commerce_mine',24,22),'Throw a stone at a tin roof')],
 ['Mr. Odom has seen'],
 ['Make Mr. Odom'],
 ['Superintendent Kell is waiting',job('two_payday_seat','While the others hold him up, search his truck',['kelltruck','Look under the seat',3])],
 ['The miners have come'],],
 then:[['The miners have come','two_payday_seat',`kell: Those are my own cigars! Forty dollars a box! Put them back!`,'Your friend has found four boxes of cigars under the seat. The miners were paid in paper.',[
  ['Pass them around to the miners',{sympathy:2,opinions:{stan_kowalski:3}}],['Count them as wages: one cigar, one day',{fame:2}]]]]},
sm_bounty_bayou_keeps:{tasks:[
 ['Go to Mount Zion Church',job('two_bayou_trail','Prepare a second trail for the dogs',[B('gibsland_church',-6,8),'Take the old blanket from the fence',1.5],[B('gibsland_church',-16,18),'Drag it along the ditch',3])],
 ['Run to Bayou Salvage'],['Drag the coat'],
 ['The Tolberts have come',job('two_bayou_bench','Push the benches against the door',[I('gibsland_church',0,4),'Push a bench against the door',3],[I('gibsland_church',1,4),'Push a second bench against it',3])],
 ['The bell rope has broken']],
 then:[['Find the soldier','two_bayou_trail',`sister_odessa: Two trails! Those dogs will not know which of you to bark at.`,'The dogs have not eaten today. Nobody has told them what they are looking for.',[
  ['Leave your sandwiches on the second trail',{sympathy:1}],['Leave Mr. Tolbert\'s own hat there',{fame:1}]]]]},
sm_law_costs:{tasks:[
 ['Haul sacks with',job('two_costs_water','You are not a prisoner. Carry water to the men, and listen',['hands_0','Give him the ladle',2],['hands_0','Ask where Judge Tibbs keeps the key',2])],
 ['Open the cash box']],
 then:[['Bring the last three','two_costs_water',`hands_0: Tell your friend Smith that Tibbs counts his money at ten, and then he sleeps like a stone.`,'Your friend is carrying sacks on the other side of the yard. How do you tell them?',[
  ['Whistle twice, and point at the office',{fame:1}],['Write it on the bottom of the water bucket',{sympathy:1}]]]]},
sm_law_file:{tasks:[
 ['The night officer is typing',job('two_file_cars','Keep the policeman at the front door busy',['night_cop','Say that somebody is letting the air out of the police cars',2],['night_cop','Describe a man you have never seen',3]),noise('Get the policeman at the door to look down the street',F('dallas_police',16,16),'Knock over a trash can')],
 ['Read the file on you'],
 ['Walk out by the front']],
 then:[['The late shift is','two_file_cars',`night_cop: A tall man, a short man, or a man with a wooden leg? You've told me three different things.`,'The policeman has written down everything. Tomorrow it will lie in the file.',[
  ['Agree on the man with the wooden leg',{fame:1}],['"I was mistaken. It was only the wind."',{sympathy:1}]]]]},
}};
