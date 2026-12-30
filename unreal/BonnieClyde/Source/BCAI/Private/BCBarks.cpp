#include "BCBarks.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCNPCCharacter.h"
#include "BCTestMap.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/GameInstance.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"

namespace
{
	struct FLine
	{
		const TCHAR* Role;
		const TCHAR* Event;
		const TCHAR* Text;
	};

	// Who, when, what. {o} the outlaw, {town}, {dir}, {n}, {victim}.
	const FLine Lines[] = {
		{TEXT("civilian"), TEXT("greet"), TEXT("Morning.")},
		{TEXT("civilian"), TEXT("greet"), TEXT("How do.")},
		{TEXT("civilian"), TEXT("greet"), TEXT("Afternoon to you.")},
		{TEXT("civilian"), TEXT("greet"), TEXT("Fine day, if you don't mind dust.")},
		{TEXT("civilian"), TEXT("greet"), TEXT("You need something, friend?")},
		{TEXT("civilian"), TEXT("greet"), TEXT("Can't complain. Nobody'd listen.")},
		{TEXT("civilian"), TEXT("greet_night"), TEXT("Evening.")},
		{TEXT("civilian"), TEXT("greet_night"), TEXT("Late to be out walking.")},
		{TEXT("civilian"), TEXT("greet_night"), TEXT("You startled me.")},
		{TEXT("civilian"), TEXT("greet_night"), TEXT("Mind yourself after dark.")},
		{TEXT("civilian"), TEXT("greet_warm"), TEXT("Well I'll be. {o}, in {town}!")},
		{TEXT("civilian"), TEXT("greet_warm"), TEXT("My cousin lost his farm to that bank you hit. God bless you.")},
		{TEXT("civilian"), TEXT("greet_warm"), TEXT("You never paid for a cup of coffee in this town, hear?")},
		{TEXT("civilian"), TEXT("greet_warm"), TEXT("I'd shake your hand if nobody was looking.")},
		{TEXT("civilian"), TEXT("greet_cold"), TEXT("I don't want trouble.")},
		{TEXT("civilian"), TEXT("greet_cold"), TEXT("I got nothing to say to you.")},
		{TEXT("civilian"), TEXT("greet_cold"), TEXT("Keep walking, please.")},
		{TEXT("civilian"), TEXT("greet_cold"), TEXT("My brother-in-law's a deputy. Just so you know.")},
		{TEXT("civilian"), TEXT("gossip"), TEXT("Bank took the Ledbetter place. Forty acres, gone for a tax bill.")},
		{TEXT("civilian"), TEXT("gossip"), TEXT("They say cotton's down to five cents. Five cents!")},
		{TEXT("civilian"), TEXT("gossip"), TEXT("The mill let forty men go Friday.")},
		{TEXT("civilian"), TEXT("gossip"), TEXT("Preacher says the dust is a judgment. I say it's bad plowing.")},
		{TEXT("civilian"), TEXT("gossip"), TEXT("Roosevelt says he'll open the banks again. I'll believe it when I see it.")},
		{TEXT("civilian"), TEXT("gossip"), TEXT("My sister wrote from California. No work there either.")},
		{TEXT("civilian"), TEXT("gossip"), TEXT("Heard there's a dance at Stringtown, Saturday night.")},
		{TEXT("civilian"), TEXT("gossip"), TEXT("They're paying three dollars a day out at the oil field, if you live long enough to collect.")},
		{TEXT("civilian"), TEXT("tip_law"), TEXT("Saw {n} lawmen over {dir}. Didn't like the look of them.")},
		{TEXT("civilian"), TEXT("tip_law"), TEXT("There's laws {dir} of here. Go the other way.")},
		{TEXT("civilian"), TEXT("tip_clear"), TEXT("Haven't seen a deputy all day.")},
		{TEXT("civilian"), TEXT("tip_clear"), TEXT("Sheriff's gone fishing. That's what they tell folks, anyhow.")},
		{TEXT("civilian"), TEXT("tip_place"), TEXT("You want {place}? It's {dir}, about {n} yards.")},
		{TEXT("civilian"), TEXT("tip_place"), TEXT("{place} is {dir} of here. Can't miss it.")},
		{TEXT("civilian"), TEXT("recognise"), TEXT("Is that...? No. Can't be.")},
		{TEXT("civilian"), TEXT("recognise"), TEXT("I seen that face in the Dispatch.")},
		{TEXT("civilian"), TEXT("recognise"), TEXT("Lord. That's {o}.")},
		{TEXT("civilian"), TEXT("recognise"), TEXT("Don't look now. Don't look.")},
		{TEXT("civilian"), TEXT("cheer"), TEXT("Give 'em hell, {o}!")},
		{TEXT("civilian"), TEXT("cheer"), TEXT("That's {o}! Hey! God love you!")},
		{TEXT("civilian"), TEXT("cheer"), TEXT("You get those bankers good!")},
		{TEXT("civilian"), TEXT("cheer"), TEXT("They took my farm! You take theirs!")},
		{TEXT("civilian"), TEXT("warn"), TEXT("Laws {dir} of here! Get going!")},
		{TEXT("civilian"), TEXT("warn"), TEXT("Psst. {n} deputies, {dir}. Don't dawdle.")},
		{TEXT("civilian"), TEXT("warn"), TEXT("They're asking about you, door to door.")},
		{TEXT("civilian"), TEXT("hide_offer"), TEXT("Quick, into the house. I never saw you.")},
		{TEXT("civilian"), TEXT("hide_offer"), TEXT("Come round the back, before they see you.")},
		{TEXT("civilian"), TEXT("hidden"), TEXT("They're gone. Take the back road.")},
		{TEXT("civilian"), TEXT("hidden"), TEXT("You can come out now. I told them you went west.")},
		{TEXT("civilian"), TEXT("scared_gun"), TEXT("He's got a gun!")},
		{TEXT("civilian"), TEXT("scared_gun"), TEXT("Easy now. Easy.")},
		{TEXT("civilian"), TEXT("scared_gun"), TEXT("Oh Lord, put that away.")},
		{TEXT("civilian"), TEXT("scared_gun"), TEXT("Somebody's going to get hurt!")},
		{TEXT("civilian"), TEXT("flee"), TEXT("Run!")},
		{TEXT("civilian"), TEXT("flee"), TEXT("They're shooting!")},
		{TEXT("civilian"), TEXT("flee"), TEXT("Get off the street!")},
		{TEXT("civilian"), TEXT("flee"), TEXT("Help! Somebody help!")},
		{TEXT("civilian"), TEXT("flee"), TEXT("Inside! Everybody inside!")},
		{TEXT("civilian"), TEXT("cower"), TEXT("Please, please, please...")},
		{TEXT("civilian"), TEXT("cower"), TEXT("Don't shoot! I got a family!")},
		{TEXT("civilian"), TEXT("cower"), TEXT("Our Father, who art in heaven...")},
		{TEXT("civilian"), TEXT("cower"), TEXT("I didn't see anything!")},
		{TEXT("civilian"), TEXT("gawk"), TEXT("You hear that?")},
		{TEXT("civilian"), TEXT("gawk"), TEXT("What in the world...")},
		{TEXT("civilian"), TEXT("gawk"), TEXT("Was that a gun or a motor?")},
		{TEXT("civilian"), TEXT("gawk"), TEXT("Somebody's catching it.")},
		{TEXT("civilian"), TEXT("phone"), TEXT("I'm calling the sheriff!")},
		{TEXT("civilian"), TEXT("phone"), TEXT("Somebody get to a telephone!")},
		{TEXT("civilian"), TEXT("phone"), TEXT("Operator! Where's a telephone?")},
		{TEXT("civilian"), TEXT("phone_talk"), TEXT("Operator? Get me the sheriff. Hurry!")},
		{TEXT("civilian"), TEXT("phone_talk"), TEXT("Yes, I saw them plain as day!")},
		{TEXT("civilian"), TEXT("phone_dead"), TEXT("Hello? Hello? Line's dead!")},
		{TEXT("civilian"), TEXT("phone_dead"), TEXT("They've cut the wire!")},
		{TEXT("civilian"), TEXT("fight"), TEXT("Not in my town!")},
		{TEXT("civilian"), TEXT("fight"), TEXT("Drop it! I mean it!")},
		{TEXT("civilian"), TEXT("fight"), TEXT("I fought at the Marne, you don't scare me!")},
		{TEXT("civilian"), TEXT("plead"), TEXT("Take it! Take it all!")},
		{TEXT("civilian"), TEXT("plead"), TEXT("It's all I got till Friday.")},
		{TEXT("civilian"), TEXT("plead"), TEXT("You don't have to do this.")},
		{TEXT("civilian"), TEXT("plead"), TEXT("I'm putting them up, see? They're up!")},
		{TEXT("civilian"), TEXT("robbed"), TEXT("That was the rent...")},
		{TEXT("civilian"), TEXT("robbed"), TEXT("I hope it does you some good.")},
		{TEXT("civilian"), TEXT("robbed"), TEXT("You ought to be ashamed.")},
		{TEXT("civilian"), TEXT("robbed"), TEXT("That's my last four dollars.")},
		{TEXT("civilian"), TEXT("hostage"), TEXT("Please, I got children at home.")},
		{TEXT("civilian"), TEXT("hostage"), TEXT("Don't shoot! He's got me!")},
		{TEXT("civilian"), TEXT("hostage"), TEXT("I'll do whatever you say.")},
		{TEXT("civilian"), TEXT("released"), TEXT("Thank you. Oh, thank God.")},
		{TEXT("civilian"), TEXT("released"), TEXT("I won't say a word. I swear it.")},
		{TEXT("civilian"), TEXT("horn"), TEXT("All right, all right!")},
		{TEXT("civilian"), TEXT("horn"), TEXT("Hold your horses!")},
		{TEXT("civilian"), TEXT("horn"), TEXT("Go around!")},
		{TEXT("civilian"), TEXT("horn"), TEXT("Where's the fire?")},
		{TEXT("civilian"), TEXT("nearmiss"), TEXT("Watch it!")},
		{TEXT("civilian"), TEXT("nearmiss"), TEXT("You trying to kill me?")},
		{TEXT("civilian"), TEXT("nearmiss"), TEXT("Learn to drive!")},
		{TEXT("civilian"), TEXT("nearmiss"), TEXT("Crazy fool!")},
		{TEXT("civilian"), TEXT("bump"), TEXT("Pardon me.")},
		{TEXT("civilian"), TEXT("bump"), TEXT("Watch where you're going.")},
		{TEXT("civilian"), TEXT("bump"), TEXT("Hey, now.")},
		{TEXT("civilian"), TEXT("bump"), TEXT("Excuse you.")},
		{TEXT("civilian"), TEXT("body"), TEXT("Oh my God. He's dead!")},
		{TEXT("civilian"), TEXT("body"), TEXT("Get a doctor! Somebody get a doctor!")},
		{TEXT("civilian"), TEXT("body"), TEXT("Don't look, honey. Don't look.")},
		{TEXT("civilian"), TEXT("mask"), TEXT("Why's he got his face covered?")},
		{TEXT("civilian"), TEXT("mask"), TEXT("That man's wearing a mask.")},
		{TEXT("civilian"), TEXT("mask"), TEXT("I don't like the look of this.")},
		{TEXT("civilian"), TEXT("rain"), TEXT("Farmers'll be glad of this.")},
		{TEXT("civilian"), TEXT("rain"), TEXT("Soaked to the skin.")},
		{TEXT("civilian"), TEXT("rain"), TEXT("About time it rained.")},
		{TEXT("civilian"), TEXT("dust"), TEXT("Get indoors! It's coming black!")},
		{TEXT("civilian"), TEXT("dust"), TEXT("Can't breathe in this.")},
		{TEXT("civilian"), TEXT("dust"), TEXT("Cover your face!")},
		{TEXT("civilian"), TEXT("beg"), TEXT("Spare a dime, brother?")},
		{TEXT("civilian"), TEXT("beg"), TEXT("I'd work for a meal. Any work.")},
		{TEXT("civilian"), TEXT("beg"), TEXT("I ain't eaten since Tuesday.")},
		{TEXT("civilian"), TEXT("thanks"), TEXT("God bless you.")},
		{TEXT("civilian"), TEXT("thanks"), TEXT("You're a Christian, whatever they print.")},
		{TEXT("civilian"), TEXT("thanks"), TEXT("That's supper. Thank you.")},
		{TEXT("civilian"), TEXT("vendor"), TEXT("Paper! Get your Dispatch! Two cents!")},
		{TEXT("civilian"), TEXT("vendor"), TEXT("Outlaws loose! Read all about it!")},
		{TEXT("civilian"), TEXT("vendor"), TEXT("Bank failures! Banks shut in {town}! Paper!")},
		{TEXT("civilian"), TEXT("preach"), TEXT("Repent! The dust is but a sign!")},
		{TEXT("civilian"), TEXT("preach"), TEXT("Who among you has fed the hungry?")},
		{TEXT("civilian"), TEXT("preach"), TEXT("The love of money is the root of it, brothers!")},
		{TEXT("civilian"), TEXT("drunk"), TEXT("It ain't illegal if nobody saw it.")},
		{TEXT("civilian"), TEXT("drunk"), TEXT("Prohibition's the best thing ever happened to drinking.")},
		{TEXT("civilian"), TEXT("drunk"), TEXT("You're a good fella. You're a good fella.")},
		{TEXT("civilian"), TEXT("calm"), TEXT("Is it over?")},
		{TEXT("civilian"), TEXT("calm"), TEXT("I'm too old for this.")},
		{TEXT("civilian"), TEXT("calm"), TEXT("I need to sit down.")},
		{TEXT("civilian"), TEXT("bye"), TEXT("Well. I'll be getting on.")},
		{TEXT("civilian"), TEXT("bye"), TEXT("Mind how you go.")},
		{TEXT("civilian"), TEXT("bye"), TEXT("Take care, now.")},
		{TEXT("police"), TEXT("challenge"), TEXT("You there! Hold up!")},
		{TEXT("police"), TEXT("challenge"), TEXT("Let me see your hands.")},
		{TEXT("police"), TEXT("challenge"), TEXT("Don't I know you?")},
		{TEXT("police"), TEXT("spotted"), TEXT("There they are!")},
		{TEXT("police"), TEXT("spotted"), TEXT("That's {o}! Take cover!")},
		{TEXT("police"), TEXT("spotted"), TEXT("Drop your guns!")},
		{TEXT("police"), TEXT("spotted"), TEXT("Hands up! Law!")},
		{TEXT("police"), TEXT("lost"), TEXT("Where'd they go?")},
		{TEXT("police"), TEXT("lost"), TEXT("Lost 'em. Spread out.")},
		{TEXT("police"), TEXT("lost"), TEXT("They can't have got far.")},
		{TEXT("police"), TEXT("search"), TEXT("Check behind there.")},
		{TEXT("police"), TEXT("search"), TEXT("Keep your eyes open.")},
		{TEXT("police"), TEXT("search"), TEXT("I know you're here, {o}!")},
		{TEXT("police"), TEXT("reload"), TEXT("Reloading! Cover me!")},
		{TEXT("police"), TEXT("reload"), TEXT("I'm dry!")},
		{TEXT("police"), TEXT("reload"), TEXT("Changing over!")},
		{TEXT("police"), TEXT("flank"), TEXT("Going round the side!")},
		{TEXT("police"), TEXT("flank"), TEXT("Keep 'em busy, I'll get behind!")},
		{TEXT("police"), TEXT("cover"), TEXT("Get down!")},
		{TEXT("police"), TEXT("cover"), TEXT("Take cover!")},
		{TEXT("police"), TEXT("cover"), TEXT("Behind the car!")},
		{TEXT("police"), TEXT("suppress"), TEXT("Pour it on!")},
		{TEXT("police"), TEXT("suppress"), TEXT("Keep their heads down!")},
		{TEXT("police"), TEXT("hurt"), TEXT("I'm hit!")},
		{TEXT("police"), TEXT("hurt"), TEXT("Got me in the arm!")},
		{TEXT("police"), TEXT("hurt"), TEXT("Damn, that burns!")},
		{TEXT("police"), TEXT("mandown"), TEXT("Man down!")},
		{TEXT("police"), TEXT("mandown"), TEXT("They got {victim}!")},
		{TEXT("police"), TEXT("mandown"), TEXT("Officer down! Get a doctor!")},
		{TEXT("police"), TEXT("retreat"), TEXT("Fall back!")},
		{TEXT("police"), TEXT("retreat"), TEXT("Too hot, fall back!")},
		{TEXT("police"), TEXT("surrender"), TEXT("Don't shoot! I'm done!")},
		{TEXT("police"), TEXT("surrender"), TEXT("All right! I got a wife!")},
		{TEXT("police"), TEXT("surrender"), TEXT("Take the gun. Just take it.")},
		{TEXT("police"), TEXT("hostage"), TEXT("Hold your fire! He's got somebody!")},
		{TEXT("police"), TEXT("hostage"), TEXT("Let her go, {o}!")},
		{TEXT("police"), TEXT("hostage"), TEXT("Nobody shoot!")},
		{TEXT("police"), TEXT("down"), TEXT("Got 'em! Move in, slow!")},
		{TEXT("police"), TEXT("down"), TEXT("Stay down!")},
		{TEXT("police"), TEXT("greet"), TEXT("Move along.")},
		{TEXT("police"), TEXT("greet"), TEXT("Keep your nose clean.")},
		{TEXT("police"), TEXT("greet"), TEXT("Everything all right here, folks?")},
		{TEXT("police"), TEXT("kill"), TEXT("He's down!")},
		{TEXT("police"), TEXT("kill"), TEXT("One less.")},
		{TEXT("police"), TEXT("plead"), TEXT("Easy. Easy! It's not worth it, son.")},
		{TEXT("police"), TEXT("robbed"), TEXT("You'll swing for this.")},
		{TEXT("police"), TEXT("gawk"), TEXT("What was that?")},
		{TEXT("police"), TEXT("gawk"), TEXT("Shots. I'll take a look.")},
		{TEXT("criminal"), TEXT("challenge"), TEXT("This is private business. Blow.")},
		{TEXT("criminal"), TEXT("challenge"), TEXT("Wrong street, pal.")},
		{TEXT("criminal"), TEXT("challenge"), TEXT("You lost?")},
		{TEXT("criminal"), TEXT("spotted"), TEXT("It's them! Let 'em have it!")},
		{TEXT("criminal"), TEXT("spotted"), TEXT("Company!")},
		{TEXT("criminal"), TEXT("spotted"), TEXT("Get 'em!")},
		{TEXT("criminal"), TEXT("lost"), TEXT("Where'd they go?")},
		{TEXT("criminal"), TEXT("lost"), TEXT("Come out, come out...")},
		{TEXT("criminal"), TEXT("search"), TEXT("Check the alley.")},
		{TEXT("criminal"), TEXT("search"), TEXT("Somebody's breathing back there.")},
		{TEXT("criminal"), TEXT("reload"), TEXT("Gimme a second!")},
		{TEXT("criminal"), TEXT("reload"), TEXT("I'm empty!")},
		{TEXT("criminal"), TEXT("flank"), TEXT("I'll go around.")},
		{TEXT("criminal"), TEXT("flank"), TEXT("Circle 'em!")},
		{TEXT("criminal"), TEXT("cover"), TEXT("Down! Down!")},
		{TEXT("criminal"), TEXT("cover"), TEXT("Watch it, they can shoot!")},
		{TEXT("criminal"), TEXT("suppress"), TEXT("Eat this!")},
		{TEXT("criminal"), TEXT("suppress"), TEXT("Come on, then!")},
		{TEXT("criminal"), TEXT("hurt"), TEXT("I'm hit! I'm hit!")},
		{TEXT("criminal"), TEXT("hurt"), TEXT("You son of a...")},
		{TEXT("criminal"), TEXT("mandown"), TEXT("They got {victim}!")},
		{TEXT("criminal"), TEXT("mandown"), TEXT("{victim}'s down!")},
		{TEXT("criminal"), TEXT("retreat"), TEXT("Forget this, let's blow!")},
		{TEXT("criminal"), TEXT("retreat"), TEXT("It ain't worth it, scram!")},
		{TEXT("criminal"), TEXT("surrender"), TEXT("Okay! Okay! You win!")},
		{TEXT("criminal"), TEXT("surrender"), TEXT("Don't! I got money!")},
		{TEXT("criminal"), TEXT("hostage"), TEXT("Go ahead, shoot through him!")},
		{TEXT("criminal"), TEXT("down"), TEXT("That's that.")},
		{TEXT("criminal"), TEXT("down"), TEXT("They ain't so tough.")},
		{TEXT("criminal"), TEXT("kill"), TEXT("Sleep tight.")},
		{TEXT("criminal"), TEXT("kill"), TEXT("Got one!")},
		{TEXT("criminal"), TEXT("greet"), TEXT("Beat it.")},
		{TEXT("criminal"), TEXT("greet"), TEXT("You looking for something?")},
		{TEXT("criminal"), TEXT("plead"), TEXT("Take it and scram.")},
		{TEXT("criminal"), TEXT("robbed"), TEXT("You know who you're robbing?")},
		{TEXT("criminal"), TEXT("gawk"), TEXT("The hell was that?")},
		{TEXT("guard"), TEXT("challenge"), TEXT("Hold it. This is as far as you go.")},
		{TEXT("guard"), TEXT("challenge"), TEXT("Private property. Turn around.")},
		{TEXT("guard"), TEXT("challenge"), TEXT("State your business.")},
		{TEXT("guard"), TEXT("spotted"), TEXT("Intruder! Sound the bell!")},
		{TEXT("guard"), TEXT("spotted"), TEXT("Stop right there!")},
		{TEXT("guard"), TEXT("gawk"), TEXT("Who's there?")},
		{TEXT("guard"), TEXT("gawk"), TEXT("I heard something.")},
		{TEXT("guard"), TEXT("greet"), TEXT("Move along.")},
		{TEXT("guard"), TEXT("greet"), TEXT("Bank opens at nine.")},
		{TEXT("gang"), TEXT("join"), TEXT("I'm with you.")},
		{TEXT("gang"), TEXT("follow"), TEXT("Right with you.")},
		{TEXT("gang"), TEXT("follow"), TEXT("Lead on.")},
		{TEXT("gang"), TEXT("hold"), TEXT("I'll be here.")},
		{TEXT("gang"), TEXT("hold"), TEXT("Staying put.")},
		{TEXT("gang"), TEXT("attack"), TEXT("On it!")},
		{TEXT("gang"), TEXT("attack"), TEXT("With pleasure!")},
		{TEXT("gang"), TEXT("cover"), TEXT("Getting down!")},
		{TEXT("gang"), TEXT("regroup"), TEXT("Coming!")},
		{TEXT("gang"), TEXT("regroup"), TEXT("Coming to you!")},
		{TEXT("gang"), TEXT("getin"), TEXT("Piling in!")},
		{TEXT("gang"), TEXT("spotted"), TEXT("Company!")},
		{TEXT("gang"), TEXT("spotted"), TEXT("Here they come!")},
		{TEXT("gang"), TEXT("kill"), TEXT("Got him!")},
		{TEXT("gang"), TEXT("reload"), TEXT("Reloading!")},
		{TEXT("gang"), TEXT("reload"), TEXT("I'm dry!")},
		{TEXT("gang"), TEXT("hurt"), TEXT("I'm hit!")},
		{TEXT("gang"), TEXT("down"), TEXT("I'm down! Don't leave me!")},
		{TEXT("gang"), TEXT("down"), TEXT("Help me up!")},
		{TEXT("gang"), TEXT("revived"), TEXT("I owe you one.")},
		{TEXT("gang"), TEXT("mandown"), TEXT("No! They got {victim}!")},
		{TEXT("gang"), TEXT("cover_fire"), TEXT("Go! I got you!")},
		{TEXT("gang"), TEXT("flank"), TEXT("Going round!")},
		{TEXT("gang"), TEXT("lost"), TEXT("I lost 'em.")},
		{TEXT("gang"), TEXT("search"), TEXT("They're here somewhere.")},
		{TEXT("gang"), TEXT("retreat"), TEXT("Too many! Back up!")},
		{TEXT("gang"), TEXT("suppress"), TEXT("Keep moving, I'll hold 'em!")},
		{TEXT("gang"), TEXT("hostage"), TEXT("We got a guest.")},
		{TEXT("gang"), TEXT("lowloyalty"), TEXT("I'm not sure about this no more.")},
		{TEXT("gang"), TEXT("desert"), TEXT("I'm out. Don't come looking.")},
		{TEXT("gang"), TEXT("idle"), TEXT("Quiet. I don't trust quiet.")},
		{TEXT("gang"), TEXT("drive"), TEXT("Nice and easy, now.")},
		{TEXT("gang"), TEXT("robbery"), TEXT("Nobody moves!")},
		{TEXT("gang"), TEXT("paid"), TEXT("That's what I'm talking about.")},
		{TEXT("gang"), TEXT("civkilled"), TEXT("We didn't have to do that.")},
		{TEXT("gang"), TEXT("night"), TEXT("Somebody ought to keep watch.")},
		{TEXT("gang"), TEXT("surrender"), TEXT("All right, all right.")},
		{TEXT("wd_jones"), TEXT("join"), TEXT("I'll go anywhere you go, Clyde. You know that.")},
		{TEXT("wd_jones"), TEXT("follow"), TEXT("Yes, sir.")},
		{TEXT("wd_jones"), TEXT("follow"), TEXT("Right behind you, Bud.")},
		{TEXT("wd_jones"), TEXT("hold"), TEXT("Stay here? All right. You're coming back, though?")},
		{TEXT("wd_jones"), TEXT("attack"), TEXT("I can do it! Watch!")},
		{TEXT("wd_jones"), TEXT("regroup"), TEXT("Wait for me!")},
		{TEXT("wd_jones"), TEXT("getin"), TEXT("I call the back seat.")},
		{TEXT("wd_jones"), TEXT("spotted"), TEXT("Oh, hell. Laws, Clyde! Laws!")},
		{TEXT("wd_jones"), TEXT("kill"), TEXT("I think... I think I got him.")},
		{TEXT("wd_jones"), TEXT("kill"), TEXT("He just fell down.")},
		{TEXT("wd_jones"), TEXT("reload"), TEXT("Hang on, hang on, I dropped a shell!")},
		{TEXT("wd_jones"), TEXT("hurt"), TEXT("It went clean through! Is that good?")},
		{TEXT("wd_jones"), TEXT("down"), TEXT("Clyde! Clyde, I can't feel my leg!")},
		{TEXT("wd_jones"), TEXT("down"), TEXT("Tell my mama...")},
		{TEXT("wd_jones"), TEXT("revived"), TEXT("I thought that was it. I really did.")},
		{TEXT("wd_jones"), TEXT("lowloyalty"), TEXT("I never figured it'd be like this.")},
		{TEXT("wd_jones"), TEXT("lowloyalty"), TEXT("I could be picking cotton in Houston.")},
		{TEXT("wd_jones"), TEXT("desert"), TEXT("I'm going home, Clyde. I just want to go home.")},
		{TEXT("wd_jones"), TEXT("idle"), TEXT("You figure they've got a wanted poster of me?")},
		{TEXT("wd_jones"), TEXT("idle"), TEXT("I can strip a Ford in nine minutes. Timed it.")},
		{TEXT("wd_jones"), TEXT("idle"), TEXT("I'm hungry. Anybody else hungry?")},
		{TEXT("wd_jones"), TEXT("drive"), TEXT("Let her out, Clyde! See what she'll do!")},
		{TEXT("wd_jones"), TEXT("robbery"), TEXT("Everybody stay put! Please!")},
		{TEXT("wd_jones"), TEXT("paid"), TEXT("I never held this much money in my life.")},
		{TEXT("wd_jones"), TEXT("civkilled"), TEXT("He wasn't doing nothing. He wasn't doing nothing!")},
		{TEXT("wd_jones"), TEXT("night"), TEXT("I keep seeing their faces when I shut my eyes.")},
		{TEXT("buck"), TEXT("join"), TEXT("Just till we get straight, little brother. Then I'm done.")},
		{TEXT("buck"), TEXT("follow"), TEXT("After you, little brother.")},
		{TEXT("buck"), TEXT("hold"), TEXT("I'll sit on it.")},
		{TEXT("buck"), TEXT("attack"), TEXT("Heads down, boys, Buck's coming!")},
		{TEXT("buck"), TEXT("regroup"), TEXT("Save me a seat!")},
		{TEXT("buck"), TEXT("spotted"), TEXT("Well, here comes the welcome wagon.")},
		{TEXT("buck"), TEXT("kill"), TEXT("Down he goes.")},
		{TEXT("buck"), TEXT("kill"), TEXT("Stay home next time!")},
		{TEXT("buck"), TEXT("reload"), TEXT("Loading! Talk among yourselves!")},
		{TEXT("buck"), TEXT("hurt"), TEXT("Ow! Now that was rude!")},
		{TEXT("buck"), TEXT("down"), TEXT("Tell Blanche... tell Blanche I was handsome.")},
		{TEXT("buck"), TEXT("revived"), TEXT("Ha! Barrows don't kill easy.")},
		{TEXT("buck"), TEXT("lowloyalty"), TEXT("I got a full pardon, you know that? Had it framed.")},
		{TEXT("buck"), TEXT("desert"), TEXT("Blanche and me are going. I promised her, Clyde.")},
		{TEXT("buck"), TEXT("idle"), TEXT("Remember the turkey? We were kids. All that fuss over a turkey.")},
		{TEXT("buck"), TEXT("idle"), TEXT("Blanche wants a house with a porch. That's all. A porch.")},
		{TEXT("buck"), TEXT("idle"), TEXT("You drive like Pa prayed. Eyes shut.")},
		{TEXT("buck"), TEXT("drive"), TEXT("That's my little brother!")},
		{TEXT("buck"), TEXT("robbery"), TEXT("Afternoon, folks! Reach for something high!")},
		{TEXT("buck"), TEXT("paid"), TEXT("Blanche is getting a new hat.")},
		{TEXT("buck"), TEXT("civkilled"), TEXT("That's blood we don't wash off, Clyde.")},
		{TEXT("buck"), TEXT("night"), TEXT("You sleep. I'll sit up.")},
		{TEXT("blanche"), TEXT("join"), TEXT("I'm here for Buck. Not for this.")},
		{TEXT("blanche"), TEXT("follow"), TEXT("Do I have a choice?")},
		{TEXT("blanche"), TEXT("hold"), TEXT("Gladly.")},
		{TEXT("blanche"), TEXT("attack"), TEXT("I am not doing that!")},
		{TEXT("blanche"), TEXT("attack"), TEXT("Oh, Lord forgive me!")},
		{TEXT("blanche"), TEXT("regroup"), TEXT("Buck? Where's Buck?")},
		{TEXT("blanche"), TEXT("spotted"), TEXT("They found us! I told you they'd find us!")},
		{TEXT("blanche"), TEXT("kill"), TEXT("Oh God. Oh God, I didn't mean to.")},
		{TEXT("blanche"), TEXT("reload"), TEXT("How do you open this thing?")},
		{TEXT("blanche"), TEXT("hurt"), TEXT("My eye! I can't see!")},
		{TEXT("blanche"), TEXT("down"), TEXT("Buck! Buck!")},
		{TEXT("blanche"), TEXT("revived"), TEXT("I want to go home.")},
		{TEXT("blanche"), TEXT("lowloyalty"), TEXT("We could have had a filling station.")},
		{TEXT("blanche"), TEXT("desert"), TEXT("I'm taking the next bus. Arrest me, I don't care.")},
		{TEXT("blanche"), TEXT("idle"), TEXT("Where's Snow Ball? Has anyone seen my dog?")},
		{TEXT("blanche"), TEXT("idle"), TEXT("I had my picture took in these breeches. Mama would die.")},
		{TEXT("blanche"), TEXT("idle"), TEXT("Could we stay two nights in one place? Just once?")},
		{TEXT("blanche"), TEXT("drive"), TEXT("Slow down! You'll kill us before they do!")},
		{TEXT("blanche"), TEXT("robbery"), TEXT("I'll wait in the car.")},
		{TEXT("blanche"), TEXT("paid"), TEXT("And what did it cost?")},
		{TEXT("blanche"), TEXT("civkilled"), TEXT("He had a wedding ring on. Did you see?")},
		{TEXT("blanche"), TEXT("night"), TEXT("Did you hear a car?")},
		{TEXT("raymond"), TEXT("join"), TEXT("Try and keep up with me.")},
		{TEXT("raymond"), TEXT("follow"), TEXT("Fine. But I'm not carrying anything.")},
		{TEXT("raymond"), TEXT("hold"), TEXT("You go play. I'll be here looking good.")},
		{TEXT("raymond"), TEXT("attack"), TEXT("Finally.")},
		{TEXT("raymond"), TEXT("attack"), TEXT("Watch how it's done!")},
		{TEXT("raymond"), TEXT("regroup"), TEXT("I was winning!")},
		{TEXT("raymond"), TEXT("spotted"), TEXT("Company! Which one's mine?")},
		{TEXT("raymond"), TEXT("kill"), TEXT("That's for Huntsville!")},
		{TEXT("raymond"), TEXT("kill"), TEXT("Too slow, screw.")},
		{TEXT("raymond"), TEXT("reload"), TEXT("Hold that thought!")},
		{TEXT("raymond"), TEXT("hurt"), TEXT("My good suit!")},
		{TEXT("raymond"), TEXT("down"), TEXT("Hey! A little help? Hey!")},
		{TEXT("raymond"), TEXT("revived"), TEXT("I had it handled.")},
		{TEXT("raymond"), TEXT("lowloyalty"), TEXT("What's my cut again? Say it slow.")},
		{TEXT("raymond"), TEXT("lowloyalty"), TEXT("I could run my own outfit.")},
		{TEXT("raymond"), TEXT("desert"), TEXT("I'm starting my own gang. A better-looking one.")},
		{TEXT("raymond"), TEXT("idle"), TEXT("Sixteen years they gave me, then two hundred and sixty-three. Who counts?")},
		{TEXT("raymond"), TEXT("idle"), TEXT("No jail in Texas can hold Ray Hamilton.")},
		{TEXT("raymond"), TEXT("idle"), TEXT("I wrote to the paper. They spelled my name wrong.")},
		{TEXT("raymond"), TEXT("drive"), TEXT("My grandmother drives faster.")},
		{TEXT("raymond"), TEXT("robbery"), TEXT("Nobody be a hero! I'm the hero!")},
		{TEXT("raymond"), TEXT("paid"), TEXT("Now that's a number.")},
		{TEXT("raymond"), TEXT("civkilled"), TEXT("Shouldn't have been standing there.")},
		{TEXT("raymond"), TEXT("night"), TEXT("There's a card game somewhere. I can feel it.")},
		{TEXT("henry_methvin"), TEXT("join"), TEXT("You got me out of Eastham. I owe you that.")},
		{TEXT("henry_methvin"), TEXT("follow"), TEXT("Yep.")},
		{TEXT("henry_methvin"), TEXT("hold"), TEXT("Suits me.")},
		{TEXT("henry_methvin"), TEXT("attack"), TEXT("All right.")},
		{TEXT("henry_methvin"), TEXT("regroup"), TEXT("Comin'.")},
		{TEXT("henry_methvin"), TEXT("spotted"), TEXT("Laws.")},
		{TEXT("henry_methvin"), TEXT("spotted"), TEXT("Yonder they come.")},
		{TEXT("henry_methvin"), TEXT("kill"), TEXT("He's dead.")},
		{TEXT("henry_methvin"), TEXT("reload"), TEXT("Empty.")},
		{TEXT("henry_methvin"), TEXT("hurt"), TEXT("Hell!")},
		{TEXT("henry_methvin"), TEXT("down"), TEXT("Don't you leave me for them!")},
		{TEXT("henry_methvin"), TEXT("revived"), TEXT("Obliged.")},
		{TEXT("henry_methvin"), TEXT("lowloyalty"), TEXT("Daddy says there might be a way out of this. For me.")},
		{TEXT("henry_methvin"), TEXT("desert"), TEXT("I'm walking home to Bienville. Don't follow.")},
		{TEXT("henry_methvin"), TEXT("idle"), TEXT("My daddy's place is just down the Sailes road. You'd like it there.")},
		{TEXT("henry_methvin"), TEXT("idle"), TEXT("You two ever stop looking over your shoulder?")},
		{TEXT("henry_methvin"), TEXT("idle"), TEXT("Clyde. If a man did wrong by you, but he had a reason...")},
		{TEXT("henry_methvin"), TEXT("drive"), TEXT("Know a road through here.")},
		{TEXT("henry_methvin"), TEXT("robbery"), TEXT("On the floor.")},
		{TEXT("henry_methvin"), TEXT("paid"), TEXT("That'll do.")},
		{TEXT("henry_methvin"), TEXT("civkilled"), TEXT("Didn't need to happen.")},
		{TEXT("henry_methvin"), TEXT("night"), TEXT("Can't sleep. Never mind why.")},
		{TEXT("driver"), TEXT("angry"), TEXT("Where'd you learn to drive?")},
		{TEXT("driver"), TEXT("angry"), TEXT("You hit my automobile!")},
		{TEXT("driver"), TEXT("angry"), TEXT("That car cost me four hundred dollars!")},
		{TEXT("driver"), TEXT("angry"), TEXT("Are you blind, mister?")},
		{TEXT("driver"), TEXT("angry"), TEXT("Look what you done to my fender!")},
		{TEXT("driver"), TEXT("scared"), TEXT("Lord have mercy!")},
		{TEXT("driver"), TEXT("scared"), TEXT("Don't shoot!")},
		{TEXT("driver"), TEXT("scared"), TEXT("Take the car, just let me go!")},
		{TEXT("driver"), TEXT("scared"), TEXT("They got guns!")},
		{TEXT("driver"), TEXT("honked"), TEXT("All right, all right!")},
		{TEXT("driver"), TEXT("honked"), TEXT("Go around, then!")},
		{TEXT("driver"), TEXT("honked"), TEXT("Where's the fire?")},
		{TEXT("driver"), TEXT("breakdown"), TEXT("Radiator's boiled dry again.")},
		{TEXT("driver"), TEXT("breakdown"), TEXT("Second flat this week.")},
		{TEXT("driver"), TEXT("breakdown"), TEXT("You wouldn't have a jack, would you?")},
	};

