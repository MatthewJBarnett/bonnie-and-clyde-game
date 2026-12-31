#include "BCLifeScenes.h"

#include "BCDataSubsystem.h"
#include "BCGameFramework.h"
#include "BCLifeData.h"
#include "BCLifeSettings.h"
#include "BCLifeStateComponent.h"
#include "BCLifeSubsystem.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCMissionsInterface.h"

enum class EBCSceneNeed : uint8 { None, News, Dust, Dead, Robbed, Bad };

struct FBCSceneActor
{
	const TCHAR* Look = nullptr;
	/** Centimetres from the middle of the front: out towards the street, and along the wall. */
	float Out = 0.f;
	float Along = 0.f;
	/** 0 looks at the street. */
	float Yaw = 0.f;
	/** Who they look at; -1 nobody. */
	int32 Faces = -1;
};

struct FBCSceneLine
{
	int32 Actor = -1;
	const TCHAR* Text = nullptr;
};

struct FBCSceneForm
{
	const TCHAR* Id;
	/** Types of places in locations.json, or street for any other front in a town. */
	const TCHAR* Places;
	/** Towns, or empty for all. */
	const TCHAR* Towns;
	float From;
	float To;
	EBCSceneNeed Need;
	/** Game hours before it can be seen again. */
	float RestHours;
	FBCSceneActor Cast[4];
	FBCSceneLine Lines[8];
};

