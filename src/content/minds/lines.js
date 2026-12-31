// How it is told, and what is said. Format: _kit.js. tale: id|weight 0..100|text.  Weight 60 and more is a turning point and is kept for good.
import {tales,talks} from './_kit.js';
export default [...tales(`
start|50|{n} told a friend what {he} wanted. {w} / {n} had made a plan. {w} / When somebody asked, {n} explained what {he} wanted. {w}
next_wed|62|After the wedding, {n} made new plans. {w} / Now that {he} was married, {n} wanted something else. {w}
next_fright|62|That night had frightened {n}, and {he} changed {his} plans. {w} / {n} had nearly been killed, and it changed what {he} wanted. {w}
next_grief|62|{n} was in mourning and spoke very little. Then {he} told a friend what {he} meant to do. {w} / After the funeral, {n} needed something to do. {w}
next_jail|60|In jail, {n} had time to think about what to do next. {w}
next_age|60|{n} had a birthday and decided not to wait any longer. {w} / {n} was getting older and made up {his} mind. {w}
next_rich|58|{n} had money now, and new plans for it. {w}
next_poor|58|{n} had no money left and had to start again. {w} / {n} needed money badly and took what work there was. {w}
quiet|22|Nothing much happened to {n} for a few months
changed|64|{n} suddenly gave up {his} old plans
trouble|74|The bank demanded its loan back from {n} within thirty days / {n} was sick for eleven nights and could not pay the doctor's bill / There was a fire in {n}'s kitchen, and nothing was insured
fined|60|{n} was arrested, but the jail was full. {He} paid a fine of {m} and was sent home
came_back|84|{n} came home from California, because there was no work there / {n} came home from California. {He} had seen the ocean, but {he} had not found a job
widowed|90|{a} died, and {n} was left alone
boards|16|{n} put up another wall of the new house
stitched|14|{n} sat up until two in the morning, sewing clothes for the baby
dug|13|{n} dug the garden early, before it got hot
hives|14|{n} brought home some bees and was stung on one eye
letters_cut|18|{n} paid the stonecutter for four more letters on the gravestone
papers|14|{n} went to {p} and signed some legal papers
asked_for|14|{n} asked at {p} for a room by the week
postcards|15|{n} went to {p} and looked up the trains to the coast
pages|13|{n} wrote another page of {his} memoirs
taught|15|{n} spent the day teaching somebody {his} trade
coupons|14|{n} mailed another lesson to the correspondence school
visits|18|{n} visited a friend in jail for an hour
pupils|15|{a} joined {n}'s reading class
players|18|{a} agreed to play in {n}'s band
numbers|13|{n} practiced another song
broadcast|74|{n} sang on the radio from {p} at ten past two in the morning
broadcast_lost|36|{n} waited at {p} until four in the morning, but there was no time left to put {him} on the radio
plates|14|{n} took photographs of people at {p} and wrote down their names
subscribers|14|{a} gave {n} a dime for the town bell
pies|13|{n} baked another pie to practice for the contest
ribbon|78|{n} won the pie contest at {p}
ribbon_lost|42|{n} came in second in the pie contest at {p}
members|15|{a} joined {n}'s cooperative
shifts|13|{n} worked the night shift
favours|18|{n} lent {a} money and did not ask when {he} would get it back
drawings|17|{n} studied the vault at {p} and made a drawing of it
crossings|18|{n} took {his} boat across the river in the fog, with a load of whiskey
proofs|18|{n} printed another test bill behind a locked door
stories|14|{n} told the story of {his} old train robbery again
next|56|Then {n} decided on something new. {w} / Soon {n} had another plan. {w} / {n} told a friend what {he} wanted now. {w} / {n} soon wanted something else. {w}
won|90|{n} {w}
gave_up|80|{n} {w}
first_crime|85|{n} had never stolen anything before. {He} had {b} left, so {he} decided to rob {p}
tempted|45|{n} stood outside {p} for an hour and thought about robbing it, but went home
stayed|62|{a} asked {n} to help with a robbery. {n} refused
work|5|{n} worked for a week and earned {m}
bought_gun|45|{n} bought a gun and told the storekeeper it was for snakes
bought_tools|30|{n} bought a drill at {p}
bought_car|40|{n} bought an old car for {m}
bought_motor|70|{n} bought a new car at {p} and paid {m} in cash
bought_truck|60|{n} bought a truck to carry whiskey in
bought_still|45|{n} bought a whiskey still and told people it was a boiler
bought_ring|60|{n} bought a wedding ring at {p}
bought_stall|60|{n} rented a market stall at {p}
bought_store|80|{n} rented a store of {his} own. {He} signed the lease at {p} and paid {m}
stole_car|45|{n} stole a car at {p}
cased|20|{n} watched {p} for three days and counted the customers / {n} kept buying small things at {p}, so that {he} could look around / {n} found out what time {p} closed for the night
partner|60|{n} and {a} met at {p} and agreed to work together
refused|35|{n} asked {a} to help with a robbery, but {a} refused
lift|12|{n} picked pockets at {p} and made {m} in a week
con|24|{n} cheated a man at {p} out of {m} / {n} sold a man at {p} shares in an oil well that does not exist, for {m}
strip|24|{n} sold a stolen car at {p} for {m} / {n} took a stolen Ford apart at {p} and sold the parts for {m}
hijack|65|{n} stopped {a}'s whiskey truck near {p} and stole it. The load was worth {m}
hijacked|65|Somebody stole {n}'s truck near {p}, with all the whiskey in it. {n} lost {m}
rob_store|55|{n} robbed {p} of {m}
rob_store_with|58|{n} and {a} robbed {p} of {m} / {n} and {a} held up {p} together and got away with {m}
burgled|45|{n} broke into {p} at night and stole {m}
safe|66|{n} opened the safe at {p} at night and stole {m}
bank|88|{n} and {a} robbed {p} of {m}
bank_player|90|{n} helped {a} to rob {p}. {His} share was {m}
beaten|55|{n} had planned to rob {p}, but {a} robbed it first
beaten_unknown|45|{n} had planned to rob {p}, but somebody else had robbed it the day before
called_off|19|{n} went to rob {p}, but there were too many people inside
empty|30|{n} broke into {p}, but there was no money there
slipped|45|{n} tried to rob {p}, but it went wrong and {he} ran away with nothing
seen|40|A witness at {p} gave the police a good description of {n}
hurt|55|{n} was shot in the shoulder at {p}. {He} told the doctor that it was an accident
bystander|82|{a}, a customer, was killed when {n} robbed {p}
killed|100|{n} was shot dead at {p}. {b}
arrested|78|{n} was arrested at {p} and got {m2} days in jail / The police were waiting for {n} at {p}. {He} got {m2} days in jail
arrested_long|86|{n} was arrested at {p} and will be in prison for a long time
talked|60|{a} was arrested and told the police about {n}
talked_self|50|{n} told the police about {a}, to get out of jail sooner
released|62|{n} was let out of jail with {m} / {n} was let out of jail. Nobody came to meet {him}. {He} had {m}
reformed|72|{n} gave up crime, but nobody believed {him} / {n} gave up crime and went to look for honest work
split|58|{n} and {a} quarreled about the money from {p}
cheated|60|{a} told {n} that they had stolen {m}. Then {n} read in the paper that it was twice as much
left_crew|52|{n} told {a} that {he} would not work with {him2} any more
spree|38|{n} bought drinks for everybody at {p}, and they all saw how much money {he} had
suit|28|{n} bought an expensive new suit
heat|30|The police were looking for {n} by name
blamed|64|The police thought {n} had robbed {p}, but {he} had been at home in bed
blamed_you|66|{n} robbed {p}, but the newspaper said it was {a}
credit|60|{a} robbed {p}, but the police suspected {n}
hid|20|{n} stayed indoors to hide from the police and told the neighbors {he} was sick
moved|30|{n} left town for a while to hide from the police
moved_on|66|Too much had gone wrong for {n} here, so {he} moved to {p}
hired|26|{n} hired {a}
customer|22|{p} now buys its whiskey from {n}
envelope|24|{n} found illegal whiskey at {p} and took {m} to keep quiet about it
ink|50|{n} wrote to the newspaper about {his} crimes and signed the letter
ink_print|64|The newspaper printed {n}'s letter
borrowed|28|{n} borrowed {m} from {a} and promised to pay it back in ten days / {a} lent {n} {m}
repaid|34|{n} paid {a} back all the money {he} owed / {n} went to {a}'s house and paid back the {m}
unpaid|44|{n} never paid {a} back and began to avoid {him2}
met_love|30|{n} walked {a} home
jilted|64|{a} told {n} that {he2} loved somebody else
engaged|88|{n} asked {a} to marry {him}, and {a} said yes
married|84|{n} and {a} were married at {p}
love_jailed|66|{a} was arrested. {n} had not known that {he2} was a criminal
singer|20|{n} talked {a} into joining the choir
votes|15|{n} shook hands with the people at {p} and asked for their votes
supper|16|{n} gave a free supper at {p} and asked everybody there to vote for {him}
elected|90|{n} won the seat on the county board by {m2} votes
defeated|80|{a} won the seat on the county board. {n} lost by {m2} votes
clue|46|{a} told {n} something new about the night of the murder
wrong_man|88|{n} told the police that {a} was the murderer, but {n} was wrong
right_man|90|{n} told the police that {a} was the murderer. They found the dead man's watch in {a}'s room
faced|78|{n} went to {a} and accused {him2} of killing {his} brother
shot_man|95|{n} shot {a} at {p} and waited there for the sheriff
watchman|20|{a} agreed to join {n}'s neighborhood watch
patrol|14|{n} walked around the neighborhood at night with a lantern
caught_him|74|{n} was on night watch and caught {a} breaking into {p}
watch_ends|40|There had been no crime for a month, so {n} stopped the night watch
column|34|The newspaper printed {n}'s article about {p}
column_named|56|{n} wrote in the newspaper that {a} was guilty of the crime at {p}
lesson|10|{n} practiced shorthand for an hour
fed|12|{n} took a plate of food to a neighbor
kindness|68|{a} gave {n} {m} as a present
turned|76|After that, {n} threw {his} gun in the river and looked for honest work
friend_player|58|{n} gave {a} some useful information and asked for nothing
stood_up|56|{n} waited at {p} for {a}, who had promised to help, but {a} never came
proposal|60|{n} asked {a} to help with a robbery
player_tip|52|{a} told {n} that there was money to steal at {p}
robbed_by|60|{a} robbed {p}, where {n} works
robbed_self|62|{a} robbed {n} of {m}
held_up|66|{n} waited for {a} in the dark and robbed {him2} of {m}
held_up_bad|60|{n} tried to rob {a} in the dark, but {a} fought back
beat|48|{n} beat up {a} at {p}
beaten_up|46|{a} beat up {n}
peace|56|{n} and {a} talked about their quarrel and made peace
sold|72|{n} told the police where to find {a}
sold_by|64|{a} told the police where to find {n}
warned|58|{n} warned {a} that somebody was looking for {him2}
warned_by|56|{a} warned {n} that somebody was looking for {him}, so {n} did not sleep at home
friend_dead|62|{a} died, and {n} went to the funeral
arrived|60|{n} arrived in town by train / {n} came to town on a coal truck and stayed
west|92|{n} sold the furniture and drove to California with {m}
retired|90|{n} did one last job for {m} and then gave up crime
stall_robbed|50|Somebody robbed {n}'s store, but {he} opened again on Monday
bought_land|85|{n} went to {p} and bought forty acres of land for {m}
sent|18|{n} sent some money home from {p}
trained|16|{n} was at {p} before dawn, training {his} mare
race|74|{n}'s mare won the race at {p}. The prize was {m}
race_lost|34|{n}'s mare came in fourth in the race
rehearsed|14|{n} practiced dancing at {p} until it closed
marathon|80|{n} and {his} partner won the dance marathon at {p}. The prize was {m} and a silver cup
marathon_lost|44|{n} fell asleep in the twenty-sixth hour of the dance marathon at {p} and lost
took_over|72|{n} took over {a}'s customers
took_shop|76|{n} bought the store that {a} used to own
first_day|40|{n} did a day of honest work
relapsed|78|{n} had been honest for {m2} days, and then stole again
`),...talks(`
> say:pick_pockets
I pick pockets at the station on Fridays, because that's when it's crowded.
I'm looking for people who carry their wallets in their back pockets.
> cover:pick_pockets
I'm waiting for my cousin's train.
I just like watching the trains.
> say:look_over_bank
I'm planning to rob that bank. There are two tellers and one guard.
I've been watching the bank for days. The guard sits down at ten past two.
> cover:look_over_bank
I'm thinking of opening an account at this bank.
I was only looking at the building. It's a handsome one.
> say:look_over
I'm going to rob that store. The owner locks up alone at six.
I buy one small thing in there every day, so I can see where he keeps the money.
> cover:look_over
I'm only looking around the store.
I came to buy some string.
> say:look_over_safe
There's an old safe in that building, and I think I can open it.
I'm finding out what time they lock the safe at night.
> cover:look_over_safe
I repair clocks. They've asked me to look at theirs.
> say:stick_up
I'm going to hold up a store tonight.
I'll be in and out of that store in one minute.
> cover:stick_up
I'm on my way home.
> say:hold_up
I'm robbing a store tonight, and I'll tell them my name so it's in the papers.
> cover:hold_up
I have a date tonight.
> say:rob_bank
We're going to rob a bank in a day or two. Don't tell anybody.
Going into the bank is easy. It's getting away that worries me.
> cover:rob_bank
I have some business at the bank.
> say:take_a_bank
I'm going to rob one bank, and then I'll never steal again.
> cover:take_a_bank
I have some business at the bank.
> say:crack_safe
I'm opening a safe tonight. I can hear the lock click when I turn it slowly.
> cover:crack_safe
I'm working late. The hotel wants me to repair a clock.
> say:open_a_safe
I'm opening a safe tonight. I can hear the lock click when I turn it slowly.
> cover:open_a_safe
I'm working late. The hotel wants me to repair a clock.
> say:burgle
I'm going to break in through the back window. The lock on it's broken.
> cover:burgle
I couldn't sleep, so I'm taking a walk.
> say:steal_car
I'm going to steal that car. The owner always leaves the key in it.
> cover:steal_car
I was only admiring this car. Is it yours?
> say:strip_car
I steal cars and take them apart. I can sell the parts for more than the car.
> cover:strip_car
I'm repairing the carburetor.
> say:take_car
I'm going to steal that car. The owner always leaves the key in it.
> cover:take_car
I'm waiting for a friend to come out of the movie.
> say:run_corn
I have forty gallons of whiskey in my car, hidden under some potatoes.
> cover:run_corn
I'm delivering potatoes.
> say:sell_corn
I sell whiskey. It's against the law here, so people pay well for it.
> cover:sell_corn
I'm delivering soda water to the hotel.
> say:find_customer
I'm looking for another bar to buy my whiskey. The first case is free.
> cover:find_customer
I sell soda water.
> say:hijack
A truck full of whiskey crosses that bridge every Tuesday. We're going to steal it.
> cover:hijack
I'm out for some fresh air.
> say:con_game
I'm going to sell that man shares in an oil well. There isn't any oil well.
> cover:con_game
Excuse me, sir. Would you like to invest in oil?
> say:find_partner
I need another person for a robbery. It has to be somebody who stays calm.
> cover:find_partner
I'm only talking to people.
> say:lie_low
The police are looking for me, so I'm staying indoors for a few days.
> cover:lie_low
I'm sick. Please go away.
> say:out_of_town
The police know my face here, so I'm leaving town for a few days.
> cover:out_of_town
I'm going to visit my aunt.
> say:buy_gun
I'm buying a gun. If the storekeeper asks, I'll say it's for snakes.
> say:buy_car
I've saved up enough money to buy a new car. I'm counting it one last time.
I'm going to buy that one. I've asked how much gas it uses.
> cover:buy_car
I'm only looking at the cars.
> say:buy_old_car
I'm buying an old car. It isn't pretty, but it runs.
> say:buy_tools
I'm buying a drill, so I can open a safe.
> say:buy_truck
I need a plain truck that nobody will remember.
> say:buy_still
I'm buying a whiskey still. If anybody asks, it's a boiler.
> say:buy_ring
I'm going to buy a wedding ring. I hope it's the right size.
> say:sign_lease
I'm going to sign the lease for my own store today.
> say:rent_stall
I'm renting a market stall next to the water pump, because everybody stops there.
> say:work
I work nine hours a day for two dollars. I'm saving to start my own business.
I'm at work. I'm lucky to have a job at all.
I have two more hours to work today.
My boss says he may have to let two of us go.
It's hard work, but it pays the rent.
They cut my pay in the spring, but I still have the job.
I can't talk long. My boss is watching.
> say:odd_jobs
They hire ten men at the gate every morning. I hope they pick me today.
I've carried coal all morning for a dollar.
Do you have any work for me? I can paint, and I can dig.
I've asked at six places today. They all said no.
> say:soup_line
I'm waiting for free soup. I give my own food to the children.
The line's long today. I hope there's some left when it's my turn.
The soup's thin, but it's hot.
> say:borrow
I need to ask somebody for a loan, and I'm ashamed to do it.
Do you know anybody who'd lend me ten dollars?
> say:dice
I'm going to play dice. I think I'll win tonight.
I lost four dollars at dice last night. I want to win it back.
> say:envelope
That bar sells whiskey, so the owner pays me to keep quiet about it.
> say:take_envelope
That bar sells whiskey, so the owner pays me to keep quiet about it.
> say:trade_goods
I buy and sell stolen goods. Somebody just brought me a silver tea set.
> cover:trade_goods
I sell second-hand goods.
> say:hire_runner
I run a numbers lottery, and I need somebody honest to collect the bets.
> say:take_bets
I collect bets for the numbers lottery. I never write them down, in case I'm arrested.
> cover:take_bets
I'm collecting money for the burial club.
> say:collect_slips
I collect bets for the numbers lottery. I never write them down, in case I'm arrested.
> cover:collect_slips
I'm collecting money for the burial club.
> say:write_to_paper
I'm writing to the newspaper about my robberies. How do you spell "desperado"?
> cover:write_to_paper
I'm writing a letter to my aunt.
> say:call_on
I'm going to visit somebody I like very much. Do I look all right?
I've bought some flowers for somebody. Do you think that's too much?
> say:ask_singer
I'm looking for singers for the church choir. Can you sing?
> say:practise
The choir's practicing. The tenors keep coming in late.
> say:shake_hands
I'm running for the county board, so I'm shaking hands with everybody here.
> say:free_supper
I'm giving a free supper tonight, and then I'll ask people to vote for me.
> say:ask_about
I'm looking for anybody who was on that road on the night of the murder.
> say:ask_neighbour
I'm asking the neighbors to walk the streets with me one night a week, to stop burglars.
> say:walk_beat
I'm on night watch. I try all the doors to see if they're locked.
> say:write_piece
I'm writing about it for the newspaper. Were you there? What did you see?
> say:lesson
I'm learning shorthand. I can already write eighty words a minute.
> say:honest_day
I used to be a thief. Now I carry sacks all day, and I sleep better.
> say:give_plate
I'm taking some soup next door. They haven't had a proper meal all week.
> say:mend
I'm repairing the front step. After that I have to do the door and the roof.
> say:leave_for_good
We're moving to California on Thursday. You can have our stove if you want it.
> say:send_money
I'm sending fifteen dollars home to my sister. She's sick.
> say:train_horse
I'm training this mare for the race at the county fair.
> say:run_race
My mare's running in the next race. I've put two dollars on her.
> say:rehearse
We're practicing for the dance marathon. One of us sleeps while the other keeps moving.
> say:marathon
We've been dancing for nineteen hours. If we stop, we lose.
> say:buy_land
I've saved enough money to buy some land. I'm going to sign for it now.
> say:nail_boards
I'm building my own house. Could you hold this board for me?
> say:stitch
I'm sewing a shirt for the baby.
> say:dig_garden
I'm digging a garden, so we can grow our own vegetables.
> say:keep_bees
I keep bees now, and I sell the honey. Stand still and they won't sting you.
> say:cut_letters
I'm paying for a gravestone. They charge for every letter.
> say:see_clerk
I'm here to make my will. I need to bring a witness who can write.
> say:ask_room
I'm looking for a room. I don't know yet how long I'll stay.
> say:go_see
I'm finding out how to get to the sea. I've never seen it.
> say:write_pages
I'm writing a book about my life.
> say:teach
I'm teaching somebody my trade. It's hard not to do it all myself.
> say:study
I'm studying for a diploma by mail. This lesson's about refrigerators.
> say:visit_jail
I'm visiting a friend in jail. I've brought him a cake.
> say:hold_class
I'm teaching grown people to read. Today we're learning the letter R.
> say:find_player
I'm starting a band, and I need more musicians. Do you play anything?
> say:rehearse_tune
We're rehearsing for Saturday. Let's play it again from the start.
> say:sing_on_air
I'm going to sing on the radio tonight, after midnight.
> say:take_picture
I'm taking photographs of everybody in town. Hold still, please.
> say:collect_dimes
I'm collecting money to buy the town a bell. Can you give a dime?
> say:bake
I'm practicing for the pie contest. This is my fourth pie this week, so please have some.
> say:enter_pie
I've entered my pie in the contest at the fair. I hope the judges like it.
> say:sign_member
We're starting a cooperative. If we buy our flour together, it costs less.
> say:night_shift
I work the night shift, from eleven until seven.
> say:do_favour
I help people when they need money. Later they'll do something for me.
> say:draw_plan
I'm drawing a plan of that building. I think there's a vault behind that wall.
> cover:draw_plan
I'm interested in architecture.
> say:cross_river
I bring whiskey across the river at night. Last time I had forty cases in the boat.
> cover:cross_river
I'm fishing for catfish.
> say:print_notes
I'm printing false banknotes. The president's eyes are the hardest part.
> cover:print_notes
I'm printing wedding invitations.
> say:pass_notes
I buy something small with a false ten-dollar bill, and I keep the real change.
> cover:pass_notes
Could you change a ten-dollar bill for me?
> say:tell_story
I once robbed a train. Sit down, and I'll tell you about it.
> say:talk_it_out
I've had a quarrel with somebody, and I'm going to try to make peace.
> say:beat_him
I'm looking for a man who cheated me. I'm going to beat him up.
> cover:beat_him
I'm looking for a friend of mine. Have you seen him?
> say:tell_the_law
I know who did it, and I'm going to tell the police.
> say:shoot_him
I'm going to shoot the man who killed somebody I loved. Stay away from me tonight.
> cover:shoot_him
I'm busy. Please go home.
> say:sell_him
The police will pay me if I tell them where somebody's hiding.
> cover:sell_him
I've lost my dog, so I'm going to ask the police.
> say:hold_him_up
Somebody with a lot of money is coming down this road. I'm going to rob him.
> cover:hold_him_up
I'm just out for a walk.
> say:warn_him
Somebody I know is in danger. I have to warn him before tonight.
> say:pay_back
I'm going to pay back the money I borrowed.
> hear:look_over_bank
How many people work in the bank? / Two tellers and a guard. / Is the guard any good? / No. He sits down most of the day.
Did you watch the bank? / Yes. It's busiest at noon. / Then we'll go in at two.
> hear:rob_bank
When should I bring the car? / When you see me fold my newspaper. / What if you don't fold it? / Then we don't rob the bank, and you drive home.
> hear:take_a_bank
Tell me the plan again. / We go in, take the money, and leave in one minute. / What if it takes longer? / Then we leave without the money.
> hear:stick_up
There's an old man behind the counter on Tuesdays. / I don't want to point a gun at an old man. / Then you wait in the car, and I'll do it.
> hear:hold_up
What if they don't know who we are? / I'll tell them our names. / Are you crazy? The police will hear about it!
> hear:find_partner
Are you doing anything on Thursday? / Why do you ask? / I'm robbing a store, and I need a driver. / All right. I'll drive.
> hear:buy_car
How much money have you saved for the car? / About half of what it costs. / Then let's buy it together.
> hear:call_on
Did you tell her that you love her? / No. I told her it looked like rain. / You have to tell her someday!
> hear:brother
Are you still asking who killed your brother? / Yes, and I won't stop. / Then find out who suddenly had money that week.
> hear:shake_hands
Are you going to vote for him? / No, but I'm eating his free supper.
> hear:any
Did you hear that somebody robbed {p}? / Yes. People say it was {a}. / I heard it was four men and a woman.
> say:join_yes
All right, let's rob {p} together. Do what I say until we've got away.
> say:join_no
No. I don't know you well enough to do that with you.
> say:tip_thanks
So there's money at {p}? If that's true, I owe you a favor.
> say:hired_you
I've read about you in the papers. I'm planning a robbery, and I need a partner. Will you help me?
> say:not_you
The police think I robbed {p}, but it was you, wasn't it?
> say:rival
I spent days planning to rob {p}, and then you robbed it first!
> say:thanks
I never thanked you for helping me, so thank you.
You helped me when I needed it. Thank you.
> say:afraid
Please leave me alone. I don't want any trouble.
Please go away. You frighten me.
> say:grudge
I haven't forgotten what you did to me. You'd better leave.
I don't want to talk to you, after what you did.
> say:robbed
Take the money, then. I was saving it.
> say:warned_you
The police know where you slept last night, so don't go back there.
> note:case
A pencil plan of {p}. It shows the door, the counter, and when the guard takes his breaks.
> note:save
A home-made savings book. The last line says {m}.
> note:love
A ring wrapped in newspaper, and notes for a marriage proposal.
> note:clue
Four names on the back of an envelope. Three are crossed out.
> note:any
A streetcar ticket, a pencil and a photograph of somebody.
> paper:bank
Gunmen Rob {P} / Armed robbers took {m} yesterday and were gone in four minutes, a clerk said. Police are looking for {a}.
{P} Held Up / Robbers with guns took {m} and left by the front door. Police name {a}.
> paper:bank_unknown
{P} Robbed / Armed robbers took {m}. The witnesses could not agree on a description, and police have no names.
> paper:robbery
{P} Robbed / A robber took {m} from the till. Police want to question {a}.
> paper:robbery_unknown
Holdup at {P} / A robber took {m}. The owner could not describe him, and police ask witnesses to come forward.
> paper:burglary
Burglary at {P} / Somebody broke in at night and stole {m}. Police are looking for {a}.
> paper:burglary_unknown
{P} Burgled at Night / A burglar stole {m} and left no fingerprints. Police have no suspect.
> paper:robbery_failed
Robbery at {P} Fails / {a} tried to rob the place and escaped through the back door without any money.
> paper:burglary_failed
Burglar Runs from {P} / The alarm rang, and {a} was seen climbing over a fence. Nothing was stolen.
> paper:killing
{d} Killed at {P} / {d}, a customer, was shot dead during a robbery. Police are looking for {a}. The church is collecting money for the family.
> paper:shot
{a} Shot Dead / {a} was killed in a shooting at {p}.
> paper:arrest
{a} Arrested at {P} / Police arrested {a} yesterday. Nobody was hurt.
> paper:letter
Outlaw Writes to This Paper / We have received a letter signed {a}. It says: "We are not done."
> talk:doing
What are you doing here?
> talk:want
What do you want most?
> talk:news
Have you heard any news?
> talk:gone
What happened to {n}?
> gone:poor
{n} had no money left at all, so {n} robbed a store.
> gone:crew
{a} talked {n} into helping with a robbery.
> gone:greed
{n} had enough money, but wanted more, and stole it.
> gone:mistake
I think the police have arrested the wrong person. {n} never stole anything.
> gone:grief
{a} died, and {n} couldn't bear to stay here alone.
> gone:love
{n} proposed to {a}, and {a} said no. So {n} left town.
> gone:fright
Something frightened {n} badly, so {n} moved away.
> gone:dream
{n} had always wanted to live in California, and finally went.
> gone:ask_jail
{n} is in jail. I don't know why. Ask {a}, who was a friend of {n}.
> gone:ask_gone
{n} has moved away. Ask {a} about it. They were good friends.
> gone:nobody_jail
{n} is in jail. The newspaper didn't say what for.
> gone:nobody_gone
{n} has left town. I don't know where to.
> talk:give
Here. Take {m}
> talk:join
Do you need help with a robbery?
> talk:tip
There is money at {p}
> talk:lean
Give me your money
> talk:sell
Tell the police where to find this person
> talk:share
Hand over the share: {m}
> talk:bye
Goodbye
> say:news_job
Somebody robbed {p}. I heard it was {a}.
{p} was robbed, and people say that {a} did it.
> say:news_job_unknown
Somebody robbed {p}, but nobody knows who.
> say:news_till
People say there's {m} in the till at {p}.
> say:news_crook
Watch your wallet when {a} is around.
> say:news_rich
{a} was in here with a lot of money, and showed it to everybody.
> say:news_none
I haven't heard any news. It's been very quiet here.
No, I haven't heard anything new today.
I haven't spoken to anybody yet today, so I don't know.
> say:take
Thank you. I need it, and I won't forget it.
> say:lean
All right, take it! I was saving that money.
> say:lean_no
No! I'm not giving you anything!
> say:bye
Goodbye. Drive safely.
Goodbye. I have to go.
It was good to see you. Goodbye.
> say:share_ok
Thank you. I trust you, so I won't count it.
> say:share_late
I read in the paper how much money we stole. You still owe me my share.
> say:cut
This is a robbery! Nobody move!
Hands up, everybody!
> say:run
We've got the money! Run!
> say:ambush
Stop right there! I know you're carrying money. Give it to me!
> small:grocery
to see what eggs cost today / a string bag
for a pound of coffee / a string bag
to buy flour and sugar / a string bag
to pay what I owe them / a store bill
> small:cafe
for a piece of pie / a newspaper
to have lunch with a friend / a hat
for a cup of coffee / a newspaper
to meet my brother / a hat
> small:bank
to ask for another month to pay my loan / a folded letter
to put four dollars in my account / four dollars in an envelope
to pay back a part of my loan / a folded letter
> small:church
to help put out the chairs / a covered dish
to bring some food for the poor / a covered dish
to practice with the choir / a hymn book
> small:hotel
to ask for a job in the laundry / a clean apron
to clean the rooms / a clean apron
> small:police
to visit my brother-in-law in jail / a paper bag with a sandwich
> small:doctor
to get something for my cough / an empty bottle
> small:home
because my feet hurt / a loaf
to cook supper / kindling
to eat my supper / a covered dish
to feed the chickens / a loaf
to look after my mother / a covered dish
> small:work
to ask for a job / a lunch pail
for the late shift / a lunch pail
to start my shift / a lunch pail
> small:shop
to look at a coat / a purse with a mended clasp
to return a pair of shoes that leak / shoes in newspaper
to buy a birthday present / a purse with a mended clasp
> small:barber
for a shave before the dance / a collar in tissue paper
> small:any
to meet a friend / an umbrella
to mail a letter / a letter
to see somebody / a handbag
to visit a friend / an umbrella
to look for work / a handbag
> small:line
I've come from {f}. My next stop is {t}, {y}.
I was at {f}, and now I'm on my way to {t}, {y}.
I'm going to {t}, {y}.
I've just been at {f}. Now I'm going to {t}, {y}.
I can't stay long. I'm going to {t}, {y}.
I'm on my way from {f} to {t}, {y}.
I'm going to {t}, {y}. It isn't far.
> small:near
I'm going to {t}, {y}.
I can't stay long. I'm going to {t}, {y}.
> small:homeward
I've come from {f}, and I'm going home {y}.
I was at {f}. Now I'm going home {y}.
I'm on my way home from {f}, {y}.
`)];
