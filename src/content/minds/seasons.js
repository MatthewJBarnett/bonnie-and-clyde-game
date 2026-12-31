// Goals that belong to a later chapter: after a wedding, a fright, a funeral, a birthday. Format: _kit.js; which follows what: chapters.js and `then`.
import {ambitions} from './_kit.js';
export default ambitions(`
house|.85|garden bees band content|cash:15000 lot;tally:boards:5 frame;tally:boards:12 roof
say Do you know how to build a chimney?
tell I'm going to build my own house, with two rooms and a porch.
win finished building {his} house and moved in
lose sold the boards and gave up building the house

cradle|.8 give|house class_night garden content|tally:stitched:3 blankets;cash:8000 doctor;tally:stitched:7 ready
say We're expecting a baby.
tell We're having a baby. I need blankets, baby clothes and eighty dollars for the doctor.
win had everything ready when the baby was born
lose lost the baby and put the cradle in the attic

garden|.6|bees pie_prize content|tally:dug:4 dug;tally:dug:10 beans
say Nothing grows in my garden. Do you know anything about soil?
tell I want to grow my own beans, so that I don't have to buy any.
win ate the first beans from {his} own garden
lose lost the garden in a dust storm

bees|.6|pie_prize hand_over content|tally:hives:3 one;tally:hives:7 honey
say Stand still, and the bees won't sting you.
tell I want seven hives, so that I can sell honey at the market.
win sold eleven jars of honey
lose found all the hives empty one morning

headstone|.95 give late|band memoir content|cash:6000 stone;tally:letters_cut:3 cut
say Do you know what a stonecutter charges to put a name on a gravestone?
tell There's only a wooden board on the grave. I want to buy a proper gravestone.
win put up a gravestone with the right name on it
lose could not afford a gravestone and painted the wooden board again

will|.7|hand_over far_town content|tally:papers:2 list;tally:papers:4 signed
say Do you know a lawyer? I want to make a will.
tell I was nearly shot, so I want to write down who gets my things when I die.
win wrote a will and signed it
lose never finished writing the will

far_town|.85|shopkeeper correspondence garden content|cash:5000 fare;tally:asked_for:3 room;tally:asked_for:6 settled
say I'm only here for a while.
tell I want to move to a town where nobody knows me and nobody's looking for me.
win moved to a town where nobody knew {him}
lose unpacked again and stayed in town

sea|.8|memoir photographs content|cash:9000 ticket;tally:postcards:4 there
say Have you ever seen the sea?
tell I've never seen the sea. I want to go there before I get any older.
win went to the Gulf of Mexico and saw the sea
lose never went to the sea

memoir|.6|class_night content|tally:pages:4 forty;tally:pages:10 done
say I'm writing a book about my life, but I've changed the names.
tell I want to write down the story of my life before I forget it.
win finished writing the story of {his} life
lose stopped writing the story of {his} life

hand_over|.75 give|garden memoir content|tally:taught:4 half;tally:taught:9 ready
say I'm looking for somebody who wants to learn my trade.
tell It took me thirty years to learn my trade. I want to teach it to somebody younger.
win taught {his} trade to somebody younger
lose found nobody who wanted to learn the trade

correspondence|.75 money|photographs co_op shopkeeper content|tally:coupons:4 half;tally:coupons:10 diploma;cash:4000 tools
say I'm learning to repair refrigerators.
tell I'm taking a course by mail. With the diploma, I can get work repairing refrigerators.
win got a diploma by mail, and a job repairing refrigerators
lose gave up the course before the last lesson

cell_debt|.8 give late|far_town straight content|cash:7000 owed;tally:visits:3 visits
say I'm going to visit a friend in jail.
tell A man in jail took the blame for something I did. I want to pay for a lawyer for him.
win paid for a lawyer for {his} friend in jail
lose stopped visiting {his} friend in jail

class_night|.7 give|co_op memoir content|tally:pupils:3 three;tally:pupils:8 eight
say I teach reading at eight in the back room. You can come too.
tell Many grown people here can't read. I want to teach eight of them this winter.
win taught eight people to read the newspaper
lose could not find enough pupils and stopped teaching

band|.7 stage|radio_voice content|tally:players:3 trio;tally:numbers:5 set
say Do you know anybody who plays the clarinet?
tell I'm starting a band. We need three players and five songs.
win played a whole Saturday night with {his} band
lose gave up the band and sold {his} banjo

radio_voice|.7 stage|band photographs content|tally:numbers:4 ready;tally:broadcasts:1 air
say Do you listen to the radio after midnight? They let anybody sing then.
tell I want to sing on the radio, so that my aunt in Kansas can hear me.
win sang on the radio and got two letters from listeners
lose gave up the idea of singing on the radio

photographs|.7 stage|shopkeeper memoir content|cash:7000 camera;tally:plates:4 street;tally:plates:10 wall
say May I take your photograph? Please don't move.
tell I want to photograph everybody in this town and hang the pictures on one wall.
win hung forty photographs of the townspeople on a wall
lose needed money and pawned the camera

bell|.7 give|choir office content|cash:12000 bronze;tally:subscribers:6 street
say I'm collecting money for a town bell. Will you give a dime?
tell This town has no bell, and few people own a watch. I want to buy one that rings at noon.
win bought a bell for the town
lose could not collect enough for a bell and gave everybody their dimes back

pie_prize|.6 stage|garden shopkeeper content|tally:pies:4 crust;tally:ribbon:1 ribbon
say I'm baking a pie for the contest at the fair.
tell The same woman has won the pie contest nine years running. I want to beat her.
win won the pie contest at the County Fairground
lose gave up trying to win the pie contest

co_op|.8 give|office class_night content|tally:members:4 four;tally:members:9 nine;cash:5000 truck
say What do you pay for flour? If six of us buy it together, it's cheaper.
tell I want nine families to buy their food together, straight from the mill, so that it costs less.
win drove the first load of cheap flour home for nine families
lose could not get nine families to agree

mill_shift|.7 money|settle_up co_op correspondence content|tally:shifts:8 steady;cash:5000 clear
say I work nights now, so I sleep in the daytime.
tell I need to work eight weeks without missing a shift. Then the job's permanent.
win got a permanent job on the night shift
lose lost the job on the night shift

boss|.9 crook|office respectable quiet_end|crew:3 two_men;tally:favours:5 favours;cash:60000 war_chest
say If you have a problem in this town, you can come to me.
tell I want everybody in this town to ask me before they do anything.
win became the most powerful crook in town
lose could not become boss, because somebody else already was

dallas_box|.9 crook|quiet_end sea far_town|have:tools tools;tally:drawings:4 drawings;tally:safes:1 box
say I'm interested in architecture.
tell There's a safe in Dallas that nobody has ever opened. I'm going to open it.
win opened the safe that nobody had ever opened
lose gave up on the safe and burned the drawings

river_run|.9 crook|county respectable sea|have:car car;tally:crossings:4 crossings;cash:30000 paid
say I'm a fisherman. I catch catfish.
tell I'm going to smuggle whiskey across the river in my boat, on foggy nights.
win smuggled whiskey across the river and was never caught
lose gave up smuggling and sold the boat

presses|.85 crook|quiet_end far_town straight|cash:8000 press;tally:proofs:5 likeness;cash:40000 spent
say I print wedding invitations.
tell I'm printing false banknotes. The paper's right, but the president's face isn't good enough yet.
win spent the last of the false banknotes and stopped printing them
lose gave up printing banknotes and threw the plates into the lake

old_song|.7 stage late|headlines2 memoir straight|tally:stories:4 stories;tally:ink:1 print
say I was famous once, but you're too young to remember.
tell I used to be a famous outlaw. I want the newspaper to print my story once more.
win got the newspaper to print {his} old story
lose found that nobody was interested in {his} old stories

headlines2|.8 crook late|quiet_end far_town|tally:stickups:2 two;tally:banks:1 last
say I'm going to do one last job.
tell I want to rob one more bank, so that people remember me for something good.
win robbed one more bank and got one more headline
lose went to rob a bank, lost {his} nerve and left again
`);