namespace
{
	const FBCSceneForm SceneForms[] = {
		{ TEXT("newsboy"), TEXT("street store bank newspaper train_station hotel"), TEXT(""), 6.5f, 19.f, EBCSceneNeed::News, 14.f,
			{ { TEXT("man_town"), 220.f, 0.f, 0.f, -1 }, { TEXT("banker"), 330.f, 130.f, 180.f, 0 } },
			{ { 0, TEXT("Newspaper! {headline}!") }, { 1, TEXT("How much is it?") }, { 0, TEXT("Two cents.") }, { 1, TEXT("All right. I'll take one.") }, { 0, TEXT("Thank you! Newspaper! Two cents!") } } },
		{ TEXT("one_cigarette"), TEXT("street store garage mill train_station camp"), TEXT(""), 7.f, 23.f, EBCSceneNeed::None, 30.f,
			{ { TEXT("worker"), 110.f, -60.f, 0.f, 1 }, { TEXT("worker"), 110.f, 60.f, 0.f, 0 } },
			{ { 0, TEXT("They're hiring six men at the cement works.") }, { 1, TEXT("How many people asked for the job?") }, { 0, TEXT("More than two hundred. I didn't get it. Do you want half of this cigarette?") }, { 1, TEXT("Thanks. You gave me half yesterday, too.") }, { 0, TEXT("I know. You'd do the same for me.") } } },
		{ TEXT("eviction"), TEXT("street house"), TEXT("dallas west_dallas boise_city joplin"), 8.f, 17.f, EBCSceneNeed::None, 50.f,
			{ { TEXT("deputy"), 260.f, 0.f, 180.f, 1 }, { TEXT("woman_town"), 120.f, -40.f, 0.f, 0 }, { TEXT("worker"), 150.f, 190.f, 0.f, 0 } },
			{ { 0, TEXT("I'm sorry, ma'am. I have to read you this order. You have to leave the house today.") }, { 1, TEXT("I know what it says. Where are we supposed to go?") }, { 0, TEXT("I don't know. I don't like doing this.") }, { 2, TEXT("Then help us to carry the furniture out, at least.") }, { 1, TEXT("Please be careful with the clock. It was my mother's.") } } },
		{ TEXT("penny_auction"), TEXT("bank street courthouse"), TEXT("boise_city"), 9.f, 16.f, EBCSceneNeed::None, 90.f,
			{ { TEXT("banker"), 170.f, 0.f, 0.f, 1 }, { TEXT("farmer"), 420.f, -110.f, 180.f, 0 }, { TEXT("farmer"), 440.f, 40.f, 180.f, 0 }, { TEXT("farmer"), 410.f, 170.f, 180.f, 0 } },
			{ { 0, TEXT("I'm selling this farmer's two mules for the bank. Who'll give me forty dollars?") }, { 1, TEXT("Five cents.") }, { 0, TEXT("Five cents? Will nobody pay more?") }, { 2, TEXT("No. We've all agreed. Nobody here will pay more than that.") }, { 3, TEXT("Then we'll give the mules back to him.") }, { 0, TEXT("All right. Sold, for five cents.") }, { 1, TEXT("Take them home, Lester. They're yours again.") } } },
		{ TEXT("breadline"), TEXT("church camp hospital street"), TEXT("dallas west_dallas joplin boise_city"), 10.f, 14.f, EBCSceneNeed::None, 26.f,
			{ { TEXT("hobo"), 180.f, -170.f, 90.f, 1 }, { TEXT("man_town"), 180.f, -60.f, 90.f, 2 }, { TEXT("woman_town"), 180.f, 60.f, 90.f, -1 }, { TEXT("worker"), 180.f, 170.f, 90.f, -1 } },
			{ { 1, TEXT("I used to own a shoe store. I had it for eleven years.") }, { 0, TEXT("Is this your first time here?") }, { 1, TEXT("Yes. I hope nobody sees me.") }, { 2, TEXT("You don't have to be ashamed. We're all hungry.") } } },
		{ TEXT("poster"), TEXT("police store street train_station bank"), TEXT(""), 8.f, 18.f, EBCSceneNeed::Bad, 40.f,
			{ { TEXT("deputy"), 70.f, 0.f, 180.f, -1 }, { TEXT("farmer"), 240.f, 80.f, 180.f, 0 } },
			{ { 1, TEXT("That picture doesn't look like {outlaw}.") }, { 0, TEXT("It's the only one they sent us.") }, { 1, TEXT("It looks like my brother-in-law.") }, { 0, TEXT("Well, if you see {outlaw}, don't go near. Call us.") }, { 1, TEXT("Is there a reward?") }, { 0, TEXT("Read the poster. It's all written there.") } } },
		{ TEXT("telephone_boy"), TEXT("street hotel bank newspaper"), TEXT("dallas joplin"), 9.f, 20.f, EBCSceneNeed::None, 45.f,
			{ { TEXT("man_town"), 240.f, 0.f, 180.f, 1 }, { TEXT("woman_town"), 110.f, 30.f, 0.f, 0 } },
			{ { 0, TEXT("I have a telegram for Mrs. Hale.") }, { 1, TEXT("That's me. Would you read it to me? I'm afraid that it's bad news.") }, { 0, TEXT("It says: Found a job. Coming home for you in June.") }, { 1, TEXT("He's found a job? Read it again, please!") } } },
		{ TEXT("dust_towels"), TEXT("street house store"), TEXT("boise_city"), 6.f, 22.f, EBCSceneNeed::Dust, 20.f,
			{ { TEXT("woman_country"), 70.f, -40.f, 180.f, -1 }, { TEXT("farmer"), 130.f, 80.f, 200.f, 0 } },
			{ { 1, TEXT("Make the next towel wetter. The dust's coming in under the window.") }, { 0, TEXT("It's coming in through the keyhole too.") }, { 1, TEXT("Then we'll put a towel there as well.") }, { 0, TEXT("We haven't got any more towels. I'll use a sheet.") } } },
		{ TEXT("strike_talk"), TEXT("mine speakeasy street quarry"), TEXT("joplin"), 14.f, 23.f, EBCSceneNeed::None, 36.f,
			{ { TEXT("worker"), 150.f, -70.f, 0.f, 1 }, { TEXT("worker"), 170.f, 70.f, 0.f, 0 }, { TEXT("worker"), 270.f, 0.f, 180.f, 1 } },
			{ { 0, TEXT("They've cut our pay again. We have to go on strike.") }, { 1, TEXT("Not so loud! The company pays men to listen to us.") }, { 2, TEXT("Eleven of us are coughing, and the company doctor says that we're fine.") }, { 0, TEXT("We're meeting on Friday, after the shift.") }, { 1, TEXT("All right. I'll tell Stan. Don't write it down.") } } },
		{ TEXT("sidewalk_preacher"), TEXT("street courthouse store"), TEXT("dallas boise_city"), 11.f, 18.f, EBCSceneNeed::None, 40.f,
			{ { TEXT("preacher"), 170.f, 0.f, 0.f, -1 }, { TEXT("woman_town"), 420.f, -90.f, 180.f, 0 }, { TEXT("hobo"), 400.f, 110.f, 180.f, 0 } },
			{ { 0, TEXT("Brothers and sisters, the church is open to everybody!") }, { 2, TEXT("Do you have any soup?") }, { 0, TEXT("Yes! Come and eat, and then stay for the prayers!") }, { 2, TEXT("I'll come for the soup.") }, { 1, TEXT("It's good soup. He cooks it himself.") } } },
		{ TEXT("street_music"), TEXT("dancehall barber speakeasy street"), TEXT("dallas"), 16.f, 24.f, EBCSceneNeed::None, 24.f,
			{ { TEXT("man_town"), 130.f, 0.f, 0.f, 1 }, { TEXT("man_town"), 200.f, 150.f, 250.f, 0 }, { TEXT("woman_town"), 330.f, 20.f, 180.f, 0 } },
			{ { 0, TEXT("Thank you! Does anybody want to hear another song?") }, { 1, TEXT("Play something faster!") }, { 2, TEXT("No, play the slow one about the train.") }, { 0, TEXT("All right. This one's for the lady.") } } },
		{ TEXT("scrip"), TEXT("store market street"), TEXT(""), 9.f, 18.f, EBCSceneNeed::None, 40.f,
			{ { TEXT("farmer"), 210.f, -50.f, 90.f, 1 }, { TEXT("man_town"), 210.f, 70.f, 270.f, 0 } },
			{ { 0, TEXT("I have three dozen eggs, laid today. Will you buy them?") }, { 1, TEXT("I don't have any cash. I can give you something from the store.") }, { 0, TEXT("My daughter needs shoes. She goes to school barefoot.") }, { 1, TEXT("What size does she wear?") }, { 0, TEXT("I drew round her foot on this paper. Here.") } } },
		{ TEXT("model_a_push"), TEXT("street garage roadside store"), TEXT(""), 7.f, 20.f, EBCSceneNeed::None, 40.f,
			{ { TEXT("man_town"), 260.f, 0.f, 0.f, 1 }, { TEXT("worker"), 250.f, 120.f, 270.f, 0 } },
			{ { 0, TEXT("I don't understand it. The car ran yesterday.") }, { 1, TEXT("When did you last put gas in it?") }, { 0, TEXT("On Tuesday, I think. I only bought a nickel's worth.") }, { 1, TEXT("Then the tank's empty. There's nothing wrong with the car.") } } },
		{ TEXT("shop_after"), TEXT("store cafe bank jewelry clothing gunsmith garage"), TEXT(""), 7.f, 21.f, EBCSceneNeed::Robbed, 20.f,
			{ { TEXT("man_town"), 100.f, 0.f, 0.f, 1 }, { TEXT("woman_town"), 270.f, -60.f, 180.f, 0 }, { TEXT("deputy"), 300.f, 110.f, 200.f, 0 } },
			{ { 1, TEXT("Were you frightened?") }, { 0, TEXT("Not until it was over. Then my hands started to shake.") }, { 2, TEXT("Can you describe the robber? How tall was he?") }, { 0, TEXT("I don't know, officer. I only looked at the gun.") }, { 1, TEXT("Come and sit down. I'll make you some coffee.") } } },
		{ TEXT("wake"), TEXT("church street house"), TEXT(""), 9.f, 20.f, EBCSceneNeed::Dead, 24.f,
			{ { TEXT("woman_town"), 140.f, -60.f, 0.f, 1 }, { TEXT("man_town"), 150.f, 60.f, 0.f, 0 }, { TEXT("preacher"), 270.f, 0.f, 180.f, 0 } },
			{ { 0, TEXT("I still can't believe that {victim} is dead.") }, { 1, TEXT("We'll stay with you tonight. You shouldn't be alone.") }, { 2, TEXT("I'd like to say something about {victim} on Sunday. What should people know?") }, { 0, TEXT("Tell them how much we laughed together.") } } },
		{ TEXT("bank_door"), TEXT("bank"), TEXT(""), 8.f, 15.f, EBCSceneNeed::None, 50.f,
			{ { TEXT("farmer"), 130.f, -60.f, 180.f, -1 }, { TEXT("woman_country"), 200.f, 70.f, 200.f, 0 }, { TEXT("man_town"), 300.f, 0.f, 180.f, 0 } },
			{ { 0, TEXT("The sign says that the bank opens at nine. It's after nine.") }, { 1, TEXT("I need my money today. I have to pay the rent.") }, { 2, TEXT("I heard that there isn't enough money in there for everybody.") }, { 0, TEXT("Then I'm staying here until they open that door.") } } },
		{ TEXT("train_hoppers"), TEXT("train_station grain mill"), TEXT(""), 0.f, 24.f, EBCSceneNeed::None, 30.f,
			{ { TEXT("hobo"), 260.f, -70.f, 0.f, 1 }, { TEXT("hobo"), 260.f, 60.f, 0.f, 0 } },
			{ { 0, TEXT("Somebody's drawn a cat on that gatepost.") }, { 1, TEXT("That means a kind woman lives there. She may give you some food.") }, { 0, TEXT("What does a circle with two arrows mean?") }, { 1, TEXT("That means you should leave quickly.") } } },
		{ TEXT("river_wash"), TEXT("camp bayou docks"), TEXT(""), 6.f, 12.f, EBCSceneNeed::None, 30.f,
			{ { TEXT("woman_country"), 230.f, -80.f, 0.f, 1 }, { TEXT("woman_country"), 230.f, 80.f, 0.f, 0 } },
			{ { 0, TEXT("I heard that the county's going to make us leave this camp.") }, { 1, TEXT("Where are they sending us?") }, { 0, TEXT("They didn't say. They only said that we can't stay.") }, { 1, TEXT("I'm not leaving until these clothes are dry.") } } },
		{ TEXT("sunday_best"), TEXT("church"), TEXT(""), 8.5f, 13.f, EBCSceneNeed::None, 60.f,
			{ { TEXT("woman_town"), 190.f, -90.f, 90.f, 1 }, { TEXT("woman_town"), 190.f, 40.f, 270.f, 0 }, { TEXT("man_town"), 240.f, 130.f, 250.f, 1 } },
			{ { 0, TEXT("Is that a new hat?") }, { 1, TEXT("No, it's my old one. I only bought a new ribbon.") }, { 0, TEXT("It looks lovely. I thought it was new.") }, { 2, TEXT("She did it herself. She's clever with her hands.") } } },
		{ TEXT("marathon"), TEXT("dancehall theatre street"), TEXT("dallas joplin"), 18.f, 24.f, EBCSceneNeed::None, 48.f,
			{ { TEXT("woman_town"), 150.f, -40.f, 0.f, 1 }, { TEXT("man_town"), 150.f, 50.f, 0.f, 0 } },
			{ { 0, TEXT("I've been in the dance marathon for four days. I'm so tired.") }, { 1, TEXT("What do you get if you win?") }, { 0, TEXT("A hundred dollars. I need it for my mother's doctor.") }, { 1, TEXT("Then sit down for a minute, while you can.") } } },
		{ TEXT("sheriff_porch"), TEXT("cafe store police street"), TEXT("gibsland"), 8.f, 20.f, EBCSceneNeed::None, 40.f,
			{ { TEXT("farmer"), 110.f, -80.f, 0.f, 1 }, { TEXT("farmer"), 110.f, 50.f, 0.f, 0 } },
			{ { 0, TEXT("A tan Ford went by at six this morning.") }, { 1, TEXT("I heard it. Did you see who was in it?") }, { 0, TEXT("No, and if the sheriff asks you, you didn't see it either.") }, { 1, TEXT("All right. I don't want any trouble.") } } },
		{ TEXT("movie_talk"), TEXT("theatre street cafe"), TEXT("dallas joplin"), 17.f, 23.5f, EBCSceneNeed::None, 40.f,
			{ { TEXT("woman_town"), 210.f, -50.f, 90.f, 1 }, { TEXT("woman_town"), 210.f, 60.f, 270.f, 0 } },
			{ { 0, TEXT("I cried at the end, when she left him.") }, { 1, TEXT("So did I. Did you see that beautiful fur coat?") }, { 0, TEXT("Yes. I couldn't buy a coat like that if I saved for ten years.") }, { 1, TEXT("At least the movie only cost us a dime.") } } }
	};

