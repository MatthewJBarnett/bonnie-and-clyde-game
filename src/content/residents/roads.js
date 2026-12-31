// People who are nowhere for long. Format: _kit.js
import {residents} from './_kit.js';
export default residents(`
frank_hamer|Frank Hamer|hamer|50|m|dallas_hotel|dallas_police|lawful brave stubborn secretive|essential offstage from=1934-02
@ Six foot three, gray hat, plain suit, many old wounds. Drives a Ford V-8.
~ .74 .75 Very quiet. Short sentences, no threats.
# Retired Texas Ranger, hired in February 1934 to stop Bonnie and Clyde. He sleeps in his car and studies their habits. He never says "arrest". He only appears in missions and in the manhunt.
* 0-4 home sleep; 4-12 work read; 12-13 dallas_cafe eat; 13-20 work write; 20-24 home read
& amos_kern needs his permission in Bienville Parish 25; ivy_methvin has a secret deal with him -5; roy_teller knows he is corrupt -55; walt_dunning thinks he is a good policeman 45; harlan_whitlock was invited to dinner by him 5; ellis_grover bought a rifle from him 35; cole_sutter works with him, dislikes him -20; cumie_barrow visited her, took off his hat 20; viola_crabtree telephoned her about her guests 20
g I'm Frank Hamer. The State of Texas hired me to find you.
g I didn't come to talk you into giving up.
w You had chances to stop. I've read all the reports, and I counted them.
c Go on and run. I'll find you.
m You slept here last night. The ashes are still warm.
n I saw where you camped, and I didn't come closer. I'm not ready yet.
r The rain has washed out your tracks. It doesn't matter. I know where you're going.
h You'll need water for the car in this heat. There are only four wells on this road.
x You robbed a small store this time. You must be short of money.
t An old woman told me you helped her. I wrote it down. It doesn't change what you've done.
k I knew the father of the man you killed. I had to write to him.
p You always drive in the same circle, and your mothers live in the middle of it.
q Everybody goes home sooner or later. I find out which road they take, and I wait there.
b I've read your poems, ma'am. You write about dying a lot. You could still walk away from him.
y You're the best driver I've ever followed, Barrow. I'm still going to stop you.
> walt_dunning Sergeant Dunning asked me to give them a chance to surrender. Nobody else in Dallas asked me that.
> cumie_barrow I went to see Barrow's mother. She knew why I was there, and she gave me a glass of water.
! lore search:dallas_hotel | A cardboard box in Hamer's room. He has written down Clyde's shoe size, Bonnie's brand of cigarettes and what they order in diners. There is also one of her poems, copied out by hand.

wade_corley|Wade Corley|ranger|37|m|dallas_hotel|love_field|lawful talkative timid kind|from=1934-02
@ New hat, new boots, new notebook, sunburn, a photograph of his twins in his hatband.
~ 1.02 1.1 Eager, explains too much, laughs when he is nervous.
# Young highway patrolman who drives for Frank Hamer. He was proud to be chosen. Now he is afraid Hamer means to kill the couple, not to arrest them.
* 0-6 home sleep; 6-7 dallas_cafe eat; 7-10 dallas_police write; 10-12 work talk; 12-13 grapevine_store eat; 13-15 state_line_store guard; 15-18 love_field watch; 18-20 dallas_theatre watch; 20-22 home write; 22-24 home sleep; 9-12 west_dallas_church sit sun; 13-16 white_rock fish sun
& frank_hamer drives him, they hardly talk 40; walt_dunning asks him what he can't ask Hamer 50; abner_hobbs buys soda pop there 40; hazel_quinn gives him free movie passes 30; mabel_dunning is knitting him a scarf 45; opal_reeves told her too much once 25; roy_teller refused him a favor -30; birdie_malone calls him "son" 40
g Good afternoon! Could I see your papers, please? And do you have a road map? I'm lost.
g Please don't be afraid of the rifle. They only gave it to me last week.
w You look like two people I'm supposed to be looking for. I'm not going to say anything about it.
c Stand still, please. I don't want to shoot anybody.
m I had to practice shooting this morning. I didn't like it.
n I telephone my wife at eight every night, so I can hear the twins. It costs ninety cents.
o Mr. Hamer stops the car, looks at a tire track and gets back in. He never tells me what he saw.
r I've been standing on this road since noon, and you're the first car.
h This uniform is made of wool. I'm boiling in it.
x There's a lady crying in there because of that robbery. I told her we'd get her money back, but I don't think we will.
t I heard you helped somebody. I left it out of my report, because Mr. Hamer would use it to find you.
k [1934-04] He was new on the motorcycles, and he was going to get married. I have his gloves, and I don't know who to give them to.
p If I see you, I have to arrest you. So I'm going to look at this map for a minute, and you should go.
q I asked Mr. Hamer what we'll do when we find them. He didn't answer me.
> frank_hamer Mr. Hamer's never been unkind to me. But he never says we'll arrest them, and that worries me.
> walt_dunning Sergeant Dunning told me to learn the names of all the dead, the policemen and the others.
! lore trust:40 | [1934-04] I've written a letter to give up this job. I keep it in my hat, behind the picture of my twins. I want to go home before we find them.
? item flowers 1 | [1934-04] Somebody put up a cross on Dove Road, where the two patrolmen were shot. I pass it every day. Could you bring me some flowers for it? | I put them at the foot of the cross. Thank you.
k When that man died, I put my coat over him, as they taught us. I didn't know what to do after that.
! lore trust:30 | Mr. Hamer left his box open, and I looked in it. He'd copied out one of her poems by hand. He'd done it twice, because he made a mistake the first time.
+ enc_wade_keys I never told anybody who opened my car that day. Please don't make me sorry for it.
+ enc_wade_papers You read the Captain's map. If he finds out, I'll lose my job, so I never saw you.
+ enc_wade_gun They took nineteen dollars out of my pay for that gun you threw away.
+ enc_hamer_cup Somebody was at the Captain's camp. He says his cup was put back with the handle on the wrong side.
`);
