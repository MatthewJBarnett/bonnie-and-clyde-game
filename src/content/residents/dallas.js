// Downtown, Deep Ellum, the railyards, Swiss Avenue. Format: _kit.js
import {residents} from './_kit.js';
export default residents(`
marco_bellini|Marco Bellini|man_town|47|m|home:dallas:north|dallas_cafe|kind gossip brave
@ Broad, bald, flour to the elbows, a waxed moustache, apron over a good waistcoat.
~ .92 1.1 Warm Italian-Texan baritone. Always cooking while he talks.
# Came from Italy through Galveston in 1907. Runs the cafe where policemen, criminals and office clerks all eat. He allows no guns at the tables.
* 0-5 home sleep; 5-6 dallas_market shop; 6-15 work cook; 15-16 dallas_barber talk; 16-21 work serve; 21-22 dallas_boxing watch; 22-24 home sleep; 9-12 dallas_barber play sun; 21-23 dallas_jazz listen fri
& moses_tate plays chess with him 60; knuckles_doyle friend 40; lila_fontaine hopelessly in love 75; walt_dunning gives him free breakfast 45; roy_teller has to pay him bribes every month -65; opal_reeves regular 45; bessie_tate buys her peaches 40; alma_reed wants her biscuit recipe 25; ned_ferris goes fishing with him 35
g Sit down. You look hungry. What can I get you?
g Coffee is a nickel, and the soup is fresh today.
w Take the table at the back. There's a second door behind it, if the police come in.
c We are closed. Those people are finishing their food, and then I lock the door.
m The bread needs ten more minutes. The coffee is ready now.
n The kitchen is closed, but I am still washing pots. If you want to talk, take a towel and help me.
r Come in out of the rain. I have hot soup.
h It is too hot to cook today. I have cold soup and cold ham.
x You robbed my cafe. If you were hungry, I would have fed you for nothing.
t I heard what you did, and I am grateful. You eat here for free this week.
k A man was shot in front of my cafe. I washed the sidewalk twice, and I still see the blood.
p Two detectives are sitting by the window. Go through the kitchen and out the back.
q I go to the Blue Lantern every Friday to hear Miss Fontaine sing. I have never told her why.
+ sm_moonshine_drain Nobody knocks inside my cellar wall any more. I hung a curtain over the hole, so I can still use the tunnel.
> harlan_whitlock Mr. Whitlock, the banker, came here once and sent back my soup. He owns the mortgage on half this street.
> roy_teller Captain Teller of the police eats here for free, and I also have to pay him every month. If I don't pay, he closes my cafe.
! robbery dallas_hotel trust:35 | Mr. Whitlock, the banker, keeps a secret room at the Adolphus Annex and pays for it in cash. His money is in the hotel safe. The night clerk told me when he ate here.
! lore overhear:dallas_barber | Marco has written Lila Fontaine a love letter every Friday for three years. He has never sent one. They are all in his flour bin.
? item flowers 1 | Miss Fontaine sings tonight, and I want to give her flowers. Please bring me wild ones. She likes them better than flowers from a shop. | They are beautiful. I will give them to her after the first song.

opal_reeves|Opal Reeves|woman_town|31|f|dallas_hotel|dallas_paper|nosy brave proud secretive
@ Sharp bob, ink on two fingers, a man's wristwatch, a grey suit she can run in.
~ 1.02 1.2 Fast, dry, educated.
# Reporter for the Dallas Dispatch. She was hired to write about weddings and now writes about bribery. She is collecting proof against Captain Teller of the police.
* 0-1 home write; 1-7 home sleep; 7-8 dallas_cafe eat; 8-12 work write; 12-13 dallas_cafe eat; 13-15 dallas_court write; 15-19 work write; 19-22 dallas_jazz listen; 22-24 work write; 10-13 dallas_mansion talk sun
& roy_teller building a file on him -70; walt_dunning gives her information 40; marco_bellini friend 45; lila_fontaine friend 40; amory_sloane knows he is a corrupt judge -30; harlan_whitlock wants to prove he is a thief -55; mabel_dunning lives across the hall 45; adele_winslow has questions about her 30; hazel_quinn trades movie passes for news 30; mags_holloway took a bad photograph of her 20
g I'm Opal Reeves, from the Dispatch. Do you have a story for me?
g You can talk to me. I won't print your name unless you want me to.
w Sit over here, where my editor can't see you. What happened this week?
c I have to finish an article, and you have nothing I can print.
m I'm writing the death notices. Give me ten minutes.
n The paper's already printed for tomorrow, so I have time. What do you know?
o Be quiet a moment, please. This has to be at the printer's by six.
r We sell more papers when it rains, because people use them to cover their heads.
h It's over a hundred degrees in the printing room. Two men fainted.
x You robbed my newspaper. I've been the only reporter in Dallas who was fair to you.
t I left your names out of my article about it. My editor is angry with me.
k I had to write about the man you killed. I made sure I spelled his name right.
p The police have sent out a description of both of you. They got your clothes wrong, so keep wearing those.
q On the first of every month a police captain walks out of the Blue Lantern with an envelope under his coat. I want to know what's in it.
b [1933-04] When we print one of your poems, we sell six thousand more papers. Do you have another one?
+ sm_robbery_express The story about Whitlock's trunk was on the front page. It's the best thing I've written.
> roy_teller Captain Teller owns two houses, and the police pay him ninety dollars a month. Somebody else must be paying him, too.
> harlan_whitlock Mr. Whitlock says his bank is safe. I've seen some of the figures, and I think the money's gone.
! blackmail about:roy_teller trust:40 | Captain Teller collects a bribe from the Blue Lantern on the first of every month. I have fourteen dates, but no photograph. With a photograph I could end his career.
! lore search:dallas_hotel | In her wardrobe: a finished novel about a woman who robs banks. Seven publishers have refused it. The first letter is from 1929, before anybody had heard of Bonnie Parker.
? letter walt_dunning | Sergeant Dunning can't be seen talking to a reporter, so he won't take my calls. Please give him this letter, and nobody else. | He read it? Good. I asked him to help me prove that his captain takes bribes.

walt_dunning|Sgt. Walt Dunning|deputy|52|m|home:dallas:west|dallas_police|lawful honest brave loyal
@ Heavy, grey, tired-eyed, uniform brushed thin, a pocket watch.
~ .85 .85 Slow and level. Never raises his voice.
# Twenty-six years with the Dallas police. He was never promoted, because he won't take bribes. He knew Clyde as a boy in West Dallas.
* 0-6 home sleep; 6-7 dallas_cafe eat; 7-11 dallas walk; 11-12 dallas_market walk; 12-13 dallas_cafe eat; 13-17 work write; 17-18 dallas_boxing watch mon; 17-18 dallas_barber sit; 18-21 home porch; 21-24 home sleep; 17-18 dallas_pawn drink tue; 9-12 west_dallas_church pray sun
& roy_teller his captain, knows he is corrupt -50; opal_reeves gives her information, carefully 30; mabel_dunning sister 85; cumie_barrow has known her sons since they were small 35; sol_adler drinks coffee with him on Tuesdays 40; eli_greer friend 50; marco_bellini breakfast 45; moses_tate trusts what he hears 45; amory_sloane used to respect him 5; frank_hamer has met men like him before 15
g Good morning. Is everything all right?
g I've walked this street for twenty-six years. If you need directions, ask me.
w I know who you are. I'm off duty, so I won't arrest you tonight. Go home.
c Keep your hands where I can see them.
m It's usually quiet at this hour. I'd like it to stay that way.
n It's late to be out. What are you carrying?
o I've spent two hours writing a report about a stolen bicycle. What do you need?
r This rain has soaked right through my cape. You should get indoors.
h People get into fights in this heat. I've stopped three today. Walk in the shade.
x That shop belonged to a poor man. I didn't think you'd rob somebody like that.
t I know it was you who did that. I won't put it in my report, but thank you.
k I had to tell that man's wife he was dead. She had his supper on the table.
p Nine police cars are out looking for you, and I'm driving one of them. I'll drive slowly. Get out of town.
q My captain signs reports about raids the day before they happen. I've been keeping copies.
y I've known you since you were a boy stealing turkeys, Clyde. I should have done more to stop you then.
+ sm_bounty_receipts Captain Teller was going to have me killed, and you stopped him. I slept nine hours last night.
> roy_teller Captain Teller buys a new car every spring. No policeman can afford that on his pay.
> cumie_barrow Mrs. Barrow has had a hard life, and she worries about her boys. When I come to her house she still gives me cornbread.
! lore trust:55 | I arrested Clyde Barrow in 1926, when he was a boy. I could have found him a job with a printer I know. I sent him to the county jail instead, and I'm sorry I did.
! blackmail about:roy_teller overhear:dallas_pawn | Every Tuesday Dunning gives Sol Adler a sealed envelope for the pawnshop safe. Inside are copies of Captain Teller's false reports. He has collected two years of them.
? item cigar 1 | It's my sister Mabel's birthday, and she likes a cigar once a year. She doesn't want anybody to know, so I can't buy it myself. Could you get me one? | Thank you. She'll smoke it on the fire escape tonight.

roy_teller|Capt. Roy Teller|deputy|49|m|home:dallas:east|dallas_police|greedy proud crooked|price=75
@ Handsome but heavy, tailored uniform, cavalry boots, a ring he turns when he lies.
~ .95 1 Smooth and smiling.
# Police captain who sells everything: raids, silence, names and sometimes people. He says he has never stolen anything himself.
* 0-8 home sleep; 8-9 dallas_barber barber; 9-12 work write; 12-14 dallas_hotel eat; 14-18 work talk; 18-19 dallas_boxing watch; 19-23 dallas_speakeasy drink; 23-24 home sleep; 10-12 dallas_mansion talk sun; 9-17 white_rock fish sat
& harlan_whitlock his protector, pays him 45; walt_dunning wants to get rid of him -45; opal_reeves wants her fired -65; amory_sloane plays golf with him 40; tiny_mazur gives him the money from the Lantern 15; knuckles_doyle buys information from him 10; cole_sutter sells him prisoners 35; frank_hamer afraid of him -40; hazel_quinn thinks he charms her 20; ned_ferris keeps his boat there 10
g I'm Captain Teller. If you want something from the police here, it costs money.
g This is a friendly town, if you pay me. What do you need?
w You pay on time, so my men will leave you alone.
c Leave now, before I decide to arrest you.
m Marco gives me my breakfast for free. You should try being a policeman.
n The Blue Lantern is that way. Tell them Captain Teller sent you, so I get my share.
r I don't go out in the rain. I send my sergeants.
h I sent Sergeant Dunning to walk the streets in this heat. He'll learn to do as he's told.
x You did a robbery in my district and you didn't pay me. My share is a quarter.
t That was useful to me. It'll cost you seventy-five dollars next time instead of a hundred.
k Now the newspapers will want to see me working. You've made a lot of trouble for me with that killing.
p There's a reward on both of you, and five hundred men want it. So do I.
q If anybody asks where I was on Saturday, I was fishing at White Rock.
+ sm_bounty_receipts Somebody stole my receipt book. I've told everybody it's a forgery, and I have a judge who'll say the same.
> walt_dunning Sergeant Dunning won't take money, and he watches what I do. I'd like him sent somewhere else.
! lore search:white_rock | Teller says he goes fishing on Saturdays, but he never buys bait. He rows a trunk to the deep end of White Rock Lake and comes back without it. One trunk is still there. It holds police badges, a ledger and a wedding ring.
! robbery white_rock trust:60 | I keep some money in a fishing box, in my boat locker at White Rock. If you ever have to pay me when I'm away, leave it there.

lila_fontaine|Lila Fontaine|woman_town|29|f|dallas_hotel|dallas_jazz|proud kind brave
@ Black, tall, sequins at night and a plain blue coat by day.
~ .95 .9 Low and unhurried. You hear Louisiana in it when she is angry.
# Singer at the Blue Lantern and the jazz hall. Pearl Washington raised her. She may sing at the Adolphus Annex, but the hotel gives her only a maid's room, because she is Black.
* 0-2 work sing; 2-10 home sleep; 10-12 dallas_barber talk; 12-13 dallas_market shop; 13-15 work sing; 15-17 dallas_tailor shop; 17-19 home rest; 19-24 work sing; 11-17 juke_joint eat sun
& pearl_washington raised her 90; moses_tate like an uncle 80; deacon_shaw plays in her band 75; marco_bellini knows he loves her, says nothing 40; opal_reeves friend 45; anton_lindqvist makes her dresses 50; dixie_rowe learned to dance from her 30; bessie_tate Sunday dinners 55; roy_teller can't stand him -80; cecil_monroe lets her in by the front door 60
g I'm Lila Fontaine. I sing here at ten. What can I do for you, honey?
g If you've come for the music, sit near the front. The sound's better.
w I kept table nine for you. It's behind the pillar, so nobody can see you from the door.
c The show's at ten. Until then I'd like to be left alone.
m I sang until three this morning. Please talk quietly.
n Stay for the second show at one. That's when we play what we like.
o Give me the count again, boys. We're starting too slow.
r Hardly anybody comes out in the rain. The house will be half empty tonight.
h I sang two shows in this heat last night, and I nearly fainted.
x Whoever robbed this place, the boss took the money out of the band's pay. Was it you?
t You did me a favour and you never asked for anything back. I won't forget it.
k I knew somebody who worked with the man you killed. I'm singing for him tonight, so please don't stay.
p Get up on the stage with the chorus. The police never look at the back row.
q My song says things about the men who run this place. They come every week, and not one of them has noticed.
b You write poems, don't you? You were listening to my words. Most people only look at the dress.
+ sm_driving_06 After I sang on the radio I got a letter from Havana, Cuba. They want me to sing it again.
+ sm_bounty_blue_cypress People still ask me to sing "Blue Cypress". I won't. I know now what happened to the man who wrote it.
> marco_bellini Marco from the cafe sends me soup every night, with a flower on the tray. He's in love with me, and he's too shy to say it.
> roy_teller Captain Teller's men arrested our saxophone player for loitering. He was on the stage, playing. They wanted money.
! robbery dallas_speakeasy trust:40 | The Blue Lantern counts its money after midnight on Fridays. From one to two there's nobody on the door, because Tiny goes home to see his mother.
! lore overhear:juke_joint | Lila's real name is Lily Washington. She sends half her pay to Pearl, who raised her. Pearl doesn't spend it. She saves it for her in a lard can with LILY painted on it.
? item laudanum 1 | My piano player broke his hand in a fight, and he's in a lot of pain. A doctor would tell the police. Can you find me some laudanum? | Thank you. He can sleep now.

deacon_shaw|Deacon Shaw|man_town|51|m|home:dallas:east|dallas_jazz|kind pious proud
@ Black, thin, bow tie, one gold tooth, wears gloves by day to protect his hands.
~ .8 .8 Deep, slow, church voice.
# Saxophone player at the jazz hall and a real deacon. Plays hymns at dawn and jazz at midnight. Taught half of Deep Ellum to read music.
* 0-2 work sax; 2-9 home sleep; 9-11 home sax; 11-14 dallas_barber play; 14-17 dallas_jazz sax; 17-19 home eat; 19-24 work sax; 8-13 west_dallas_church sax sun
& lila_fontaine plays in her band 80; moses_tate plays dominoes with him 65; eli_greer plays at his Sunday service 60; hazel_quinn taught her piano 55; sol_adler pawns his horn there every spring 40; roy_teller his men arrested him -45; lonnie_tate godson 50
g Good day, brother, sister. Mind that case, please. My horn's in it.
g I play at the church in the morning and at the jazz hall at night. Come to either one.
w Sit down by me. I'll play you something I wrote myself.
c I forgive you, because I have to. I still don't want you near me.
m I practise hymns at this hour. The jazz can wait until tonight.
n We start at midnight. It's a dollar for the table.
o Let me finish this tune, and then we can talk.
r Wet weather's bad for my horn. The pads swell up and the notes come out wrong.
h The reed keeps drying out in this heat. I have to wet it after every tune.
x The Bible says "Thou shalt not steal." I'd like you to give that money back.
t I say a prayer for both of you every night, because of what you did.
k I'm playing at that man's funeral on Thursday. I hope I won't have to play at another one.
p Get behind the bass drum and keep down. The police never look there.
q I'm not proud of everything I did when I was young. Moses knows about it. I'd rather not say.
+ sm_driving_06 The police had to let me go and give me back my horn. I went out and played on the courthouse steps for an hour.
> hazel_quinn Miss Quinn played piano for the silent films. When the talking pictures came, she lost that job. Now she sells the tickets.
> lila_fontaine Miss Fontaine's the best singer I've ever played with. She ought to be on the radio.
! lore trust:40 | In 1922 I was hungry, so I sold a song I'd written for nine dollars. It became famous, and another man's name is on it.
? money 11 | Sol Adler has my horn in his pawnshop, and I have to play at a funeral on Thursday. Can you lend me eleven dollars to get it back? | Thank you. I got the horn, and I played for him.

moses_tate|Moses Tate|man_town|58|m|home:dallas:east|dallas_barber|kind gossip loyal pious
@ Black, silver-haired, immaculate white jacket, spectacles low on the nose, a very steady hand.
~ .82 .85 Soft, amused, careful with names.
# Barber in Deep Ellum for twenty-six years. He owns his shop. His customers tell him everything, and he is careful whom he repeats it to.
* 0-6 home sleep; 6-7 home pray; 7-12 work barber; 12-13 dallas_market eat; 13-18 work barber; 18-20 home porch; 20-22 dallas_jazz listen; 22-24 home sleep; 8-13 west_dallas_church pray sun; 13-18 sharecropper_row eat sun; 7-18 work barber sat
& bessie_tate wife 95; lonnie_tate nephew, always in debt 60; calvin_tate nephew 65; lila_fontaine like an uncle to her 80; sol_adler has played chess with him for twelve years 65; marco_bellini friend 55; deacon_shaw plays dominoes with him 65; isaiah_booker cousin by marriage 60; pearl_washington nearly married her in 1899 45; knuckles_doyle hears about his business 10; walt_dunning shaves him, respects him 45; roy_teller shaves him, tells him nothing -55
g Take a seat. Do you want a haircut or a shave?
g Everybody in Dallas talks in this chair. If you want to know something, ask me.
w Sit in the back chair. Nobody can see you there from the window.
c I'm full today, and tomorrow, too. You'll have to find another barber.
m You're my first customer. You look as if you didn't sleep.
n The shop's closed, but come in if you're in trouble.
o Hold still, please. This razor is sharp.
r Nobody wants a haircut today. They come in to get warm and wait for the rain to stop.
h Lie back. I've got a cold towel with ice in it for your face.
x Somebody broke into my shop. There was only six dollars in the till, and I needed it for the rent.
t I heard what you did. I've told people it was somebody else, so the police won't look for you.
k I shaved that man every Tuesday, and now he's dead. Please leave my shop.
p The police were just here, asking for you. I told them I hadn't seen you. Go out through the back.
q I tell customers that the third chair is broken. It isn't. I just don't want anybody to look under it.
+ sm_bounty_the_count You got my brother Reuben to our mother's side and back to the prison before the count, so nobody was punished. You'll never pay for a haircut here.
+ sm_moonshine_table My nephew Lonnie gambled away my shop, and you got it back for me. He's sweeping the floor now, to pay me.
> roy_teller Captain Teller talks a lot while I shave him. He says he's going to buy a third house.
> sol_adler Sol Adler cheats at chess. He moves the pieces when he thinks I'm not looking, but I can see him in the window.
> pearl_washington I nearly married Pearl Washington in 1899, before I met Bessie. Bessie still gets angry about it.
! robbery dallas_bank trust:40 | A man from the Merchants Bank told me something while I shaved him. The armoured car comes on Mondays, and the vault stays open for an hour while they count the money.
! lore search:dallas_barber | Under the third chair: a list of twenty-nine names with train times. For eleven years Moses has helped people get out of town before a lynch mob or a false arrest could reach them. All of them got away.
? money 12 | I have to pay the bank twelve dollars by Friday, or I lose my shop. I don't want to ask my friend Sol, because he can't afford it. Can you help me? | Thank you. I can keep the shop open another month. You can always hide here.

bessie_tate|Bessie Tate|woman_town|54|f|home:dallas:east|dallas_market|kind pious gossip proud
@ Black, round and quick, straw hat with peach blossom, sleeves rolled, a cash box under her stool.
~ 1.05 1.1 Loud market voice. Whispers when it matters.
# Moses Tate's wife. Sells peaches and eggs at the farmers' market, and knows which families can no longer pay for food.
* 0-4 home sleep; 4-5 sharecropper_row load; 5-13 work sell; 13-14 dallas_barber eat; 14-17 home sew; 17-18 home cook; 18-21 home porch; 21-24 home sleep; 8-13 west_dallas_church sing sun; 13-18 sharecropper_row cook sun
& moses_tate husband 95; lonnie_tate nephew, she feeds him 45; lila_fontaine Sunday dinners 60; alma_reed her friend, the Whitlocks' cook 65; cumie_barrow buys eggs from her 45; marco_bellini haggles over peaches 40; mae_caldwell buys her okra 55; pearl_washington jealous of her since 1899 -15; gus_halloran sells her the damaged crates cheaply 25
g The peaches are fresh this morning. They're a nickel for three.
g Please don't squeeze the peaches unless you're buying them.
w I kept some good ones for you, under the cloth. They're free, but don't show anybody.
c I'm sold out. Those are for another customer.
m You're up early. Have you had any breakfast? Take an egg.
n Come in quietly. Moses is asleep, and he has to work tomorrow.
r Help me pull that cover over the eggs, please, before they get wet.
h Fruit goes bad in two hours in this heat, so I'm selling it at half price.
d This dust gets into everything. I'll have to wash every egg.
x Somebody stole the market women's cash boxes. Eleven of us lost a week's money. I hope it wasn't you.
t You helped my Moses. You can come to our house for dinner any Sunday.
k I heard what you did. I won't sell you anything today.
p Get down behind the melons and stay there. I'll tell the police you ran to the station.
q Alma Reed bought forty lemons for the Whitlocks this morning, so they must be giving a big party. The whole house will be busy.
> constance_whitlock Mrs. Whitlock, the banker's wife, sold me a silver spoon at the market. I think they've run out of money.
> alma_reed My friend Alma has cooked for the Whitlocks for nine years, and they haven't paid her for nine weeks.
! lore trust:35 | My husband helps people who have to get out of town fast, before a mob gets them. He keeps their names under a chair in his shop. He thinks I don't know, but I pack the sandwiches.
? item rope 1 | The cover over my stall blew down, and the sun is spoiling the fruit. Could you get me a long piece of rope? | That'll hold it. Thank you. Take two peaches.

lonnie_tate|Lonnie Tate|worker|22|m|home:dallas:east|dallas_barber|poor coward kind talkative
@ Black, skinny, a loud tie, nervous.
~ 1.12 1.25 Talks too fast. Hums when he is frightened.
# Moses Tate's nephew. He has tried barber college, the mine and gambling, and he is in debt. In love with Hazel Quinn, who sells tickets at the Palace.
* 0-1 dallas_speakeasy play; 1-9 home sleep; 9-12 work sweep; 12-13 dallas_market eat; 13-18 work sweep; 18-20 dallas_jazz sing; 20-24 dallas_speakeasy play; 9-13 west_dallas_church sing sun; 22-24 home sleep sun
& moses_tate uncle, strict with him 65; bessie_tate aunt, feeds him 80; calvin_tate cousin 40; hazel_quinn in love with her, hasn't told her 85; deacon_shaw godfather 50; stan_kowalski worked one shift with him in the mine 45; tiny_mazur owes him four dollars -10; knuckles_doyle owes him much more -40; dixie_rowe writes to her 25
g Did Mr. Doyle send you? If he did, tell him I'll pay on Friday.
g You don't have five dollars I could borrow, do you?
w If you need somebody to hold a door or drive a car, ask me. I need the money.
c I can't talk now. My uncle will be angry if I stop working.
m I didn't get to bed until four, and Uncle Moses had me up at six.
n I shouldn't be out this late. This is when I always lose my money.
o Uncle Moses makes me sweep the shop to pay back what I owe him.
r Somebody at the card game won my hat, so I'm getting wet.
h I worked in a mine once. I hated it, but at least it was cool.
x Everybody thinks I robbed the shop, because I owe money. It wasn't me this time!
t You helped me when I was in trouble, and you didn't have to. Thank you.
k I heard you killed somebody. I don't want to stand near you.
p Go out through the back. If the police ask me, I'll say I didn't see you.
q I go to the Palace every Tuesday. I don't care about the film. I go because of who sells the tickets.
+ sm_moonshine_table I lost my uncle's shop in a card game. You got it back, and now I have to sweep it for a year.
> hazel_quinn Hazel Quinn sells the tickets at the Palace. I've been there forty-one times, and I've kept every ticket.
> knuckles_doyle Don't borrow money from Knuckles Doyle. I borrowed ten dollars, and now I owe him thirty.
! lore search:dallas_barber | In his jacket: forty-one torn tickets from the Palace, each with a note about Hazel Quinn. "Tuesday, green dress." "Tuesday, she laughed."
? letter hazel_quinn | Could you give this letter to Hazel Quinn at the Palace? I wrote that I love her. If she laughs, tell her it's from my cousin Calvin. | She didn't laugh? Then I'll go and talk to her on Tuesday.

sol_adler|Sol Adler|man_town|55|m|home:dallas:east|dallas_pawn|greedy nosy proud secretive
@ Small, stooped, a loupe on a ribbon, sleeve garters, a black armband for his wife.
~ .98 .95 Dry Yiddish-Texan voice. Pretends to be harder than he is.
# Pawnbroker in Deep Ellum, and he also buys stolen goods. His wife died six years ago. When poor women pawn their wedding rings, he often gives them back for nothing.
* 0-7 home sleep; 7-8 home pray; 8-12 work write; 12-13 dallas_cafe eat; 13-19 work write; 19-21 dallas_barber play; 21-24 home read; 8-19 home read sat; 13-16 white_rock sit sun
& moses_tate plays chess with him 70; walt_dunning drinks coffee with him on Tuesdays 40; knuckles_doyle a customer he doesn't like 5; tully_banks sells him parts and radios 25; septimus_clore thinks he is a swindler -45; deacon_shaw looks after his horn 45; constance_whitlock pawns her silver by the back door 20; ruby_lamar an old customer 35; cecil_monroe looks after his winter coat 30
g This is a pawnshop. Do you want to sell something or borrow money on it?
g If it's stolen, don't tell me. I will still give you a price.
w For you I pay more than for the others. Put it on the counter.
c I'm not buying anything from you. Please go.
m Every morning people come in to pawn their things, so that they can eat. I'd rather sell you something.
n I'm closed. If it's urgent, go to the back door and knock once.
o Sit down. I'm weighing a gold brooch, and then I'm free.
r I have umbrellas, thirty cents each.
h Fur coats are half price today. In December you'll pay double.
x You robbed me? I buy your stolen goods! Who will buy them now?
t That was kind of you. My wife would have liked you.
k That watch belonged to the man you killed. I won't buy it. Take it off my counter.
p Sergeant Dunning is in my shop, drinking coffee. Come back in half an hour, or go out through the coal chute.
q That ring in the case belonged to my wife. The tag says forty dollars, but I never sell it.
+ sm_robbery_paste The pearls we found in Joplin were glass. My wife's real pearls are with Mr. Whitlock, the banker.
> septimus_clore Septimus Clore, the jeweller in Joplin, sells glass and calls it pearls. He also has himself robbed, for the insurance.
> constance_whitlock Mrs. Whitlock, the banker's wife, sells me her silver. She comes in by the alley and wears a veil, so that nobody knows.
! robbery joplin_jeweler trust:35 | Neosho Jewelers in Joplin has a new load of stones, insured for twice what they are worth. The owner won't be sorry if you rob him.
! lore search:dallas_pawn | The second ledger lists the wedding rings he has taken in. Next to forty-four of them he has written in red: "Returned. Told her she had already paid."
? item pocket_watch 1 | A boy is coming on Saturday for his dead father's watch, and I sold it by mistake. Can you bring me another pocket watch? I don't want to tell him. | He said it sounded different, but he was happy. Thank you.
+ sm_robbery_coat Mr. Whitlock has my wife's pearls with him, and he plans to leave town. I will find out which train he takes.

harlan_whitlock|Harlan Whitlock|banker|61|m|dallas_mansion|dallas_bank|greedy proud lawful|wealth=1
@ Tall, silver-haired, morning coat, a walking stick with a gold knob.
~ .8 .8 Deep and formal. No short forms.
# President of the Merchants Bank. His bank owns most of the farm mortgages around Boise City. He has been stealing the depositors' money, and his wife does not know it.
* 0-7 home sleep; 7-8 home eat; 8-9 home read; 9-12 work write; 12-14 dallas_hotel eat; 14-16 work write; 16-18 dallas_court talk; 18-20 home eat; 20-24 home drink; 9-12 dallas_court talk sat; 10-12 home read sun; 9-11 dallas_tailor shop wed
& constance_whitlock wife, they hardly speak 15; roy_teller pays him for protection 25; silas_crane collects the farm debts for him 20; amory_sloane owns his mortgage and so his rulings 45; alma_reed has never learned her surname 5; opal_reeves complains about her to her editor -50; anton_lindqvist owes him for three suits 15; royce_caldwell lent him the money for the cotton gin 30; auguste_lemoine does business with his bank 25; jack_rusk refused him a loan -20; frank_hamer has invited him to dinner 35
g I am Harlan Whitlock. I own this bank. Do you have an appointment?
g If you want to talk about your account, go to the window like everybody else.
w You are welcome in my house. I like people who understand money.
c Guard! Take these people out of here!
m I read the financial news at this hour. Please do not disturb me.
n You are on my land. Leave, or I will call the police.
o Your money is perfectly safe in my bank, madam.
r My gardener will be pleased about the rain. I have no other opinion of it.
h They tell me the heat is killing the crops in Oklahoma. The farmers must pay me all the same.
d That dust is from Oklahoma. My bank owns some of those farms.
x That was the depositors' money! Now I shall have to tell them.
t I do not like to owe anybody. Tell me what you want for it.
k This is what happens when the police are too soft on criminals.
p The bankers offer five thousand dollars for you, dead or alive. I proposed it myself.
q I tell my wife that I dine at the Adolphus Annex. In fact I have a room there, and she must not find out what I keep in it.
+ sm_robbery_express I have nothing to say about the trunk. I was travelling to visit my sister.
> silas_crane Mr. Crane collects the farmers' debts for me in Boise City. He is very good at it, and nobody likes him.
> jack_rusk Mr. Rusk wanted forty thousand dollars from me to drill for oil. I refused. I do not believe that there is any oil.
! blackmail about:harlan_whitlock search:dallas_hotel | Room 412 at the Annex: a cot, two packed suitcases and nine years of the bank's real accounts. They show that Whitlock has been stealing the depositors' money.
! robbery dallas_mansion trust:70 | I would never keep my own valuables in a bank. They are in a safe in my study, behind the painting of the cows.

constance_whitlock|Constance Whitlock|woman_town|44|f|dallas_mansion|dallas_mansion|proud nosy secretive|wealth=1
@ Fair, exact, pearls that may be paste, gloves at all hours, the straightest back in Texas.
~ 1.08 .9 Finishing-school vowels laid over a Waco childhood.
# Was Connie Tubbs of Waco until she was twenty. Has worked out precisely how much money is left, and is quietly turning the silver into cash.
* 0-9 home sleep; 9-10 home eat; 10-12 home write; 12-13 dallas_hotel eat; 13-15 dallas_tailor shop; 15-18 home read; 15-16 dallas_pawn sell thu; 18-20 home eat; 20-22 home play; 22-24 home sleep; 14-17 dallas_theatre watch wed; 10-12 west_dallas_church sit sun
& harlan_whitlock husband 10; alma_reed owes her nine weeks' wages 50; wiley_tubbs brother, has not seen him in 25 years 40; sol_adler buys her silver 25; lila_fontaine engages her for parties 25; anton_lindqvist turns last year's gowns 40; irene_voss sits on her hospital board 30; mabel_dunning suspects she counts too 15
g Deliveries are at the side. Oh. You are not a delivery.
g Do sit. That one is only for looking at.
w I find I would rather talk to you than anybody I have invited.
c You have mistaken this for a public street.
m I do the accounts before he comes down. Somebody ought to.
n I heard the third stair. Everybody forgets the third stair.
r How it does come down. One thinks of people with less roof.
h Alma has frozen the soup. We are calling it French.
x You took the wrong candlesticks. I say that as a friend. The good ones went in March.
t That was kind. I had forgotten there was a way to do it without a committee.
k I knew his mother slightly. I shall have to write. What does one write?
p They have asked us to keep the dogs loose. The dogs like you, I notice.
q I go to the little chapel across the river, some Sundays. For the music. There is a man in the fourth pew I do not speak to.
> harlan_whitlock My husband says we are perfectly sound. He says it to the shaving mirror.
> wiley_tubbs There is a workman, across the river. Tubbs, I think. Has anybody seen to his coat?
! lore overhear:west_dallas_church | Wiley Tubbs who hauls cement in West Dallas is Constance Whitlock's brother. She puts ten dollars in the plate on the Sundays he looks thin.
! blackmail about:constance_whitlock trust:45 | I have sold thirty-one pieces of this house and replaced them in plate. When he runs, and he will run, I intend to have the servants paid. I should be obliged if you did not steal the last of it.
? letter wiley_tubbs | There is a man at the cement works. He must not know who it is from. He will know. Give it to him regardless. | Did he... no. Do not tell me what he said. Was he wearing a coat?
+ sm_robbery_express I left by the front door, in the middle of the afternoon. I had always wondered what it was like.
^ sm_robbery_express | home:west_dallas:south | west_dallas_church | 0-7 home sleep; 7-9 home cook; 9-12 work write; 12-13 west_dallas_store eat; 13-16 work talk; 16-18 home porch; 18-19 home eat; 19-22 home read; 22-24 home sleep; 10-12 work sing sun

alma_reed|Alma Reed|woman_town|46|f|dallas_mansion|dallas_mansion|loyal kind proud secretive
@ Black, tall, starched grey uniform, burn scars on both forearms like bracelets, reading glasses hidden in the apron.
~ .9 .95 Two voices: a flat one for upstairs and a real one for the kitchen.
# Cook on Swiss Avenue nine years. Her biscuits have changed votes. Feeds the alley behind the mansion out of the front dining room's leftovers and calls it waste.
* 0-5 home sleep; 5-6 home pray; 6-9 work cook; 9-10 dallas_market shop; 10-14 work cook; 14-15 home write; 15-20 work cook; 20-21 home wash; 21-22 home read; 22-24 home sleep; 9-15 west_dallas_church sing sun; 14-18 dallas_barber talk thu
& constance_whitlock pities her, will not say it 40; harlan_whitlock cooks for him, that is all -25; bessie_tate best friend 75; marco_bellini he wants the biscuit recipe 35; moses_tate thinks well of him 60; ida_moon leaves her the kitchen door 45; mae_caldwell cousin 60; eli_greer sings alto for him 55
g Kitchen door is round the side. It's the better door.
g You smell like a road. Stand by the stove, not on it.
w There's a plate under the bowl. You never saw the bowl.
c Family is not at home. Neither am I.
m Four dozen biscuits and not a thank you. I say it to myself, out loud.
n Whoever that is on my back step, I have a skillet and I am a Methodist.
o Talk while I roll. Don't lean on that, it's rising.
r Leave the shoes. I just did that floor and I will know.
h Ninety-eight outside and I am roasting a goose for two people. One of them is on a diet.
x You came in through my kitchen and took their spoons. And who do you think they'll look at first?
t They would have searched my room for that. You know that? You thought of that. Well.
k Nobody up there will say his name at table. I'll say it down here.
p Pantry. The deep one. If they come, I will drop a tray.
q I write everything down, what they waste. Nine years of it. Someday somebody might like to read that.
> harlan_whitlock He counts the sugar. A man with eleven bathrooms counts the sugar.
> constance_whitlock Missus eats standing up, out of the pan, at midnight. She thinks I think it's mice.
! lore search:dallas_mansion | Under her mattress, nine notebooks: every dinner thrown away on Swiss Avenue, dated, next to the length of the breadline that day. Opal Reeves would give an arm for them.
! robbery dallas_mansion trust:45 | New Year's he gives a ball. The whole house is in the front rooms, and the study key lives in the blue ginger jar, and I will be busy with a sauce.
? item bandage 2 | There's a woman sleeps in the alley with a burned hand, and if I take gauze from this house they'll count it. | She has five fingers yet. I told her it was from the Whitlocks. She laughed till she coughed.

irene_voss|Dr. Irene Voss|doctor|38|f|home:dallas:north|dallas_hospital|kind brave proud stubborn|heals
@ Cropped dark hair, white coat with a torn pocket, sleeves always up, the walk of somebody three patients behind.
~ 1 1.15 Clipped, exact, gallows humour.
# Only woman on Parkland's surgical staff. Does four extra hours a night at the river camps on carbolic and temper.
* 0-5 home sleep; 5-6 home read; 6-12 work heal; 12-13 work eat; 13-18 work heal; 18-19 dallas_cafe eat; 19-22 hoover_camp heal; 22-24 home sleep; 8-14 wd_camp heal sat; 9-12 home sleep sun; 13-18 sharecropper_row heal sun
& june_hadley trained her 75; hollis_finch swaps cases by telephone 40; ida_moon trusts her to hold a lamp 50; harlan_whitlock begs his board for money -30; constance_whitlock gets the money anyway 35; mick_dolan fights him about the dust -55; lou_holloway stitched a hand no brush ever cut 30; mags_holloway set her collarbone, twice 45; knuckles_doyle sews up his mistakes 10; birdie_malone old patient 25
g If you are not bleeding, walk with me while I talk.
g What did you do to it? And what did you do to it after that?
w I keep a bag by the back door. For emergencies like you.
c I treat everyone. I don't have to like it. Sit.
m I have been up since yesterday. Say it in short words.
n Lower your voice, there are forty people pretending to sleep.
o Hold this. Tighter. If you faint, faint that way.
r Damp brings the coughs in. By Thursday I will be out of beds and by Friday out of floor.
h Salt and water, in the shade. I say it four hundred times a day. Nobody writes it on a tonic bottle, so nobody believes it.
d Wet cloth over your mouth. I have seen what it does to a lung. I have held one.
x You robbed the hospital. I have nothing to say to you that my hands would not say better.
t The ward has gauze and nobody will tell me how. I have decided not to be a detective.
k I had him for forty minutes. He asked if it was serious. You did very neat work.
p Ward three, end bed, sheet over your head. If anyone lifts it, be contagious.
q I had a letter from June, in the dust. She says she's fine, four times. I taught her to count better than that.
+ sm_moonshine_jake Two of the nine can feel their feet. Two. I went into the supply closet and danced.
> mick_dolan Dolan says cement dust is good for the chest. He says it between coughs.
> hollis_finch Finch treats half the outlaws in Missouri and sends me the ones he's ashamed of.
! lore trust:45 | I signed a death certificate for a man who isn't dead. A miner. The company was going to send him back down. He's got a chicken farm now. That's one crime. There have been nine others.
? item bandage 3 | The county cut my supply order in half. Three packs of gauze would get the river camp through the week. | Three. You can count. That puts you ahead of the county.

knuckles_doyle|Knuckles Doyle|gangster|50|m|dallas_boxing|dallas_boxing|brave greedy loyal crooked
@ Broken nose twice each way, cauliflower ears, cardigan, a towel round his neck like a priest's stole.
~ .75 1 Gravel, Irish at the edges, rhymes when pleased.
# Lost to a contender in 1911 and has been collecting on it since. Takes bets, lends money, trains kids for nothing. Will sell you out only once, and tells you the price first.
* 0-7 home sleep; 7-8 work eat; 8-13 work train; 13-14 dallas_cafe eat; 14-19 work train; 19-20 dallas_speakeasy talk; 20-24 dallas_speakeasy drink; 9-11 home sleep sun; 13-18 kansas_racetrack watch sat
& marco_bellini friend 45; tiny_mazur trained him 40; lonnie_tate holds his paper -5; roy_teller sells him names, washes his hands after 5; mags_holloway bets against her, admires her 30; roscoe_finn splits the gate 30; sol_adler hocks trophies 15; hazel_quinn niece 70; irene_voss calls her Doc, takes his hat off 45
g Left hand up. Always. Even in conversation.
g You want odds or you want advice?
w Kid, I'd put my own money on you. I'd hedge it, but I'd put it.
c You owe me, or I owe you. Either way stay out of arm's reach.
m Road work. You see that? That's a kid running because nobody's chasing him.
n This is when I do the books. The books lose.
o Bag hits back today. Watch him. No, watch his feet, his face is no use to anyone.
r My nose knows rain a day ahead. Which day, it's vague about.
h Sweat it out! That's not heat, that's Saturday night leaving!
x You knocked over my gym. My gym! There's nothing here but a bucket and my good name!
t All right. That's one I owe. I write those down in the small book.
k I've seen men die in a ring and there was a bell for it. That was no bout.
p There's a drain out back a fella could walk upright. I'd hold my nose and go.
q Trophy case, second shelf, the big one. Funny thing, I never won that.
+ sm_driving_04 That Saturday cost me, one way or another. I'm not discussing saws.
> tiny_mazur Tiny could've been champion of Texas, only his mother asked him to stop.
> hazel_quinn My sister's girl has hands on her. Ten fingers, all trained. And they gave the job to a loudspeaker.
! robbery dallas_armory trust:35 | Two of the Guard boys box here Tuesdays and Thursdays. While they're getting hit, one old man has the armory keys, and he's asleep by eight.
! lore search:dallas_boxing | Inside the big trophy, a notebook: every boy he ever paid to lose, what the fight did to him, and what Doyle has mailed his people each Christmas since. The last page is headed MINE.
? letter hazel_quinn | Tell my niece she's won another raffle. Nine dollars. If she asks what raffle, it was hogs. No. It was a church. Say it was a church with hogs. | "Nobody wins that many raffles," she says? Smart kid. Kid that smart ought to have a piano.

gus_halloran|Gus Halloran|worker|44|m|home:dallas:south|dallas_station|poor gossip kind
@ Barrel chest, porter's cap, one shoulder lower than the other, a harmonica in the bib pocket.
~ .9 1 Easy yard-hand's drawl, train times instead of clock times.
# Loads freight at Union Terminal and looks at the sky while the hobos climb down. Eleven years without a day off sick; two of them sick.
* 0-4.5 home sleep; 4.5-5 home eat; 5-9 work load; 9-9.5 work eat; 9.5-13 work load; 13-14 dallas_cafe eat; 14-17 work load; 17-18 dallas_market shop; 18-21 home porch; 21-24 home sleep; 10-15 white_rock fish sun
& cecil_monroe brother-in-law 50; cap_purdy lets him off the freights 55; josie_kemp friends by telegraph 45; bessie_tate bruised crates 30; ned_ferris fishing 40; jeb_moon chases him off, politely -5; otto_brandt drinks with him 35; stan_kowalski union man 40
g Watch the trolley. It don't watch you.
g You just missed the 9:15. Or you're real early for the next one.
w Third freight on the left. The door sticks but it don't lock.
c Platform's for passengers.
m Five o'clock and I'm carrying other folks' trunks to places I never been.
n Night freight's the honest one. Nobody waves at it.
o Mind your back! Piano! It's always a piano!
r Wet crates weigh double and pay the same.
h Rails are so hot they've got a kink in them. Ten mile an hour till sundown.
d Train come in from Oklahoma looking like somebody dug it up.
x They docked the whole crew for that. Forty cents a man. I ain't saying you, I'm saying forty cents.
t The boys passed a hat to say thanks. Then somebody took the hat. But they meant it.
k Man bled on my platform. I put sand down. I walk round it.
p Railroad bulls at both ends. Go through the mail shed, and carry something. Nobody stops a man who's carrying.
q You want to know what a town's worth, look at what it ships in the night.
> cap_purdy Cap was conductor on the Limited, once. He still checks his watch when she goes by.
> cecil_monroe Cecil opens doors for a living. I told him, I do that too, only mine are full of hogs.
! robbery dallas_station trust:30 | Company moves the freight cash on the night train now. It sits in the depot strongbox till the ten o'clock, and the box is older than I am.
? item coffee 1 | I've been on since five and the canteen shut. A coffee. I'd give you a nickel, only I'm hoping you won't take it. | That's the stuff. Listen: trunks with new locks and old corners. That's all I'll say.

anton_lindqvist|Anton Lindqvist|man_town|63|m|home:dallas:east|dallas_tailor|proud secretive honest
@ Pin-thin, tape measure as a necktie, white eyebrows, three-piece suit in ninety-degree heat.
~ 1.02 .85 Swedish lilt, precise, wounded by lapels.
# Cuts suits for judges and for the men they sentence, and never mentions one to the other. Can tell your trade, your sins and which shoulder the holster hangs on.
* 0-6 home sleep; 6-7 home eat; 7-12 work sew; 12-13 work eat; 13-18 work sew; 18-19 dallas_hotel drink; 19-23 home sew; 23-24 home sleep; 10-13 white_rock sit sun; 19-23 dallas_jazz listen sat
& lila_fontaine finest shoulders in Texas 65; constance_whitlock turns her gowns in secret 45; harlan_whitlock three suits behind -10; amory_sloane let out his robe twice 10; axel_larsen brother, not speaking since 1909 -30; cecil_monroe made his coat 40; mabel_dunning buttons and gossip 45
g Stand. Turn. Ah. Who did this to you?
g You are a thirty-eight pretending to be a forty.
w For you I have put in a pocket. You did not ask. You will find it.
c I am fully engaged until autumn. Which autumn, I have not decided.
m The light is good until ten. After that one is only guessing.
n At night I do the black work. People die without giving any notice.
o Do not breathe. You may breathe on Thursday.
r You have let good wool get wet. It is not laughing, so why are you?
h Linen, sir. We are not in Stockholm. I look out of the window every day to be sure.
x Eleven bolts of worsted, and a dummy. What does a person want with the dummy?
t I have taken in the waist and I have not written it down.
k He was to collect it Friday. It fits him still. That is what is so terrible.
p The police described your suit. I was ashamed. They said "brown".
q My brother is a lumberman. I do not have a brother. Both are true.
y Yes, yes, the shotgun must hang inside. I have done this before. You dress to which side?
> harlan_whitlock A man who will not pay his tailor is about to leave town. It is never wrong.
> axel_larsen In the piney woods there is a man who wears my father's watch and has not written one word.
! lore overhear:dallas_hotel | The Lindqvist brothers, Anton and Axel, both loved a girl named Signe, in 1909. She married a dentist. They have not spoken since, and each still thinks the other one told her.
? letter axel_larsen | To the lumber mill. He will say he cannot read. He can read. I taught him. | He read it? Standing? ...He has kept my spelling mistakes from 1890, he says. That is Axel. That is him exactly.

mabel_dunning|Mabel Dunning|woman_town|55|f|dallas_hotel|dallas_hotel|nosy lawful brave loyal
@ Stout, cardigan, headset marks in her grey hair, knitting always at the elbow, a shotgun case that says UMBRELLA.
~ .98 1.05 Switchboard sing-song with iron underneath.
# Night operator at the Adolphus Annex and Walt Dunning's older sister. Has knitted scarves for four witnesses, a bookkeeper and a very cold bootlegger.
* 0-6 work talk; 6-7 dallas_cafe eat; 7-14 home sleep; 14-17 home sew; 17-18 dallas_market shop; 18-22 home sew; 22-24 work talk; 9-12 west_dallas_church pray sun
& walt_dunning brother 90; opal_reeves across the hall 50; josie_kemp line-mates, 300 miles apart 60; cecil_monroe night shift 50; anton_lindqvist buttons 45; harlan_whitlock listens to him lie -40; roy_teller hung up on him twice -60; effie_maddox pen friends 45
g Number, please. Force of habit. Hello.
g Hold this wool. No, with both hands. There, now you can't get into trouble.
w Sit where I can see the door, dear. You're good company and a terrible liar.
c I shall count my stitches until you have gone.
m I'm going to bed. If the building burns down, let it.
n The whole city talks between two and three. Nobody says anything true before two.
r Lines crackle in the rain. You'd think they were frying bacon at the exchange.
h I am knitting a muffler. I refuse to be told what season it is.
x They robbed the hotel while I was on the board. Four hundred calls about it. I have opinions about your timing.
t Walter told me. He didn't say it was you. He said "somebody", in that voice.
k I put the call through to his wife. I had to say "go ahead, please".
p Every line to headquarters is lit up, dear, and they're all saying your name. Service stairs.
q Room 412 orders one supper and rings nobody. In my experience a man alone in a hotel rings somebody.
> roy_teller The captain rings the prison farm on Fridays, and they don't talk about prisoners. They talk about prices.
> walt_dunning Walter was offered a house once, to look the other way. He came home and polished his badge until two in the morning.
! blackmail about:cole_sutter overhear:dallas_hotel | Fridays at ten Captain Teller rings Warden Sutter. So many men, so many dollars a head. Mabel has it in shorthand, inside a pattern for a bed jacket.
? item cigarettes 1 | I am out of wool and out of patience. A packet of cigarettes for the night porter, and he'll lend me his key to the linen room. Don't ask. | Eleven yards of hotel blanket. It'll unravel beautifully.

cecil_monroe|Cecil Monroe|man_town|48|m|home:dallas:south|dallas_hotel|proud loyal secretive kind
@ Black, magnificent, burgundy greatcoat with brass buttons, white gloves, six foot three before the hat.
~ .78 .85 Cathedral bass, formal to everybody, a different meaning in every "sir".
# Head doorman at the Annex for nineteen years. Holds the door of a building he may not eat in, and has learned who comes out of it with whom.
* 0-6 home sleep; 6-7 home eat; 7-12 work guard; 12-13 dallas_barber talk; 13-19 work guard; 19-20 dallas_jazz listen; 20-22 home read; 22-24 home sleep; 8-13 west_dallas_church pray sun; 14-17 home write sun
& gus_halloran brother-in-law 50; lila_fontaine holds the front door for her 70; mabel_dunning night shift 50; moses_tate Tuesday chair 60; sol_adler keeps his winter coat 30; harlan_whitlock nineteen years, never a name 5; roy_teller holds the door, not his breath -50; isaiah_booker sends the Row his newspapers 50
g Good day. Mind the step, it is new and it is proud.
g Will you be dining, or merely entering?
w The side door is unlocked at six. I could not say why. It does it every evening.
c The hotel is full, sir. It has just filled.
m The brass before breakfast. If a thing has your face in it, you keep it clean.
n All sorts come out after dark. In, they are husbands.
o Taxi? No. No, sir, I believe you prefer to leave more quickly than that.
r I have one umbrella and forty guests. It is a study in character.
h This coat weighs nineteen pounds. I have never once been seen to sweat. I will tell you the secret when I retire.
x They asked me for a description. I said "average". I have been saying average for nineteen years.
t I shall hold this door a moment longer than is usual. That is my way of saying it.
k I have closed the eyes of two guests in nineteen years. I did not expect to do it on the sidewalk.
p Two gentlemen in the lobby are reading one newspaper upside down. I would not go in.
q I write it all down, of an evening. Arrivals and departures. One day it will be a very short book, or a very long trial.
> harlan_whitlock Mr. Whitlock has called me George for nineteen years. I have never corrected him. I am saving it.
> amory_sloane The judge has a table on Thursdays with the gentlemen he fines on Fridays.
! blackmail about:amory_sloane trust:40 | Thursday nights Judge Sloane dines with men who are to appear before him on Friday. I hold their coats. The coats are lighter going out.
! lore search:dallas_hotel | The doorman's daybooks, nineteen of them, are in the luggage room in a trunk labelled MR. GEORGE.
? item pocket_watch 1 | My watch has stopped, after nineteen years, and a doorman who does not know the hour is only a man in a coat. | It loses a minute a day. So do I. We shall get along.

ellis_grover|Ellis Grover|man_town|60|m|dallas_guns|dallas_guns|greedy lawful nosy cautious
@ Pear-shaped, leather apron, half-moon glasses, eight-fingered from a demonstration.
~ .95 .9 Patient hardware-man's drone, sells you nails while discussing murder.
# Elm Street Hardware and Guns. Has sold shotguns to the police, the bank and the people who robbed it, all in one morning, and gave each a calendar.
* 0-6 home sleep; 6-7 home eat; 7-12 work serve; 12-13 dallas_cafe eat; 13-18 work serve; 18-19 work wrench; 19-21 home listen; 21-24 home sleep; 9-12 home read sun; 13-17 dallas_armory talk sun
& frank_hamer sold him a rifle, dines out on it 55; walt_dunning buys pencils 25; roy_teller buys Thompsons, no receipt 10; hiram_stokes brother-in-law 35; knuckles_doyle bad risk -10; abner_hobbs supplies him 35; hank_dillard forty years' trade 45; clem_yoder writes off his bill every year 40
g Nails, rope, lamp oil, and the other thing. Which is it?
g Is this for shooting at something, or being shot at with?
w I've put two boxes in the bag. The law says I have to write it down. My pencil's blunt.
c I've sold out of everything you're looking at.
m Farmers first, then fools, then lawmen. You can set a clock by it.
n Shop's shut! There are three hundred guns in here, and I'm the one who's nervous!
o Eight pounds of tenpenny. Man's building something or burying something.
r Sold nine umbrellas and a rifle. The rifle was for the roof.
h Don't leave shells on the dash. I had one go off in a window display. Mannequin never felt a thing.
x You robbed a gun store. I'd like you to think for a minute how that could have gone.
t I marked your bill paid. My wife will find it by Tuesday. Enjoy it until Tuesday.
k They'll trace the number. I sold it, so I'll be the one reading it out to the jury.
p There's a poster of you on my own door. I put it up crooked, best I could do.
q I count my dynamite every night. Some nights I count it twice and get two answers.
y You know what the police bought after you came through last? Everything on that wall. You're the best salesman I ever had.
> frank_hamer Mr. Hamer didn't haggle and didn't talk. He put the stock to his cheek and looked out the window for a full minute. Folks crossed the street.
> clem_yoder Clem Yoder sends me two dollars a month on a ninety-dollar bill. Cash, with a note about the weather.
! lore trust:40 | Six sticks went missing in March, and I never reported it, because I know who. It's my own boy. He's gone with the well shooters at Kilgore. If I tell the sheriff, that's prison. If I tell his mother, that's worse.
! robbery dallas_guns search:dallas_guns | A note taped in the till: "Back lock froze. Fix before winter." It is dated four winters ago.
? item road_map 1 | My boy's run off to the oil field, and I've never been east of Commerce Street. A road map. I only want to look at how far it is. | It's four inches. Well. Four inches isn't so far.

hazel_quinn|Hazel Quinn|woman_town|24|f|home:dallas:south|dallas_theatre|kind brave poor proud
@ Auburn curls, usher's jacket with one missing button, always drumming on something with eight fingers.
~ 1.1 1.05 Quick, bright, hums the score under everything she says.
# Was the Palace pianist until the pictures learned to talk. Sells the tickets now, and plays the lobby upright after the last show for whoever is left.
* 0-1 work play; 1-9 home sleep; 9-11 home sew; 11-12 dallas_market shop; 12-18 work sell; 18-19 dallas_boxing eat; 19-24 work sell; 14-17 dallas_jazz play mon; 10-12 west_dallas_church play sun
& knuckles_doyle uncle 65; lonnie_tate Tuesdays, row F 60; deacon_shaw taught her stride 65; opal_reeves tips for passes 35; dixie_rowe was at school with her 45; roy_teller does not find him charming -25; cricket_malloy one wild summer 50
g One? Two? The picture's rotten but there's a mouse in it, and the mouse is very good.
g I used to be the music. Now I'm the change.
w Balcony. Row A. The bulb's gone up there and I keep forgetting to say so.
c Full price for you. It's only fair to the others.
m Don't talk to me before noon, I'm still in the last reel.
n Everybody's gone home. Listen: this is what the chase sounded like, before they put noises in.
o Tear, smile, tear, smile. If I'm ever hanged they'll find I did it down the perforation.
r Rain fills the house. Half of them only want the dark and the chairs.
h Twenty degrees cooler inside! They'd pay a dime to look at a wall!
x They got Tuesday's take. Tuesday! It was all nickels! Did you need a hand carrying it?
t I put your names on the pass list. "Mr. and Mrs. Smith." There are thirty-one Mr. and Mrs. Smiths.
k They're saying it like it's a serial. "What happens next?" I had to go and stand in the alley.
p You're in the newsreel. Second item, after the bathing beauties. You'd better not sit through it.
q Somebody comes every Tuesday and never once looks at the screen. I've started doing my hair for it.
b They'll make a picture of you someday. They'll get somebody taller and leave out the jokes.
> lonnie_tate Skinny fellow, hums when the lights go down. He's always half a bar early.
> knuckles_doyle Uncle Knuckles paid for every lesson I had. He told me it was raffle money. Nobody wins that many raffles.
! lore overhear:dallas_theatre | Hazel has been offered a place playing in a picture house in Chicago that still runs silents. The letter is a month old. She has not answered it, and will not say why, and it was a Tuesday.
? item camera_film 1 | The newsreel man left his camera on the seat. I'd love to get one picture of the old organ before they sell it for the pipes. | Got her. She looks like a cathedral with a hangover.

otto_brandt|Otto Brandt|worker|41|m|home:dallas:west|dallas_garage|honest poor secretive stubborn
@ Square, oil to the hairline, one brown eye and one glass one, a St. Christopher medal wired to his cap.
~ .85 .9 German Hill Country burr, speaks to engines more gently than to people.
# Night mechanic on Commerce Street. Lost the eye at Cantigny, on the other side of the war from what people assume. Can hear a bad bearing from across a river.
* 0-4 work wrench; 4-11 home sleep; 11-12 home eat; 12-14 dallas_cafe eat; 14-16 west_dallas_scrap wrench; 16-18 home rest; 18-24 work wrench; 10-16 love_field wrench sun
& gus_halloran drinks with him 35; tully_banks buys parts, does not ask 25; henry_barrow taught him to weld 50; hiram_stokes argues by post about carburettors 40; mags_holloway built her engine 60; wes_tolliver old war stories, same battle 45; roy_teller made to fix police cars free -30
g Don't tell me what is wrong with it. Start it. She will tell me.
g That is not a knock. That is a man in there with a hammer.
w Bay two. The one with no light. I am used to it, I only use the half.
c I have a waiting list. You are under it.
m I am going to bed. If it breaks before noon, push it.
n Night is best. Nobody stands and watches and says "my uncle had one of those".
o Hold the lamp. Other side. That eye is glass, my friend.
r Dry your points. Rain never stopped an engine, only wet wires and cowards.
h Do not open that radiator. ...He opened it. There is always one.
d Change the oil. Then change it again. That is not dust, that is sandpaper.
x They have taken my good spanners. The money I would understand.
t I put in the new plugs and left the old ones in the ashtray, so you would know.
k I hosed out the seat. I have done that before, for a government. I do not like doing it again.
p The police are bringing in three cars to have made faster. For you, they say. I am a slow worker, some weeks.
q Folks see the eye and ask me what did the Germans do. I say, which ones?
y You brake late and change up early. The car told me. She likes you anyhow.
> mags_holloway The Magpie does not drive an engine, she asks it. I have seen her say thank you to a gearbox.
> roy_teller The captain's own car, I put sugar in only once. I had a very good reason and very little sugar.
! lore search:dallas_garage | Behind the parts catalogues: a photograph of the American first division, and Otto in the front row, sergeant's stripes, two medals. He has never told anybody who bought him a beer "for the losing side".
? item whiskey 1 | Every year the 28th of May I drink one with the fellas who are not here. This year I have no money for it. | Prost. That is for Billy, and Schatz, and the lieutenant with the ukulele.

amory_sloane|Judge Amory Sloane|banker|66|m|home:dallas:north|dallas_court|proud crooked cautious|wealth=1 price=200
@ Leonine white hair, black robe over a golfing pullover, a gavel he carries like a pipe.
~ .8 .75 Great rolling voice, quotes Latin at parking tickets.
# Was a good judge for twenty years and has been a bought one for four, since Whitlock took up his mortgage. Knows the exact day it happened.
* 0-7 home sleep; 7-8 home eat; 8-9 dallas_barber barber; 9-12 work write; 12-14 dallas_hotel eat; 14-17 work write; 17-19 home read; 19-22 home drink; 22-24 home sleep; 18-22 dallas_hotel eat thu; 9-12 white_rock walk sat; 10-12 home read sun
& harlan_whitlock holds his mortgage -20; roy_teller golf -5; walt_dunning cannot meet his eye 30; opal_reeves reads her column first 25; cole_sutter sends him men, and does not ask 5; cecil_monroe never tips enough 15; emma_parker sentenced her daughter's husband 20; isaiah_booker dismissed his case -10
g Approach. Not that close.
g The court is in recess. The court would like to stay there.
w You know, I could have been a decent man at almost any time. It was always going to be Thursday.
c I could give you thirty days for that hat.
m The docket is long, and life is longer. Good morning.
n I do not sleep, sir. I adjourn.
o Drunk, drunk, vagrant, drunk. And somewhere in this building, a banker's having lunch.
r "Let it rain on the just and the unjust." The unjust have better umbrellas.
h I have heard sixteen cases in this robe today and I am wearing nothing of consequence underneath.
x You have robbed a court of law. The irony has been entered into evidence.
t I find for the defendant. That would be you. It is a small thing. I used to do it all the time.
k That is not a matter for my court. That is a matter for all of them.
p The warrant came to my desk at nine. I have put it under the inkwell. It is a heavy inkwell. You have till noon.
q Four years ago, on the ninth of October, I signed something. Everybody thinks men fall gradually.
b Your husband stood there, Miss Parker. I said five years. He looked at you, not at me. I have remembered that.
> harlan_whitlock I owe Mr. Whitlock twelve thousand dollars. He has never mentioned it. He mentions that he has never mentioned it.
> walt_dunning Sergeant Dunning still stands up when I come in. I wish to God he would stop.
! blackmail about:harlan_whitlock trust:50 | There is a letter in my chambers, inside the second volume of Blackstone. From Whitlock, telling me how to rule. I kept it. Cowards are great keepers of things.
? item whiskey 1 | The prosecution drank my exhibit. A bottle, before two o'clock, or I shall have to dismiss for want of evidence. | Exhibit A. Restored. The man will get his fair trial, and a very cheerful jury.

tiny_mazur|Tiny Mazur|gangster|33|m|home:dallas:west|dallas_speakeasy|loyal kind brave|price=5
@ Six foot six, dinner jacket split at the shoulder and mended by his mother, a daisy in the buttonhole.
~ .65 .8 Voice like furniture being moved, very polite.
# Doorman at the Blue Lantern. Undefeated in twenty-three bouts, retired because his mother cried at the next one. Has a horror of raised voices.
* 0-1 work guard; 1-2 home talk; 2-4 work guard; 4-12 home sleep; 12-14 home cook; 14-16 dallas_boxing train; 16-18 dallas_market shop; 18-24 work guard; 9-12 home cook sun
& knuckles_doyle trained by him 50; lila_fontaine walks her to the trolley 65; lonnie_tate lets him owe it 20; roy_teller hands him the envelope -35; dixie_rowe sweet on her, from a distance 60; cecil_monroe professional respect 45; nell_ortega buys his mother's rice there 40
g Evening. Do you have a coat, a gun or a grievance? I check all three.
g Mother says I should smile more. This is it.
w You can go in. You can go out the other way, too, if it comes to that.
c I would rather not. Please don't make me do the thing I would rather not.
m I do not usually see you with the sun on. You look nice.
n It is quiet. I like it best just before it is not.
o No spitting, no fighting, no politics. The politics is the worst one.
r You are dripping, sir. Would you like to stand here with me? It is a big awning. It was put up for me.
h The jacket stays on. It is that or show people the mending.
x They hit me with a chair. It was a nice chair. If you are going to rob us again you could just say.
t I told Mother about you. She has made you a scarf. It is very long. She only has me to measure by.
k I stopped because I hurt a fellow once and he never talked right again. I send him things. You ought to send somebody something.
p If police come I ring this bell with my foot. It means the bar turns into a Bible class. It takes nine seconds.
q Fridays at one I go home and wind Mother's clock. She thinks it is Thursday if nobody winds it.
> roy_teller The captain never says thank you for the envelope. I say you're welcome, anyhow, so that he will hear it.
> dixie_rowe There is a lady in Kilgore who dances for ten cents. I bought a dollar's worth and we just talked. It was the best dollar.
! robbery dallas_speakeasy overhear:dallas_boxing | Tiny leaves the Lantern door from one to two on Friday nights to sit with his mother. The bell under his foot is the only alarm the place has.
? item chocolates 1 | It is Mother's name day and I have only the one night off, and I am spending it here. Chocolates. The soft ones, on account of her teeth. | She has hidden them from me. She does that. I know where. I will not let on.

ned_ferris|Ned Ferris|man_town|67|m|white_rock|white_rock|honest cautious superstitious talkative
@ Leathery, canvas hat stuck with flies, rolled trousers, a heron's way of standing on one leg.
~ .88 .8 Whispers even on dry land so as not to scare the fish.
# Rents rowing boats at White Rock Lake. Has pulled ten things out of it that were not fish and reported seven.
* 0-4 home sleep; 4-8 home fish; 8-12 work serve; 12-13 home eat; 13-18 work serve; 18-20 home fish; 20-24 home sleep; 7-9 dallas_market sell fri
& marco_bellini sells him catfish 45; gus_halloran Sunday fishing 40; roy_teller rents him a locker, afraid to open it -25; sol_adler sits with him, neither talks 40; birdie_malone proposes to her yearly 60; remy_thibodeaux fish-hook correspondence 30
g Shh. You'll wake the big one.
g Fifteen cents the hour. If you drown, it's the full day.
w Take the green one. It leaks, so nobody ever checks it.
c Boats are all out. Those are the bad ones.
m They bite before the sun's an inch up. After that it's just sitting.
n Lamp on the water, out by the deep end. I turn my chair round and look at the trees.
r Rain on a lake. I'd pay the fifteen cents myself, just for that.
h Water's down two feet. You can see the old road, and the gatepost, and something else I don't look at.
s Ice at the edges. The ducks come in to land like drunks on a stair.
x You took the tin off the counter. It had flies in it. Not money. Flies. Three years' tying.
t I saved you the best one. Nine pound. Named him after you, then I ate him, so I had to catch another.
k Don't put him in here. I'm asking. There's room, but don't.
p Boathouse floor lifts up. There's a skiff under. Been there since we had Prohibition to be afraid of.
q A man who fishes every Saturday and never buys bait. I ask you.
> roy_teller Captain takes a trunk out and brings a hat back. I never seen a trunk float, and I never seen one bite.
! lore trust:30 | Third thing I didn't report: a car. Whole one. Sat there on the bottom with its lights pointing up. Low water you can walk out to the roof of it.
! stash white_rock+14,22 $46 trust:45 | I don't hold with banks. There's a bait tin down the old gatepost, the one that shows when the lake is low.
? letter birdie_malone | It's my yearly. She keeps them all on a nail. You just hand it over the counter and duck. | "Ask me when the lake freezes," she says? It froze in '30! I'm going to look that up. I'm going to look that up and send her the clipping.

arlo_finney|Arlo Finney|man_town|36|m|dallas_speakeasy|dallas_speakeasy|timid honest kind nosy|offstage
@ Mole-like, celluloid collar, ledger under the arm like a hot-water bottle, jumps at doors.
~ 1.14 1.1 Small, quick, corrects his own sentences.
# Kept the books at the Blue Lantern, and kept them accurately, which was the trouble. Not seen about the city until somebody pulls him out of the river he was about to be shown.
* 0-7 home sleep; 7-12 work write; 12-13 work eat; 13-18 work write; 18-24 home sit
& walt_dunning put him somewhere safe 65; mabel_dunning his keeper, his wool-holder 60; roy_teller was going to show him the river -85; tiny_mazur left a window unlocked for him 55; adele_winslow has never met her, has read her figures 45; opal_reeves would like to be asked, dreads it 25
g I'm not here. That is, I am, but I would rather it wasn't widely known.
g Is that a Packard? Is it a GREEN Packard?
w You two have the kindest faces I've ever been driven at a hundred miles an hour by.
c I've written everything down and it's in three places. I say that to everyone.
m I slept four hours. That's up from three. I've a chart.
n Was that the stair? It was the clock. We've had it stopped, and it still does it.
r Rivers. That's all that is, you know. It's a river on its way.
h Miss Dunning's finished the muffler. It's ninety-six degrees. I'm wearing it.
x I must record it. I can't help it. "Item: one confidence, misplaced."
t I'd put you down as a debit. I've had to rule a line through it. I used the red.
k I've only ever been near it as a sum. It isn't a sum.
p Miss Dunning has loaded the umbrella. Do go. She'll enjoy it.
q The first of every month was never "sundries". It was always the same sundry.
> roy_teller He told me I'd be fond of the river. He had his hand on my shoulder. It was a very warm hand.
! blackmail about:roy_teller trust:25 | I can do the Lantern's books from memory. All four years. Captain Teller: forty dollars on the first, in an envelope I licked myself.
? item typewriter 1 | If I could only set it out properly, in columns. A court likes columns. Any machine with a dollar sign. | Page one of two hundred and six. Oh, I do feel better.
^ sm_driving_01 | home:dallas:west | home:dallas:west | 0-4 home sit; 4-8 home sleep; 8-12 home write; 12-13 home eat; 13-17 home write; 17-19 home sew; 19-22 home listen; 22-24 home sit; 20-22 white_rock walk fri
`);