	bool HasWord(const TCHAR* List, FName Word)
	{
		TArray<FString> Words;
		FString(List).ParseIntoArray(Words, TEXT(" "));
		return Words.ContainsByPredicate([Word](const FString& Item) { return Word == FName(*Item); });
	}

	bool IsUneasy(EBCAIBehavior Behavior)
	{
		return Behavior == EBCAIBehavior::Flee || Behavior == EBCAIBehavior::Cower || Behavior == EBCAIBehavior::Combat || Behavior == EBCAIBehavior::Surrender || Behavior == EBCAIBehavior::Held || Behavior == EBCAIBehavior::Phone
			|| Behavior == EBCAIBehavior::Down || Behavior == EBCAIBehavior::Dead;
	}
}

void FBCLifeScenes::Tick(float DeltaTime)
{
	for (int32 Index = Running.Num() - 1; Index >= 0; --Index)
	{
		if (!Step(Running[Index]))
		{
			Running.RemoveAt(Index);
		}
	}
	if ((StartIn -= DeltaTime) > 0.f)
	{
		return;
	}
	StartIn = 4.f;
	Funerals();
	if (Running.Num() >= UBCLifeSettings::Get().ScenesTotal)
	{
		return;
	}
	for (const FBCLifePlayer& Player : Life.GetPlayers())
	{
		const double* Last = LastNear.Find(Player.CastId);
		const bool bBusy = Running.ContainsByPredicate([&Player](const FRunning& Scene) { return FVector::DistSquared(Scene.Position, Player.Position) < FMath::Square(15000.0); });
		if (Player.Heat < 0.5f && !bBusy && (!Last || Life.Seconds() - *Last > UBCLifeSettings::Get().ScenePause))
		{
			TryStart(Player);
			break;
		}
	}
}

