import {rows} from './_kit.js';
// A robbery for more than one: nobody chooses a job in a menu, it comes from where somebody stands. UBCRobberySubsystem (BCRobberyTasks.cpp), docs/unreal/economy.md.
//
// POSTS  the line somebody sees after three seconds in a place, once per robbery and only when there are two or more players.
// street outside, car in a car, door inside at the door, safe at the safe, people anywhere else inside with a gun, quiet inside without gun and mask
const posts=rows('post','post:',['id','tell:text'],`
street|You are watching the street. Talk to people before they reach the bank. If the police come, sound a horn or call out.
car|You are the driver. Keep the engine running: a warm car starts faster. The horn warns your friends inside.
door|You are at the door. Close it and turn the sign, so that no customers come in.
safe|You are at the safe. Your friends have to watch the people while you work.
people|You are watching the people. Keep your gun on them, because somebody who is not watched will run or call for help.
quiet|Nobody knows that you belong to the robbers. Tell people to stay calm. Do not show a gun, and the police will not look for you.
`);
// TASKS  what happens while the robbery goes on, one after the other in this order, each once per robbery.
// kind   guest   somebody walks up to the door. Told in time, they turn round; a closed door does the same
//        officer a policeman or marshal who is near walks over to look. Somebody without a gun can keep him busy
//        ring    the telephone rings. Answered by a player at the telephone
//        person  one of the people in the room needs a word
// crew   only with so many players. places, uses: as in twists.js; the use "bank" is every bank. look: for guest, who comes
// say: the person at the beginning. ask: what the player says or does. good, bad: the answer when somebody does it and when nobody does. tell: the line on the screen. lost: the line when it went wrong
const tasks=rows('task','task:',['id','kind','crew','places:list','uses:list','look:text','say:text','ask:text','good:text','bad:text','tell:text','lost:text'],`
farmer|guest|2|-|bank|man_farmer|-|"The bank is closed today. Come back tomorrow."|Closed again? All right. I'll come back tomorrow.|What's going on here? Help! It's a robbery!|A farmer is walking to the bank. Stop him before he comes in.|The farmer has seen the robbery.
whisper|person|2|-|bank|-|If we both run at the same time, they can't stop us.|"No talking! Look at the floor!"|All right, all right. I'm quiet.|Now! Run!|Two people in the bank are whispering. Tell them to be quiet.|Somebody is running for the door!
ring|ring|3|-|bank|-|-|Answer the telephone|-|-|The telephone in the bank is ringing. Somebody has to answer it.|Nobody answered the telephone, so the operator is sending somebody to look.
officer|officer|3|-|bank|-|It's very quiet over there. I'll go and have a look.|"Can you help me, please? My car won't start."|Of course. Show me where it is.|Drop your guns! This is a robbery!|A policeman is walking to the bank. Somebody without a gun has to talk to him.|The policeman has seen the robbery!
faint|person|3|-|bank|-|I can't breathe. Please, I have a weak heart.|"Sit down and breathe slowly. Nobody will hurt you."|Thank you. That's better.|I have to get out of here!|Somebody in the bank feels ill. Talk to them before they panic.|Somebody is running for the door!
widow|guest|3|-|bank|woman_town|-|"The bank is closed today. Come back tomorrow."|Oh. Then I'll buy my bread first.|Oh, no! They have guns! Help!|A woman is walking to the bank. Stop her before she comes in.|The woman has seen the robbery.
hero|person|4|-|bank|-|There are only a few of them. Somebody should do something.|"Don't be a hero. It isn't your money."|You're right. It isn't my money.|I'm going for help!|One of the customers is getting brave. Talk to them.|Somebody is running for the door!
clerk_late|guest|4|-|bank|banker|-|"The bank is closed today. Go home, with pay."|With pay? That's never happened before. Thank you!|Oh, no. Robbers! Help!|A man who works at the bank is coming back. Stop him before he comes in.|The man has seen the robbery.
ring_again|ring|5|-|bank|-|-|Answer the telephone|-|-|The telephone is ringing again. Somebody has to answer it.|Nobody answered the telephone, so the operator is sending somebody to look.
`);
export default [...posts,...tasks];
