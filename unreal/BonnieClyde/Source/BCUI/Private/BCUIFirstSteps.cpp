// What teaches the game: a line at the moment it is needed, once, and never to somebody who already does it. And the marks of friends who call for help.

#include "BCDataSubsystem.h"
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
	if (Hud.HintLife <= 0.f && SayWhereWorkIs())
	{
		return;
	}
	if (Hud.HintLife > 0.f && Hud.HintAge < 3.5f)
	{
		return;
	}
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

	// ---- what somebody does to you comes first
	const APlayerController* Controller = GetController();
	const APlayerState* Me = GetLocalState();
	const IBCLawInterface* Law = IBCLawInterface::Get(GetPlayWorld());
	const IBCLawPlayerInterface* File = Me ? IBCLawPlayerInterface::Get(Me) : nullptr;
	if (Law && Controller)
	{
		// Somebody walks to a telephone, and until they get there nobody else knows.
		for (const FBCLawCall& Call : Law->GetCalls())
		{
			if (Call.bPlayers && FVector::Dist(FVector(Call.Location), Hud.Place) < 8000.0 && Teach(TEXT("word_witness"), TEXT("Somebody saw what you did and is walking to a telephone to call the police. If they never get there, the police do not find out.")))
			{
				return;
			}
		}
	}
	for (const FBCCrewView& Friend : Hud.Crew)
	{
		if (!Friend.bLocal && Friend.Condition == EBCCondition::Down && FVector::Dist(Friend.Place, Hud.Place) < 3000.0 && Teach(TEXT("friend_down"), TEXT("Your friend is badly hurt. Go to them and hold {Interact} to help them up before their time runs out.")))
		{
			return;
		}
		if (!Friend.bLocal && Friend.Custody == EBCCustody::Held && Teach(TEXT("friend_held"), TEXT("The police have put handcuffs on your friend. You have about twenty seconds. Go to your friend and hold {Interact} to free them.")))
		{
			return;
		}
		if (!Friend.bLocal && Friend.Custody == EBCCustody::Jailed && Teach(TEXT("friend_jailed"), TEXT("Your friend is in jail. Go to the police station, where the way is marked. You can pay the fine at the desk, open the cell door, or park at the barred window with a rope and pull out the bars.")))
		{
			if (Friend.bHasPlace)
			{
				SetWaypoint(Friend.Place);
			}
			return;
		}
	}
	const bool bWanted = File && File->GetStars() >= 1.f;
	if (bWanted && Teach(TEXT("word_wanted"), TEXT("The police are looking for you where they last saw you. Get out of sight and change your car, because they know the old one.")))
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
		if (Teach(TEXT("word_travels"), TEXT("The police here have stopped looking for you. But the news spreads by telephone, newspaper and talk, so people in the next town may already know what you did.")))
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

	// ---- what one can do
	if (Hud.bDriving)
	{
		if (First.AtWheel > 2.5f && Hud.Car.Speed < 60.f && Teach(TEXT("drive"), bGamepad ? TEXT("{Throttle} drives forward, {Brake} brakes and drives back, {Steer} steers. {ExitVehicle} gets out.") : TEXT("{Throttle} drives forward, {Brake} brakes and drives back, {Steer.Left} and {Steer.Right} steer. {ExitVehicle} gets out.")))
		{
			return;
		}
		if (First.AtWheel > 25.f)
		{
			const bool bOtherCar = Hud.Heat >= 1.f && Hud.Crew.ContainsByPredicate([this](const FBCCrewView& Friend) { return !Friend.bLocal && Friend.bInCar && Friend.bHasPlace && FVector::Dist(Friend.Place, Hud.Place) > 600.0 && FVector::Dist(Friend.Place, Hud.Place) < 60000.0; });
			if (bOtherCar && Teach(TEXT("two_chased"), TEXT("With two cars you can split up: then the police have to split up too. {Horn} draws the ones who see you away from your friends.")))
			{
				return;
			}
			if (Hud.Crew.Num() > 1 && Teach(TEXT("drive_friends"), TEXT("Somebody who sits beside you can shoot, put a bandage on you and mark the way for you on the map. Wait until your friends are in the car before you drive off.")))
			{
				return;
			}
			Teach(TEXT("drive_more"), TEXT("{Handbrake} pulls the handbrake for sharp bends. Hold {LookBack} to look behind you."));
		}
		return;
	}
	if (Hud.bInCar)
	{
		const APawn* Rider = GetPerson();
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Rider);
		if (Body && Body->GetSeat().Pose == EBCSeatPose::Stand && Teach(TEXT("ride_board"), TEXT("You are standing on the running board. You can shoot to your side of the car. In a wild bend you can fall off. When a seat is free, {ChangeSeat} takes you inside.")))
		{
			return;
		}
		// Beside the driver there is plenty to do, and nobody finds it out alone.
		if (Teach(TEXT("ride"), TEXT("You can shoot out of the window: {Aim} aims and {Fire} shoots. {ChangeSeat} changes your seat, so that you can shoot to the other side.")))
		{
			return;
		}
		if (Teach(TEXT("ride_map"), TEXT("You can show the driver the way. Open the map with {Map} and set a flag. The driver sees the flag and the road to it.")))
		{
			return;
		}
		if (Hud.Crew.Num() > 1 && Teach(TEXT("calls"), bGamepad ? TEXT("Hold {WeaponWheel} and press {SwitchCharacter} to say something to your friends, for example \"Turn left\" or \"Stop the car\".")
			: TEXT("Hold {Ping} to say something to your friends, for example \"Turn left\" or \"Stop the car\". Press it for a moment to point at something.")))
		{
			return;
		}
		Teach(TEXT("ride_care"), TEXT("If somebody in the car is hurt, {Handbrake} puts a bandage on them. If the driver is shot, {ChangeSeat} gives you the wheel."));
		return;
	}
	if (First.Still > 4.f && Teach(TEXT("walk"), bGamepad ? TEXT("Walk with {Move} and look around with {Look}. Hold {Sprint} to run.") : TEXT("Walk with {Move.Forward} {Move.Left} {Move.Back} {Move.Right} and look around with the mouse. Hold {Sprint} to run.")))
	{
		return;
	}
	if (First.AtPrompt > 3.f && Hud.Prompts[0].InputAction == BCInput::Interact && Teach(TEXT("use"), TEXT("Press {Interact} to do what is written beside it. Where it says hold, keep the key pressed.")))
	{
		return;
	}
	if (First.AtPrompt > 0.8f && Hud.Prompts[0].bCrime && Teach(TEXT("crime"), TEXT("Where it says crime, it is against the law. The police only come if somebody sees you and tells them.")))
	{
		return;
	}
	if (First.Free > 30.f && Teach(TEXT("free"), TEXT("You can do what you like now. Go into shops, talk to people, take a car or rob a till. {Journal} shows the jobs you have begun.")))
	{
		return;
	}
	if (First.Free > 75.f && SayWhenStoryGoesOn())
	{
		return;
	}
	if (Hud.bObjective && Hud.ObjectiveShown <= 0.f && First.Still > 6.f && Teach(TEXT("map"), TEXT("The orange mark shows where you have to go. {Map} opens the map.")))
	{
		return;
	}
	const int32 Players = Hud.Crew.Num();
	if (Players > 1 && First.Played > 40.f && Teach(TEXT("calls"), bGamepad ? TEXT("Hold {WeaponWheel} and press {SwitchCharacter} to say something to your friends, for example \"Come to me\" or \"I need help\".")
		: TEXT("Hold {Ping} to say something to your friends, for example \"Come to me\" or \"I need help\". Press it for a moment to point at something.")))
	{
		return;
	}
	if (Players > 1 && Hud.bObjective && Hud.Heat < 0.05f)
	{
		if (Teach(TEXT("pair"), TEXT("Only one of you has to go to the orange mark or do what is written there. The others can watch the street, wait at the wheel or keep a gun on the guard.")))
		{
			return;
		}
		if (Players > 2 && Teach(TEXT("many"), TEXT("You are more than two, so share the work: two go in, one waits at the wheel, and the others watch the street and call out when the police come.")))
		{
			return;
		}
		if (Players > 4 && Teach(TEXT("two_cars"), TEXT("Four people fit inside a car, and two more can stand outside on the running boards, where they can fall off. It is safer to take a second car.")))
		{
			return;
		}
	}
	for (const FBCCrewView& Friend : Hud.Crew)
	{
		if (!Friend.bLocal && !Friend.bAway && Friend.bHasPlace && Hud.Heat < 0.05f && FVector::Dist(Friend.Place, Hud.Place) > 60000.0 && Teach(TEXT("lost_friend"), TEXT("Your friend is far away. {Menu} opens the menu. Under \"Friends and game code\" you can go to your friend at once.")))
		{
			return;
		}
	}
	if (First.Free > 20.f && First.NextIdea <= 0.f && First.Lines >= 2 && SayWhatElse())
	{
		return;
	}
	if (!Hud.bHolstered && Teach(TEXT("gun"), TEXT("{Aim} aims, {Fire} shoots and {Holster} puts the gun away. Most people do what you want if you only aim at them.")))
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
	static const TCHAR* const Months[] = { TEXT("January"), TEXT("February"), TEXT("March"), TEXT("April"), TEXT("May"), TEXT("June"), TEXT("July"), TEXT("August"), TEXT("September"), TEXT("October"), TEXT("November"), TEXT("December") };
	const FDateTime Opens = FDateTime(1932, 3, 1) + FTimespan::FromDays(Day);
	PutHint(Id, FString::Printf(TEXT("The next important day is %d %s %d. Until then you can take jobs or do what you like. If you do not want to wait, go to bed in a hideout and choose to stay hidden until there is news."), Opens.GetDay(), Months[Opens.GetMonth() - 1], Opens.GetYear()), 11.f);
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
		FVector Flag;
		if (!GetWaypoint(Flag))
		{
			Point(Offer->Position);
		}
		// Whoever comes back to a saved game elsewhere needs no introduction to the bank.
		const UBCDataSubsystem* Data = UBCDataSubsystem::Get(World);
		const FBCLocation* Bank = Data ? Data->FindLocation(TEXT("grapevine_bank")) : nullptr;
		const bool bAtBank = Bank && FVector::Dist2D(Bank->Position, Hud.Place) < 12000.0;
		First.Lines = bAtBank ? 1 : 2;
		PutHint(TEXT("town_work"), bAtBank ? TEXT("Knuckles Doyle has a plan to rob the bank. He is waiting in front of the store in Grapevine. The way is marked.")
			: TEXT("Knuckles Doyle has a job for you. He is waiting in front of the store in Grapevine. The way is marked."), 9.f);
	}
	else
	{
		First.Lines = 2;
		if (Hud.bInCar)
		{
			return false;
		}
		PutHint(TEXT("town_car"), TEXT("The Ford at the curb is yours. Walk to its door and press {Interact} to get in. {Map} opens the map."), 8.f);
	}
	First.Rest = 12.f;
	return true;
}

