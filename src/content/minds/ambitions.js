// What people want. Milestones in order; `then` = what may come after it is reached or given up, the first that fits the person.
// Second field: how much they want it, whom it suits (own money give stage crook), and `late` for goals that never come out of the blue.
// say = to a stranger, tell = to a friend, win / lose = the last line of a chapter in their story.
import {ambitions} from './_kit.js';
export default ambitions(`
wheels|.8 crook|flash big_job river_run straight|have:motor motor
say I like looking at the cars in this window.
tell I want to buy that blue car. I'm tired of walking everywhere.
win bought the blue car and paid for it in cash
lose gave up the idea of buying a car

flash|.55 money|presses big_job racer straight west|cash:30000 roll
say Do you like my new hat?
tell I want to have three hundred dollars in my pocket at once.
win had three hundred dollars in {his} pocket and showed it to everybody
lose gave up trying to get rich and sold {his} good hat

county|1 crook late|boss river_run west shopkeeper|have:truck truck;tally:route:5 five_doors;have:still still;tally:route:11 county
say I deliver soda water.
tell I want to sell whiskey to every bar in the county.
win sold whiskey to every bar in the county
lose stopped selling whiskey

safe_man|.9 crook late|quiet_end dallas_box|tally:safes:2 two_safes;cash:60000 nest;tally:safes:4 four_safes
say I repair clocks.
tell I'm going to open four safes and then stop, before I get caught.
win opened four safes and then stopped
lose gave up opening safes and threw {his} drills in the river

quiet_end|.8 money|garden sea bees west|cash:90000 nest;have:store store
say I'm looking for a small shop to buy.
tell I want to give up crime and buy a small shop where nobody knows me.
win gave up crime and opened a small shop
lose did not make enough money to open a shop

headlines|1 crook late|big_job old_song straight|tally:stickups:2 two_stores;have:car car;tally:ink:2 ink;tally:banks:1 bank
say Do you read the papers? You'll soon read about me.
tell The papers only write about Bonnie and Clyde. I want them to write about me.
win robbed a bank and got {his} name in the headlines
lose gave up trying to be famous

big_job|.85 crook|quiet_end dallas_box boss west straight|cash:18000 stake;tally:banks:1 bank
say I'm between jobs just now.
tell I want to rob one bank. Then I'll never have to steal again.
win robbed a bank and got away with it
lose decided that robbing a bank was too dangerous

badge|.8 crook late|west quiet_end|tally:envelopes:6 envelopes;cash:45000 nest;tally:votes:40 votes
say I'm an officer of the law, so be careful what you say to me.
tell I want to be sheriff. I need money and votes for that.
win had enough money and votes to run for sheriff
lose gave up the idea of running for sheriff

respectable|.8 money late|presses photographs bell west|cash:35000 nest;have:store store
say I buy and sell second-hand goods.
tell I want to stop selling stolen goods and open an honest shop on a good street.
win opened an honest shop on a good street
lose could not live from honest trade and went back to selling stolen goods

numbers|.9 crook late|presses respectable boss west|tally:runners:3 runners;tally:book:12 book;have:store store
say I sell tickets for a small lottery. Do you have a lucky number?
tell My husband left me with nothing but debts. I want to run the numbers lottery for this whole street.
win ran the numbers lottery for the whole street from behind the counter of a shop
lose gave up the lottery and burned all the betting slips

garage_king|.8 money late|river_run shopkeeper big_job|tally:cars:6 six_cars;cash:26000 stake;have:store store
say I like working on engines.
tell I need to sell a few more stolen cars. Then I can buy a garage and go honest.
win bought a garage
lose gave up the idea of owning a garage

straight|.9 own late|send_home shopkeeper sweetheart racer west|tally:straight:14 fortnight;tally:straight:40 forty
say I used to be a thief, but I'm not any more.
tell I've stopped stealing. I want to stay honest for forty days, and then for good.
win stayed honest for forty days and never went back to crime
lose could not make an honest living and gave up trying

shopkeeper|.8 money|sweetheart feed_street racer content|have:stall stall;tally:mended:3 mended;have:store store
say I'm saving my money to open a store.
tell I want my own store, with my name on the window.
win opened a store with {his} own name on the window
lose spent the savings for the store on food and rent

sweetheart|.75|shopkeeper marathon content west|tally:court:4 walked_out;have:ring ring;tally:court:7 answer
say That's private. I'd rather not talk about it.
tell I'm in love with {a}. I want us to get married, but I'm too shy to ask.
win asked {a} to get married, and {a} said yes
lose gave up hope of marrying {a}

choir|.7 give|feed_street content|tally:singers:6 singers;tally:practice:4 practice;tally:votes:12 concert
say Do you like singing? I'm looking for people for our choir.
tell I need six singers, so that we can give a concert.
win gave a concert with a choir of six
lose could not find enough singers and gave up the choir

office|.85 stage|content column_man|tally:votes:25 name_known;tally:votes:60 sixty;tally:seat:1 seat
say I'm running for the county board, and I'd like your vote.
tell I want a seat on the county board, so that I can change things here.
win won a seat on the county board
lose lost the election for the county board

west|.8 money|content|have:car car;cash:14000 fare;gone gone
say I've heard that there's work in California, picking oranges.
tell I'm saving to move to California. I need a car and a hundred and forty dollars.
win packed the car and left for California
lose gave up the idea of moving to California

brother|1 own late|content watch|tally:clue:2 two_clues;tally:clue:4 name;even settled
say Did you know {a}? I'm trying to find out who did the shooting.
tell Somebody murdered {a}, and nobody was ever arrested. I'm going to find out who did it.
win found out who had killed {a} and settled the matter
lose asked everybody about the murder of {a} but never found out who did it

watch|.8 give|content office|tally:watchmen:4 four_men;tally:patrol:8 patrols
say Good evening. Do you live around here?
tell There have been too many burglaries. I want the neighbours to patrol the street at night.
win got the neighbours to patrol the street every night
lose could not find enough neighbours for the night watch

column_man|.8 stage|content office|tally:column:3 three;tally:column:7 seven
say Did you see what happened? I write for the newspaper.
tell I want to have my own column in the Dispatch.
win got a column in the newspaper
lose gave up trying to write for the newspaper

typist|.7 stage|sweetheart marathon shopkeeper content|tally:lesson:6 half;tally:lesson:12 trained;cash:3500 suit
say Could you speak more slowly? I'm practising my shorthand.
tell I'm learning shorthand, so that I can get a job in an office.
win passed the shorthand test and got a job in an office
lose gave up learning shorthand

feed_street|.75 give|content choir|tally:fed:6 six_plates;tally:fed:16 sixteen
say Have you eaten today? I have some food left.
tell Some families on this street have nothing to eat. I want to take them food until things get better.
win fed the hungry families on the street for a whole season
lose ran out of money to feed the neighbours

keep_house|.8|send_home shopkeeper choir west content|cash:4000 rent;tally:mended:2 mended;cash:9000 winter
say Times are hard, but I manage.
tell I need money for the rent, a new roof and enough food for the winter.
win paid the rent, repaired the roof and saved enough for the winter
lose could not pay the rent and had to move in with a cousin

settle_up|.8|keep_house homestead shopkeeper content|cash:6000 half_debt;tally:straight:8 kept;cash:12000 debt
say I owe some money, and I'm working to pay it back.
tell I'm going to pay back every dollar I owe. I'm ashamed to meet those people in the street.
win paid back the last of the debt
lose could not pay the debt and lost the house

homestead|.95|content choir|cash:9000 start;tally:straight:6 season;have:land land
say I used to have a farm, but the bank took it.
tell The bank took my farm. I'm saving to buy it back.
win bought the old farm back from the bank
lose gave up hope of getting the farm back

send_home|.85 give|keep_house west content|tally:sent:4 four;tally:sent:9 nine
say Do you know if the post office is open?
tell My sister's ill in the lungs. I send her fifteen dollars a month for the hospital.
win got a postcard from {his} sister, who was well again
lose got a letter that said {his} sister had died

racer|.85 stage|racer2 shopkeeper content|tally:trained:3 trained;tally:races:1 race
say This is my mare. She's faster than she looks.
tell Everybody laughed at my mare. I want her to win the race at the County Fairground.
win won the race at the County Fairground with {his} mare
lose gave up racing and sold the mare

racer2|.7 stage late|shopkeeper content|tally:races:3 three
say My mare runs best on a wet track.
tell My mare has won a race. I want her to win three more.
win won three more races with {his} mare
lose stopped racing the mare and put her out to pasture

marathon|.85 stage|sweetheart shopkeeper west|tally:rehearsed:4 rehearsed;tally:marathon:1 marathon
say I'm practising for a dance marathon. It lasts thirty hours.
tell I want to win the dance marathon, because the prize money would buy us a stove.
win was still dancing when the marathon ended after thirty hours
lose gave up the idea of entering the dance marathon

content|.3 own late|homestead racer flash shopkeeper west watch garden photographs co_op band class_night correspondence|tally:mended:4 mended
say I have everything I need, thank you.
tell I got what I wanted. For now, I just want to look after my house.
win was content with what {he} had
lose let the repairs on the house wait
`);
