// Criminals who are nobody's friends, and people at the wheel of a car. Format: _kit.js.
import {barks} from './_kit.js';
export default barks(`
@criminal
> greet
What do you want?
This is our place. You'd better leave.
I don't know you, so I'm not talking to you.
Are you looking for somebody?
Go away. We're busy.
Are you from the police? You look like it.
> greet_night
What are you doing here at this time of night?
Go home. This isn't a safe street at night.
> challenge
Stop! You're not allowed in here.
Who sent you? Answer me!
Turn around and go back the way you came.
Don't come any closer. I have a gun.
You've come to the wrong place. Leave now.
> spotted
There they are! Shoot!
Somebody's here! Get your guns!
It's them! Don't let them leave!
They're here! Wake the others!
> lost
Where did they go? I can't see them!
Did they run away?
I think they've gone. Keep looking.
> search
Look behind the building.
Come out! We'll find you anyway!
I heard somebody. Go and look.
> reload
Wait! I'm loading!
I've got no bullets left in this one!
> flank
I'll go round behind them!
You go left! I'll go right!
> cover
Get down! They can shoot!
Get behind something, you fool!
> suppress
Don't let them come out!
Keep shooting! They're stuck in there!
> hurt
I'm hit! I'm bleeding!
They got me in the leg!
> mandown
They've killed {victim}!
{victim}'s down! Somebody help him!
> retreat
Let's get out of here! They'll kill us all!
Run! It isn't worth it!
> surrender
Stop! I give up!
Don't shoot! You can have the money!
> hostage
Come any closer, and I'll shoot this one!
> down
They're down. Take their money.
Leave them. Let's go.
> kill
He's dead. Let's get out of here.
I got one of them!
> plead
Take the money and go!
All right, take it! Don't shoot!
> robbed
You'll be sorry that you robbed us!
I'll remember your face!
> gawk
Were those shots?
Go and see what that noise was.

@driver
> scared
Don't shoot! Take the car!
All right! I'm getting out!
Please don't hurt me! The key's in it!
Take it! Just let me go!
Don't shoot! I'll walk home!
I haven't finished paying for this car! All right, take it!
Oh, Lord! Please put the gun down!
I'm stopping! I'm stopping!
`);
