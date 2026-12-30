// What people want. Milestones in order; `then` = what may come after it is reached or given up, the first that fits the person.
// Second field: how much they want it, whom it suits (own money give stage crook), and `late` for goals that never come out of the blue.
// say = to a stranger, tell = to a friend, win / lose = the last line of a chapter in their story.
import {ambitions} from './_kit.js';
export default ambitions(`
wheels|.8 crook|flash big_job river_run straight|have:motor motor
say Me? I like looking in the window. Looking is free.
tell A blue one, with the spare on the side. Nobody ever looked down at a man in a car.
win drove out of the lot in a car {he} had paid for in ones and dimes
lose stopped going past the car lot

flash|.55 money|presses big_job racer straight west|cash:30000 roll
say You ever notice how folks move over for a good hat?
tell Three hundred dollars, in one roll, in my own pocket. Just to know how it sits.
win walked around with three hundred dollars in one roll, and told people
lose sold the good hat

county|1 crook late|boss river_run west shopkeeper|have:truck truck;tally:route:5 five_doors;have:still still;tally:route:11 county
say Deliveries. Soda water, mostly.
tell Every glass poured between the river and the state line. Not today. But every one.
win supplied every back door in the county
lose let the customers go, one door at a time

safe_man|.9 crook late|quiet_end dallas_box|tally:safes:2 two_safes;cash:60000 nest;tally:safes:4 four_safes
say I repair clocks. When people have clocks.
tell Four boxes. Not five. The men who are in jail are all in there for the fifth.
win opened four safes, and never a fifth
lose put the drills in the river

quiet_end|.8 money|garden sea bees west|cash:90000 nest;have:store store
say I am looking at property. A small one.
tell A shop with a bell on the door, and nobody in it who knows me.
win turned the key in a shop of {his} own and hung a bell on the door
lose could not make the quiet pay

headlines|1 crook late|big_job old_song straight|tally:stickups:2 two_stores;have:car car;tally:ink:2 ink;tally:banks:1 bank
say You read the papers? You will.
tell They print those two every day of the week. We can shoot straighter. We just need the press.
win got a bank, and a headline over it, with the name spelled right
lose stopped buying the paper

big_job|.85 crook|quiet_end dallas_box boss west straight|cash:18000 stake;tally:banks:1 bank
say Between engagements.
tell One bank, done properly, and I never have to be clever again.
win took a bank, and lived through it
lose decided that banks were for other people

badge|.8 crook late|west quiet_end|tally:envelopes:6 envelopes;cash:45000 nest;tally:votes:40 votes
say Law and order, friend. Somebody has to be paid for it.
tell The sheriff's chair costs votes, and votes cost supper, and I never paid for a supper yet.
win had enough promises to stand for sheriff
lose found that nobody was handing out envelopes any more

respectable|.8 money late|presses photographs bell west|cash:35000 nest;have:store store
say Buy, sell, no questions, no credit.
tell A place on a good street with my name in gold leaf. And no back door.
win moved the business to a street with trees, and had the name done in gold leaf
lose nailed the back door open again

numbers|.9 crook late|presses respectable boss west|tally:runners:3 runners;tally:book:12 book;have:store store
say Pennies, honey. Everybody has got a lucky number.
tell My husband left me a hat and a debt. In a year I want them to owe me.
win ran the numbers for the whole street from behind the counter of an honest shop
lose burned the slips in the stove

garage_king|.8 money late|river_run shopkeeper big_job|tally:cars:6 six_cars;cash:26000 stake;have:store store
say I just like engines.
tell Ten more and I buy the garage. Then I will be so honest it will make you sick.
win bought the garage, and hired somebody else to like engines
lose left the engines alone

straight|.9 own late|send_home shopkeeper sweetheart racer west|tally:straight:14 fortnight;tally:straight:40 forty
say I am not in that line any more.
tell Forty days honest. It is worse than jail, they do not even count them for you.
win had been honest for forty days, and had stopped counting
lose got tired of counting honest days

shopkeeper|.8 money|sweetheart feed_street racer content|have:stall stall;tally:mended:3 mended;have:store store
say Saving. Everybody is saving. Some of us have got something to show for it.
tell My name on the glass. I have the letters picked out.
win opened a store with {his} own name on the glass
lose spent the store money on getting by

sweetheart|.75|shopkeeper marathon content west|tally:court:4 walked_out;have:ring ring;tally:court:7 answer
say That is a private matter.
tell I say it all beautifully until {a} looks at me.
win asked {a}, and was told yes
lose stopped calling on {a}

choir|.7 give|feed_street content|tally:singers:6 singers;tally:practice:4 practice;tally:votes:12 concert
say Do you sing? Everybody says no. Do you sing in the bath?
tell Six voices who hate each other all week and agree for one hour. That is all a church is.
win stood six people up in front of the town, and they sang
lose locked the hymn books away

office|.85 stage|content column_man|tally:votes:25 name_known;tally:votes:60 sixty;tally:seat:1 seat
say I would like your vote. I would settle for your name spelled out.
tell Somebody has to sit in that chair, and it is always the man who wants it for the wrong reason.
win won the seat on the county board
lose lost the count, and thanked everybody who had come

west|.8 money|content|have:car car;cash:14000 fare;gone gone
say They say you can pick an orange off a tree. Just off the tree.
tell I have got the road written out on the back of a seed bill. Every water stop.
win loaded the car and left for California
lose folded up the map

brother|1 own late|content watch|tally:clue:2 two_clues;tally:clue:4 name;even settled
say I am only asking. You knew {a}? No. Nobody did.
tell Somebody in this county shot my brother and went home to supper. I would like to know what he had.
win knew who had killed {a}, and it was finished
lose had asked everybody there was to ask

watch|.8 give|content office|tally:watchmen:4 four_men;tally:patrol:8 patrols
say Evening. You from around here?
tell Four neighbours and one lantern. We never caught a soul, but the street sleeps.
win had a watch on the street every night, and people slept
lose handed the lantern back

column_man|.8 stage|content office|tally:column:3 three;tally:column:7 seven
say What did you see? No, start with where you were standing.
tell The Dispatch pays by the inch. I am going to be a yard long.
win had {his} name over a column in the paper
lose went back to letters to the editor

typist|.7 stage|sweetheart marathon shopkeeper content|tally:lesson:6 half;tally:lesson:12 trained;cash:3500 suit
say Say that again, slower? No, it is only practice.
tell A hundred words a minute and a door that closes. That is the whole plan.
win passed the test and got the desk
lose lent the shorthand book to somebody younger

feed_street|.75 give|content choir|tally:fed:6 six_plates;tally:fed:16 sixteen
say Have you eaten? That was not a question about your health.
tell If everybody took one plate next door there would be no such thing as the Depression.
win had fed a street for a season, and nobody had asked for a list
lose ran out of plates

keep_house|.8|send_home shopkeeper choir west content|cash:4000 rent;tally:mended:2 mended;cash:9000 winter
say Can't complain. Nobody left to complain to.
tell The rent, the roof, the winter. In that order, and only one at a time.
win had the rent, a roof and enough put by for a winter
lose moved in with a cousin

settle_up|.8|keep_house homestead shopkeeper content|cash:6000 half_debt;tally:straight:8 kept;cash:12000 debt
say I owe a little. Who doesn't?
tell When it is paid I am going to walk past that house on their side of the street.
win paid the last of the debt, and walked home on the other side of the street
lose let the debt have the house

homestead|.95|content choir|cash:9000 start;tally:straight:6 season;have:land land
say I used to farm. I still do, only not on anything.
tell There is a section on that calendar with my gate in the picture. I am going to buy it back off them, by the foot if I have to.
win bought the old place back, and took the calendar down
lose drove past the old gate without slowing down

send_home|.85 give|keep_house west content|tally:sent:4 four;tally:sent:9 nine
say There is a post office here, isn't there?
tell My sister has a cough and three rooms upstairs. Fifteen dollars is a month of mountain air.
win got a postcard. The cough was gone
lose got a letter with a black edge, and stopped going to the post office

racer|.85 stage|racer2 shopkeeper content|tally:trained:3 trained;tally:races:1 race
say Don't look at her knees. Look at her eye.
tell Everybody laughed at that mare. I have got the names of everybody.
win won at the County Fairground with a mare that everybody had laughed at
lose sold the mare to a man with a wagon

racer2|.7 stage late|shopkeeper content|tally:races:3 three
say She likes a wet track. I never told you that.
tell Three wins and they have to put her name in the book.
win won three races, and they put the mare's name in the book
lose let the mare have the pasture

marathon|.85 stage|sweetheart shopkeeper west|tally:rehearsed:4 rehearsed;tally:marathon:1 marathon
say Thirty hours. It is not dancing, it is standing up with music.
tell You sleep on each other's shoulder, an hour each. First prize would buy a stove.
win was still on the floor when the band stopped, after thirty hours
lose gave the shoes away

content|.3 own late|homestead racer flash shopkeeper west watch garden photographs co_op band class_night correspondence|tally:mended:4 mended
say I have what I need. It took some doing.
tell I got what I was after. Funny thing, you still have to get up in the morning.
win had nothing {he} wanted that could be bought
lose let things be
`);
