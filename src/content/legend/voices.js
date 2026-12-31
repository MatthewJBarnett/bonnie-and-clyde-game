// What strangers say to somebody whose name they know, and what the witnesses saw.
import {greets,looks} from './_kit.js';
export default [...greets(`
== hero
I know who you are, but don't worry. I won't tell the police.
Sit down and have something to eat. You're safe here.
My mother prays for you every night.
Is it true that you burned the mortgages at the bank? Everybody here is grateful.
You can sleep in my barn tonight if you need to hide.
You're {o}! I've heard a song about you.
== butcher
Take whatever you want, but please don't hurt me.
Please don't shoot. I have two children.
I knew one of the men you killed. He was my friend.
We don't want any trouble here. Please leave.
You're {o}. Please keep your hands where I can see them.
I'll serve you, but I don't want to talk to you.
== famous
Aren't you {o}? I've read about you in the newspaper!
Would you sign your name for me, please? You can write it on this flour sack.
I thought that you'd be taller.
A man came in on Tuesday and said that he was you. He left without paying.
My husband told me that you were dead!
You look just the way people describe you. You should wear a different hat, or the police will know you.
== ghost
There have been some robberies near here, and nobody knows who did them. Have you seen anybody?
Somebody has been stealing money around here at night. Can I help you?
Did you just come in? I didn't hear the door.
`),...looks(`
== name
I heard the name. One of the robbers shouted it, and another one turned around.
== face
The robber wasn't wearing a mask. I saw the whole face, and I'd know it again.
I'd recognise that face anywhere.
== plate
I wrote down the license plate. It was {plate}.
The plate was {plate}. I remembered it, so that I could tell the police.
== car
I didn't see their faces, but I saw the car. It was a {car}.
They came in a {car}. It stood outside for five minutes with the motor running.
== coat
I couldn't see the face, but I remember the clothes: {coat}.
== mask
They had handkerchiefs over their faces, so I only saw their eyes.
== voice
I was lying on the floor, so I only saw their shoes. But I heard them talk, and I'd know that voice again.
== kind
They were polite to us. They asked me to tell you that, but it's true.
== dead
I didn't see who fired. I was trying to help the man who was shot.
== nothing
I didn't see anything. I only heard the till open, and I thought it was a customer.
I was in the back room. When I came out, the money was gone.
`)];