bool UBCUISubsystem::SayWhatElse()
{
	const UWorld* World = GetPlayWorld();
	const UBCDataSubsystem* Data = BCTestMap::IsTownGame(World) && !GIsAutomationTesting ? UBCDataSubsystem::Get(World) : nullptr;
	const FBCLocation* Bank = Data ? Data->FindLocation(TEXT("grapevine_bank")) : nullptr;
	const IBCMissionsInterface* Work = IBCMissionsInterface::Get(World);
	if (!Bank || !Work || GetSetting(TEXT("hud.hints"), 1.f) < 0.5f)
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
	if (FVector::Dist2D(Bank->Position, Hud.Place) < 15000.0)
	{
		if (Tell(TEXT("gv_shops"), TEXT("Every shop on Main Street has a till with money in it. Go in, point your gun at the clerk with {Aim}, then hold {Interact} at the till. You can also just buy things.")))
		{
			return true;
		}
		if (Tell(TEXT("gv_marshal"), TEXT("Marshal Tom Ledbetter walks up and down Main Street all day and always stops at the same places. Before you rob anybody, look where he is. He spends the longest time at the cafe called Eat.")))
		{
			return true;
		}
		const bool bFriendHere = Hud.Crew.ContainsByPredicate([this](const FBCCrewView& Friend) { return !Friend.bLocal && Friend.bHasPlace && FVector::Dist(Friend.Place, Hud.Place) < 8000.0; });
		if (bFriendHere && Tell(TEXT("gv_two"), TEXT("Two people can rob a shop faster. One of you points a gun at the clerk while the other empties the till. The one at the door can close it, so that nobody comes in or runs out.")))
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
				if (What.Model == TEXT("packard") && Tell(TEXT("gv_car"), TEXT("The big Packard on Main Street is not yours, but it is faster than your Ford and worth a lot of money. Stealing it is a crime, so first make sure that nobody is looking.")))
				{
					return true;
				}
			}
		}
	}
	const IBCWalletInterface* Wallet = IBCWalletInterface::Get(GetLocalState());
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World);
	for (const FBCItemStack& Stack : Wallet && Economy ? Wallet->GetItems() : TArray<FBCItemStack>())
	{
		FBCItemInfo What;
		if (Economy->GetItemInfo(Stack.Item, What) && What.Kind == EBCItemKind::Valuable && Tell(TEXT("gv_sell"), TEXT("You have things that you can sell. Tully Banks at the scrap yard in West Dallas buys stolen goods and cars. {Map} shows where it is.")))
		{
			Flag(TEXT("west_dallas_scrap"));
			return true;
		}
	}
	// One job after the other, the big one first. Said once in each game, also to those who know all the rest.
	const FName Big = BCTestMap::GetSliceMission(World);
	if (First.Free > 60.f || Work->IsMissionDone(Big))
	{
		for (const FBCUIMarker& Job : Hud.Markers)
		{
			if (Job.Kind != TEXT("mission_side") || Job.Id == Big || Job.Label.IsEmpty() || First.Jobs.Contains(Job.Id))
			{
				continue;
			}
			First.Jobs.Add(Job.Id);
			FVector Already;
			if (!GetWaypoint(Already))
			{
				Point(Job.Position);
			}
			PutHint(TEXT("gv_next"), FString::Printf(TEXT("Somebody in Dallas has another job for you. It is called \"%s\". {Map} shows where to go."), *Job.Label), 9.f);
			First.NextIdea = 90.f;
			return true;
		}
	}
	return First.Free > 90.f && Tell(TEXT("gv_home"), TEXT("The back room of the Barrow filling station in West Dallas belongs to you. You can sleep there, change your clothes and leave your money."));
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