	const TCHAR* const Chats[][3] = {
		{TEXT("You find anything yet?"), TEXT("Two days hauling ice. That's it."), TEXT("That's two more than me.")},
		{TEXT("They closed the bank."), TEXT("Which bank?"), TEXT("All of them, looks like.")},
		{TEXT("She left on the noon train."), TEXT("With the piano tuner?"), TEXT("With the piano.")},
		{TEXT("You read about those Barrow kids?"), TEXT("Kids! They've killed men."), TEXT("I know it. Still.")},
		{TEXT("Rain Thursday, the almanac says."), TEXT("Almanac said rain in August."), TEXT("Well. It didn't say which August.")},
		{TEXT("How's your mother?"), TEXT("Same. Mean as a snake and strong as a mule."), TEXT("")},
		{TEXT("They want eleven cents for a loaf."), TEXT("Eleven!"), TEXT("I said, does it sing?")},
		{TEXT("You going Saturday?"), TEXT("If I can get my shoes back from the pawn."), TEXT("")},
		{TEXT("He voted for Hoover."), TEXT("He never."), TEXT("Said it right out loud, in church.")},
		{TEXT("That new Ford does sixty-five."), TEXT("Where would you go at sixty-five?"), TEXT("Anywhere but here.")},
		{TEXT("Gable's at the Palace this week."), TEXT("I'd have to sell a chicken."), TEXT("Sell the rooster. He's no Gable.")},
		{TEXT("Fella came round buying up notes."), TEXT("What did you tell him?"), TEXT("Showed him the dog.")},
	};

