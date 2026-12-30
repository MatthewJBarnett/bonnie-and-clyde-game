import {rows,lines,news} from './_kit.js';
export default [
...rows('developer',['place','use','keeper','hours','price','print','trust','mail','note'],`
 -|drugs|-|0|.45|.04|-|-|Eastman finishing, in by ten and out by five. Done in the back, by whoever is not selling ice cream.
 dallas_paper|-|opal_reeves|3|1.50|.10|-|-|The Dispatch has a real darkroom, and takes portraits on slow days. What goes through it is seen by people whose trade it is to look.
 platte_doctor|-|hollis_finch|4|.75|.05|15|-|Doc Finch does his own X-ray plates in the back, after dark. Nothing he sees there is what he ever saw.
 dallas_hospital|-|irene_voss|3|0|0|30|-|The X-ray room in the cellar has a red lamp, a tap and a bolt on the inside.
 gibsland_store|-|lucille_broussard|60|.40|.04|-|1|Goes to Shreveport by post and comes back by post. It is opened at least once on the way, over a kettle.
 boise_store|-|hattie_yoder|60|.40|.04|-|1|Goes off with Tuesday's mail. Hattie puts it in the drawer with the other people's babies and does not look, or says so.`),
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
taken:`Eight on the roll. Any name for the envelope? Any at all.
That'll be tomorrow, or today if the boy turns up.
Write what you like on the ticket. People do.
We don't look at them. We only count them.`,
wait:`Still hanging up to dry. You can't hurry it, it isn't toast.
Not yet. They're in the wash.
The boy's got them. He's careful, so he's slow.`,
ready:`Here you are. That one of the car is lovely.
All eight came out. Somebody in your family has a steady hand.
There. I put them in face down.
Two were a little dark. So was the night, I expect.`,
nervous:`They're... not quite dry. Why don't you sit down? Have a soda. It's on the house. Sit down.
Oh! It's you. Your pictures. Yes. I'll be right back with your pictures. Don't go.
Would you look at that, I've lost the ticket. It won't take ten minutes. Will you wait ten minutes?`,
seized:`Two men had them. With a paper. I'm sorry. I've got the empty envelope, if you want it.
They're gone, folks. County took them. If I were you I'd be gone too.`,
short:`Seven came out. You can count them if you like. Seven's a good number.
One of them stuck to the drum. It happens.`,
caught:`All right! All right, here. It was only going to be the one. They pay twenty dollars, do you know what twenty dollars is?
I was keeping it safe for you. Here. Look how safe it is.`,
quiet:`I'd keep these somewhere else than on you. I didn't say anything. Good afternoon.
Nice-looking bunch. I've already forgotten them.`,
trust:`Give it here. And stand outside, you're letting the light in.
I'll do it tonight. You weren't here, and neither was it.`,
refuse:`I do my own plates in there. I don't do strangers'.
Not for somebody I know as little as I know you.`,
bystander:`Hold it! Oh, that's a beauty!
Stand still a second! ...Got them!
Nobody'll believe me. Hold it!`,
sold:`Give it here, I'm not running. Here. It's only a picture.
Two dollars? It's yours. My wife says I waste film anyway.`,
pays:`Where did you... How much? No. How much for all of them?
Put that away. Put it AWAY. Here. Now I never saw you, and you never saw him.`,
dares:`Print it. Go on. I've been married to her for thirty years, there's nothing you can tell her.
You're trying to frighten me with a photograph? Sheriff's got a telephone, friend, and so have I.`}),
...news(`
evidence
POLICE DEVELOP FILM: IT IS {WHO}
The roll was no longer than a man's thumb. Officers who came by it at {found} had it developed overnight, and this morning {who} looked back at them out of the tray, taken at {place}. Every office in four states will have a print by the end of the week. "We have been hunting a description," said one of them. "Now we are hunting a face."

evidence
{WHO}, AS THEY SEE THEMSELVES
They took these themselves, and for fun. The pictures come from a roll of film which the police found at {found}. They show {who} at {place}, and nobody had asked them to smile. Mothers are requested to look closely, and then to look at whoever has rented the room upstairs.

sold
OUR READER HAD IT ALL THE TIME
A photograph has come to this paper from a person who handles a great many and does not usually look. This one shows {who} at {place}. The person asks for no thanks, and was given twenty dollars.

sent
{WHO} SEND US THEIR LIKENESS
It came in the ordinary mail with three cents on it, and a note that this one was better than the last. We print it for the public safety. The editor has been asked by the public's daughters whether there will be others.

bystander
MAN WITH A BOX CAMERA STOOD STILL WHEN OTHERS RAN
He was trying it out on his wife. Behind the wife, somewhat out of focus, is {who}, leaving {place} in a hurry. "I only pressed it," he says. The wife came out very well, too.

evidence_blank
FILM FOUND; SHOWS A DOG
Four officers and a chemist worked until morning on a roll of film from {found}. It shows a dog, a fence, half of somebody's hat, and the dog again. The inquiry goes on.`)
];
