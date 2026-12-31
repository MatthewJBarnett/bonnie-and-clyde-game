import {rows,lines,news} from './_kit.js';
export default [
...rows('developer',['place','use','keeper','hours','price','print','trust','mail','note'],`
 -|drugs|-|0|.45|.04|-|-|Bring the film before ten, and the prints are ready at five. One of the clerks develops it in the back room.
 dallas_paper|-|opal_reeves|3|1.50|.10|-|-|The newspaper has a good darkroom and develops film for the public too. Reporters see every picture.
 platte_doctor|-|hollis_finch|4|.75|.05|15|-|Doc Finch develops his own X-ray pictures at night. He will do yours too, and he tells nobody.
 dallas_hospital|-|irene_voss|3|0|0|30|-|The X-ray room in the cellar can be used as a darkroom, and the door can be locked from the inside.
 gibsland_store|-|lucille_broussard|60|.40|.04|-|1|The film goes to Shreveport and back by mail. The postmistress opens letters and looks at the pictures.
 boise_store|-|hattie_yoder|60|.40|.04|-|1|The film goes off with Tuesday's mail. Hattie keeps the prints in a drawer and says that she does not look at them.`),
...rows('nature',['trait','call','talk','keep'],`
 lawful|.45|0|0
 honest|.2|0|-.2
 timid|.15|.05|0
 coward|.15|.1|0
 pious|.1|.05|-.1
 proud|.05|0|.05
 gossip|0|.55|.05
 nosy|0|.25|.15
 talkative|0|.4|0
 greedy|-.05|0|.4
 crooked|-.4|0|.3
 poor|-.1|0|.1
 secretive|-.2|-.35|0
 loyal|-.25|-.2|-.15
 kind|-.15|0|-.15
 generous|-.1|0|-.15
 brave|-.05|0|0
 bitter|.05|.1|.05`),
...lines({
taken:`Eight pictures on this roll. What name shall I write on the envelope?
Your pictures will be ready tomorrow, or tonight if we're quick.
Write your name on this ticket, please, and keep the other half.
We'll develop it for you. We don't look at people's private pictures.`,
wait:`Your pictures aren't ready. They still have to dry.
Not yet, I'm sorry. We're still developing them.
They aren't finished. Please come back a little later.`,
ready:`Here are your pictures. The one with the car is lovely.
All eight pictures came out well. Whoever took them is good at it.
Here you are. I put them in an envelope for you.
Two of the pictures are a little dark, but the others are fine.`,
nervous:`Your pictures? They aren't quite dry yet. Please sit down and have a free soda. Don't go away!
Oh! It's you. I'll fetch your pictures. Please wait here. Don't leave!
I can't find your ticket. It'll take me ten minutes. Will you wait here for ten minutes?`,
seized:`Two policemen came and took your pictures. I'm sorry. I couldn't stop them.
The police have your pictures. They know who you are, so you should leave quickly.`,
short:`There are only seven pictures. I'm afraid that one of them was spoiled.
One picture is missing. It stuck to the drum, and I had to throw it away.`,
caught:`All right, here it is! I only kept one picture. The newspaper pays twenty dollars for them, and I need the money!
I was only keeping it safe for you! Here, take it back!`,
quiet:`I know who you are. Hide these pictures somewhere. I won't tell anybody.
I saw who's in these pictures, but I won't tell the police.`,
trust:`Give me the film, and wait outside, please. No light can get into this room.
I'll develop it tonight, and I won't tell anybody that you were here.`,
refuse:`No, I'm sorry. I only develop my own pictures in there.
I don't know you well enough to do that for you.`,
bystander:`Hold still! I want a picture of you!
I got them! I took a picture of them!
Nobody will believe that I saw them! I need a photograph!`,
sold:`Please don't hurt me! You can have the picture. Here!
Two dollars for my picture? All right, you can have it.`,
pays:`Where did you get that photograph? How much money do you want for it?
Put that picture away before somebody sees it! Here's your money. Please don't show it to anybody.`,
dares:`Show it to my wife, then. She already knows about it. I won't pay you anything.
You can't frighten me with a photograph. If you don't leave, I'll telephone the sheriff.`}),
...news(`
evidence
POLICE FIND PHOTOGRAPHS OF {WHO}
Police have found a roll of film at {found}. They developed it overnight, and the pictures show {who} at {place}. Police in four states will get copies this week. "Until now we only had a description," an officer said. "Now we know their faces."

evidence
{WHO} IN THEIR OWN PHOTOGRAPHS
Police found a roll of film at {found}, with pictures that the outlaws took of themselves. They show {who} at {place}. Look at these faces carefully. If you know them, telephone the police.

sold
PHOTOGRAPH OF {WHO} SOLD TO THIS PAPER
Somebody who develops film for a living has sold this paper a photograph for twenty dollars. It shows {who} at {place}. We have given a copy to the police.

sent
{WHO} SEND PHOTOGRAPH TO THIS PAPER
This photograph came by mail, with a note. The note says that the last picture we printed was a bad one, and that this one is better. Police have the envelope and are looking for the place where it was mailed.

bystander
MAN PHOTOGRAPHS OUTLAWS BY CHANCE
A man was taking a picture of his wife when {who} ran out of {place} behind her. He pressed the button. The outlaws are a little out of focus, but police say that they can be recognized. The picture of his wife is good, too.

evidence_blank
FILM FOUND BY POLICE SHOWS ONLY A DOG
Police worked all night on a roll of film from {found}, because they hoped to find pictures of the outlaws. It shows a dog, a fence, and the same dog again. They are now looking for the owner of the dog.`)
];