	const TCHAR* RoleOf(EBCAIFaction Faction)
	{
		switch (Faction)
		{
		case EBCAIFaction::Guard: return TEXT("guard");
		case EBCAIFaction::Police:
		case EBCAIFaction::Ranger: return TEXT("police");
		case EBCAIFaction::Criminal: return TEXT("criminal");
		case EBCAIFaction::Gang: return TEXT("gang");
		default: return TEXT("civilian");
		}
	}

	/** Lines that fit only sometimes. */
	struct FSometimes
	{
		FName Town;
		FName PlaceType;
		FName Weather;
		FName Time;
		FName Mood;
		FName Season;
		FName After;
		FName About;
		FString From;
		FString Before;
		TArray<FString> Texts;

		bool Fits(const FBCBarkScene& Scene, const UObject* WorldContext) const
		{
			if ((!Town.IsNone() && Town != Scene.Town) || (!PlaceType.IsNone() && PlaceType != Scene.PlaceType) || (!Weather.IsNone() && Weather != Scene.Weather)
				|| (!Season.IsNone() && Season != Scene.Season) || (!Mood.IsNone() && !Scene.Moods.Contains(Mood)) || (!About.IsNone() && !Scene.Near.Contains(About))
				|| (Time == TEXT("morning") && !Scene.bMorning) || (Time == TEXT("night") && !Scene.bNight))
			{
				return false;
			}
			// YYYY-MM compares as text.
			if ((!From.IsEmpty() && Scene.Month.Compare(From) < 0) || (!Before.IsEmpty() && Scene.Month.Compare(Before) >= 0))
			{
				return false;
			}
			const IBCMissionsInterface* Missions = After.IsNone() ? nullptr : IBCMissionsInterface::Get(WorldContext);
			return After.IsNone() || (Missions && Missions->IsMissionDone(After));
		}
	};

