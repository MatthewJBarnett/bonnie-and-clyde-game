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
			{ { 0, TEXT("Paper! Paper! {headline}!") }, { 1, TEXT("How much?") }, { 0, TEXT("Two cents. It was two cents yesterday, too, but yesterday was worse news.") }, { 1, TEXT("Hm. They have got the picture upside down.") }, { 0, TEXT("{headline}! Read it before it is wrapped round a fish!") } } },
		{ TEXT("one_cigarette"), TEXT("street store garage mill train_station camp"), TEXT(""), 7.f, 23.f, EBCSceneNeed::None, 30.f,
			{ { TEXT("worker"), 110.f, -60.f, 0.f, 1 }, { TEXT("worker"), 110.f, 60.f, 0.f, 0 } },
			{ { 0, TEXT("They are taking on six men at the cement works.") }, { 1, TEXT("How many went?") }, { 0, TEXT("I stopped counting at two hundred. Here. You have the first half.") }, { 1, TEXT("You had the first half yesterday.") }, { 0, TEXT("Yesterday I was rich.") } } },
		{ TEXT("eviction"), TEXT("street house"), TEXT("dallas west_dallas boise_city joplin"), 8.f, 17.f, EBCSceneNeed::None, 50.f,
			{ { TEXT("deputy"), 260.f, 0.f, 180.f, 1 }, { TEXT("woman_town"), 120.f, -40.f, 0.f, 0 }, { TEXT("worker"), 150.f, 190.f, 0.f, 0 } },
			{ { 0, TEXT("I have to read it out, ma'am. The whole page. It is the law that I read it.") }, { 1, TEXT("Read it, then. I know how it ends.") }, { 0, TEXT("I would sooner carry the bed out for you than do this.") }, { 2, TEXT("Then carry the bed, Ed. Nobody will tell them you stopped reading.") }, { 1, TEXT("The clock stays till last. It was my mother's, and it is the only thing in there that still works.") } } },
		{ TEXT("penny_auction"), TEXT("bank street courthouse"), TEXT("boise_city"), 9.f, 16.f, EBCSceneNeed::None, 90.f,
			{ { TEXT("banker"), 170.f, 0.f, 0.f, 1 }, { TEXT("farmer"), 420.f, -110.f, 180.f, 0 }, { TEXT("farmer"), 440.f, 40.f, 180.f, 0 }, { TEXT("farmer"), 410.f, 170.f, 180.f, 0 } },
			{ { 0, TEXT("One team of mules, sound. Do I hear forty dollars? Thirty?") }, { 1, TEXT("Five cents.") }, { 0, TEXT("Five... Gentlemen. Somebody say thirty.") }, { 2, TEXT("Nobody is going to say thirty, mister.") }, { 3, TEXT("Five cents is a good price. We all think so. Ask any of us.") }, { 0, TEXT("Sold. God help me. Sold.") }, { 1, TEXT("Walk them home, Lester. They were always yours.") } } },
		{ TEXT("breadline"), TEXT("church camp hospital street"), TEXT("dallas west_dallas joplin boise_city"), 10.f, 14.f, EBCSceneNeed::None, 26.f,
			{ { TEXT("hobo"), 180.f, -170.f, 90.f, 1 }, { TEXT("man_town"), 180.f, -60.f, 90.f, 2 }, { TEXT("woman_town"), 180.f, 60.f, 90.f, -1 }, { TEXT("worker"), 180.f, 170.f, 90.f, -1 } },
			{ { 1, TEXT("I had a store. Eleven years. Shoes.") }, { 0, TEXT("Then you know about lines.") }, { 1, TEXT("I never knew they were this quiet.") }, { 2, TEXT("Put your collar down, mister. Nobody here is looking at you. We are all looking at the door.") } } },
		{ TEXT("poster"), TEXT("police store street train_station bank"), TEXT(""), 8.f, 18.f, EBCSceneNeed::Bad, 40.f,
			{ { TEXT("deputy"), 70.f, 0.f, 180.f, -1 }, { TEXT("farmer"), 240.f, 80.f, 180.f, 0 } },
			{ { 1, TEXT("That does not look like {outlaw}.") }, { 0, TEXT("It is the picture they sent.") }, { 1, TEXT("It looks like my brother-in-law.") }, { 0, TEXT("What does your brother-in-law do Fridays?") }, { 1, TEXT("Not a thing. He never has. Is there a reward for that?") } } },
		{ TEXT("telephone_boy"), TEXT("street hotel bank newspaper"), TEXT("dallas joplin"), 9.f, 20.f, EBCSceneNeed::None, 45.f,
			{ { TEXT("man_town"), 240.f, 0.f, 180.f, 1 }, { TEXT("woman_town"), 110.f, 30.f, 0.f, 0 } },
			{ { 0, TEXT("Telegram for Mrs. Hale. Somebody has to sign.") }, { 1, TEXT("Read it to me. My eyes.") }, { 0, TEXT("Ma'am, there is nothing the matter with your eyes. They all say that.") }, { 1, TEXT("Read it to me.") }, { 0, TEXT("\"Got work stop. Real work stop. Coming home for you in June.\" ... Ma'am? Should I read it again?") }, { 1, TEXT("Yes. Slower.") } } },
		{ TEXT("dust_towels"), TEXT("street house store"), TEXT("boise_city"), 6.f, 22.f, EBCSceneNeed::Dust, 20.f,
			{ { TEXT("woman_country"), 70.f, -40.f, 180.f, -1 }, { TEXT("farmer"), 130.f, 80.f, 200.f, 0 } },
			{ { 1, TEXT("Wet the next one more. It is coming in at the sill.") }, { 0, TEXT("It is coming in at the keyhole. It is coming in at the nail holes.") }, { 1, TEXT("That is Kansas you are breathing.") }, { 0, TEXT("Then Kansas can come round and sweep.") } } },
		{ TEXT("strike_talk"), TEXT("mine speakeasy street quarry"), TEXT("joplin"), 14.f, 23.f, EBCSceneNeed::None, 36.f,
			{ { TEXT("worker"), 150.f, -70.f, 0.f, 1 }, { TEXT("worker"), 170.f, 70.f, 0.f, 0 }, { TEXT("worker"), 270.f, 0.f, 180.f, 1 } },
			{ { 0, TEXT("They cut the powder money and the lamp oil. What is next, the air?") }, { 1, TEXT("Keep it down. Maddox pays a man to stand about in doorways.") }, { 2, TEXT("Then he can hear this: eleven of us are coughing, and the doctor is the company's.") }, { 0, TEXT("Friday. After the shift. The room behind the ice box.") }, { 1, TEXT("Friday. Tell Stan. Do not write it down.") } } },
		{ TEXT("sidewalk_preacher"), TEXT("street courthouse store"), TEXT("dallas boise_city"), 11.f, 18.f, EBCSceneNeed::None, 40.f,
			{ { TEXT("preacher"), 170.f, 0.f, 0.f, -1 }, { TEXT("woman_town"), 420.f, -90.f, 180.f, 0 }, { TEXT("hobo"), 400.f, 110.f, 180.f, 0 } },
			{ { 0, TEXT("The banks are shut, brothers, but there is one door that has no time lock!") }, { 2, TEXT("Has it got soup?") }, { 0, TEXT("It has got mercy!") }, { 2, TEXT("Mercy after. Soup first.") }, { 1, TEXT("There is soup at the chapel, and he knows it. He makes it. He just cannot help the shouting.") } } },
		{ TEXT("street_music"), TEXT("dancehall barber speakeasy street"), TEXT("dallas"), 16.f, 24.f, EBCSceneNeed::None, 24.f,
			{ { TEXT("man_town"), 130.f, 0.f, 0.f, 1 }, { TEXT("man_town"), 200.f, 150.f, 250.f, 0 }, { TEXT("woman_town"), 330.f, 20.f, 180.f, 0 } },
			{ { 0, TEXT("That was in E flat, if anybody is counting.") }, { 1, TEXT("Nobody on Elm Street ever paid for an E flat.") }, { 2, TEXT("Play the one about the train.") }, { 0, TEXT("They are all about the train, sweetheart. Which train?") }, { 2, TEXT("The one he got off of.") } } },
		{ TEXT("scrip"), TEXT("store market street"), TEXT(""), 9.f, 18.f, EBCSceneNeed::None, 40.f,
			{ { TEXT("farmer"), 210.f, -50.f, 90.f, 1 }, { TEXT("man_town"), 210.f, 70.f, 270.f, 0 } },
			{ { 0, TEXT("Eggs. Three dozen, laid today.") }, { 1, TEXT("I have eggs. Everybody has eggs. I have shoes nobody can buy and eggs nobody can eat.") }, { 0, TEXT("Then shoes for eggs. She goes to school barefoot.") }, { 1, TEXT("What size?") }, { 0, TEXT("I drew round her foot. Here.") } } },
		{ TEXT("model_a_push"), TEXT("street garage roadside store"), TEXT(""), 7.f, 20.f, EBCSceneNeed::None, 40.f,
			{ { TEXT("man_town"), 260.f, 0.f, 0.f, 1 }, { TEXT("worker"), 250.f, 120.f, 270.f, 0 } },
			{ { 0, TEXT("It ran yesterday.") }, { 1, TEXT("They all ran yesterday. When did you last put gasoline in it?") }, { 0, TEXT("I put in a nickel's worth Tuesday.") }, { 1, TEXT("Mister, there is nothing wrong with this car that a dime would not fix.") } } },
		{ TEXT("shop_after"), TEXT("store cafe bank jewelry clothing gunsmith garage"), TEXT(""), 7.f, 21.f, EBCSceneNeed::Robbed, 20.f,
			{ { TEXT("man_town"), 100.f, 0.f, 0.f, 1 }, { TEXT("woman_town"), 270.f, -60.f, 180.f, 0 }, { TEXT("deputy"), 300.f, 110.f, 200.f, 0 } },
			{ { 1, TEXT("Were you frightened?") }, { 0, TEXT("I was angry. The frightened came after, when I went to lock up and could not find my hands.") }, { 2, TEXT("How tall would you say?") }, { 0, TEXT("When a man points a gun at you, officer, he is nine feet tall.") }, { 1, TEXT("Come and eat something. The till will be just as empty in an hour.") } } },
		{ TEXT("wake"), TEXT("church street house"), TEXT(""), 9.f, 20.f, EBCSceneNeed::Dead, 24.f,
			{ { TEXT("woman_town"), 140.f, -60.f, 0.f, 1 }, { TEXT("man_town"), 150.f, 60.f, 0.f, 0 }, { TEXT("preacher"), 270.f, 0.f, 180.f, 0 } },
			{ { 0, TEXT("I keep setting out the cup. {victim} always wanted the blue one.") }, { 1, TEXT("Leave it out. Nobody minds.") }, { 2, TEXT("They will write about who did it. Somebody ought to write down who it was done to.") }, { 0, TEXT("Then you write it, Reverend. You spell better than God does.") } } },
		{ TEXT("bank_door"), TEXT("bank"), TEXT(""), 8.f, 15.f, EBCSceneNeed::None, 50.f,
			{ { TEXT("farmer"), 130.f, -60.f, 180.f, -1 }, { TEXT("woman_country"), 200.f, 70.f, 200.f, 0 }, { TEXT("man_town"), 300.f, 0.f, 180.f, 0 } },
			{ { 0, TEXT("It says open at nine. It is nine.") }, { 1, TEXT("It said that the last time, too.") }, { 2, TEXT("I hear they have the money. I hear it is only that they do not have it here.") }, { 0, TEXT("Where I come from, if it is not here, you do not have it.") } } },
		{ TEXT("train_hoppers"), TEXT("train_station grain mill"), TEXT(""), 0.f, 24.f, EBCSceneNeed::None, 30.f,
			{ { TEXT("hobo"), 260.f, -70.f, 0.f, 1 }, { TEXT("hobo"), 260.f, 60.f, 0.f, 0 } },
			{ { 0, TEXT("There is a cat scratched on that gatepost. Means a kind woman lives there.") }, { 1, TEXT("There is a circle on the next one with two arrows out of it.") }, { 0, TEXT("What is that?") }, { 1, TEXT("Means go. Do not stop to read it.") } } },
		{ TEXT("river_wash"), TEXT("camp bayou docks"), TEXT(""), 6.f, 12.f, EBCSceneNeed::None, 30.f,
			{ { TEXT("woman_country"), 230.f, -80.f, 0.f, 1 }, { TEXT("woman_country"), 230.f, 80.f, 0.f, 0 } },
			{ { 0, TEXT("They say the county is going to move us off the levee.") }, { 1, TEXT("Where to?") }, { 0, TEXT("They did not say where to. They only said off.") }, { 1, TEXT("Wring that out twice. If I am moved, I am going to be moved clean.") } } },
		{ TEXT("sunday_best"), TEXT("church"), TEXT(""), 8.5f, 13.f, EBCSceneNeed::None, 60.f,
			{ { TEXT("woman_town"), 190.f, -90.f, 90.f, 1 }, { TEXT("woman_town"), 190.f, 40.f, 270.f, 0 }, { TEXT("man_town"), 240.f, 130.f, 250.f, 1 } },
			{ { 0, TEXT("Is that a new hat?") }, { 1, TEXT("It is a new ribbon. The hat has been to four funerals and a flood.") }, { 2, TEXT("She turned the brim. I held the kettle.") }, { 0, TEXT("Well, I would have been taken in.") } } },
		{ TEXT("marathon"), TEXT("dancehall theatre street"), TEXT("dallas joplin"), 18.f, 24.f, EBCSceneNeed::None, 48.f,
			{ { TEXT("woman_town"), 150.f, -40.f, 0.f, 1 }, { TEXT("man_town"), 150.f, 50.f, 0.f, 0 } },
			{ { 0, TEXT("Four hundred and eleven hours. They give you an egg at midnight.") }, { 1, TEXT("What do you win?") }, { 0, TEXT("A hundred dollars. If the other girl falls down.") }, { 1, TEXT("And if she does not?") }, { 0, TEXT("Then it is four hundred and twelve.") } } },
		{ TEXT("sheriff_porch"), TEXT("cafe store police street"), TEXT("gibsland"), 8.f, 20.f, EBCSceneNeed::None, 40.f,
			{ { TEXT("farmer"), 110.f, -80.f, 0.f, 1 }, { TEXT("farmer"), 110.f, 50.f, 0.f, 0 } },
			{ { 0, TEXT("Tan Ford went by at six. V8.") }, { 1, TEXT("I heard it.") }, { 0, TEXT("Same as Thursday.") }, { 1, TEXT("Did you see who was in it?") }, { 0, TEXT("I saw nobody was in it. That is what I saw, and that is what you saw.") } } },
		{ TEXT("movie_talk"), TEXT("theatre street cafe"), TEXT("dallas joplin"), 17.f, 23.5f, EBCSceneNeed::None, 40.f,
			{ { TEXT("woman_town"), 210.f, -50.f, 90.f, 1 }, { TEXT("woman_town"), 210.f, 60.f, 270.f, 0 } },
			{ { 0, TEXT("She gives him up at the end. For his own good.") }, { 1, TEXT("Whose good?") }, { 0, TEXT("The picture's.") }, { 1, TEXT("If I had that coat I would not give up so much as a cough.") } } }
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
