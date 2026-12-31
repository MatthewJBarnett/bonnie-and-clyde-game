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
	const bool bAimStays = !bGamepad && FMath::RoundToInt32(GetSetting(TEXT("input.play"), 0.f)) == 1;
	if (bGun && (Hud.HintLife <= 0.f || Hud.HintAge >= 1.5f) && Teach(TEXT("gun"), bAimStays ? TEXT("Press {Aim} to start aiming, then {Fire} to shoot. Press {Aim} again to stop aiming. {Reload} reloads and {Weapon1} puts the gun away or takes it out.")
		: TEXT("Hold {Aim} to aim and press {Fire} to shoot. {Reload} reloads and {Weapon1} puts the gun away or takes it out.")))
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
	if (Law && Controller)
	{
		// Somebody walks to a telephone, and until they get there nobody else knows.
		for (const FBCLawCall& Call : Law->GetCalls())
		{
			if (Call.bPlayers && FVector::Dist(FVector(Call.Location), Hud.Place) < 8000.0 && Teach(TEXT("word_witness"), TEXT("Somebody saw what you did and is on the way to a telephone to call the police. If they never get there, the police won't find out.")))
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
		if (!Friend.bLocal && Friend.Custody == EBCCustody::Held && Teach(TEXT("friend_held"), TEXT("The police have handcuffed your friend. You have about twenty seconds. Go to your friend and hold {Interact} to free them.")))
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
	if (bWanted && Teach(TEXT("word_wanted"), TEXT("The police are looking for you where they last saw you. Get out of sight and switch cars, because they know the old one.")))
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

	if (!bWanted && First.Played > 100.f && Teach(TEXT("tell_us"), TEXT("Something wrong, or something that bothers you? Press {TellUs} and tell us in a few words. It stays on this computer.")))
	{
		return;
	}
	if (!bGamepad && !Hud.bHolstered && FMath::RoundToInt32(GetSetting(TEXT("input.play"), 0.f)) == 1 && UBCUISettings::Get()->WasHintSeen(TEXT("gun"))
		&& Teach(TEXT("trackpad"), TEXT("{Aim} starts and stops aiming, and running stops it too. While you aim, {Fire} shoots. A click also shoots, and the arrow keys also look around.")))
	{
		return;
	}

	// ---- what one can do
	if (Hud.bDriving)
	{
		if (First.AtWheel > 2.5f && Hud.Car.Speed < 60.f && Teach(TEXT("drive"), bGamepad ? TEXT("{Throttle} drives forward, {Brake} brakes and backs up, {Steer} steers. {ExitVehicle} gets out.") : TEXT("{Throttle} drives forward, {Brake} brakes and backs up, {Steer.Left} and {Steer.Right} steer. {ExitVehicle} gets out.")))
		{
			return;
		}
		if (First.AtWheel > 25.f)
		{
			const bool bOtherCar = Hud.Heat >= 1.f && Hud.Crew.ContainsByPredicate([this](const FBCCrewView& Friend) { return !Friend.bLocal && Friend.bInCar && Friend.bHasPlace && FVector::Dist(Friend.Place, Hud.Place) > 600.0 && FVector::Dist(Friend.Place, Hud.Place) < 60000.0; });
			if (bOtherCar && Teach(TEXT("two_chased"), TEXT("With two cars you can split up, and then the police have to split up too. {Horn} draws the ones who can see you away from your friends.")))
			{
				return;
			}
			if (Hud.Crew.Num() > 1 && Teach(TEXT("drive_friends"), TEXT("A passenger can shoot, bandage you and mark the way on the map. Wait until your friends are in the car before you drive off.")))
			{
				return;
			}
			Teach(TEXT("drive_more"), TEXT("{Handbrake} pulls the handbrake for sharp turns. {Horn} is the horn while you don't hold a gun."));
		}
		return;
	}
	if (Hud.bInCar)
	{
		const APawn* Rider = GetPerson();
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Rider);
		if (Body && Body->GetSeat().Pose == EBCSeatPose::Stand && Teach(TEXT("ride_board"), TEXT("You are standing on the running board. You can shoot from your side of the car. You can fall off in a sharp turn. When a seat is free, {ChangeSeat} takes you inside.")))
		{
			return;
		}
		// Beside the driver there is plenty to do, and nobody finds it out alone.
		if (Teach(TEXT("ride"), TEXT("You can shoot out of the window: {Aim} aims and {Fire} shoots. {ChangeSeat} switches seats so you can shoot from the other side.")))
		{
			return;
		}
		if (Teach(TEXT("ride_map"), TEXT("You can show the driver where to go. Open the map with {Map} and set a flag. The driver will see the flag and the road to it.")))
		{
			return;
		}
		if (Hud.Crew.Num() > 1 && HasKey(bGamepad ? BCInput::SwitchCharacter : BCInput::Ping) && Teach(TEXT("calls"), bGamepad ? TEXT("Hold {WeaponWheel} and press {SwitchCharacter} to say something to your friends, for example \"Turn left\" or \"Stop the car\".")
			: TEXT("Hold {Ping} to say something to your friends, for example \"Turn left\" or \"Stop the car\". Tap it to point at something.")))
		{
			return;
		}
		Teach(TEXT("ride_care"), TEXT("If somebody in the car is hurt, {Handbrake} puts a bandage on them. If the driver is shot, {ChangeSeat} gives you the wheel."));
		return;
	}
	if (First.Still > 4.f && Teach(TEXT("walk"), bGamepad ? TEXT("Walk with {Move} and look around with {Look}. Hold {Sprint} to run.") : bAimStays ? TEXT("Walk with {Move.Forward} {Move.Left} {Move.Back} {Move.Right} and look around with the trackpad or the arrow keys. Hold {Sprint} to run.")
		: TEXT("Walk with {Move.Forward} {Move.Left} {Move.Back} {Move.Right} and look around with the mouse. Hold {Sprint} to run.")))
	{
		return;
	}
	if (First.AtPrompt > 3.f && Hud.Prompts[0].InputAction == BCInput::Interact && Teach(TEXT("use"), TEXT("Press {Interact} to do what is written beside it. If it says hold, keep the key down.")))
	{
		return;
	}
	if (First.AtPrompt > 0.8f && Hud.Prompts[0].bCrime && Teach(TEXT("crime"), TEXT("If it says crime, it's against the law. The police only come if somebody sees you and tells them.")))
	{
		return;
	}
	if (First.Free > 30.f && Teach(TEXT("free"), TEXT("You can do whatever you want now. Go into stores, talk to people, take a car or rob a cash register. {Journal} shows the jobs you've started.")))
	{
		return;
	}
	if (First.Free > 75.f && SayWhenStoryGoesOn())
	{
		return;
	}
	if (Hud.bObjective && Hud.ObjectiveShown <= 0.f && First.Still > 6.f && Teach(TEXT("map"), TEXT("The orange mark shows where you need to go. {Map} opens the map.")))
	{
		return;
	}
	const int32 Players = Hud.Crew.Num();
	if (Players > 1 && First.Played > 40.f && HasKey(bGamepad ? BCInput::SwitchCharacter : BCInput::Ping) && Teach(TEXT("calls"), bGamepad ? TEXT("Hold {WeaponWheel} and press {SwitchCharacter} to say something to your friends, for example \"Come to me\" or \"I need help\".")
		: TEXT("Hold {Ping} to say something to your friends, for example \"Come to me\" or \"I need help\". Tap it to point at something.")))
	{
		return;
	}
	if (Players > 1 && Hud.bObjective && Hud.Heat < 0.05f)
	{
		if (Teach(TEXT("pair"), TEXT("Only one of you has to go to the orange mark or do what is written there. The others can watch the street, wait at the wheel or keep a gun on the guard.")))
		{
			return;
		}
		if (Players > 2 && Teach(TEXT("many"), TEXT("There are more than two of you, so split up the work: two go in, one waits at the wheel, and the others watch the street and call out when the police come.")))
		{
			return;
		}
		if (Players > 4 && Teach(TEXT("two_cars"), TEXT("Four people fit inside a car, and two more can stand outside on the running boards, where they can fall off. It's safer to take a second car.")))
		{
			return;
		}
	}
	for (const FBCCrewView& Friend : Hud.Crew)
	{
		if (!Friend.bLocal && !Friend.bAway && Friend.bHasPlace && Hud.Heat < 0.05f && FVector::Dist(Friend.Place, Hud.Place) > 60000.0 && Teach(TEXT("lost_friend"), TEXT("Your friend is far away. {Menu} opens the menu. Under \"Friends and game code\" you can go to your friend right away.")))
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
		PutHint(TEXT("town_work"), bAtBank ? TEXT("Knuckles Doyle has a plan to rob the bank. He's waiting in front of the store in Grapevine. The way there is marked.")
			: TEXT("Knuckles Doyle has a job for you. He's waiting in front of the store in Grapevine. The way there is marked."), 9.f);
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
		if (Tell(TEXT("gv_shops"), TEXT("Every store on Main Street has a cash register with money in it. Go in, point your gun at the clerk with {Aim}, then hold {Interact} at the register. You can also just buy things.")))
		{
			return true;
		}
		if (Tell(TEXT("gv_marshal"), TEXT("Marshal Tom Ledbetter walks up and down Main Street all day and always stops at the same places. Before you rob anybody, check where he is. He spends the most time at the cafe called Eat.")))
		{
			return true;
		}
		const bool bFriendHere = Hud.Crew.ContainsByPredicate([this](const FBCCrewView& Friend) { return !Friend.bLocal && Friend.bHasPlace && FVector::Dist(Friend.Place, Hud.Place) < 8000.0; });
		if (bFriendHere && Tell(TEXT("gv_two"), TEXT("Two people can rob a store faster. One of you points a gun at the clerk while the other empties the register. Whoever is at the door can close it so nobody comes in or runs out.")))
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
				if (What.Model == TEXT("packard") && Tell(TEXT("gv_car"), TEXT("The big Packard on Main Street isn't yours, but it's faster than your Ford and worth a lot of money. Stealing it is a crime, so make sure nobody is looking first.")))
				{
					return true;
				}
			}
		}
	}
	// Until the bank is done nothing sends anybody to Dallas (docs/unreal/PLAYTEST.md): the goal is Main Street and its bank.
	const FName Big = BCTestMap::GetSliceMission(World);
	if (!Work->IsMissionDone(Big))
	{
		return false;
	}
	const IBCWalletInterface* Wallet = IBCWalletInterface::Get(GetLocalState());
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(World);
	static const TArray<FBCItemStack> Nothing;
	for (const FBCItemStack& Stack : Wallet && Economy ? Wallet->GetItems() : Nothing)
	{
		FBCItemInfo What;
		if (Economy->GetItemInfo(Stack.Item, What) && What.Kind == EBCItemKind::Valuable && Tell(TEXT("gv_sell"), TEXT("You have things you can sell. Tully Banks at the scrap yard in West Dallas buys stolen goods and cars. {Map} shows where it is.")))
		{
			Flag(TEXT("west_dallas_scrap"));
			return true;
		}
	}
	// One job after the other. Said once in each game, also to those who know all the rest.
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
		PutHint(TEXT("gv_next"), FString::Printf(TEXT("Somebody in Dallas has another job for you. It's called \"%s\". {Map} shows where to go."), *Job.Label), 9.f);
		First.NextIdea = 90.f;
		return true;
	}
	return First.Free > 90.f && Tell(TEXT("gv_home"), TEXT("The back room of the Barrow filling station in West Dallas belongs to you. You can sleep there, change clothes and stash your money."));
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
