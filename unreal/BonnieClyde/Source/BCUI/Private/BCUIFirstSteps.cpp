// What teaches the game: a line at the moment it is needed, once, and never to somebody who already does it. And the marks of friends who call for help.

#include "BCDataSubsystem.h"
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
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCMissionsInterface.h"

void UBCUISubsystem::TeachFirstSteps(float DeltaTime)
{
	First.Rest -= DeltaTime;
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
	if (First.Rest > 0.f || Hud.HintLife > 0.f)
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
	const bool bWanted = File && File->GetStars() >= 1.f;
	if (bWanted && Teach(TEXT("word_wanted"), TEXT("The police are looking for you where they last saw you. Get out of sight and change your car, because they know the old one.")))
	{
		First.bWasWanted = true;
		return;
	}
	First.bWasWanted |= bWanted;
	if (IsBusy())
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
			Teach(TEXT("drive_more"), TEXT("{Handbrake} pulls the handbrake for sharp bends. Hold {LookBack} to look behind you."));
		}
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
	if (Hud.bObjective && Hud.ObjectiveShown <= 0.f && First.Still > 6.f && Teach(TEXT("map"), TEXT("The orange mark shows where you have to go. {Map} opens the map.")))
	{
		return;
	}
	if (!Hud.bHolstered && Teach(TEXT("gun"), TEXT("{Aim} aims, {Fire} shoots and {Holster} puts the gun away. Most people do what you want if you only aim at them.")))
	{
		return;
	}
	for (const FBCCrewView& Friend : Hud.Crew)
	{
		if (!Friend.bLocal && Friend.Condition == EBCCondition::Down && FVector::Dist(Friend.Place, Hud.Place) < 3000.0 && Teach(TEXT("friend_down"), TEXT("Your friend is badly hurt. Go to them and hold {Interact} to help them up before their time runs out.")))
		{
			return;
		}
	}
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
			// Not known here yet, or done long ago.
			return false;
		}
		FVector Flag;
		if (!GetWaypoint(Flag))
		{
			SetWaypoint(Offer->Position);
		}
		// Whoever comes back to a saved game elsewhere needs no introduction to the bank.
		const UBCDataSubsystem* Data = UBCDataSubsystem::Get(World);
		const FBCLocation* Bank = Data ? Data->FindLocation(TEXT("grapevine_bank")) : nullptr;
		const bool bAtBank = Bank && FVector::Dist2D(Bank->Position, Hud.Place) < 12000.0;
		First.Lines = bAtBank ? 1 : 2;
		PutHint(TEXT("town_work"), bAtBank ? TEXT("Knuckles Doyle has a plan to rob the bank. Drive to the Trinity Boxing Gym in Dallas and talk to him. The way is marked.")
			: TEXT("Knuckles Doyle has a job for you. Drive to the Trinity Boxing Gym in Dallas and talk to him. The way is marked."), 9.f);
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
