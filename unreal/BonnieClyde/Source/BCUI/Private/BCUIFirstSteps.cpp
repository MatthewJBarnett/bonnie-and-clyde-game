// What teaches the game: a line at the moment it is needed, once, and never to somebody who already does it. And the marks of friends who call for help.

#include "BCDataSubsystem.h"
#include "BCDates.h"
#include "BCGameFramework.h"
#include "BCInputSubsystem.h"
#include "BCTestMap.h"
#include "BCUISettings.h"
#include "BCUISubsystem.h"
#include "CollisionQueryParams.h"
#include "CoreGlobals.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "SBCHud.h"

void UBCUISubsystem::TeachFirstSteps(float DeltaTime)
{
	First.Rest -= DeltaTime;
	First.NextIdea -= DeltaTime;
	if (!Hud.bPlaying || Curtain > 0.f || Hud.Custody != EBCCustody::Free || Hud.bHidden || bChoice || !Pages.IsEmpty() || Hud.Condition != EBCCondition::Able)
	{
		First.Still = 0.f;
		First.AtPrompt = 0.f;
		return;
	}
	const bool bMoved = FVector::DistSquared2D(Hud.Place, First.Last) > FMath::Square(20.f * DeltaTime);
	First.Last = Hud.Place;
	First.Still = bMoved ? 0.f : First.Still + DeltaTime;
	First.AtPrompt = Hud.Prompts.Num() > 0 ? First.AtPrompt + DeltaTime : 0.f;
	First.AtWheel = Hud.bDriving ? First.AtWheel + DeltaTime : 0.f;
	First.Played += DeltaTime;
	First.Free = Hud.bObjective || bMission || Hud.Heat > 0.05f ? 0.f : First.Free + DeltaTime;
	// One at a time. The settings keep those that have been seen.
	const auto Teach = [this](const TCHAR* Id, const TCHAR* Text)
	{
		if (GetSetting(TEXT("hud.hints"), 1.f) < 0.5f || UBCUISettings::Get()->WasHintSeen(Id))
		{
			return false;
		}
		PutHint(Id, Text, 7.f);
		First.Rest = 16.f;
		return true;
	};
	// Whoever holds a gun needs its keys now: before the job, in trouble, and while others speak.
	const bool bGun = !Hud.bHolstered && !Hud.bInCar && BCWeapons::HasRounds(Hud.Weapon);
	const bool bAimStays = !bGamepad && FMath::RoundToInt32(GetSetting(TEXT("input.play"), 0.f)) == 1 && GetSetting(TEXT("input.mouse_now"), 0.f) < 0.5f;
	if (bGun && (Hud.HintLife <= 0.f || Hud.HintAge >= 1.5f) && Teach(TEXT("gun"), bAimStays ? TEXT("{Fire} to shoot, {Reload} to reload, {Aim} to aim.")
		: TEXT("Hold {Aim} to aim. {Fire} to shoot, {Reload} to reload.")))
	{
		return;
	}
	if (Hud.HintLife <= 0.f && SayWhereWorkIs())
	{
		return;
	}
	if (Hud.HintLife > 0.f && Hud.HintAge < 3.5f)
	{
		return;
	}

	// ---- what somebody does to you comes first
	const APlayerController* Controller = GetController();
	const APlayerState* Me = GetLocalState();
	const IBCLawInterface* Law = IBCLawInterface::Get(GetPlayWorld());
	const IBCLawPlayerInterface* File = Me ? IBCLawPlayerInterface::Get(Me) : nullptr;
	// In the middle of a job there is one voice: its goal. Whoever has to get to the car is not sent after a witness.
	if (Law && Controller && !Hud.bObjective)
	{
		// Somebody walks to a telephone, and until they get there nobody else knows.
		for (const FBCLawCall& Call : Law->GetCalls())
		{
			if (Call.bPlayers && FVector::Dist(FVector(Call.Location), Hud.Place) < 8000.0 && Teach(TEXT("word_witness"), TEXT("Somebody saw you. Stop them before they reach a telephone.")))
			{
				return;
			}
		}
	}
	for (const FBCCrewView& Friend : Hud.Crew)
	{
		if (!Friend.bLocal && Friend.Condition == EBCCondition::Down && FVector::Dist(Friend.Place, Hud.Place) < 3000.0 && Teach(TEXT("friend_down"), TEXT("Press {Interact} at your friend to help them up.")))
		{
			return;
		}
		if (!Friend.bLocal && Friend.Custody == EBCCustody::Held && Teach(TEXT("friend_held"), TEXT("Press {Interact} at your friend to free them.")))
		{
			return;
		}
		if (!Friend.bLocal && Friend.Custody == EBCCustody::Jailed && Teach(TEXT("friend_jailed"), TEXT("Your friend is in jail. Go to the police station.")))
		{
			if (Friend.bHasPlace)
			{
				SetWaypoint(Friend.Place);
			}
			return;
		}
	}
	const bool bWanted = File && File->GetStars() >= 1.f;
	if (bWanted && (!Hud.bObjective || Hud.bDriving) && Teach(TEXT("word_wanted"), TEXT("Get out of sight. A different car helps.")))
	{
		First.bWasWanted = true;
		return;
	}
	First.bWasWanted |= bWanted;
	if (First.Rest > 0.f || IsBusy())
	{
		// Everything from here on can wait until the words before it are read.
		return;
	}
	if (First.bWasWanted && !bWanted)
	{
		First.bWasWanted = false;
		if (!BCTestMap::IsTownGame(GetPlayWorld()) && Teach(TEXT("word_travels"), TEXT("The police stopped looking, but the news travels.")))
		{
			return;
		}
	}
	if (!bWanted && HintsWaiting.Num() > 0)
	{
		// What other parts of the game have to say.
		const FHintWaiting Said = HintsWaiting[0];
		HintsWaiting.RemoveAt(0);
		if (!UBCUISettings::Get()->WasHintSeen(Said.Id))
		{
			PutHint(Said.Id, Said.Text, Said.Seconds);
			First.Rest = 16.f;
			return;
		}
	}

	if (!bWanted && !Hud.bObjective && First.Played > 100.f && Teach(TEXT("tell_us"), TEXT("Something wrong? Press {TellUs} and tell us.")))
	{
		return;
	}
	if (bAimStays && Hud.bAiming && UBCUISettings::Get()->WasHintSeen(TEXT("gun"))
		&& Teach(TEXT("trackpad"), TEXT("Press {Aim} again to stop aiming.")))
	{
		return;
	}

	// ---- what one can do
	if (Hud.bDriving)
	{
		if (First.AtWheel > 2.5f && Hud.Car.Speed < 60.f && Teach(TEXT("drive"), bGamepad ? TEXT("{Throttle} to drive, {Brake} to brake, {ExitVehicle} to get out.") : TEXT("{Throttle} to drive, {Brake} to brake, {ExitVehicle} to get out.")))
		{
			return;
		}
		if (First.AtWheel > 25.f)
		{
			const bool bOtherCar = Hud.Heat >= 1.f && Hud.Crew.ContainsByPredicate([this](const FBCCrewView& Friend) { return !Friend.bLocal && Friend.bInCar && Friend.bHasPlace && FVector::Dist(Friend.Place, Hud.Place) > 600.0 && FVector::Dist(Friend.Place, Hud.Place) < 60000.0; });
			if (bOtherCar && Teach(TEXT("two_chased"), TEXT("Split up. {Horn} draws the police to you.")))
			{
				return;
			}
			if (Hud.Crew.Num() > 1 && Teach(TEXT("drive_friends"), TEXT("Wait until your friends are in the car.")))
			{
				return;
			}
			Teach(TEXT("drive_more"), TEXT("{Handbrake} for sharp turns. {Horn} is the horn."));
		}
		return;
	}
	if (Hud.bInCar)
	{
		const APawn* Rider = GetPerson();
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Rider);
		if (Body && Body->GetSeat().Pose == EBCSeatPose::Stand && Teach(TEXT("ride_board"), TEXT("Hold on: you can fall off in sharp turns.")))
		{
			return;
		}
		// Beside the driver there is plenty to do, and nobody finds it out alone.
		if (Teach(TEXT("ride"), TEXT("{Aim} to aim out of the window, {Fire} to shoot.")))
		{
			return;
		}
		if (Teach(TEXT("ride_map"), TEXT("Set a flag on the {Map} map for the driver.")))
		{
			return;
		}
		if (Hud.Crew.Num() > 1 && HasKey(bGamepad ? BCInput::SwitchCharacter : BCInput::Ping) && Teach(TEXT("calls"), bGamepad ? TEXT("{WeaponWheel} and {SwitchCharacter} to call to your friends.")
			: TEXT("Tap {Ping} to point. Hold it to call out.")))
		{
			return;
		}
		Teach(TEXT("ride_care"), TEXT("{ChangeSeat} to change seats."));
		return;
	}
	if (First.Still > 4.f && Teach(TEXT("walk"), bGamepad ? TEXT("{Move} to walk, {Look} to look, {Sprint} to run.") : bAimStays ? TEXT("{Move.Forward} {Move.Left} {Move.Back} {Move.Right} to walk, {Sprint} to run.")
		: TEXT("{Move.Forward} {Move.Left} {Move.Back} {Move.Right} to walk, {Sprint} to run.")))
	{
		return;
	}
	if (First.AtPrompt > 3.f && Hud.Prompts[0].InputAction == BCInput::Interact && Teach(TEXT("use"), TEXT("Press {Interact} to do what the button says.")))
	{
		return;
	}
	if (First.AtPrompt > 0.8f && !Hud.bObjective && Hud.Prompts[0].bCrime && Teach(TEXT("crime"), TEXT("Red means crime. Don't let anybody see you.")))
	{
		return;
	}
	// In the small game the line of the goal says it: "Rob a store" (SayNow).
	if (First.Free > 30.f && !BCTestMap::IsTownGame(GetPlayWorld()) && Teach(TEXT("free"), TEXT("You are free now. {Journal} shows all jobs.")))
	{
		return;
	}
	if (First.Free > 75.f && SayWhenStoryGoesOn())
	{
		return;
	}
	if (Hud.bObjective && Hud.ObjectiveShown <= 0.f && First.Still > 6.f && Teach(TEXT("map"), TEXT("Go to the yellow mark. {Map} opens the map.")))
	{
		return;
	}
	const int32 Players = Hud.Crew.Num();
	if (Players > 1 && First.Played > 40.f && HasKey(bGamepad ? BCInput::SwitchCharacter : BCInput::Ping) && Teach(TEXT("calls"), bGamepad ? TEXT("{WeaponWheel} and {SwitchCharacter} to call to your friends.")
		: TEXT("Tap {Ping} to point. Hold it to call out.")))
	{
		return;
	}
	if (Players > 1 && Hud.bObjective && Hud.Heat < 0.05f)
	{
		if (Teach(TEXT("pair"), TEXT("Only one of you has to do it.")))
		{
			return;
		}
		if (Players > 2 && Teach(TEXT("many"), TEXT("Split up: some go in, one waits at the wheel.")))
		{
			return;
		}
		if (Players > 4 && Teach(TEXT("two_cars"), TEXT("Four people fit in a car. Take two cars.")))
		{
			return;
		}
	}
	for (const FBCCrewView& Friend : Hud.Crew)
	{
		if (!Friend.bLocal && !Friend.bAway && Friend.bHasPlace && Hud.Heat < 0.05f && FVector::Dist(Friend.Place, Hud.Place) > 60000.0 && Teach(TEXT("lost_friend"), TEXT("Go to your friend: {Menu}, then Friends.")))
		{
			return;
		}
	}
	if (First.Free > 20.f && First.NextIdea <= 0.f && First.Lines >= 2 && SayWhatElse())
	{
		return;
	}
}