bool FBCLifeScenes::Fits(const FBCSceneForm& Form, FName PlaceType, FName Town, float Hour) const
{
	if (Hour < Form.From || Hour >= Form.To || !HasWord(Form.Places, PlaceType) || (Form.Towns[0] != 0 && !HasWord(Form.Towns, Town)))
	{
		return false;
	}
	const float* Again = Rest.Find(FName(Form.Id));
	return !Again || *Again < Life.Now();
}

void FBCLifeScenes::TryStart(const FBCLifePlayer& Player)
{
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(&Life);
	FBCMissionView View;
	if (Missions && Missions->GetMissionView(Player.State, View))
	{
		return;
	}
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(&Life);
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(&Life);
	if (!Buildings || !Files)
	{
		return;
	}
	TArray<const FBCPlace*> Near;
	Buildings->GetPlacesNear(Player.Position, 8500.f, Near);
	Near.RemoveAll([&](const FBCPlace* Building)
	{
		const FVector Door = Building->GetDoorLocation();
		return Building->bBoarded || FVector::DistSquared(Door, Player.Position) < FMath::Square(3200.0) || !Building->MainDoor() || FMath::Abs(Door.Z - Player.Position.Z) > 1500.0;
	});
	if (Near.Num() == 0)
	{
		return;
	}
	const FBCPlace& Building = *Near[BCLife::Hash(++Rolls, static_cast<uint32>(Life.Now() * 60.f)) % static_cast<uint32>(Near.Num())];
	const FTransform Where(FRotator(0.0, Building.Transform.Rotator().Yaw, 0.0), Life.DoorOf(Building.Id));
	if (Life.IsWatched(Where.GetLocation(), 2500.f))
	{
		return;
	}
	const FBCLocation* Location = Files->FindLocation(Building.LocationId);
	const FName Type = Location ? Location->Type : FName(TEXT("street"));
	const float Hour = FMath::Fmod(Life.Now(), 24.f);

	FBCPlaceState Place;
	Life.State()->GetPlaceState(Building.Id, Place);
	const bool bDead = Life.GetPeople().ContainsByPredicate([this](const TSharedPtr<FBCResidentState>& Entry) { return Entry->Fate == EBCFate::Dead && Life.Now() - Entry->FateUntil < 120.f; });
	TArray<FBCNewsStory> News;
	Life.State()->GetNews(BCLife::PaperTownAt(&Life, Where.GetLocation()), 1, News);
	const float DustNow = Life.WeatherAt(Where.GetLocation()).Dust;
	const FBCWeatherSample Weather = Life.WeatherAt(Where.GetLocation());
	if (Weather.Rain > 0.5f || Weather.Storm > 0.5f)
	{
		return;
	}
	TArray<const FBCSceneForm*> Choice;
	for (const FBCSceneForm& Form : SceneForms)
	{
		bool bNeed = true;
		int32 Weight = 1;
		switch (Form.Need)
		{
		case EBCSceneNeed::News: bNeed = News.Num() > 0; Weight = 2; break;
		case EBCSceneNeed::Dust: bNeed = DustNow > 0.25f; Weight = 4; break;
		case EBCSceneNeed::Dead: bNeed = bDead; Weight = 3; break;
		case EBCSceneNeed::Robbed: bNeed = Place.RobbedTimes > 0 && !Place.bBurnt; Weight = 6; break;
		case EBCSceneNeed::Bad: bNeed = News.Num() > 0 && News[0].Importance >= 40; Weight = 2; break;
		default: bNeed = DustNow < 0.4f; break;
		}
		if (bNeed && Fits(Form, Type, Building.Town, Hour))
		{
			for (int32 Copy = 0; Copy < Weight; ++Copy)
			{
				Choice.Add(&Form);
			}
		}
	}
	if (Choice.Num() > 0 && Make(*Choice[FMath::RandHelper(Choice.Num())], Where))
	{
		LastNear.Add(Player.CastId, Life.Seconds());
	}
}