	/** Role and event. */
	using FKeyOf = TPair<FName, FName>;

	struct FTable
	{
		TMap<FKeyOf, TArray<FString>> Always;
		TMap<FKeyOf, TArray<FSometimes>> Sometimes;
	};

	FName ReadName(const FJsonObject& Object, const TCHAR* Key)
	{
		FString Value;
		return Object.TryGetStringField(Key, Value) ? FName(*Value) : FName();
	}

	const FTable& GetTable(const UObject* WorldContext)
	{
		static FTable Table;
		if (Table.Always.Num() > 0)
		{
			return Table;
		}
		for (const FLine& Line : Lines)
		{
			Table.Always.FindOrAdd(FKeyOf(FName(Line.Role), FName(Line.Event))).Add(Line.Text);
		}
		// The writers' own: {role, event, lines} and, for some moments only, {role, event, base, when, lines}.
		UBCDataSubsystem* Data = UBCDataSubsystem::Get(WorldContext);
		if (!Data)
		{
			return Table;
		}
		for (const TSharedPtr<FJsonValue>& Value : Data->GetBucket(TEXT("dialogue_barks")))
		{
			const TSharedPtr<FJsonObject> Object = Value.IsValid() ? Value->AsObject() : nullptr;
			TArray<FString> Extra;
			if (!Object.IsValid() || !Object->TryGetStringArrayField(TEXT("lines"), Extra))
			{
				continue;
			}
			const FName Role = ReadName(*Object, TEXT("role"));
			const FName Base = ReadName(*Object, TEXT("base"));
			const TSharedPtr<FJsonObject>* When = nullptr;
			if (Base.IsNone() || !Object->TryGetObjectField(TEXT("when"), When) || !When)
			{
				Table.Always.FindOrAdd(FKeyOf(Role, ReadName(*Object, TEXT("event")))).Append(Extra);
				continue;
			}
			const FJsonObject& Wanted = **When;
			FSometimes& Entry = Table.Sometimes.FindOrAdd(FKeyOf(Role, Base)).AddDefaulted_GetRef();
			Entry.Town = ReadName(Wanted, TEXT("town"));
			Entry.PlaceType = ReadName(Wanted, TEXT("place_type"));
			Entry.Weather = ReadName(Wanted, TEXT("weather"));
			Entry.Time = ReadName(Wanted, TEXT("time"));
			Entry.Mood = ReadName(Wanted, TEXT("mood"));
			Entry.Season = ReadName(Wanted, TEXT("season"));
			Entry.After = ReadName(Wanted, TEXT("after"));
			Entry.About = ReadName(Wanted, TEXT("about"));
			Wanted.TryGetStringField(TEXT("from"), Entry.From);
			Wanted.TryGetStringField(TEXT("before"), Entry.Before);
			Entry.Texts = MoveTemp(Extra);
		}
		return Table;
	}