bool UBCUISubsystem::SayWhenStoryGoesOn()
{
	// A day lasts 24 minutes, and the next chapter can be seven weeks away. Somebody has to say that one can sleep until then.
	const UWorld* World = GetPlayWorld();
	const IBCMissionsInterface* Work = BCTestMap::HasStory(World) ? IBCMissionsInterface::Get(World) : nullptr;
	const ABCGameState* Clock = World->GetGameState<ABCGameState>();
	const int32 Day = Work ? Work->GetNextStoryDay() : INDEX_NONE;
	const FName Id(TEXT("story_wait"), FMath::Max(0, Day) + 1);
	if (!Clock || Clock->GetDateDay() < 0 || Day <= Clock->GetDateDay() + 1 || GetSetting(TEXT("hud.hints"), 1.f) < 0.5f || UBCUISettings::Get()->WasHintSeen(Id))
	{
		return false;
	}
	PutHint(Id, FString::Printf(TEXT("The next important day is %s. Until then you can take jobs or do whatever you want. If you don't want to wait, go to bed in a hideout and choose to stay hidden until there's news."), *BCDates::Text(BCDates::OfDay(Day))), 11.f);
	First.Rest = 20.f;
	return true;
}

bool UBCUISubsystem::SayWhereWorkIs()
{
	const UWorld* World = GetPlayWorld();
	if (!BCTestMap::IsTownGame(World) || GIsAutomationTesting)
	{
		return false;
	}
	if (First.Told.Get() != World)
	{
		First.Told = World;
		First.Lines = 0;
		First.bStoreDone = false;
		First.Job = NAME_None;
		First.Left.Reset();
		First.Played = 0.f;
		First.Jobs.Reset();
		First.NextIdea = 0.f;
	}
	const IBCMissionsInterface* Work = IBCMissionsInterface::Get(World);
	const bool bOpened = Work && Work->IsMissionDone(TEXT("gv_opening"));
	if (First.Lines == 0 && !bOpened && First.Played < 8.f)
	{
		return false;
	}
	if (First.Lines >= 2 || bMission || Hud.bObjective || Hud.Heat > 0.05f)
	{
		return false;
	}
	if (First.Lines == 0)
	{
		const FName Job = BCTestMap::GetSliceMission(World);
		const FBCUIMarker* Offer = Hud.Markers.FindByPredicate([Job](const FBCUIMarker& Item) { return Item.Id == Job; });
		if (!Offer)
		{
			// Not known here yet, or done long ago: then there is nothing to say about it.
			First.Lines = Work && Work->IsMissionDone(Job) ? 2 : 0;
			return false;
		}
		// One thing at a time: the Ford has its mark as soon as the job needs it, so nobody is told of it on the way to Knuckles Doyle.
		First.Lines = 2;
		// Who and where stands under NOW all the time. Here only how one gets there.
		PutHint(TEXT("town_work"), TEXT("Follow the yellow line on the map."), 6.f);
	}
	// Whoever still stands there then is told the keys for walking.
	First.Rest = 6.f;
	return true;
}