bool FBCLifeScenes::Make(const FBCSceneForm& Form, const FTransform& Where)
{
	IBCAIService* Minds = Life.AI();
	if (!Minds)
	{
		return false;
	}
	TArray<FBCAISpawn> Spawns;
	for (const FBCSceneActor& Actor : Form.Cast)
	{
		if (!Actor.Look)
		{
			break;
		}
		// The door point is already 90 cm outside.
		FVector Place = Where.TransformPositionNoScale(FVector(Actor.Out - 90.0, Actor.Along, 0.0));
		if (!Life.Ground(Place))
		{
			return false;
		}
		FBCAISpawn& Spawn = Spawns.AddDefaulted_GetRef();
		Spawn.Transform = FTransform(FRotator(0.0, Where.Rotator().Yaw + Actor.Yaw, 0.0), Place);
		Spawn.Look = Actor.Look;
		Spawn.HomeRadius = 1500.f;
		// Afterwards they are passers-by, and BCAI takes them away once nobody is near.
		Spawn.bPersistent = false;
		Spawn.Seed = FMath::RandRange(1, MAX_int32 - 1);
		if (Spawn.Look == TEXT("deputy"))
		{
			Spawn.Role = EBCAIRole::Police;
			Spawn.Faction = EBCAIFaction::Police;
			Spawn.Weapon = TEXT("revolver");
		}
	}
	FRunning Scene;
	Scene.Form = &Form;
	Scene.Position = Where.GetLocation();
	Scene.MadeAt = Life.Seconds();
	for (const FBCAISpawn& Spawn : Spawns)
	{
		APawn* Body = Minds->SpawnNPC(Spawn);
		if (!Body)
		{
			LetGo(Scene, true);
			return false;
		}
		Scene.Cast.Add(Body);
	}
	for (int32 Index = 0; Index < Scene.Cast.Num(); ++Index)
	{
		const int32 Faces = Form.Cast[Index].Faces;
		IBCAIPerson* Person = Cast<IBCAIPerson>(Scene.Cast[Index].Get());
		if (Person)
		{
			AActor* Other = Scene.Cast.IsValidIndex(Faces) ? Scene.Cast[Faces].Get() : nullptr;
			Person->CommandBehavior(Other ? EBCAIBehavior::Talk : EBCAIBehavior::Idle, Other);
		}
	}
	Rest.Add(FName(Form.Id), Life.Now() + Form.RestHours);
	Life.Raise(TEXT("BC.Event.Life.Scene"), nullptr, nullptr, Scene.Position, FName(Form.Id));
	Running.Add(Scene);
	return true;
}

