// What somebody who knows nothing needs (PLAYTEST 29). For each step of a job: one sentence with what, where and how, and a second one that helps more and comes when nothing has happened for 30 seconds.
// The key is the objective as its author wrote it, so nobody's file has to change. An entry that finds nothing is reported and lint-missions.mjs fails on it. {Interact} and the like become the player's key.
// Not the words "any car" in an objective: ABCMissionRun::EnsureCar then brings none.
// unsaid: lines of the author that are left out, word for word.
// town: what is different in the small game of Grapevine only (UBCMissionsComponent::GetLibrary puts it over the rest). leaveOut: beginnings of lines that are not said there.
// info: how long the job takes and what it pays, for the page "Jobs".
export const STEPS={
 bk_grapevine:{unsaid:['Leave your gun in the car. Today we only look around.'],info:{minutes:15,pays:'$100 to $560, when Knuckles has taken his ten percent'},steps:{
  'Hear about the bank from Knuckles Doyle':['Listen to Knuckles Doyle. He tells you about the bank','Press {Jump} to go on when you have read a line.'],
  'Stop near the bank and look at it':['Go to the yellow mark in Main Street and look at the bank from there','The bank is the brick house across the street from the store. The mark is in the street, a little to the side of it.'],
  'Go in as a customer and open an account':['Go into the bank and hold {Interact} at Mr. Frye to open an account','The front door is in Main Street. Mr. Frye stands behind the counter. Don\'t take out a gun: today you only look around.'],
  'Get a good look at the safe behind the counter':['Look straight at the safe behind the counter and stand still for two seconds','Stay inside the bank, on the customers\' side. Turn until the yellow mark is in the middle of the screen, and don\'t walk.'],
  'Find out about the guard':['Hold {Interact} at the guard to talk to him. He sits to the right of the front door','His name is Dewey Askew. The yellow mark is over his head.'],
  'Go round the back and see what is there':['Leave the bank and walk around it to the back door','Go out through the front door, then along the side of the building. The yellow mark is behind it.'],
  'Cut the telephone wire behind the bank':['Hold {Interact} at the telephone pole behind the bank to cut the wire','The pole stands a few steps behind the back door, under the yellow mark. Keep the key down until the ring is full.'],
  'Take the broom salesman\'s Chevrolet and leave it at Dove Road':['Get into the red-brown Chevrolet near the store and drive it to Dove Road','Press {Interact} at its door to get in. Then follow the red line on the map, and stop at the yellow mark.'],
  'Ride back to the bank':['Leave the Chevrolet there. Take your own car and drive back to the bank','Your car stands in the road close by. Press {Interact} at its door, then follow the red line on the map to the yellow mark in Main Street.'],
  'Drive the hay wagon to the narrow part of the road and leave a gap to get by':['Get on the hay wagon by the store and drive it to the yellow mark on the road out of town','Press {Interact} at the wagon to get on. You drive it like a car. The red line on the map shows the way.'],
  'Go back to the bank':['Go back to the bank','The red line on the map shows the way. Stop at the yellow mark in Main Street.'],
  'Walk up to the front door':['Walk to the front door of the bank. Don\'t take out your gun yet','The yellow mark is in front of the door, in Main Street.'],
  'Aim your gun at the guard before he stands up':['Go in and hold {Aim} to point your gun at the guard. Don\'t shoot','He sits right behind the front door, under the yellow mark. {Aim} also takes your gun out. Keep it on him for one second and he gives up.'],
  'Take the money out of the lunch pail':['Point your gun at Mr. Frye and press {Interact}. He puts the money in your bag','He empties the lunch pail and then the second drawer. Stay close to him and keep pointing the gun at him.'],
  'Open the safe. It sticks':['Go behind the counter and hold {Interact} at the safe to kick it open','The door to the back is to the left of the counter. The safe is under the yellow mark. Keep the key down until the ring is full.'],
  'Get out of the bank':['Leave the bank through the front door','The yellow mark is in the street in front of the bank.'],
  'Tell Mr. Frye you are from the state':['Go into the bank and hold {Interact} at Mr. Frye. Say you are from the state','He is behind the counter, under the yellow mark. Keep your gun put away.'],
  'Keep him from thinking about it':['Listen to Mr. Frye','Press {Jump} to go on when you have read a line.'],
  'Turn around, and do not look back':['Wait while Mr. Frye opens the safe','Press {Jump} to go on when you have read a line.'],
  'Mr. Frye has got it open':['Go behind the counter and hold {Interact} at the safe to take the money','The door to the back is to the left of the counter. The safe is under the yellow mark.'],
  'Sign Mr. Frye\'s receipt':['Hold {Interact} at Mr. Frye to sign his receipt','He is under the yellow mark.'],
  'Let him read it':['Wait while Mr. Frye reads the receipt','Press {Jump} to go on when you have read a line.'],
  'Wait for night, down the road with the lamps off':['Get in a car and park at the yellow mark down the road. You wait there until 11 at night','Press {Interact} at your Ford to get in. When you stop at the mark, the game asks if you want to wait.'],
  'Reach the back door while the guard walks round the front':['Get to the back door of the bank. The guard must not see you','Wait until his lantern goes around the corner, then walk to the yellow mark. {Crouch} makes you harder to see.'],
  'Open the back door':['Press {Interact} at the back door to pick the lock','The door is under the yellow mark. The keys for the lock are written on the screen.'],
  'Open the safe quietly':['Go in and press {Interact} at the safe to open it with the dial','The safe is behind the counter, under the yellow mark. Turn the dial slowly and listen for the click.'],
  'Get to a car':['Run to a car and get in with {Interact}','Any car will do. Your Ford is at the curb in Main Street.'],
  'Take the road out of Grapevine. It is the only one':['Drive to the yellow mark on the road out of town','Follow the red line on the map.'],
  'Get to the car you left at Dove Road':['Drive to the Chevrolet you left at Dove Road','Follow the red line on the map to the yellow mark.'],
  'Change cars':['Get out, and get into the Chevrolet with {Interact}','Press {ExitVehicle} to get out. The Chevrolet is under the yellow mark. The police don\'t know this car.'],
  'Get past the hay wagon':['Drive through the gap beside the hay wagon and stop behind it','Follow the red line on the map to the yellow mark. Go slowly.'],
  'Close the road behind you':['Get out and hold {Interact} at the hay wagon to pull it across the road','Press {ExitVehicle} to get out. Keep the key down until the ring is full.'],
  'Back in the car':['Get back in the car','Press {Interact} at its door.'],
  'Mr. Frye has found out you were lying. Hold off the first police car':['Mr. Frye knows you lied. Stay alive until the clock runs out','Keep driving, or get out and hide behind something. You don\'t have to kill anybody.'],
  'Lose the law before you go back to Dallas':['Get away from the police','Leave their sight and keep going. The stars at the top of the screen go out when they stop looking for you.'],
  'Take Knuckles Doyle his ten percent':['Drive to the Trinity Boxing Gym in Dallas and give Knuckles Doyle his share','It is about a mile. Follow the red line on the map to the yellow mark.'],
  'Split the money':['Listen to Knuckles Doyle','Press {Jump} to go on when you have read a line.']},
  town:{title:'The Grapevine bank',leaveOut:['So look at the bank first. If you do it, bring me ten percent.'],
   stages:B=>({'Take Knuckles Doyle his ten percent':{at:B('grapevine_store',0,6),objective:'Go to Knuckles Doyle behind the store in Grapevine and give him ten percent of the money',
    help:'He waits where nobody sees him, a few steps from where he gave you the job. Follow the red line on the map to the yellow mark.',knuckles:B('grapevine_store',1,4)}})}},
 sm_bounty_dead_only:{info:{minutes:20}},
 sm_showbiz_hour:{info:{minutes:15}},
 sm_showbiz_box:{info:{minutes:15}}
};
