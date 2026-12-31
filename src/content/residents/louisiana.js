// Gibsland, the bayou, the river docks, the piney woods. Format: _kit.js
import {residents} from './_kit.js';
export default residents(`
rosa_canfield|Rosa Pomeroy|waitress|36|f|gibsland_cafe|gibsland_cafe|kind gossip nosy honest
@ Plump, dimpled, order pad on a ribbon, hair coming down by noon.
~ 1.08 1.1 Louisiana singsong. Friendly and curious.
# Owns the cafe in Gibsland, where the whole town eats, the sheriff too. She remembers what everybody orders.
* 0-4 home sleep; 4-5 work sweep; 5-13 work cook; 13-14 home rest; 14-20 work serve; 20-22 home porch; 22-24 home sleep; 9-12 gibsland_church sing sun; 14-15 gibsland_store shop thu
& sister_odessa friend 60; john_cole regular, thinks he's too thin 40; amos_kern regular, black coffee 25; lucille_broussard rivals since a pie contest 5; della_bright good customer, hardly talks 55; remy_thibodeaux knows he smuggles 30; ivy_methvin always sits facing the door 10; birdie_malone sends her recipes 45; auguste_lemoine leaves advice instead of tips 15
g Sit down. The coffee's hot. Where are you folks from?
g Do you want two sandwiches to take with you, same as last time?
w I put extra pickles in your sandwich, the way you like it.
c I'm closing now. You'll have to eat somewhere else.
m The biscuits come out at five, and the sheriff comes in at six. Eat before then.
n Who's down there? I'm on the porch, and I've got a bucket of water!
o That's one bologna and bacon sandwich and one plain. I'll wrap them for you.
r It'll rain all day. The road to the bayou will be flooded by tonight.
h The pie's melted in this heat, so I'm selling it as pudding.
f The fog's so thick that you can't see the church. The bayou people come in to shop when it's like this.
x You robbed me? I would have let you eat and pay me later. I do that for everybody.
t Sister Odessa told me what you did for her people. Breakfast's on me.
k I was cooking that man's eggs when I heard you'd killed him.
p The sheriff's in the last booth, with his back to you. I'll drop a plate, and when he looks at me, you run.
q [1934-03] Some men I don't know have started coming in here every day. They drink coffee and watch the road. I think they're waiting for somebody.
b [1933-04] I read your poem in the newspaper. I liked it, but it made me sad.
+ sm_moonshine_sugar You found that sugar for us. I can bake pies again.
> lucille_broussard Lucille Broussard won the pie contest, and she says she uses shortening. That's a lie.
> ivy_methvin [1934-03] Ivy Methvin never has any money, but he paid me with a five-dollar bill last week. Who gave it to him?
! lore overhear:gibsland_cafe | [1934-03] Four men in Texas hats have eaten in Rosa's back room three times this month. They ask which road John Averill uses. One of them never takes off his gray hat.
? item apple 4 | I want to bake a better pie than Lucille Broussard. Could you bring me four good apples? | This is the best one I've made. I'm taking it to the church supper, so Lucille has to taste it.
q If a family starts buying more sandwiches than they can eat, I know they're hiding somebody.
! lore trust:35 | Lucille's own mother gave me the recipe that won the pie contest. It says butter. Lucille has told everybody it's shortening for six years. I can't say so, because then she'd know who told me.

john_cole|John Averill|farmer|48|m|cole_house|cole_house|loyal poor cautious honest
@ Slope-shouldered, straw hat, shirt buttoned to the neck, an old hound beside him.
~ .85 .8 Murmurs. Talks to his dog, Senator.
# Farmer near Gibsland. He rents an empty house to people who pay in advance and want to stay hidden. He worries about it at night.
* 0-5 home sleep; 5-6 home eat; 6-12 home plow; 12-13 gibsland_cafe eat; 13-18 home plow; 18-21 home porch; 21-24 home sleep; 9-12 gibsland_church sit sun; 10-12 lumber_mill haul sat
& rosa_canfield gives him free pie 45; ivy_methvin neighbor, doesn't trust him 5; amos_kern thinks the sheriff is hiding something 10; axel_larsen sells him timber 35; della_bright mends his clothes, he brings her wood 45; auguste_lemoine owes him money, due in May 0; remy_thibodeaux trades him ducks for tobacco 35
g Nobody comes down this road unless they're lost. Are you lost?
g That's my dog, Senator. He doesn't bite.
w The key to the house is where you left it. I won't tell anybody you're here.
c I've got nothing to say to you.
m The dew was heavy, and your tire tracks showed all the way to the house. I swept them away with a branch.
n Put your lamp in the back room. The front window can be seen from the ridge.
o I have to finish this row before dark. What do you want?
r This road's going to be all mud. You can't drive out today, but nobody can drive in, either.
h It's too hot to work the mule, so I'm waiting until evening.
f You'll be safe today. Nobody can see the house in this fog.
x I'm poor, and I let you hide in my house, and you robbed me anyway.
t You fixed the roof on that house. It doesn't leak anymore. Thank you.
k I heard about that killing. You have to leave my house by dark. I can't hide you after that.
p I saw a strange car at the turn an hour ago. There were men in it, watching this road.
q The sheriff asked me how much rent I charge for the empty house. I said nobody lives there, and he wrote that down.
> ivy_methvin [1934-03] Ivy Methvin asked me which nights you two are at the house. I said I didn't know. I don't know why he wants to know that.
> amos_kern [1934-03] Sheriff Kern used to stop and talk to me. Now he just drives past. I think he's hiding something from me.
! lore trust:35 | [1934-03] Some men from Texas said they would pay my debt to the bank if I keep quiet about what they're doing here. I haven't agreed to it. But I haven't told you until now, and I'm ashamed of that.
? item jerrycan 1 | My truck's out of gas. If I buy some in town, people will ask where I'm driving. Could you bring me a can? | Thank you. I'll pay you back when I've sold the cotton.
+ enc_cole_dog I still talk to my dog about you folks. He says you should stay off the mill road.

ivy_methvin|Ivy Methvin|farmer|50|m|methvin_farm|methvin_farm|poor greedy nosy loyal|essential
@ Gaunt, tobacco-stained, squints with one eye, never sits with his back to anything.
~ .88 .9 Whining. Talks about his family when he is thinking about money.
# Henry Methvin's father. He drives a log truck. He has made a secret deal with the Texas police: he will help them catch Clyde and Bonnie, and his son will be pardoned.
* 0-5 home sleep; 5-10 lumber_mill haul; 10-12 gibsland_store shop; 12-13 gibsland_cafe eat; 13-18 home haul; 18-22 home drink; 22-24 home sleep; 21-23 ambush_site sit mon; 9-12 gibsland_church sit sun
& ava_methvin wife 60; amos_kern has a secret deal with him 15; john_cole neighbor 10; frank_hamer has a written promise from him 0; axel_larsen fired him and hired him again 5; remy_thibodeaux stole his boat -30; auguste_lemoine owes him money, wants it forgotten 5
g Have you seen my boy Henry? Is he getting enough to eat?
g A man has to look after his own family first. Don't you think so?
w [1934-03] Are you two staying the night? Which night are you coming back?
c I won't tell anybody I saw you. Now go away.
m [1934-03] I was awake all night. I had a toothache, that's all.
n Who's there? Don't come up to a man's house in the dark like that. You frightened me.
o This old truck loses a wheel whenever I load it. It's usually on the Sailes road.
r There won't be anybody on the Sailes road today, in all this mud.
h I'm only sweating because it's hot. Why are you looking at me?
x You robbed me? I've got a family to feed!
t [1934-03] You shouldn't be so good to me. I mean it. I don't deserve it.
k My boy Henry wasn't there when that man was killed. If anybody asks you, you tell them that.
p [1934-03] Some policemen came to the house. They were very polite, and they asked about Henry.
q [1934-03] Do you always take the same road here? You ought to change it sometimes. I'm only saying.
> frank_hamer [1934-03] A man in a gray hat came to see me. He said he wanted to buy a hog. He only asked about Henry.
> ava_methvin My wife Ava prays out in the yard now. I tell her to do it indoors, so the neighbors don't start asking why.
! blackmail about:ivy_methvin search:methvin_farm | [1934-03] A letter hidden in a boot, with the seal of the State of Texas: "In return for the father's help, the State will look favorably on a pardon for the son." The space for the date is empty.
? money 10 | Could you lend me ten dollars? It's for Ava's teeth. | Thank you. Be careful on the road, both of you.
w Sit down, sit down. Any friend of Henry's is welcome here.
m The truck's broken again, so I've got no work today.
p Two policemen drove past here, toward the river. Go the other way.
q If your son was in prison, you'd sign anything to get him out. Wouldn't you?
t That was good of you. Nobody gives us anything as a rule.
! lore trust:35 | I went to the prison to see Henry. They made me wait three hours, and then they said it was the wrong Sunday. I told Ava I'd seen him and that he looked well.

ava_methvin|Ava Methvin|woman_town|47|f|methvin_farm|methvin_farm|poor pious kind loyal|essential
@ Worn feed-sack dress with a cornflower print, barefoot, wrings her apron when a car passes.
~ 1 .8 Nearly a whisper, slow.
# Henry Methvin's mother. She knows her husband has made a deal with the police, and she is afraid to tell anybody.
* 0-5 home sleep; 5-9 home cook; 9-15 home wash; 15-17 home cook; 17-19 home sew; 19-21 home porch; 21-24 home sleep; 9-12 gibsland_church pray sun; 10-11 gibsland_store shop sat
& ivy_methvin husband 50; sister_odessa prays with her, asks nothing 60; della_bright understands her, lost a brother 45; rosa_canfield sends her pie 35; cumie_barrow wants to write to her, can't finish the letter 40; lucille_broussard feels watched by her -10
g Henry never cried when he was a baby. I should have worried about that.
g Will you have some buttermilk? You must be tired.
w Stay a while and eat with us. You could stay until Thursday.
c Henry isn't here. I'd tell you that even if he was, but he really isn't.
m You come so often that I know the sound of your car.
n I can't sleep. I sit here and listen for cars.
r The rain's good for the beans. They needed it.
h I've hung wet sheets in the doorway. You can sit behind them, where it's cool.
x Take the money. If it helps you get far away from here, I'm glad.
t You're kind to my son Henry. I've seen it, and I thank you for it.
k Did that man have a mother? Somebody should go and see her.
p Don't take the road. Go along the creek, please. There are police on the road.
q [1934-03] Please don't come here on Wednesday. Don't ask me why.
b You remind me of myself at your age. I had a red dress, too.
> ivy_methvin [1934-03] My husband talks in his sleep. He says, "I never asked for money." I'm afraid of what he's done.
! lore trust:50 | I want to write to Clyde's mother. I've started the letter sixteen times. It says, "Dear Cumie, we both have boys in trouble." I don't know what to write after that.
? letter sister_odessa | [1934-03] Please give this letter to Sister Odessa at the church. Don't read it. Tell her to keep it safe and not to talk about it until I say so. | She put it inside a hymnal? That's a good place. Thank you.
q I write to Henry every month, and the prison sends the letters back. Now I write the answers myself.

amos_kern|Sheriff Amos Kern|deputy|53|m|home:gibsland:east|gibsland|lawful brave proud honest
@ Heavy-lidded, linen jacket, star pinned inside the lapel.
~ .8 .75 Slow and polite. Notices everything.
# Sheriff of Bienville Parish in Louisiana. He is honest. The Texas police want his help with an ambush, and he doesn't like it.
* 0-6 home sleep; 6-7 gibsland_cafe eat; 7-10 gibsland walk; 10-11 gibsland_bank talk; 11-12 gibsland walk; 12-13 gibsland_cafe eat; 13-15 shreveport_docks walk; 15-18 gibsland walk; 18-21 home porch; 21-24 home sleep; 9-11 gibsland walk sun; 11-12 gibsland_church sing sun; 22-23 bayou_camp watch fri
& ivy_methvin has a secret deal with him 5; rosa_canfield eats at her cafe 35; sister_odessa knows she hides people, says nothing 45; remy_thibodeaux knows he smuggles, lets him 30; frank_hamer invited him here, regrets it 0; john_cole should warn him, but may not 20; della_bright helps her with her letters 35; auguste_lemoine the bank is next door 25; lucille_broussard tells him everything, every hour 15
g Good morning. I'm Sheriff Kern. What are your names?
g Are you folks only passing through? I hope so.
w I'm going to look the other way for five minutes. You should leave in that time.
c This is a small town, and I know every car in it. I noticed yours right away.
m I always have my coffee here at this hour. It's early for strangers to be on the road.
n Only the doctor drives around here this late. Is somebody sick?
r Tire tracks last a long time in this red clay. I can follow any car after a rain.
h I don't run after people in this heat. I wait in the shade by the bridge, because they all have to cross it.
f You can't see ten yards in this fog. Drive slowly, or you'll end up in the bayou.
x The people you robbed have nobody but me to protect them. I'm going to find you.
t I heard what you did. I won't put it in a report.
k I have to go and tell that man's wife tonight. You ought to have to come with me.
p [1934-03] There are four policemen from Texas in my parish. I can't tell you why they're here, but you should leave.
q [1934-03] I've been asked to help with something. It's legal, and I still don't think it's right.
+ sm_moonshine_sugar That federal man searched the church cellar and found nothing. I knew he wouldn't.
> frank_hamer [1934-03] Frank Hamer never talks about arresting them. He talks about stopping them. I noticed that the first day.
> remy_thibodeaux Remy says he fishes for catfish at night, in January. I know he's smuggling whiskey.
! lore trust:55 | [1934-03] I asked the men from Texas if they'll call out a warning before they shoot. They couldn't agree about it.
? item cigar 1 | [1934-03] I gave up cigars for my wife. She's dead now, and I'm about to do a job I hate. Could you bring me one? | Thank you. I'll keep it until that job is over.
p There's a car I don't know on the Arcadia road. I'm going there now, and I'll drive slowly.
q On Sundays I stand outside Mount Zion and sing along. White people here don't go into a Black church, and I've never had the courage to do it.
! lore overhear:gibsland_cafe | Kern lost two elections because he wouldn't give Black prisoners to a lynch mob. He won the third by four votes. Sister Odessa voted for him, but they refused to count her vote.

remy_thibodeaux|Remy Thibodeaux|moonshiner|43|m|bayou_camp|shreveport_docks|brave greedy loyal superstitious
@ Slight, brown, muskrat cap, red kerchief, a gap in his teeth.
~ 1 1.15 Cajun. Cheerful, simple sentences, calls the water "she".
# Trapper in the Louisiana bayou. At night he smuggles rum and takes people across the water. He once nearly married Ruby Lamar in Joplin.
* 0-4 work haul; 4-10 home sleep; 10-14 home skin; 14-16 gibsland_store sell; 16-18 home smoke; 18-19 home eat; 19-24 work haul; 9-12 home sleep sun; 10-18 shreveport_fence sell sat
& sister_odessa afraid of her sermons 45; amos_kern the sheriff knows what he does 25; lou_holloway taught her to steer on the river 45; ruby_lamar nearly married her 50; ivy_methvin borrowed his boat and kept it -20; della_bright helped bury her brother 50; rosa_canfield she gives him credit 35; axel_larsen floats his logs down the river 25; lucille_broussard sells her possum and says it's rabbit 10; ned_ferris they send each other fish hooks 30
g You want to cross the water? I got a boat, and nobody can follow your tracks on the bayou.
g Be careful where you walk. In some places the mud, she will pull you under.
w Ah, my friends! Come, sit down. You need the boat tonight?
c I got no room in my boat for you.
m I worked all night. Me, I'm going to bed.
n Put out the lamp and don't talk. The sheriff's men are on the bank.
o This is a muskrat skin. In town they give me a dollar for it.
r The water, she's rising. We have to tie up the boat well.
h Don't swim here. The alligators lie in the shade, and you don't see them.
f This fog is good for smuggling. Tonight I can go right past the sheriff.
x You steal from my hiding place? Then you find your own way out of this swamp.
t For what you did, I take you across for free. Any night.
k Don't put that man in my bayou. You have to bury him, with a prayer.
p There's a little boat under the moss, by the dead tree. Take it. If I stop singing, the police are here.
q The sheriff counts my lanterns every night. So I hang up an extra one, and he looks in the wrong place.
+ sm_bounty_bayou_keeps They paid me to find that soldier. I told them I looked everywhere. He's safe on the far side of the water.
> sister_odessa Sister Odessa hides people in her cellar when there's fog. I bring them to her in my boat.
> amos_kern Sheriff Kern knows I'm smuggling. He never says it. He asks me how the catfish are.
! robbery shreveport_docks trust:30 | On Saturdays the rum money stays on the docks at Shreveport until the boat comes. There's only one man to guard it, and he drinks.
! stash bayou_camp+12,17 $52 search:bayou_camp | Inside a dead cypress behind the camp, wrapped in oilskin: money, a lady's comb and a wedding license from Joplin. It has two names on it, Remy's and Ruby Lamar's. It was never signed.
? item rope 1 | My rope, she broke, and without one the river takes my boat. You can bring me a good rope? | That's a strong one. I take you across any night, and you don't pay.
+ enc_nate_safe The boy got across, thanks to your lamp. If you ever need a boat, you come to me.
+ enc_nate_sold I know what you did to that boy. My boat isn't for you.

sister_odessa|Sister Odessa|woman_town|58|f|home:gibsland:north|gibsland_church|pious kind brave gossip stubborn|aliases=odessa
@ Black, small, white head wrap, choir robe, a hickory stick, two widow's rings.
~ .92 .95 Strong church voice. In private quiet and direct.
# Leads Mount Zion church near Gibsland and its school. On foggy nights she hides families in the cellar who are running from debts or a mob. Pearl Washington's elder sister.
* 0-4 home sleep; 4-5 home pray; 5-8 work sweep; 8-12 gibsland walk; 12-13 gibsland_cafe talk; 13-15 work sing; 15-17 methvin_farm talk; 17-20 home porch; 20-24 home sleep; 8-13 work sing sun; 13-15 bayou_camp talk sat; 15-17 work sew mon
& pearl_washington her younger sister 65; rosa_canfield friend 60; remy_thibodeaux wants to save his soul 50; eli_greer they sang in a choir together 65; ava_methvin prays with her 60; della_bright sat with her when her brother died 70; amos_kern hears him singing outside 40; lucille_broussard she counts everybody in church 15; auguste_lemoine refused her church a loan -30; lila_fontaine like a niece 65
g I'm Sister Odessa, and this is Mount Zion. Are you here to pray, or do you need help?
g Stand up straight when you come into this church.
w If anybody's after you, hide in the choir room. Nobody ever looks there.
c I'm trying to find something kind to say to you, and I can't.
m You're late. We started an hour ago.
n The church is always open. Come in and rest, if you need to.
o Altos, that was the wrong note. We'll sing it again from the beginning.
r This church stands high, so the water never gets in. Stay until the rain stops.
h There are paper fans in the pews. Take one.
f People who need to hide come to me on foggy nights. I've made up twelve beds in the cellar.
x You stole from people who trusted you. Take the money back to them, today.
t I thanked God for what you did, and now I'm thanking you.
k You killed a man, and you'll have to live with that. Come here, and I'll pray with you.
p There's a door under the altar, and twelve steps down to the cellar. Be careful, because the ninth one's broken.
q Two families at the lumber mill are being kept there because of their debts. I want to get them out, but I only have a mule and a wagon.
b [1933-04] I read your poem in the newspaper. You think a lot about dying. Come and talk to me about it.
+ sm_driving_07 I can drive the church truck now. A policeman stopped me for doing fifty-one miles an hour.
+ sm_robbery_ledger Thirty-one families were told every year that they still owed money. We have the real accounts now, and they never owed a cent.
> pearl_washington My sister Pearl runs a bar in Texas. I don't like it, but she's a good woman.
> remy_thibodeaux Remy brings people across the bayou to me at night. He smuggles whiskey, too, and I'm going to make him stop.
> ivy_methvin [1934-03] Ivy Methvin can't look me in the eye anymore. He's done something he's ashamed of.
! lore search:gibsland_church | [1934-03] A letter from Ava Methvin, inside hymnal number 214: "They are going to do it on the Sailes road. I am too afraid to warn them, and I cannot live with keeping quiet."
? item candlesticks 1 | Somebody stole the silver candlesticks from our altar. Could you find us another pair? I won't ask where you got them. | They're beautiful. We'll light them on Sunday.
! lore trust:40 | I've walked to Shreveport nine times to vote. Each time they ask me a question nobody can answer, such as how many bubbles are in a bar of soap, because I'm Black. I'm going back again.
+ enc_odessa_line You stood behind me at the registrar's office. I went back last Thursday, and he turned me away again. I'm going back.
+ enc_registrar_list What you wrote down is in Della's book now. She has eleven names, and she wants to show them to a judge.
+ enc_odessa_gun You meant well with that pistol, but now the registrar has a policeman at his door. Next time, stand beside me and put it away.

lucille_broussard|Lucille Broussard|woman_town|51|f|gibsland_store|gibsland_store|gossip nosy lawful proud
@ Corseted, cameo brooch, opera glasses on a stick, brass-coloured hair.
~ 1.12 1.15 Breathless. Gossips to everybody.
# Runs the general store and the post office in Gibsland. She opens other people's letters. Her nephew Nate has deserted from the army and is hiding in the bayou, and she tells nobody.
* 0-6 home sleep; 6-7 home eat; 7-12 work serve; 12-13 gibsland_cafe watch; 13-18 work serve; 18-19 gibsland walk; 19-22 home porch; 22-24 home sleep; 9-12 gibsland_church watch sun
& rosa_canfield rivals since a pie contest -5; amos_kern reports to him every hour 45; sister_odessa hasn't made up her mind about her 25; auguste_lemoine hopes he will court her 60; remy_thibodeaux knows his rabbit is possum 15; ava_methvin thinks she is hiding something 5; della_bright gives her too little sugar -5; axel_larsen buys a stamp every week, never posts a letter 20
g I don't know your faces. Where have you come from?
g That's a hat from Dallas. What brings you all the way to Gibsland?
w The sheriff asked me about your car. I told him it was blue. I know it isn't.
c I'm going to tell the sheriff that you were here.
m The mail came at six. I already know who got a letter.
n I wasn't watching you. I was only closing the curtain.
o The sugar's five cents a pound. Did you hear that Mrs. Pettigrew's having a baby?
r Everybody comes in here when it rains, and they all talk. I hear a lot that way.
h It's so hot that the glue on the envelopes melts. That's why some of them are open.
x You stole sixteen dollars and my best scissors. I've told everybody from here to Minden.
t I know what you did, and I won't tell anybody. For once I mean it.
k I love to talk about other people, but I can't talk about that killing. It made me sick.
p A man gave me a telephone number to call if I saw you. I'll say I lost it. Go quickly.
q My nephew Nate? He's in the army. I haven't heard from him lately. Why do you ask?
+ sm_bounty_bayou_keeps The newspaper says nobody named Broussard was ever found in the bayou. I've framed it.
> ivy_methvin [1934-03] Ivy Methvin gets letters from the State of Texas. I only looked at the envelope, but I'd like to know why.
> axel_larsen Axel from the lumber mill buys a stamp every Saturday. He's done it for four years, and he\'s never mailed a letter.
! lore trust:35 | The soldier they're looking for in the bayou is my nephew Nate. I gossip about everybody else, so nobody asks about my own family.
? item chocolates 1 | I'd like Mr. Lemoine at the bank to think somebody's courting me. Could you bring me a box of chocolates with a ribbon? | I opened it right in front of the bank, and he looked. Thank you. You can have a stamp for free.
+ enc_nate_safe Remy told me who held the lamp for my nephew. He's safe, and I won't forget it.
+ enc_nate_mill My nephew Nate has work at the lumber mill, and a bed. They tell me you drove him there.
+ enc_nate_sold You sold my nephew to the army for fifty dollars. I'll sell you what's on the shelf, but don't talk to me.

della_bright|Della Bright|woman_town|37|f|home:gibsland:south|gibsland|brave proud honest stubborn
@ Black, tall, yellow dress with a mourning band, a scrapbook under her arm.
~ .9 .85 Calm and exact. Won't be interrupted.
# Seamstress in Gibsland. Her brother Lucius worked in the lead mines in Joplin and died of the dust at thirty-four. She writes to newspapers, miners and doctors to prove that the company knew.
* 0-6 home sleep; 6-8 home sew; 8-12 gibsland_store sew; 12-13 gibsland_cafe eat; 13-15 gibsland_church write; 15-18 home sew; 18-20 home write; 20-22 home porch; 22-24 home sleep; 8-13 gibsland_church sing sun
& sister_odessa sat with her when Lucius died 75; stan_kowalski sends her the names of sick miners 60; opal_reeves prints her letters 50; irene_voss sends her X-rays 55; calvin_tate they write to each other 45; amos_kern took off his hat at the funeral 40; rosa_canfield friend 55; isaiah_booker reads her letters aloud at meetings 45; remy_thibodeaux dug her brother's grave 50; auguste_lemoine refused her a loan -25
g I'm Della Bright. I sew and mend clothes. Do you need something fixed?
g Did the mining company send you? If it did, please leave.
w Sit down. That was my brother's chair, but you may use it.
c I have nothing more to say to you.
m The mail comes at nine. I'm waiting for a letter from the miners in Joplin.
n I'm sewing late, because this dress has to be finished tomorrow.
o Hold out your arm, please. This sleeve is too short, but I can let it down.
r My brother coughed worst in wet weather. I think of him when it rains.
h I wear yellow because my brother hated black. It's cooler in summer, too.
x You stole the money I was saving for my brother's gravestone.
t You helped me. I wrote it in my book, but I didn't use your names.
k I keep a list of people who died because nobody cared. I have to add that man to it.
p Get under this wedding dress and keep still. I'll tell the police I'm in the middle of a fitting.
q I have the names of forty-one miners who died from the dust in Joplin. The company knew they were sick, and it said nothing.
+ sm_people_dust_card The newspaper has printed it now. The company knew the miners were sick, and it never told them.
> stan_kowalski Mr. Kowalski sends me the name of every miner who dies in Joplin. He's never forgotten one.
> auguste_lemoine I asked Mr. Lemoine at the bank for a loan, to take the mining company to court. He refused.
! lore trust:40 | The company offered me eight hundred dollars to sign a paper saying that my brother died of a weak heart. I need the money to keep my house. I haven't signed it.
? item camera_film 1 | A doctor in Dallas says a photograph of the X-ray can be used in court. I've got a camera, but I can't afford the film. Could you bring me a roll? | It came out clearly. That white part is the dust in his lungs.
+ enc_registrar_list Sister Odessa brought me the page you wrote at the registrar's office. Thank you for putting the date on it.

auguste_lemoine|Auguste Lemoine|banker|59|m|home:gibsland:west|gibsland_bank|proud timid lawful cautious
@ White goatee, pince-nez, a black silk umbrella, always bows a little.
~ 1.02 .8 Very polite, formal, nervous.
# Runs the bank in Gibsland. He is very careful with loans and terrified of thunder. He is fond of Lucille Broussard and too shy to say it.
* 0-7 home sleep; 7-8 home eat; 8-12 work write; 12-13 gibsland_cafe eat; 13-15 work write; 15-17 plantation_house talk; 17-19 home play; 19-22 home read; 22-24 home sleep; 9-12 gibsland_church sit sun
& lucille_broussard likes her, too shy to speak 35; leland_frye plays chess with him by post 45; harlan_whitlock used to admire him 10; amos_kern has the sheriff next door 30; della_bright refused her a loan, is ashamed of it 20; sister_odessa refused her four times 15; ivy_methvin was told to forget his debt 0; john_cole was told to forget his debt 5; rosa_canfield eats her plum tart 30
g Good day. I am sorry, but the bank is not lending any money at present.
g You are not here to rob me, I hope?
w I leave the side door of the bank unlocked. You may use it if you need to hide.
c I have to tell you that the sheriff's office is on the other side of this wall.
m I open the bank at nine. Please come back then.
n Who is that on the porch? You frightened me.
o Please sign here, and then here.
r Was that thunder? I am afraid of thunder. I shall have to lie down.
h It is far too hot for a collar, but a banker must wear one.
x You robbed my bank very politely, but I have been shaking ever since.
t I am in your debt. I did not expect that, and I am grateful.
k That man asked me for a loan of forty dollars, so he could move to Shreveport. I refused. He would still be alive.
p [1934-03] Four men from Texas have been here for weeks. They are not here on business, because they have not opened an account.
q [1934-03] The State of Texas has bought the debts of two farmers here, John Averill and Ivy Methvin. I cannot think why.
> john_cole [1934-03] Somebody told me not to ask John Averill for his money in May. In thirty years I have never had such an order.
> lucille_broussard Somebody gave Madame Broussard chocolates. I was jealous. Then I saw the receipt, and she had bought them herself.
! blackmail about:frank_hamer trust:40 | [1934-03] I have seen the letters. Texas will pay John Averill's debt and Ivy Methvin's in May, when a certain job is done. The letters do not say what the job is.
! robbery gibsland_bank overhear:gibsland_cafe | Lemoine is terrified of thunder. When there's a storm he shuts himself in the vault, and the money is left in the drawers at the counter.
? letter leland_frye | I play chess by mail with Mr. Frye at the bank in Grapevine, but the mail takes nine days. Could you bring him my next move? | He took my knight! I did not see that coming. I must think about my answer.
p The sheriff is asleep on the other side of that wall. I can hear him snore. You should go now.
q When there is a storm, I am not at my desk. I would rather not say where I am.
+ enc_lemoine_song You are the one who sang to me during the storm. I would know that voice anywhere. Please don't tell my customers.
+ enc_lemoine_robbed You robbed me while I was sitting in my own vault! I stay at my desk now, even when it thunders.

axel_larsen|Axel Larsen|worker|59|m|lumber_mill|lumber_mill|stubborn proud kind secretive
@ Very big, two fingers missing, sawdust in his beard, an old silver watch.
~ .7 .75 Swedish accent. Very few words, but whole sentences.
# Foreman at the lumber mill in Louisiana. His real name is Lindqvist. He changed it after a quarrel with his brother Anton, the tailor in Dallas. He has not spoken to him since 1909.
* 0-5 home sleep; 5-6 home eat; 6-12 work weld; 12-13 work eat; 13-18 work guard; 18-20 home drink; 20-22 home write; 22-24 home sleep; 9-11 gibsland_store shop sat; 10-15 bayou_camp fish sun
& anton_lindqvist brother, not spoken to since 1909 35; john_cole sells him timber 40; ivy_methvin fired him, hired him again -5; remy_thibodeaux floats his logs 30; lucille_broussard sells him a stamp every Saturday 20; stan_kowalski wants him to start a union 35; ola_benton tells him the news at the baths 45
g Yes? What do you want?
g Don't stand there. The logs roll down on that side.
w Sit down. There is coffee.
c Go away.
m The saws start at six. Then we can't hear each other.
n The men are asleep. Walk quietly.
o Stay away from the saw. It took two of my fingers.
r Rain is good. When the wood is wet, it can't burn.
h Put out that cigarette. In this heat, one spark burns down the mill.
f Nobody works in this fog. I lost a man that way.
x That was the pay for forty men. You could have asked me for work.
t That was good work. Thank you.
k I knew him. Go away from my mill.
p Hide behind the green wood. The dogs can't smell you there, because of the resin.
q I buy a stamp every Saturday to write to my brother. I never know how to begin.
> anton_lindqvist There is a tailor in Dallas named Anton. He is my brother. If you see him, tell me how he is.
> stan_kowalski Kowalski, the miner, writes to me every month. He wants my men to start a union. I think he is right.
! lore search:lumber_mill | In a cigar box by Axel's bed: two hundred and eight unused stamps and a letter he began four years ago. "Dear Anton, I was not the one who told Signe."
? item coffee 2 | We have no coffee left. The cook makes it from acorns, and the men are angry. Can you bring two cans? | This is real coffee. Thank you.
+ enc_nate_mill That young man you brought me counts well. I still haven't asked his name.
`);