bool FBCLifeScenes::Step(FRunning& Scene)
{
	const double Time = Life.Seconds();
	const float Near = Life.NearestPlayer(Scene.Position);
	if (Near > 13000.f || (!Scene.bStarted && Time - Scene.MadeAt > 260.0 && Near > 4000.f))
	{
		// Nobody came.
		LetGo(Scene, true);
		return false;
	}
	for (const TWeakObjectPtr<APawn>& Body : Scene.Cast)
	{
		const IBCAIPerson* Person = Cast<IBCAIPerson>(Body.Get());
		if (!Person || !Person->IsAliveAndUp() || IsUneasy(Person->GetBehavior()))
		{
			LetGo(Scene, false);
			return false;
		}
	}
	if (!Scene.bStarted)
	{
		if (Near < 1900.f)
		{
			Scene.bStarted = true;
			Scene.NextAt = Time + 0.8;
		}
		return true;
	}
	if (Time < Scene.NextAt)
	{
		return true;
	}
	// The size of FBCSceneForm::Lines.
	constexpr int32 MaxLines = 8;
	if (Scene.NextLine >= MaxLines || !Scene.Form->Lines[Scene.NextLine].Text)
	{
		LetGo(Scene, false);
		return false;
	}
	const FBCSceneLine& Line = Scene.Form->Lines[Scene.NextLine++];
	const FString Text = Fill(Line.Text);
	if (Scene.Cast.IsValidIndex(Line.Actor))
	{
		if (IBCAIPerson* Person = Cast<IBCAIPerson>(Scene.Cast[Line.Actor].Get()))
		{
			Person->Say(Text);
		}
	}
	// Long enough to say it, and a breath.
	Scene.NextAt = Time + FMath::Clamp(Text.Len() * 0.065, 1.4, 7.0) + 0.7;
	return true;
}