bool UBCUISubsystem::SayWhatElse()
{
	const UWorld* World = GetPlayWorld();
	const UBCDataSubsystem* Data = BCTestMap::IsTownGame(World) && !GIsAutomationTesting ? UBCDataSubsystem::Get(World) : nullptr;
	const FBCLocation* Bank = Data ? Data->FindLocation(TEXT("grapevine_bank")) : nullptr;
	const IBCMissionsInterface* Work = IBCMissionsInterface::Get(World);
	if (!Bank || !Work || !IsTownOpen() || GetSetting(TEXT("hud.hints"), 1.f) < 0.5f)
	{
		return false;
	}
	const auto Tell = [this](const TCHAR* Id, const TCHAR* Text)
	{
		if (UBCUISettings::Get()->WasHintSeen(Id))
		{
			return false;
		}
		PutHint(Id, Text, 9.f);
		// The next one after they have had time to do something about this one.
		First.NextIdea = 45.f;
		return true;
	};
	const auto Flag = [this, Data](const TCHAR* Place)
	{
		FVector Already;
		const FBCLocation* Spot = Data->FindLocation(Place);
		if (Spot && !GetWaypoint(Already))
		{
			Point(Spot->Position);
		}
	};
	if (Hud.JobOf != INDEX_NONE && !(Hud.Markers.IsValidIndex(Hud.GoalOf) && Hud.Markers[Hud.GoalOf].Id == TEXT("run_store")))
	{
		// The goal says who has a job. Advice about stores, cars or loot beside it would be a second thing to do. Only who has walked into a store learns how one robs it.
		const UBCInteractionServiceBase* Houses = UBCInteractionServiceBase::Get(World);
		const FBCPlace* Inside = Houses ? Houses->FindPlaceAt(Hud.Place, 0.f) : nullptr;
		return Inside && Hud.Tills.ContainsByPredicate([Inside](const FBCShopSign& Till) { return Till.Place.Equals(Inside->GetDoorLocation(), 10.0); })
			&& Tell(TEXT("gv_shops"), TEXT("To rob a store, aim at the clerk with {Aim}."));
	}
	if (FVector::Dist2D(Bank->Position, Hud.Place) < 15000.0)
	{
		if (Tell(TEXT("gv_shops"), TEXT("To rob a store, aim at the clerk with {Aim}.")))
		{
			return true;
		}
		if (Tell(TEXT("gv_marshal"), TEXT("Look where the marshal is before you rob anybody.")))
		{
			return true;
		}
		const bool bFriendHere = Hud.Crew.ContainsByPredicate([this](const FBCCrewView& Friend) { return !Friend.bLocal && Friend.bHasPlace && FVector::Dist(Friend.Place, Hud.Place) < 8000.0; });
		if (bFriendHere && Tell(TEXT("gv_two"), TEXT("One aims at the clerk, one empties the register.")))
		{
			return true;
		}
		if (const UBCVehicleServiceBase* Garage = UBCVehicleServiceBase::Get(World))
		{
			TArray<APawn*> Cars;
			Garage->GetVehicles(Cars);
			for (const APawn* Car : Cars)
			{
				const IBCVehicleInterface* Seen = Cast<IBCVehicleInterface>(Car);
				if (!Seen || FVector::Dist2D(Car->GetActorLocation(), Hud.Place) > 12000.0)
				{
					continue;
				}
				FBCVehicleReadout What;
				Seen->GetReadout(What);
				if (What.Model == TEXT("packard") && Tell(TEXT("gv_car"), TEXT("The big Packard is faster than your Ford. Steal it.")))
				{
					return true;
				}
			}
		}
	}
	const IBCWalletInterface* Wallet = IBCWalletInterface::Get(GetLocalState());
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World);
	static const TArray<FBCItemStack> Nothing;
	for (const FBCItemStack& Stack : Wallet && Economy ? Wallet->GetItems() : Nothing)
	{
		FBCItemInfo What;
		if (Economy->GetItemInfo(Stack.Item, What) && What.Kind == EBCItemKind::Valuable && Tell(TEXT("gv_sell"), TEXT("Sell stolen things to Tully Banks in West Dallas.")))
		{
			Flag(TEXT("west_dallas_scrap"));
			return true;
		}
	}
	// No word of the bed: it stands in West Dallas, and nothing here needs it (docs/unreal/INTUITIVE.md, 125).
	return false;
}