	/** Lines that fit the moment win two times in three. Empty when this role has nothing. */
	FString PickRole(const APawn* Person, FName Role, FName Event, const FBCBarkScene& Scene)
	{
		const FTable& Table = GetTable(Person);
		const FKeyOf Key(Role, Event);
		TArray<FString> Fitting;
		if (const TArray<FSometimes>* Some = Table.Sometimes.Find(Key))
		{
			for (const FSometimes& Entry : *Some)
			{
				if (Entry.Fits(Scene, Person))
				{
					Fitting.Append(Entry.Texts);
				}
			}
		}
		const TArray<FString>* Plain = Table.Always.Find(Key);
		const bool bPlain = Plain && Plain->Num() > 0;
		if (Fitting.Num() > 0 && (!bPlain || FMath::FRand() < 0.67f))
		{
			return Fitting[FMath::RandRange(0, Fitting.Num() - 1)];
		}
		return bPlain ? (*Plain)[FMath::RandRange(0, Plain->Num() - 1)] : FString();
	}
}

FBCBarkScene BCBarks::Look(const APawn* Person)
{
	FBCBarkScene Scene;
	const UWorld* World = Person ? Person->GetWorld() : nullptr;
	if (!World)
	{
		return Scene;
	}
	const FVector Here = Person->GetActorLocation();
	const UBCDataSubsystem* Data = BCTestMap::Is(World) ? nullptr : UBCDataSubsystem::Get(World);
	if (Data)
	{
		double Best = FMath::Square(4500.0);
		float Smallest = TNumericLimits<float>::Max();
		for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
		{
			const double Distance = FVector::DistSquared2D(Pair.Value.Position, Here);
			if (Pair.Value.Radius > 0.f)
			{
				// A town. The smallest one wins where two overlap.
				if (Pair.Value.Radius < Smallest && Distance < FMath::Square(static_cast<double>(Pair.Value.Radius)))
				{
					Smallest = Pair.Value.Radius;
					Scene.Town = Pair.Key;
				}
			}
			else if (Distance < Best)
			{
				Best = Distance;
				Scene.PlaceType = Pair.Value.Type;
			}
		}
	}
	if (const IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(World))
	{
		switch (Environment->SampleWeather(Here).Kind)
		{
		case EBCWeather::Rain: Scene.Weather = TEXT("rain"); break;
		case EBCWeather::Storm: Scene.Weather = TEXT("storm"); break;
		case EBCWeather::Fog: Scene.Weather = TEXT("fog"); break;
		case EBCWeather::DustStorm: Scene.Weather = TEXT("duststorm"); break;
		case EBCWeather::Heat: Scene.Weather = TEXT("heat"); break;
		case EBCWeather::Snow: Scene.Weather = TEXT("snow"); break;
		default: break;
		}
	}
	if (const ABCGameState* State = World->GetGameState<ABCGameState>())
	{
		const FDateTime Date = State->GetDate();
		static const TCHAR* const Seasons[] = { TEXT("winter"), TEXT("spring"), TEXT("summer"), TEXT("autumn") };
		Scene.Month = FString::Printf(TEXT("%04d-%02d"), Date.GetYear(), Date.GetMonth());
		Scene.Season = Seasons[(Date.GetMonth() % 12) / 3];
		Scene.bMorning = State->Hour >= 5.f && State->Hour < 11.f;
		Scene.bNight = State->Hour >= 21.f || State->Hour < 5.f;
		for (const APlayerState* Player : State->PlayerArray)
		{
			const IBCPlayerInterface* Human = Player ? Cast<IBCPlayerInterface>(Player->GetPlayerController()) : nullptr;
			const APawn* Other = Human ? Human->GetPlayerCharacter() : nullptr;
			const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Other);
			if (Character && Other != Person && FVector::DistSquared(Other->GetActorLocation(), Here) < FMath::Square(2500.0))
			{
				Scene.Near.Add(Character->GetCastId());
			}
		}
	}
	if (const ABCPlayerState* Player = Person->GetPlayerState<ABCPlayerState>())
	{
		const IBCLawInterface* Law = IBCLawInterface::Get(World);
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
		if (Law && Law->GetHeat(Player) >= 1.f)
		{
			Scene.Moods.Add(TEXT("hunted"));
		}
		if (Combatant && Combatant->GetWoundLevel() > 0.5f)
		{
			Scene.Moods.Add(TEXT("hurt"));
		}
		if (Player->Money < 500)
		{
			Scene.Moods.Add(TEXT("broke"));
		}
		else if (Player->Money > 100000)
		{
			Scene.Moods.Add(TEXT("flush"));
		}
	}
	return Scene;
}

