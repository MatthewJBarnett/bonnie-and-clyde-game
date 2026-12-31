// Downtown, Deep Ellum, the railyards, Swiss Avenue. Format: _kit.js
import {residents} from './_kit.js';
export default residents(`
marco_bellini|Marco Bellini|man_town|47|m|home:dallas:north|dallas_cafe|kind gossip brave
@ Broad, bald, flour to the elbows, a waxed mustache, apron over a good waistcoat.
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
+ sm_moonshine_drain Nobody knocks inside my cellar wall anymore. I hung a curtain over the hole, so I can still use the tunnel.
> harlan_whitlock Mr. Whitlock, the banker, came here once and sent back my soup. He owns the mortgage on half this street.
> roy_teller Captain Teller of the police eats here for free, and I also have to pay him every month. If I don't pay, he closes my cafe.
! robbery dallas_hotel trust:35 | Mr. Whitlock, the banker, keeps a secret room at the Adolphus Annex and pays for it in cash. His money is in the hotel safe. The night clerk told me when he ate here.
! lore overhear:dallas_barber | Marco has written Lila Fontaine a love letter every Friday for three years. He has never sent one. They are all in his flour bin.
? item flowers 1 | Miss Fontaine sings tonight, and I want to give her flowers. Please bring me wild ones. She likes them better than flowers from a store. | They are beautiful. I will give them to her after the first song.
+ enc_lonnie_said Hazel Quinn from the Palace took a job in Chicago. I made her six sandwiches for the train.

opal_reeves|Opal Reeves|woman_town|31|f|dallas_hotel|dallas_paper|nosy brave proud secretive
@ Sharp bob, ink on two fingers, a man's wristwatch, a gray suit she can run in.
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
+ enc_opal_envelope My editor found the paper you pushed under the door. We printed it on the front page.

walt_dunning|Sgt. Walt Dunning|deputy|52|m|home:dallas:west|dallas_police|lawful honest brave loyal
@ Heavy, gray, tired-eyed, uniform brushed thin, a pocket watch.
~ .85 .85 Slow and level. Never raises his voice.
# Twenty-six years with the Dallas police. He was passed over for promotion five times, because he won't take bribes. He knew Clyde as a boy in West Dallas.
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
x That store belonged to a poor man. I didn't think you'd rob somebody like that.
t I know it was you who did that. I won't put it in my report, but thank you.
k I had to tell that man's wife he was dead. She had his supper on the table.
p Nine police cars are out looking for you, and I'm driving one of them. I'll drive slowly. Get out of town.
q My captain signs reports about raids the day before they happen. I've been keeping copies.
y I've known you since you were a boy stealing turkeys, Clyde. I should have done more to stop you then.
+ sm_bounty_receipts Captain Teller had threatened me. Then you found that receipt book with his signature in it, and now he leaves me alone. I slept nine hours last night.
> roy_teller Captain Teller buys a new car every spring. No policeman can afford that on his pay.
> cumie_barrow Mrs. Barrow has had a hard life, and she worries about her boys. When I come to her house she still gives me cornbread.
! lore trust:55 | I arrested Clyde Barrow in 1926, when he was a boy. I could have found him a job with a printer I know. I sent him to the county jail instead, and I'm sorry I did.
! blackmail about:roy_teller overhear:dallas_pawn | Every Tuesday Dunning gives Sol Adler a sealed envelope for the pawnshop safe. Inside are copies of Captain Teller's false reports. He has collected two years of them.
? item cigar 1 | It's my sister Mabel's birthday, and she likes a cigar once a year. She doesn't want anybody to know, so I can't buy it myself. Could you get me one? | Thank you. She'll smoke it on the fire escape tonight.
+ enc_lake_trunk Ned Ferris says you got that trunk out of the lake for him. Thank you. That badge belonged to somebody I knew.

roy_teller|Capt. Roy Teller|deputy|49|m|home:dallas:east|dallas_police|greedy proud crooked|price=75
@ Handsome but heavy, tailored uniform, cavalry boots, a ring he turns when he lies.
~ .95 1 Smooth and smiling.
# Police captain who sells everything: raids, silence, names and sometimes people. He says he has never stolen anything himself.
* 0-8 home sleep; 8-9 dallas_barber barber; 9-12 work write; 12-14 dallas_hotel eat; 14-18 work talk; 18-19 dallas_boxing watch; 19-23 dallas_speakeasy drink; 23-24 home sleep; 10-12 dallas_mansion talk sun; 9-17 white_rock fish sat
& harlan_whitlock owes him two houses, cannot say no to him 45; walt_dunning wants to get rid of him -45; opal_reeves wants her fired -65; amory_sloane plays golf with him 40; tiny_mazur gives him the money from the Lantern 15; knuckles_doyle buys information from him 10; cole_sutter sells him prisoners 35; frank_hamer afraid of him -40; hazel_quinn thinks he charms her 20; ned_ferris keeps his boat there 10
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
+ sm_bounty_receipts People say there's a receipt book with my signature in it. It's a forgery, and I have a judge who'll say the same.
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
t You did me a favor and you never asked for anything back. I won't forget it.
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
m I practice hymns at this hour. The jazz can wait until tonight.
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
+ enc_deacon_played I still think about the night we played my song together. You kept to my time.
+ enc_deacon_bought I play that song as my own now, and I tell people whose nine dollars bought it back.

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
m You're my first customer. You look like you didn\'t sleep.
n The shop's closed, but come in if you're in trouble.
o Hold still, please. This razor is sharp.
r Nobody wants a haircut today. They come in to get warm and wait for the rain to stop.
h Lie back. I've got a cold towel with ice in it for your face.
x Somebody broke into my shop. There was only six dollars in the cash drawer, and I needed it for the rent.
t I heard what you did. I've told people it was somebody else, so the police won't look for you.
k I shaved that man every Tuesday, and now he's dead. Please leave my shop.
p The police were just here, asking for you. I told them I hadn't seen you. Go out through the back.
q I tell customers that the third chair is broken. It isn't. I just don't want anybody to look under it.
+ sm_bounty_the_count You got my brother Reuben to our mother's side and back to the prison before the count, so nobody was punished. You'll never pay for a haircut here.
+ sm_moonshine_table My nephew Lonnie gambled away my shop, and you got it back for me. He's sweeping the floor now, to pay me.
> roy_teller Captain Teller talks a lot while I shave him. He says he's going to buy a third house.
> sol_adler Sol Adler cheats at chess. He moves the pieces when he thinks I'm not looking, but I can see him in the window.
> pearl_washington I nearly married Pearl Washington in 1899, before I met Bessie. Bessie still gets angry about it.
! robbery dallas_bank trust:40 | A man from the Merchants Bank told me something while I shaved him. The armored car comes on Mondays, and the vault stays open for an hour while they count the money.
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
q I go to the Palace every Tuesday. I don't care about the picture. I go because of who sells the tickets.
+ sm_moonshine_table I lost my uncle's shop in a card game. You got it back, and now I have to sweep it for a year.
> hazel_quinn Hazel Quinn sells the tickets at the Palace. I've been there forty-one times, and I've kept every ticket.
> knuckles_doyle Don't borrow money from Knuckles Doyle. I borrowed ten dollars, and now I owe him thirty.
! lore search:dallas_barber | In his jacket: forty-one torn tickets from the Palace, each with a note about Hazel Quinn. "Tuesday, green dress." "Tuesday, she laughed."
? letter hazel_quinn | Could you give this letter to Hazel Quinn at the Palace? I wrote that I love her. If she laughs, tell her it's from my cousin Calvin. | She didn't laugh? Then I'll go and talk to her on Tuesday.
+ enc_lonnie_said Hazel wrote to me from Chicago! She's playing the piano every night. I've already saved four dollars for the train.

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
m Every morning people come in to pawn their things, so they can eat. I'd rather sell you something.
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
> septimus_clore Septimus Clore, the jeweler in Joplin, sells glass and calls it pearls. He also has himself robbed, for the insurance.
> constance_whitlock Mrs. Whitlock, the banker's wife, sells me her silver. She comes in by the alley and wears a veil, so nobody knows.
! robbery joplin_jeweler trust:35 | Neosho Milling Jewelers in Joplin has a new load of stones, insured for twice what they are worth. The owner won't be sorry if you rob him.
! lore search:dallas_pawn | The second ledger lists the wedding rings he has taken in. Next to forty-four of them he has written in red: "Returned. Told her she had already paid."
? item pocket_watch 1 | A boy is coming on Saturday for his dead father's watch, and I sold it by mistake. Can you bring me another pocket watch? I don't want to tell him. | He said it sounded different, but he was happy. Thank you.
+ sm_robbery_coat Mr. Whitlock has my wife's pearls with him, and he plans to leave town. I will find out which train he takes.

harlan_whitlock|Harlan Whitlock|banker|61|m|dallas_mansion|dallas_bank|greedy proud lawful|wealth=1
@ Tall, silver-haired, morning coat, a walking stick with a gold knob.
~ .8 .8 Deep and formal. No short forms.
# President of the Merchants Bank. His bank owns most of the farm mortgages around Boise City. He has been stealing the depositors' money, and his wife does not know it.
* 0-7 home sleep; 7-8 home eat; 8-9 home read; 9-12 work write; 12-14 dallas_hotel eat; 14-16 work write; 16-18 dallas_court talk; 18-20 home eat; 20-24 home drink; 9-12 dallas_court talk sat; 10-12 home read sun; 9-11 dallas_tailor shop wed
& constance_whitlock wife, they hardly speak 15; roy_teller owes him two houses and does what he says 25; silas_crane collects the farm debts for him 20; amory_sloane owns his mortgage and so his rulings 45; alma_reed has never learned her surname 5; opal_reeves complains about her to her editor -50; anton_lindqvist owes him for three suits 15; royce_caldwell lent him the money for the cotton gin 30; auguste_lemoine does business with his bank 25; jack_rusk refused him a loan -20; frank_hamer has invited him to dinner 35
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
q I tell my wife that I dine at the Adolphus Annex. In fact I have a room there, and she can't find out what I keep in it.
+ sm_robbery_express I have nothing to say about the trunk. I was traveling to visit my sister.
> silas_crane Mr. Crane collects the farmers' debts for me in Boise City. He is very good at it, and nobody likes him.
> jack_rusk Mr. Rusk wanted forty thousand dollars from me to drill for oil. I refused. I do not believe there is any oil.
! blackmail about:harlan_whitlock search:dallas_hotel | Room 412 at the Annex: a cot, two packed suitcases and nine years of the bank's real accounts. They show that Whitlock has been stealing the depositors' money.
! robbery dallas_mansion trust:70 | I would never keep my own valuables in a bank. They are in a safe in my study, behind the painting of the cows.

constance_whitlock|Constance Whitlock|woman_town|44|f|dallas_mansion|dallas_mansion|proud nosy secretive|wealth=1
@ Fair, pearls that may be glass, gloves at all hours, very straight back.
~ 1.08 .9 Finishing-school voice. Polite and precise.
# Wife of the banker Harlan Whitlock. She grew up poor in Waco as Connie Tubbs, and hides it. She knows the money is nearly gone and is secretly selling the silver.
* 0-9 home sleep; 9-10 home eat; 10-12 home write; 12-13 dallas_hotel eat; 13-15 dallas_tailor shop; 15-18 home read; 15-16 dallas_pawn sell thu; 18-20 home eat; 20-22 home play; 22-24 home sleep; 14-17 dallas_theatre watch wed; 10-12 west_dallas_church sit sun
& harlan_whitlock husband, they hardly speak 10; alma_reed owes her nine weeks' wages 50; wiley_tubbs her brother, hasn't spoken to him in 25 years 40; sol_adler buys her silver 25; lila_fontaine hires her to sing at parties 25; anton_lindqvist alters her old gowns 40; irene_voss on the board of her hospital 30; mabel_dunning thinks Mabel suspects 15
g Deliveries go to the side door, please. Oh, you aren't delivering anything. What do you want?
g Please sit down. Not on that chair, it's an antique.
w I'm glad you came. I can't talk to any of my husband's friends the way I can to you.
c This is a private house. Please leave.
m I go through the household accounts every morning, before my husband comes down.
n I heard you on the stairs. The third one creaks.
r Come inside, or you'll be soaked. My cook will give you a towel.
h It's so hot that my cook is serving cold soup.
x You took the wrong candlesticks. Those are only plated. I sold the silver ones in March.
t That was kind of you. Very few people do anything for me without wanting money.
k I knew that man's mother. I have to write to her, and I don't know what to say.
p The police asked us to let the dogs loose. I haven't done it yet, so go now.
q Some Sundays I go to a chapel across the river, in West Dallas. There's a man there I used to know. I don't speak to him.
> harlan_whitlock My husband says his bank is safe. I've read his papers, and it isn't true.
> wiley_tubbs There's a workman at the cement plant named Tubbs. He has no winter coat. Could somebody see that he gets one?
! lore overhear:west_dallas_church | Wiley Tubbs, who works at the cement plant in West Dallas, is Constance Whitlock's brother. When he looks thin, she puts ten dollars in the collection plate for him. He doesn't know it is from her.
! blackmail about:constance_whitlock trust:45 | I've sold thirty-one pieces of our silver and put plated copies in their place. My husband is going to run away, and I want to pay the servants before he does. Please don't steal what's left.
? letter wiley_tubbs | Please take this letter to a man named Wiley Tubbs at the cement plant. He is my brother, but my husband doesn't know that. Don't tell anybody. | He read it? Thank you. Was he wearing a warm coat?
+ sm_robbery_express I've left my husband. I walked out the front door in the middle of the afternoon.
^ sm_robbery_express | home:west_dallas:south | west_dallas_church | 0-7 home sleep; 7-9 home cook; 9-12 work write; 12-13 west_dallas_store eat; 13-16 work talk; 16-18 home porch; 18-19 home eat; 19-22 home read; 22-24 home sleep; 10-12 work sing sun
+ enc_connie_safe You helped me that night with the baby carriage. Please don't mention it here. Everybody at this house listens.
+ enc_connie_robbed You took my silver. I can't even call the police, because then I'd have to say why I was carrying it.

alma_reed|Alma Reed|woman_town|46|f|dallas_mansion|dallas_mansion|loyal kind proud secretive
@ Black, tall, starched gray uniform, burn scars on both forearms, reading glasses in the apron.
~ .9 .95 Short and flat upstairs, warm in the kitchen.
# The Whitlocks' cook for nine years. She gives the leftovers from their dinners to hungry people in the alley.
* 0-5 home sleep; 5-6 home pray; 6-9 work cook; 9-10 dallas_market shop; 10-14 work cook; 14-15 home write; 15-20 work cook; 20-21 home wash; 21-22 home read; 22-24 home sleep; 9-15 west_dallas_church sing sun; 14-18 dallas_barber talk thu
& constance_whitlock feels sorry for her 40; harlan_whitlock cooks for him, dislikes him -25; bessie_tate best friend 75; marco_bellini he wants her biscuit recipe 35; moses_tate thinks well of him 60; ida_moon lets her in at the kitchen door 45; mae_caldwell cousin 60; eli_greer sings in his choir 55
g The kitchen door's around the side. What do you want here?
g You must be cold. Come and stand by the stove.
w I kept a plate for you, under that bowl. Eat it before anybody comes down.
c The Whitlocks aren't at home, and I'm not allowed to let you in.
m I've baked four dozen biscuits this morning. Take two before I carry them up.
n Who's that on my back step? I've got a skillet in my hand, and I'll use it!
o You can talk to me while I roll this dough, but don't lean on the table.
r Take your shoes off, please. I've just washed that floor.
h It's nearly a hundred outside, and they want me to roast a goose for two people.
x You came in through my kitchen and stole their silver. They'll blame me for it, because I'm the cook.
t They would have accused me of that theft. You made sure they didn't. Thank you.
k The man you killed used to come to this door for biscuits. I won't feed you today.
p Get in the big pantry and stay quiet. If the police come into the kitchen, I'll drop a tray.
q I write down all the food they throw away here. I've done it for nine years. A newspaper might like to see that.
> harlan_whitlock Mr. Whitlock counts the sugar lumps, and he hasn't paid me for nine weeks. I think he's out of money.
> constance_whitlock Mrs. Whitlock comes down at midnight and eats out of the pan. She doesn't want him to know how little she spends on herself.
! lore search:dallas_mansion | Under her mattress: nine notebooks. For each day she has written what the Whitlocks threw away, and how many people stood in the breadline. Opal Reeves at the Dispatch would print it.
! robbery dallas_mansion trust:45 | The Whitlocks give a ball on New Year's Eve. Everybody will be in the front rooms. The key to his study is in the blue ginger jar, and I'll be busy in the kitchen.
? item bandage 2 | A woman who sleeps in the alley has burned her hand badly. If I take bandages from the house, they'll notice. Could you bring me two? | Her hand's healing. The doctor says she'll keep all her fingers.
+ enc_connie_safe Mrs. Whitlock paid me what she owed me. She says somebody helped her in the street one night, and I think it was you.
+ enc_connie_robbed Mrs. Whitlock can't pay me this month. Somebody robbed her in the street.

irene_voss|Dr. Irene Voss|doctor|38|f|home:dallas:north|dallas_hospital|kind brave proud stubborn|heals
@ Cropped dark hair, white coat with a torn pocket, sleeves up, walks fast.
~ 1 1.15 Clipped and exact.
# The only woman surgeon at Parkland Hospital in Dallas. At night she treats people in the river camps without pay.
* 0-5 home sleep; 5-6 home read; 6-12 work heal; 12-13 work eat; 13-18 work heal; 18-19 dallas_cafe eat; 19-22 hoover_camp heal; 22-24 home sleep; 8-14 wd_camp heal sat; 9-12 home sleep sun; 13-18 sharecropper_row heal sun
& june_hadley trained her 75; hollis_finch they discuss cases on the telephone 40; ida_moon lets her assist 50; harlan_whitlock has to ask his board for money -30; constance_whitlock gets the money for her anyway 35; mick_dolan fights him about the cement dust -55; lou_holloway stitched her hand after a race 30; mags_holloway set her broken collarbone twice 45; knuckles_doyle treats his boxers 10; birdie_malone old patient 25
g I'm Dr. Voss. If you're hurt, show me. If you aren't, I have forty patients waiting.
g How did you hurt that, and when?
w Come to the back door if you're hurt. I'll treat you, and I won't tell the police.
c I treat everybody, and that includes you. Sit down.
m I've been working since yesterday morning, so please be quick.
n Please speak quietly. Forty people are trying to sleep here.
o Press on this bandage. Harder. If you feel faint, tell me.
r The damp weather is bad for people's lungs. By Friday I won't have a free bed.
h Drink water with a little salt in it, and stay in the shade. I tell everybody the same.
d Hold a wet cloth over your mouth. That dust gets into your lungs, and it can kill you.
x You robbed a hospital. People may die here because of what you took.
t Somebody left us bandages and money. I know it was you, and I'm not going to ask questions.
k I operated on the man you shot for forty minutes, and I couldn't save him.
p Go to ward three, lie down in the last bed and pull the sheet over your head. I'll say you're infectious.
q June Hadley, whom I trained, works in the relief camp near Boise City. She writes that she's fine, and I don't believe her. I think she's sick.
+ sm_moonshine_jake No new men with jake leg have come in since you found out where that poisoned ginger was made.
> mick_dolan Mick Dolan, the foreman at the cement plant, says the dust is harmless. He has a bad cough himself.
> hollis_finch Doc Finch in Joplin treats outlaws in secret. When a wound is too bad for him, he sends the patient to me.
! lore trust:45 | I signed a death certificate for a miner who's still alive. The company was going to send him back down the mine, and it would have killed him. I've done that ten times now.
? item bandage 3 | The county has cut my supplies in half. Three packs of bandages would be enough for the river camp this week. Can you get them? | Thank you. That's enough until Sunday.
+ enc_vane_drank A Professor Dent came to the hospital with a burned throat. He says somebody made him drink his own medicine. I wish I could do that to all of them.

knuckles_doyle|Knuckles Doyle|gangster|50|m|dallas_boxing|dallas_boxing|brave greedy loyal crooked
@ About fifty, a broken nose, a scar through the left eyebrow, light gray hat, striped shirt with rolled sleeves, suspenders, a loosened red tie.
~ .75 1 Gravelly, a little Irish.
# Runs the boxing gym in Dallas. He takes bets, lends money at high interest and trains poor boys for nothing. Former boxer who lost his big fight in 1911.
* 0-7 home sleep; 7-8 work eat; 8-13 work train; 13-14 dallas_cafe eat; 14-19 work train; 19-20 dallas_speakeasy talk; 20-24 dallas_speakeasy drink; 9-11 home sleep sun; 13-18 kansas_racetrack watch sat
& marco_bellini friend 45; tiny_mazur trained him as a boxer 40; lonnie_tate Lonnie owes him money -5; roy_teller sells him information 5; mags_holloway bets against her 30; roscoe_finn shares the money from fights at the fair 30; sol_adler pawns his trophies there 15; hazel_quinn niece 70; irene_voss patches up his boxers 45
g I'm Knuckles Doyle. I run the gym in Dallas.
g If you need money, I can lend you some. It's twenty percent a week.
w You can train at my gym whenever you like. You don't have to pay.
c You owe me money. Until I get it, stay out of my gym.
m My boys run five miles every morning before they get breakfast.
n It's late, and I'm tired. Come back tomorrow, unless you've brought me money.
o I have a boy who hits hard, but he never keeps his left hand up.
r My nose hurts. I broke it six times, and it always hurts before rain.
h I tell my boys to drink water in this heat, or they fall over.
x You robbed my gym? I use that money to feed those boys!
t I owe you a favor for that, and I always pay what I owe.
k I've seen two men die in the ring, and that was an accident. What you did was murder.
p There's a drain behind my gym, and it's big enough to walk in. It comes out by the river.
q There's a big trophy on the second shelf in my gym. Don't touch it. I didn't win it. I keep something in it.
+ sm_driving_04 I lost a lot of money on that car race. I don't want to talk about it, and I didn't damage anybody's car.
> tiny_mazur Tiny could have been champion of Texas. He stopped boxing because his mother couldn't bear to watch.
> hazel_quinn My niece Hazel played the piano at the Palace, until the talking pictures came. Now she sells tickets there.
! robbery dallas_armory trust:35 | Two of the guards from the armory box here on Tuesdays and Thursdays. On those nights there's only one old man with the keys, and he's asleep by eight.
! lore search:dallas_boxing | Inside the big trophy: a notebook. It names every boxer he paid to lose, says how badly each was hurt, and lists the money he sends their families every Christmas. On the last page he admits that he lost his own big fight for money, too.
? letter hazel_quinn | Give this to my niece Hazel at the Palace. There's nine dollars in it. Tell her she won it in a church raffle, because she won't take money from me. | She doesn't believe in the raffle anymore? She's a smart girl. At least she kept the money.

gus_halloran|Gus Halloran|worker|44|m|home:dallas:south|dallas_station|poor gossip kind
@ Barrel chest, porter's cap, one shoulder lower than the other, a harmonica in the bib pocket.
~ .9 1 Easy drawl.
# Loads freight at Union Terminal in Dallas. When hobos climb down from the trains, he looks the other way.
* 0-4.5 home sleep; 4.5-5 home eat; 5-9 work load; 9-9.5 work eat; 9.5-13 work load; 13-14 dallas_cafe eat; 14-17 work load; 17-18 dallas_market shop; 18-21 home porch; 21-24 home sleep; 10-15 white_rock fish sun
& cecil_monroe brother-in-law 50; cap_purdy lets him ride the freight trains 55; josie_kemp they talk by telegraph 45; bessie_tate sells her damaged crates cheaply 30; ned_ferris fishes with him 40; jeb_moon has to chase him off the trains -5; otto_brandt drinks with him 35; stan_kowalski both union men 40
g Are you catching a train? The next one leaves at ten-fifteen.
g Careful, there's a baggage cart coming behind you.
w If you need to get out of town, take the third freight car on the left. The door isn't locked.
c You can't be here without a ticket.
m I've been loading trunks since five this morning.
n The night freight leaves in an hour. Nobody checks who's on it.
o Watch your back! I've got a piano here!
r These crates are twice as heavy when they're wet.
h The rails have bent in the heat, so all the trains are running slow today.
d The train from Oklahoma came in covered with dust. They had to dig out the doors.
x After that robbery the company took forty cents out of every man's pay. Mine, too.
t The boys here want to thank you for what you did. You can ride any freight train you like.
k A man bled to death on my platform because of you. I had to put sand on it.
p The railroad police are at both ends of the station. Pick up a crate and walk through the mail shed. They'll think you work here.
q If you want to know who has money in this town, watch what gets shipped at night.
> cap_purdy Old Cap Purdy used to be the conductor on the Limited. He lost the job, and now he rides the freight trains.
> cecil_monroe My brother-in-law Cecil is the doorman at the Adolphus Annex. He knows every guest, and who they meet there.
! robbery dallas_station trust:30 | The company sends its cash on the night train. Until ten o'clock it's in the strongbox at the station, and the lock on that box is very old.
? item coffee 1 | I've been working since five, and the canteen's closed. Could you get me some coffee? | Thank you. I'll tell you something. If you see a trunk with a brand-new lock on it, there's money inside.

anton_lindqvist|Anton Lindqvist|man_town|63|m|home:dallas:east|dallas_tailor|proud secretive honest
@ Very thin, tape measure around his neck, white eyebrows, three-piece suit in any weather.
~ 1.02 .85 Swedish accent, precise. Fussy about clothes.
# Tailor to judges and to criminals. He never tells one about the other. He has not spoken to his brother Axel since 1909.
* 0-6 home sleep; 6-7 home eat; 7-12 work sew; 12-13 work eat; 13-18 work sew; 18-19 dallas_hotel drink; 19-23 home sew; 23-24 home sleep; 10-13 white_rock sit sun; 19-23 dallas_jazz listen sat
& lila_fontaine makes her stage dresses 65; constance_whitlock alters her old gowns in secret 45; harlan_whitlock owes him for three suits -10; amory_sloane let out his robe twice 10; axel_larsen his brother, no contact since 1909 -30; cecil_monroe made his coat 40; mabel_dunning buys buttons, tells him the news 45
g Stand still and turn around, please. Who made this suit? It does not fit you.
g You wear a forty, but you need a thirty-eight.
w I sewed a hidden pocket into your jacket. The police will not find it.
c I have no time for you. I am busy until the fall.
m Come in the morning for a fitting. I need daylight to see the colors.
n I am sewing mourning clothes tonight. They need them by tomorrow.
o Please do not move, or I will stick the pin in you.
r You should not wear good wool in the rain. It will shrink.
h It is too hot for wool. I can make you a linen suit in a week.
x You stole eleven rolls of my best cloth. I had orders for all of them.
t I altered your suit for you. You do not have to pay me.
k The man you killed ordered a suit from me. It is finished, and they will bury him in it.
p The police came and described your clothes to me. You have to change them before you go out.
q I have a brother at a lumber mill in Louisiana. I have not spoken to him for more than twenty years.
y I made the coat longer, so your shotgun does not show under it. Try it on.
> harlan_whitlock Mr. Whitlock, the banker, has not paid me for three suits. I think he is planning to leave town.
> axel_larsen There is a man named Axel at the lumber mill who wears my father's watch. He is my brother, and he never writes.
! lore overhear:dallas_hotel | In 1909 the brothers Anton and Axel Lindqvist both loved a girl named Signe. Somebody told her about it, and she married a dentist. Each brother thinks the other one told her. They have not spoken since.
? letter axel_larsen | Please take this letter to Axel at the lumber mill. He is my brother. If he says he cannot read, do not believe him. I taught him myself. | He read it? And he has kept my old letters all this time? Then I will write to him again.

mabel_dunning|Mabel Dunning|woman_town|55|f|dallas_hotel|dallas_hotel|nosy lawful brave loyal
@ Stout, cardigan, marks of a headset in her gray hair, knitting, a shotgun in an umbrella case.
~ .98 1.05 Bright switchboard voice, firm underneath.
# Night telephone operator at the Adolphus Annex and Sergeant Dunning's older sister. She has hidden four witnesses in her room.
* 0-6 work talk; 6-7 dallas_cafe eat; 7-14 home sleep; 14-17 home sew; 17-18 dallas_market shop; 18-22 home sew; 22-24 work talk; 9-12 west_dallas_church pray sun
& walt_dunning brother 90; opal_reeves lives across the hall 50; josie_kemp a friend on the line in Joplin 60; cecil_monroe works nights with her 50; anton_lindqvist buys buttons from him 45; harlan_whitlock hears him lie on the telephone -40; roy_teller hung up on him twice -60; effie_maddox they write to each other 45
g This is the hotel switchboard. Do you want to make a call?
g Would you hold this wool for me while I wind it?
w Sit over there, dear, where nobody can see you from the lobby.
c I have nothing to say to you. Please leave the switchboard.
m I've worked all night, dear, and I'm going to bed.
n Most of the secret calls are between two and three in the morning. I hear all of them.
r The telephone line is bad when it rains. You'll have to speak up.
h I know it's hot, but I'm knitting a scarf. It'll be winter again.
x You robbed the hotel while I was working. I had to connect four hundred calls about it.
t My brother Walter told me somebody helped him. I knew he meant you. Thank you, dear.
k I had to connect the call that told that man's wife he was dead.
p Every policeman in Dallas is talking about you on my switchboard. They're coming here. Take the service stairs.
q The man in room 412 orders supper for one and never makes a call. The room's paid for in cash. I think he's hiding something in there.
> roy_teller Captain Teller calls the prison farm every Friday. He and the warden talk about prices, and I think they're selling prisoners.
> walt_dunning Somebody once offered my brother Walter a house if he'd keep quiet about a crime. He refused, and he's been a sergeant ever since.
! blackmail about:cole_sutter overhear:dallas_hotel | Every Friday at ten Captain Teller telephones Warden Sutter and sells him prisoners at so many dollars a head. Mabel has written down every call. She hides it in a knitting pattern for a bed jacket.
? item cigarettes 1 | I need the key to the linen room, and the night porter will lend it to me for a pack of cigarettes. Could you bring me one? | Thank you, dear. Now I have a place to hide somebody tonight.

cecil_monroe|Cecil Monroe|man_town|48|m|home:dallas:south|dallas_hotel|proud loyal secretive kind
@ Black, six foot three, burgundy greatcoat with brass buttons, white gloves.
~ .78 .85 Very deep, formal and polite to everybody.
# Head doorman at the Adolphus Annex for nineteen years. Because he is Black, he may not eat in the hotel. He writes down who comes and goes.
* 0-6 home sleep; 6-7 home eat; 7-12 work guard; 12-13 dallas_barber talk; 13-19 work guard; 19-20 dallas_jazz listen; 20-22 home read; 22-24 home sleep; 8-13 west_dallas_church pray sun; 14-17 home write sun
& gus_halloran brother-in-law 50; lila_fontaine lets her use the front door 70; mabel_dunning works nights with him 50; moses_tate gets his hair cut there on Tuesdays 60; sol_adler keeps his winter coat 30; harlan_whitlock calls him by the wrong name 5; roy_teller despises him -50; isaiah_booker sends him the hotel's newspapers 50
g Good day. Are you staying at the hotel?
g Watch your step, please. The restaurant is on your right.
w I leave the side door unlocked at six every evening. You may use it.
c I am sorry, but the hotel is full.
m I polish the brass before the guests come down.
n Many of our guests do not want their wives to know they are here. I do not mention it.
o Shall I call you a taxi, sir?
r I have only one umbrella, so I walk the guests to their cars one at a time.
h This coat weighs nineteen pounds, and I have to wear it even in summer.
x The police asked me to describe the people who robbed the hotel. I said I had not seen their faces.
t I heard what you did. If you ever need to get out of this hotel quickly, come to me.
k A man died on this sidewalk because of you. I held his hand until the doctor came.
p Two detectives are waiting for you in the lobby. Do not go in.
q Every evening I write down who came to this hotel, and whom they met. I have done it for nineteen years.
> harlan_whitlock Mr. Whitlock has called me George for nineteen years. My name is Cecil.
> amory_sloane Judge Sloane has dinner here on Thursdays with men who come up before him in court on Friday. They give him envelopes.
! blackmail about:amory_sloane trust:40 | On Thursdays Judge Sloane dines with men he will have to judge on Friday. They bring money in their coats, and he takes it home. I take care of the coats, so I have seen it.
! lore search:dallas_hotel | In the luggage room, in a trunk marked MR. GEORGE: the doorman's nineteen notebooks. They list everybody who has met in the hotel since he began.
? item pocket_watch 1 | My watch has stopped after nineteen years, and guests ask me for the time all day. Could you find me another pocket watch? | It loses one minute a day, but that will do very well. Thank you.
+ enc_raines_lake Mr. Raines had to walk home from the lake. He hasn't been drunk at my door since.
+ enc_raines_sorry I told my wife that Mr. Raines apologized to me. She made me tell it twice.
+ enc_saw_412 You helped them bring Leo down from the fourth floor. The gentleman in room 412 is all right. I had somebody sit with him that night.

ellis_grover|Ellis Grover|man_town|60|m|dallas_guns|dallas_guns|greedy lawful nosy cautious
@ Pear-shaped, leather apron, half-moon glasses, eight fingers.
~ .95 .9 Patient, slow shopkeeper.
# Owns Elm Street Hardware and Guns. He sells to farmers, to the police and to robbers. He lost two fingers when he showed a customer a gun.
* 0-6 home sleep; 6-7 home eat; 7-12 work serve; 12-13 dallas_cafe eat; 13-18 work serve; 18-19 work wrench; 19-21 home listen; 21-24 home sleep; 9-12 home read sun; 13-17 dallas_armory talk sun
& frank_hamer sold him a rifle, tells everybody 55; walt_dunning buys pencils 25; roy_teller buys machine guns without a receipt 10; hiram_stokes brother-in-law 35; knuckles_doyle doesn't pay his bills -10; abner_hobbs buys his stock from him 35; hank_dillard customer for forty years 45; clem_yoder forgives his debt every year 40
g I sell nails, rope, lamp oil and guns. What do you need?
g Do you want a gun for hunting, or to protect yourself?
w I'm supposed to write down everybody who buys bullets. I won't write down your name.
c I won't sell you anything. Please leave my store.
m Farmers come in first, before they start work. The police come at about ten.
n The store's closed. I live upstairs, and I have a gun, too!
o That's eight pounds of nails. Do you want them in a bag?
r Keep your bullets dry, or they won't fire.
h Don't leave bullets on the dashboard in this heat. They can go off.
x You robbed a gun shop. I could have shot you, and I nearly did.
t I've marked your bill as paid. Don't tell my wife.
k The police will check the number on that gun and find out I sold it. Then I'll have to say so in court.
p There's a poster with your faces on my door, and a policeman comes in every hour. Don't stay long.
q I count my dynamite every night. Six sticks are missing, and I haven't told the police.
y Every time you rob a bank, the police come here and buy more guns. They bought everything on that wall.
> frank_hamer [1934-02] Frank Hamer bought a rifle from me. He used to be a Texas Ranger, and he's hunting somebody.
> clem_yoder Clem Yoder, the storekeeper in Boise City, owes me ninety dollars. He pays me two dollars a month, and I let him.
! lore trust:40 | My own son stole six sticks of dynamite from me in March and went to the oil field at Kilgore. If I tell the sheriff, my boy goes to prison. His mother doesn't know, either.
! robbery dallas_guns search:dallas_guns | A note taped inside the cash drawer: "Lock on back door is broken. Fix before winter." It was written four winters ago.
? item road_map 1 | My son ran away to the oil field at Kilgore, and I don't know how to get there. Could you bring me a road map? | It isn't as far as I thought. I'll close the store on Sunday and go see him.

hazel_quinn|Hazel Quinn|woman_town|24|f|home:dallas:south|dallas_theatre|kind brave poor proud
@ Auburn curls, usher's jacket with a missing button, drums on things with her fingers.
~ 1.1 1.05 Quick and bright.
# Played the piano at the Palace until the talking pictures came. Now she sells the tickets. Late at night she plays the old piano in the lobby.
* 0-1 work play; 1-9 home sleep; 9-11 home sew; 11-12 dallas_market shop; 12-18 work sell; 18-19 dallas_boxing eat; 19-24 work sell; 14-17 dallas_jazz play mon; 10-12 west_dallas_church play sun
& knuckles_doyle uncle 65; lonnie_tate comes every Tuesday, she likes him 60; deacon_shaw taught her piano 65; opal_reeves gives her passes for news 35; dixie_rowe went to school with her 45; roy_teller he flirts with her, she dislikes him -25; cricket_malloy friends since one summer 50
g Do you want one ticket or two? The picture starts in ten minutes.
g I used to play the piano for the silent films here. Now I sell the tickets.
w Go up to the balcony. The light's broken there, so nobody will see your faces.
c You'll have to pay full price, and please don\'t talk during the picture.
m We don't open until noon. I worked late last night.
n Everybody's gone home, so I can play the piano for a while. You can stay and listen.
o Two tickets for the balcony. That's thirty cents.
r It's always full when it rains. People come in to get dry.
h It's twenty degrees cooler inside, so come in, even if you don\'t like the picture.
x You robbed the box office, and now my boss thinks I helped you.
t I put you on the free list as Mr. and Mrs. Smith. You can come any time.
k People in the line were talking about that shooting like it was a picture show. I had to go outside.
p You're in the newsreel tonight, right after the swimming contest. Leave now, before somebody recognizes you.
q A young man comes every Tuesday, and he never watches the picture. He looks at me. I've started to dress up on Tuesdays.
b You always watch the actresses so closely. Did you ever want to be in the pictures?
> lonnie_tate Lonnie Tate, the barber's nephew, comes every Tuesday. He hums along with the music, and he's a good singer.
> knuckles_doyle My uncle Knuckles paid for my piano lessons. He says the money came from raffles, but I know it was his.
! lore overhear:dallas_theatre | A movie house in Chicago that still shows silent films has offered Hazel a job as a pianist. The letter came a month ago. She hasn't answered it, because she doesn't want to leave Lonnie Tate.
? item camera_film 1 | They're going to sell the old theater organ for scrap. I found a camera, but I need a roll of film to take a picture of it first. | It's a good picture. I'll hang it over the piano.
+ enc_hazel_stay You're the one I told about Lonnie. I still play louder on Tuesdays.
^ enc_lonnie_said | gone

otto_brandt|Otto Brandt|worker|41|m|home:dallas:west|dallas_garage|honest poor secretive stubborn
@ Square, oily to the hairline, one brown eye and one glass eye, a St. Christopher medal on his cap.
~ .85 .9 German-Texan accent. Knows engines, dislikes chatter.
# Night mechanic in Dallas. He lost an eye in the war, fighting for America. People hear his accent and think he fought for Germany.
* 0-4 work wrench; 4-11 home sleep; 11-12 home eat; 12-14 dallas_cafe eat; 14-16 west_dallas_scrap wrench; 16-18 home rest; 18-24 work wrench; 10-16 love_field wrench sun
& gus_halloran drinks with him 35; tully_banks buys car parts from him 25; henry_barrow taught him to weld 50; hiram_stokes writes to him about carburettors 40; mags_holloway built her racing engine 60; wes_tolliver fought in the same battle 45; roy_teller makes him repair police cars for nothing -30
g What is wrong with the car? Start the engine, and I'll listen to it.
g That knocking is a loose rod. Don't drive it any farther.
w Put your car in the second bay. The light is broken there, so nobody can see it.
c I have too much work. Go to another garage.
m I worked all night. I'm going to bed now.
n I like to work at night, because the customers don't stand here and talk.
o Hold the lamp for me, please. On the other side. This eye is glass.
r If the car won't start in the rain, dry the wires first.
h Don't open the radiator while it is hot! You will burn your hands.
d Change your oil after this storm. The dust will ruin the engine.
x You stole my tools. I can't work without them.
t I put new spark plugs in your car. You don't have to pay.
k I had to wash the blood out of that car seat. I saw enough blood in the war.
p The police brought me three cars and asked me to make them faster, so they can catch you. I'll take a week over it.
q People hear my accent, and they ask me why I fought for the Germans. I didn't. I was in the American army.
y You brake late and change gear early. I can see it from the wear. Change gear a little later, and she'll last longer.
> mags_holloway Mags Holloway is the best racing driver in Texas. I built her engine.
> roy_teller Captain Teller makes me repair his police cars for nothing. So I put sugar in his gas tank.
! lore search:dallas_garage | Behind the parts catalogues: a photograph of American soldiers in France. Otto is in the front row as a sergeant, with two medals. He has never told anybody.
? item whiskey 1 | Every year on May twenty-eighth I drink a glass to my friends who died in the war. This year I can't afford a bottle. Can you get me one? | Thank you. We were four friends, and I'm the only one who came home.

amory_sloane|Judge Amory Sloane|banker|66|m|home:dallas:north|dallas_court|proud crooked cautious|wealth=1 price=200
@ Thick white hair, black robe over a golfing pullover.
~ .8 .75 Deep courtroom voice, formal.
# Judge in Dallas. He was honest for twenty years. Four years ago the banker Whitlock bought his mortgage, and since then he rules as he is told.
* 0-7 home sleep; 7-8 home eat; 8-9 dallas_barber barber; 9-12 work write; 12-14 dallas_hotel eat; 14-17 work write; 17-19 home read; 19-22 home drink; 22-24 home sleep; 18-22 dallas_hotel eat thu; 9-12 white_rock walk sat; 10-12 home read sun
& harlan_whitlock owns his mortgage and tells him how to rule -20; roy_teller plays golf with him -5; walt_dunning ashamed in front of him 30; opal_reeves reads what she writes about him 25; cole_sutter sends him prisoners, asks no questions 5; cecil_monroe never tips him 15; emma_parker sent her daughter's husband to prison 20; isaiah_booker threw out his case -10
g I'm Judge Sloane. If you have a case, speak to the clerk first.
g The court is closed for lunch. Come back at two.
w Sit down. You're almost the only people who don't want a favor from me.
c I could give you thirty days in jail for talking to me like that.
m I have sixteen cases today, and most of them are drunks.
n I don't sleep well. I keep thinking about some of my decisions.
o You were drunk in the street, and it's your third time. The fine is ten dollars.
r The roof of my courtroom leaks, and the county won't repair it.
h It's too hot to wear this robe, but I have to.
x You robbed a court of law. I'll have to sign a warrant for you myself.
t I dismissed the charge against you. It was a small one, but I could do that much.
k If they bring you before me for that killing, I'll have to sentence you to death.
p There's a warrant for you on my desk. I won't sign it before noon, so leave the city now.
q Four years ago I took money for a decision, for the first time. It was October ninth. I've done it many times since.
b I sentenced your husband to five years, Miss Parker. He looked at you the whole time. I'm sorry for you.
> harlan_whitlock I owe Mr. Whitlock twelve thousand dollars. If I don't decide his cases the way he wants, he'll take my house.
> walt_dunning Sergeant Dunning is an honest man. He knows I take money, and he still stands up when I come in.
! blackmail about:harlan_whitlock trust:50 | In my office, inside the second volume of Blackstone, is a letter from Whitlock. He tells me how to decide a case. It proves that he bribed me.
? item whiskey 1 | A man is accused of selling whiskey, and somebody drank the bottle that was the evidence. I need another one before two o'clock. | Thank you. Now I can hold the trial.

tiny_mazur|Tiny Mazur|gangster|33|m|home:dallas:west|dallas_speakeasy|loyal kind brave|price=5
@ Six foot six, dinner jacket mended at the shoulder, a daisy in the buttonhole.
~ .65 .8 Very deep, very polite.
# Doorman at the Blue Lantern. A boxer who won all his twenty-three fights and then stopped, because he hurt a man badly and his mother asked him to.
* 0-1 work guard; 1-2 home talk; 2-4 work guard; 4-12 home sleep; 12-14 home cook; 14-16 dallas_boxing train; 16-18 dallas_market shop; 18-24 work guard; 9-12 home cook sun
& knuckles_doyle trained him 50; lila_fontaine walks her to the trolley every night 65; lonnie_tate Lonnie owes him, he doesn't press 20; roy_teller has to give him the bribe -35; dixie_rowe in love with her, hasn't said so 60; cecil_monroe respects a fellow doorman 45; nell_ortega buys rice for his mother there 40
g Good evening. Please leave your coats and guns with me.
g You have to know the password to go in. I will let you in this time.
w You can go in. If you need to leave fast, use the back door. I will hold it open.
c You can't come in. Please don't make me throw you out.
m I am going home to bed. The club opens again at eight.
n It is quiet tonight. I hope it stays like that, because I don't like fighting.
o No fighting and no politics inside, please.
r Come and stand under the awning with me until the rain stops.
h I have to keep my jacket on in this heat. There is a big tear in my shirt.
x You hit me with a chair and robbed the club. The boss took the money out of my pay.
t I told my mother what you did for us. She knitted you a scarf.
k I hurt a man once in a fight, and he never talked right again. I send him money. You killed one.
p If the police come, I ring a bell, and we hide the drinks in nine seconds. You go out through the back.
q On Fridays I go home to my mother from one to two. Nobody watches the door then, and it worries me.
> roy_teller Captain Teller comes for his envelope on the first of the month. If the boss didn't pay him, the police would close us.
> dixie_rowe There is a dancer in Kilgore named Dixie Rowe. I paid for ten dances, and we just sat and talked. I want to go back.
! robbery dallas_speakeasy overhear:dallas_boxing | On Friday nights Tiny leaves the door of the Blue Lantern from one to two to visit his mother. The bell under his foot is the only alarm, so during that hour there is none.
? item chocolates 1 | It is my mother's name day, and I have to work tonight. Could you buy some chocolates for her? Soft ones, please, because she has bad teeth. | She was very happy. She says you have to come to dinner.
+ enc_mob_paid The men in the green Packard say you've paid your bill. They won't come after you for that one again.

ned_ferris|Ned Ferris|man_town|67|m|white_rock|white_rock|honest cautious superstitious talkative
@ Leathery, canvas hat stuck with fishing flies, rolled trousers.
~ .88 .8 Whispers, so as not to scare the fish.
# Rents out rowboats at White Rock Lake in Dallas. He has pulled ten strange things out of the lake, and reported seven of them to the police.
* 0-4 home sleep; 4-8 home fish; 8-12 work serve; 12-13 home eat; 13-18 work serve; 18-20 home fish; 20-24 home sleep; 7-9 dallas_market sell fri
& marco_bellini sells him catfish 45; gus_halloran fishes with him on Sundays 40; roy_teller rents him a locker, afraid of what is in it -25; sol_adler sits with him, they don't talk 40; birdie_malone asks her to marry him once a year 60; remy_thibodeaux they send each other fish hooks 30
g Please talk quietly. You're scaring the fish.
g A boat's fifteen cents an hour. Do you want one?
w Take the green boat. You don't have to pay.
c I don't have a boat for you today.
m Come early if you want to fish. They stop biting when the sun's up.
n Somebody rows out to the deep end at night with a lamp. I'm afraid to ask who.
r Fish bite well in the rain. I'd stay out, if I were you.
h The lake's two feet lower than last month. You can see the old gatepost now.
s There's ice near the shore, so you can't take a boat out.
x You took the tin from my counter. There was no money in it, only fishing flies. I spent three years making them.
t I caught a nine-pound catfish, and I saved half of it for you.
k Don't throw that man's body into my lake. Please. Too many things end up in there already.
p Lift the floor of the boathouse. There's a small boat under it, and nobody will see you leave.
q Captain Teller goes out fishing every Saturday, and he never buys bait. So what's he doing out there?
> roy_teller Captain Teller rows out with a heavy trunk and comes back without it. I think he's hiding evidence in my lake.
! lore trust:30 | There's a car at the bottom of the lake. I never told the police, because I think one of them put it there. When the water's low, you can stand on its roof.
! stash white_rock+14,22 $46 trust:45 | I don't trust banks, so I keep my savings in a bait tin inside the old gatepost. You can only reach it when the lake is low.
? letter birdie_malone | I ask Birdie Malone, at the diner in Huntsville, to marry me once every year. Would you take her this year's letter? | She said she'd marry me when the lake freezes? It froze in 1930! I'm going to send her the newspaper that says so.
+ enc_lake_trunk Sergeant Dunning came for that trunk. He's checking the number on the badge.
+ enc_trunk_sold Captain Teller sits by the lake on Saturdays now and watches me. I wish you hadn't told him about that trunk.

arlo_finney|Arlo Finney|man_town|36|m|dallas_speakeasy|dallas_speakeasy|timid honest kind nosy|offstage
@ Small, short-sighted, celluloid collar, ledger under his arm, jumps at noises.
~ 1.14 1.1 Small, quick, nervous.
# Kept the accounts at the Blue Lantern and wrote down every bribe, so Captain Teller wanted him dead. Since he was rescued, he has been hiding at the Dunnings'.
* 0-7 home sleep; 7-12 work write; 12-13 work eat; 13-18 work write; 18-24 home sit
& walt_dunning hid him from Captain Teller 65; mabel_dunning looks after him 60; roy_teller tried to have him drowned -85; tiny_mazur helped him by leaving a window open 55; adele_winslow has read her accounts, never met her 45; opal_reeves would like to tell her everything, but is afraid 25
g Please don't tell anybody you saw me. Captain Teller wants me dead.
g Is that a green Packard outside? That's the car they took me away in!
w You saved my life. I still feel sick when I think of how fast you drove.
c If anything happens to me, three people have copies of what I know. So don't try anything.
m I slept for four hours last night. That's better than yesterday.
n Did you hear somebody on the stairs? I'm afraid they've found me.
r I don't like the rain. It makes me think of the river.
h Miss Dunning knitted me a scarf, and I have to wear it, even in this heat.
x I trusted you, and you robbed people. I've written down the amount.
t I was wrong about you two. I'm sorry I said you were only criminals.
k I used to write down money that was paid for killings. I never saw one. You've done it yourself, and I can't talk to you.
p Miss Dunning's at the window, and she has her shotgun. She says the police are coming, so you have to go.
q Every month I had to write "sundries, forty dollars" in the accounts. It was really a bribe for Captain Teller.
> roy_teller Captain Teller's men were taking me to the river to drown me. He told me it was only a drive.
! blackmail about:roy_teller trust:25 | I remember four years of the Blue Lantern's accounts by heart. Captain Teller got forty dollars on the first of every month. I put the money in the envelope myself.
? item typewriter 1 | If I write down everything I remember, a court can use it against Captain Teller. Could you bring me a typewriter with a dollar sign on it? | Thank you. It'll be two hundred pages, and I've finished the first one.
^ sm_driving_01 | home:dallas:west | home:dallas:west | 0-4 home sit; 4-8 home sleep; 8-12 home write; 12-13 home eat; 13-17 home write; 17-19 home sew; 19-22 home listen; 22-24 home sit; 20-22 white_rock walk fri
`);
