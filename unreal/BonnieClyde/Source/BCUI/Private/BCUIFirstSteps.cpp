// What teaches the game: a line at the moment it is needed, once, and never to somebody who already does it. And the marks of friends who call for help.

#include "BCInputSubsystem.h"
#include "BCUISubsystem.h"
#include "CollisionQueryParams.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCLawInterface.h"

void UBCUISubsystem::TeachFirstSteps(float DeltaTime)
{
	First.Rest -= DeltaTime;
	if (!Hud.bPlaying || Hud.bHidden || bChoice || !Pages.IsEmpty() || Hud.Condition != EBCCondition::Able)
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
	if (First.Rest > 0.f)
	{
		return;
	}
	// One at a time. ShowHint keeps those that have been seen.
	const auto Teach = [this](const TCHAR* Id, const TCHAR* Text)
	{
		const FString Before = Hud.Hint;
		const float Age = Hud.HintAge;
		ShowHint(Id, Text, 7.f, false);
		const bool bShown = Hud.Hint != Before || Hud.HintAge < Age;
		First.Rest = bShown ? 9.f : First.Rest;
		return bShown;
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
			if (FVector::Dist(FVector(Call.Location), Hud.Place) < 8000.0 && Teach(TEXT("word_witness"), TEXT("Somebody saw that and is walking to a telephone. Until they get there, nobody else knows.")))
			{
				return;
			}
		}
	}
	const bool bWanted = File && File->GetStars() >= 1.f;
	if (bWanted && Teach(TEXT("word_wanted"), TEXT("They look for you where they last saw you. Get out of sight, and not in the same car.")))
	{
		First.bWasWanted = true;
		return;
	}
	if (First.bWasWanted && !bWanted)
	{
		First.bWasWanted = false;
		if (Teach(TEXT("word_travels"), TEXT("Over, here. The story of it travels: by wire, by paper, by mouth. The next town may have heard.")))
		{
			return;
		}
	}
	First.bWasWanted |= bWanted;

	// ---- what one can do
	if (Hud.bDriving)
	{
		if (First.AtWheel > 2.5f && Hud.Car.Speed < 60.f && Teach(TEXT("drive"), bGamepad ? TEXT("{Throttle} goes, {Brake} stops, {Steer} steers. {ExitVehicle} gets out.") : TEXT("{Throttle} goes, {Brake} stops, {Steer.Left} {Steer.Right} steer. {ExitVehicle} gets out.")))
		{
			return;
		}
		if (First.AtWheel > 25.f)
		{
			Teach(TEXT("drive_more"), TEXT("{Handbrake} pulls the brake for a tight bend. {LookBack} looks behind you."));
		}
		return;
	}
	if (First.Still > 4.f && Teach(TEXT("walk"), bGamepad ? TEXT("{Move} walks, {Look} looks around.") : TEXT("{Move.Forward} {Move.Left} {Move.Back} {Move.Right} walk. The mouse looks around.")))
	{
		return;
	}
	if (First.AtPrompt > 3.f && Hud.Prompts[0].InputAction == BCInput::Interact && Teach(TEXT("use"), TEXT("Hold {Interact} for what stands there.")))
	{
		return;
	}
	if (Hud.bObjective && Hud.ObjectiveShown <= 0.f && First.Still > 6.f && Teach(TEXT("map"), TEXT("The mark shows the way. {Map} opens the map.")))
	{
		return;
	}
	if (!Hud.bHolstered && Teach(TEXT("gun"), TEXT("{Aim} aims, {Fire} shoots, {Holster} puts it away. Pointing it is often enough.")))
	{
		return;
	}
	for (const FBCCrewView& Friend : Hud.Crew)
	{
		if (!Friend.bLocal && Friend.Condition == EBCCondition::Down && FVector::Dist(Friend.Place, Hud.Place) < 3000.0 && Teach(TEXT("friend_down"), TEXT("Kneel beside them and hold {Interact}. They have not got long.")))
		{
			return;
		}
	}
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