FString BCBarks::PickCast(const APawn* Person, FName CastId, FName Event)
{
	return Person && !CastId.IsNone() ? PickRole(Person, CastId, Event, Look(Person)) : FString();
}

FString BCBarks::Pick(const ABCNPCCharacter* Person, FName Event, const TMap<FString, FString>& Words)
{
	const FBCBarkScene Scene = Look(Person);
	const EBCAIFaction Faction = Person->GetFaction();
	// Known companions have words of their own, then the gang's; clerks fall back on the townspeople's, guards on the police's.
	const FName Roles[] = { Person->GetPersonId(), Person->GetAIRole() == EBCAIRole::Clerk ? FName(TEXT("clerk")) : FName(), FName(RoleOf(Faction)), Faction == EBCAIFaction::Guard ? FName(TEXT("police")) : FName() };
	for (const FName Role : Roles)
	{
		FString Line = Role.IsNone() ? FString() : PickRole(Person, Role, Event, Scene);
		if (Line.IsEmpty())
		{
			continue;
		}
		for (const TPair<FString, FString>& Word : Words)
		{
			Line.ReplaceInline(*Word.Key, *Word.Value);
		}
		Line.ReplaceInline(TEXT("{o}"), TEXT("Clyde Barrow"));
		Line.ReplaceInline(TEXT("{town}"), TEXT("these parts"));
		Line.ReplaceInline(TEXT("{dir}"), TEXT("yonder"));
		Line.ReplaceInline(TEXT("{n}"), TEXT("a few"));
		Line.ReplaceInline(TEXT("{victim}"), TEXT("him"));
		Line.ReplaceInline(TEXT("{place}"), TEXT("the store"));
		return Line;
	}
	return FString();
}

FString BCBarks::Driver(FName Event)
{
	int32 Count = 0;
	const TCHAR* Chosen = TEXT("");
	for (const FLine& Line : Lines)
	{
		if (FCString::Strcmp(Line.Role, TEXT("driver")) == 0 && Event == Line.Event && FMath::RandRange(0, Count++) == 0)
		{
			Chosen = Line.Text;
		}
	}
	return Chosen;
}

FString BCBarks::Chat(int32 Conversation, int32 Turn)
{
	return Turn >= 0 && Turn < 3 ? FString(Chats[static_cast<uint32>(Conversation) % UE_ARRAY_COUNT(Chats)][Turn]) : FString();
}