void FBCLifeScenes::LetGo(FRunning& Scene, bool bDestroy)
{
	for (const TWeakObjectPtr<APawn>& Body : Scene.Cast)
	{
		if (!Body.IsValid())
		{
			continue;
		}
		if (bDestroy && !Life.IsWatched(Body->GetActorLocation(), 2000.f))
		{
			Body->Destroy();
		}
		else if (IBCAIPerson* Person = Cast<IBCAIPerson>(Body.Get()))
		{
			Person->ReleaseCommand();
		}
	}
	Scene.Cast.Reset();
}

void FBCLifeScenes::Alarm(const FVector& Where, float Radius)
{
	for (int32 Index = Running.Num() - 1; Index >= 0; --Index)
	{
		if (FVector::DistSquared(Running[Index].Position, Where) < FMath::Square(static_cast<double>(Radius)))
		{
			LetGo(Running[Index], false);
			Running.RemoveAt(Index);
		}
	}
}

FString FBCLifeScenes::Fill(const TCHAR* Text) const
{
	FString Out(Text);
	if (Out.Contains(TEXT("{headline}")))
	{
		TArray<FBCNewsStory> News;
		Life.State()->GetNews(NAME_None, 1, News);
		Out.ReplaceInline(TEXT("{headline}"), News.Num() > 0 ? *News[0].Headline : TEXT("NO RAIN AGAIN"));
	}
	if (Out.Contains(TEXT("{outlaw}")))
	{
		const TArray<FBCLifePlayer>& Players = Life.GetPlayers();
		Out.ReplaceInline(TEXT("{outlaw}"), Players.Num() > 0 ? *BCLife::CastName(&Life, Players[0].CastId) : TEXT("Clyde Barrow"));
	}
	if (Out.Contains(TEXT("{victim}")))
	{
		FString Name = TEXT("She");
		float Latest = -1.f;
		for (const TSharedPtr<FBCResidentState>& Entry : Life.GetPeople())
		{
			if (Entry->Fate == EBCFate::Dead && Entry->FateUntil > Latest)
			{
				Latest = Entry->FateUntil;
				Name = Entry->Data->Name;
			}
		}
		Out.ReplaceInline(TEXT("{victim}"), *Name);
	}
	return Out;
}