bool UBCUISubsystem::IsWithinSenses(const AActor* Friend, double Earshot) const
{
	const APlayerController* Controller = GetController();
	const APawn* Me = GetPerson();
	const UWorld* World = GetPlayWorld();
	if (!Friend || !Controller || !World || Friend == Me)
	{
		return false;
	}
	const FVector There = Friend->GetActorLocation();
	if (FVector::Dist(There, Hud.Place) < Earshot)
	{
		return true;
	}
	FVector Eye;
	FRotator View;
	Controller->GetPlayerViewPoint(Eye, View);
	const FVector Way = There - Eye;
	if (Way.Size() > 15000.0 || FVector::DotProduct(Way.GetSafeNormal(), View.Vector()) < 0.55)
	{
		return false;
	}
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCHelpMark), false, Me);
	Query.AddIgnoredActor(Friend);
	return !World->LineTraceTestByChannel(Eye, There + FVector(0.0, 0.0, 30.0), ECC_Visibility, Query);
}

void UBCUISubsystem::OnCall(const FBCEvent& Event)
{
	const IBCCharacterInterface* Caller = Cast<IBCCharacterInterface>(Event.Instigator);
	if (!Caller || !Caller->IsPlayerSide() || !IsWithinSenses(Event.Instigator, 7000.0))
	{
		return;
	}
	const AActor* From = Event.Instigator;
	HelpMarks.RemoveAll([From](const FHelpMark& Mark) { return Mark.Actor.Get() == From; });
	FHelpMark& Mark = HelpMarks.AddDefaulted_GetRef();
	Mark.Actor = From;
	Mark.Position = Event.Position;
	Mark.Icon = TEXT("i_down");
	Mark.Label = TEXT("Here!");
	Mark.Until = GetPlayWorld()->GetTimeSeconds() + 4.0;
}

void UBCUISubsystem::OnPoint(const FBCEvent& Event)
{
	// An arm is only of use to those who see it, or stand beside it.
	const IBCCharacterInterface* Friend = Cast<IBCCharacterInterface>(Event.Instigator);
	if (!Friend || !Friend->IsPlayerSide() || !IsWithinSenses(Event.Instigator, 1200.0))
	{
		return;
	}
	if (HelpMarks.Num() >= 6)
	{
		HelpMarks.RemoveAt(0);
	}
	FHelpMark& Mark = HelpMarks.AddDefaulted_GetRef();
	Mark.Actor = Event.Target;
	Mark.Position = Event.Position;
	Mark.Icon = TEXT("i_danger");
	Mark.Label = TEXT("There!");
	Mark.Until = GetPlayWorld()->GetTimeSeconds() + FMath::Clamp(static_cast<double>(Event.Amount), 1.0, 6.0);
}