void FBCLifeScenes::Funerals()
{
	const float Time = Life.Now();
	const int32 Today = FMath::FloorToInt32(Time / 24.f);
	const float Hour = Time - Today * 24.f;
	if (Hour < 10.f || Hour > 12.f)
	{
		return;
	}
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(&Life);
	for (const TSharedPtr<FBCResidentState>& Entry : Life.GetPeople())
	{
		static const FName Buried(TEXT("buried"));
		if (Entry->Fate != EBCFate::Dead || Entry->SaidAbout.Contains(Buried) || Today != FMath::FloorToInt32(Entry->FateUntil / 24.f) + 2)
		{
			continue;
		}
		Entry->SaidAbout.Add(Buried);
		const FBCLocation* Church = Files ? Files->FindNearestLocation(Life.DoorOf(Entry->Data->Life.Home.GetId()), TEXT("church")) : nullptr;
		if (Church)
		{
			Life.Raise(TEXT("BC.Event.Life.Funeral"), nullptr, nullptr, Life.DoorOf(Church->Id), Entry->Data->Id);
		}
	}
}

bool FBCLifeScenes::Force(FName Id)
{
	const TArray<FBCLifePlayer>& Players = Life.GetPlayers();
	if (Players.Num() == 0 || !Players[0].Pawn)
	{
		return false;
	}
	for (const FBCSceneForm& Form : SceneForms)
	{
		if (FName(Form.Id) == Id)
		{
			const FRotator Facing(0.0, Players[0].Pawn->GetActorRotation().Yaw + 180.0, 0.0);
			return Make(Form, FTransform(Facing, Players[0].Position - Facing.Vector() * 700.0 - FVector(0.0, 0.0, 90.0)));
		}
	}
	return false;
}
