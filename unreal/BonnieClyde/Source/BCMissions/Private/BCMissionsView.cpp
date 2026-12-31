// What this machine shows and hears of missions. Everything is read from replicated state, so somebody who has just joined sees the same.

#include "BCDataSubsystem.h"
#include "BCDates.h"
#include "BCMissionsComponent.h"

#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCTestMap.h"
#include "BCInputSubsystem.h"
#include "BCMissionCrew.h"
#include "BCMissionPlayerComponent.h"
#include "BCMissionProp.h"
#include "BCMissionRun.h"
#include "BCMissionSettings.h"
#include "BCMissionWorld.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCOnlineInterface.h"

namespace
{
	const FName ActionUse = TEXT("mission.use");
	const FName ActionOffer = TEXT("mission.offer");

	FString Dollars(int64 Cents)
	{
		const TCHAR* Sign = Cents < 0 ? TEXT("-") : TEXT("");
		const int64 Value = FMath::Abs(Cents);
		return Value % 100 == 0 ? FString::Printf(TEXT("%s$%lld"), Sign, Value / 100) : FString::Printf(TEXT("%s$%lld.%02lld"), Sign, Value / 100, Value % 100);
	}

	FString ClockText(float Seconds)
	{
		const int32 Whole = FMath::Max(0, FMath::RoundToInt32(Seconds));
		return FString::Printf(TEXT("%d:%02d"), Whole / 60, Whole % 60);
	}

	FName MarkerIcon(EBCMarkerKind Kind)
	{
		switch (Kind)
		{
		case EBCMarkerKind::Person: return TEXT("person");
		case EBCMarkerKind::Vehicle: return TEXT("car");
		case EBCMarkerKind::Pickup: return TEXT("loot");
		case EBCMarkerKind::Danger: return TEXT("danger");
		default: return TEXT("objective");
		}
	}

	FString FirstSentence(const FString& Text)
	{
		const int32 End = Text.Find(TEXT(". "));
		return End == INDEX_NONE ? Text : Text.Left(End + 1);
	}

	APlayerState* StateOf(const APlayerController* Player)
	{
		return Player ? Player->PlayerState.Get() : nullptr;
	}
}

bool UBCMissionsComponent::IsPairPlaying() const
{
	TArray<FName> Party;
	if (const AGameStateBase* State = GetWorld()->GetGameState())
	{
		for (const APlayerState* Player : State->PlayerArray)
		{
			const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
			if (Member && !Member->IsInactive() && !Member->CastId.IsNone())
			{
				Party.AddUnique(Member->CastId);
			}
		}
	}
	if (Party.Num() == 1)
	{
		TArray<APawn*> Partners;
		BCMissionWorld::GetPartners(GetWorld(), Partners);
		for (const APawn* Partner : Partners)
		{
			const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Partner);
			if (Person && !Person->GetCastId().IsNone())
			{
				Party.AddUnique(Person->GetCastId());
			}
		}
	}
	return BCMissionCrew::IsPair(Party);
}

APlayerController* UBCMissionsComponent::GetLocalPlayer() const
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		return nullptr;
	}
	APlayerController* Player = GetWorld()->GetFirstPlayerController();
	return Player && Player->IsLocalController() ? Player : nullptr;
}

UBCMissionPlayerComponent* UBCMissionsComponent::GetPlayerComponent(const APlayerController* Player) const
{
	return UBCMissionPlayerComponent::Get(Player);
}

bool UBCMissionsComponent::IsLocalMember(const ABCMissionRun* Run) const
{
	const APlayerController* Player = GetLocalPlayer();
	return Player && Run && Run->IsMember(Player->PlayerState);
}

bool UBCMissionsComponent::GetMissionView(const APlayerState* Player, FBCMissionView& Out) const
{
	const ABCMissionRun* Run = FindRunOf(Player);
	const FBCMissionDef* Def = Run ? Run->GetDef() : nullptr;
	if (!Def)
	{
		return false;
	}
	const FBCStageDef* Stage = Run->GetStage();
	Out.Id = Def->Id;
	Out.Title = Run->Words(Def->Title);
	Out.StageType = Stage ? FBCStageDef::TypeName(Stage->Type) : NAME_None;
	// The stars around a word are for the instruments, which make it yellow.
	Out.Objective = ABCMissionRun::NoStars(Run->GetObjectiveText());
	Out.Music = Run->Music;
	Out.bStory = Def->bStory;
	Out.bEncounter = Def->bEncounter;
	Out.bInCutscene = Run->IsViewer(Player);
	return true;
}

// ---------------------------------------------------------------- news from the runs

void UBCMissionsComponent::OnRunPhase(ABCMissionRun* Run, bool bFirst)
{
	const FBCMissionDef* Def = Run->GetDef();
	const APlayerController* Player = GetLocalPlayer();
	if (!Def || !Player)
	{
		return;
	}
	UBCUIServiceBase* UI = UBCUIServiceBase::Get(Player);
	if (!IsLocalMember(Run))
	{
		return;
	}
	LocalOffer = NAME_None;
	if (UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(this))
	{
		TArray<FString> Lines;
		TArray<FName> Party;
		if (Run->Phase == EBCRunPhase::Over)
		{
			Audio->StopStory();
			Audio->PrepareStory(NAME_None, Lines, Party);
		}
		else
		{
			// All that may be said in this mission, and nothing of the others.
			const auto Take = [&Lines](const TArray<FBCLineDef>& Some)
			{
				for (const FBCLineDef& Line : Some)
				{
					Lines.Add(Line.Text);
					if (!Line.Any.IsEmpty())
					{
						Lines.Add(BCMissionCrew::DropNames(Line.Any));
					}
					for (const auto& Own : Line.Own)
					{
						Lines.Add(BCMissionCrew::DropNames(Own.Value));
					}
				}
			};
			Run->GetParty(Party);
			for (const FBCStageDef& Stage : Def->Stages)
			{
				Take(Stage.Say);
				Take(Stage.Lines);
				for (const FBCShotDef& Shot : Stage.Shots)
				{
					Take(Shot.Lines);
				}
			}
			Audio->PrepareStory(Def->Id, Lines, Party);
		}
	}
	switch (Run->Phase)
	{
	case EBCRunPhase::Playing:
		if (bFirst && !Def->bEncounter && Run->StageIndex <= 0)
		{
			Raise(TEXT("BC.Event.MissionFX.Sting"), TEXT("start"), 0.f, Run);
			if (UI && !BCTestMap::IsTownGame(GetWorld()))
			{
				UI->ShowTitleCard(Run->Words(Def->Title), Def->bStory ? DateOf(*Def) : FString(), Def->bStory ? 4.5f : 3.f);
			}
		}
		break;
	case EBCRunPhase::Failed:
		Raise(TEXT("BC.Event.MissionFX.Sting"), TEXT("failed"), 0.f, Run);
		break;
	case EBCRunPhase::Passed:
		if (!Def->bQuiet)
		{
			Raise(TEXT("BC.Event.MissionFX.Sting"), TEXT("passed"), 0.f, Run);
		}
		if (UI && !Def->bQuiet && !Def->bEncounter && !Def->bStory && !GIsAutomationTesting)
		{
			// Name and money, and the street goes on. A chapter still has its page. In the small game the money is at the top right, and nothing stands in the middle.
			if (!BCTestMap::IsTownGame(GetWorld()))
			{
				UI->ShowTitleCard(Run->Words(Def->Title), Run->Result.Cents != 0 ? Dollars(Run->Result.Cents) : FString(TEXT("Done")), 3.f);
			}
			SeenResults.Add(Run->Serial);
			if (UBCMissionPlayerComponent* Component = GetPlayerComponent(Player))
			{
				Component->ServerSkip(Run->Serial, 0);
			}
		}
		break;
	case EBCRunPhase::Over:
		if (UI)
		{
			UI->ClearSubtitles();
			if (Def->bEncounter && !Run->Result.Text.IsEmpty())
			{
				UI->ShowToast(Run->Result.Text, Run->Result.Medals > 0 || Run->Result.Cents >= 0 ? EBCUITone::Plain : EBCUITone::Bad);
			}
		}
		break;
	default:
		break;
	}
}

void UBCMissionsComponent::OnRunStage(ABCMissionRun* Run, bool bFirst)
{
	const FBCStageDef* Stage = Run->GetStage();
	const FBCMissionDef* Whole = Run->GetDef();
	if (UBCAudioServiceBase* Audio = !bFirst && Whole && !BCTestMap::IsTownGame(GetWorld()) && IsLocalMember(Run) && Whole->Stages.IsValidIndex(Run->StageIndex - 1) && Whole->Stages[Run->StageIndex - 1].Type == EBCStageType::Photograph ? UBCAudioServiceBase::Get(this) : nullptr)
	{
		// The picture is taken: the shutter and the flash powder. In the small game MulticastPicture has done it with the key.
		Audio->PlayFlat(TEXT("camera_press"));
	}
	if (!bFirst && Stage && IsLocalMember(Run) && !Stage->Objective.IsEmpty())
	{
		const FBCMissionDef* Def = Run->GetDef();
		if (Def && Def->Stages.IsValidIndex(Run->StageIndex - 1) && !Def->Stages[Run->StageIndex - 1].Objective.IsEmpty())
		{
			Raise(TEXT("BC.Event.MissionFX.Sting"), TEXT("reached"), 0.f, Run);
		}
		Raise(TEXT("BC.Event.MissionFX.Sting"), Stage->Type == EBCStageType::Choice ? TEXT("vote") : TEXT("stage"), 0.f, Run);
	}
}

void UBCMissionsComponent::OnRunSpeech(ABCMissionRun* Run)
{
	UBCUIServiceBase* UI = UBCUIServiceBase::Get(GetLocalPlayer());
	const FBCMissionSpeech& Speech = Run->Speech;
	if (Speech.Text.IsEmpty())
	{
		if (UI && Speech.Serial != 0)
		{
			UI->ClearSubtitles();
		}
		if (UBCAudioServiceBase* Audio = Speech.Serial != 0 ? UBCAudioServiceBase::Get(this) : nullptr)
		{
			Audio->StopStory();
		}
		return;
	}
	const float Left = Speech.Start + Speech.Duration - Run->GetServerTime();
	if (Left < 0.4f)
	{
		// Said before we came in.
		return;
	}
	if (UI)
	{
		UI->ShowSubtitle(Speech.Name, Speech.Text, FMath::Min(Left, Speech.Duration + 0.5f), Speech.Actor);
	}
	if (UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(this))
	{
		// With the words, so that a recording can be found; it also moves the mouth.
		FBCStoryLine Line;
		Line.Speaker = Speech.Actor;
		Line.SpeakerId = Speech.Speaker;
		Line.Text = Speech.Text;
		Line.bVoiced = Speech.bVoiced;
		Line.Seconds = Speech.Duration;
		Line.Into = Speech.Duration - Left;
		Audio->SpeakStory(Line);
	}
	else
	{
		Raise(TEXT("BC.Event.MissionFX.Line"), Speech.Speaker, Left, Speech.Actor, Speech.Actor ? Speech.Actor->GetActorLocation() : FVector::ZeroVector);
	}
}

// ---------------------------------------------------------------- prompts on people and cars

void UBCMissionsComponent::AddOptions(const FBCInteractTarget& Target, const APawn* By, TArray<FBCInteractOption>& Out) const
{
	const APlayerState* Player = Target.Actor ? BCMissionWorld::PlayerOf(By) : nullptr;
	if (!Player)
	{
		return;
	}
	for (const ABCMissionRun* Run : Runs)
	{
		const FBCMissionUse* Use = IsValid(Run) && Run->Phase == EBCRunPhase::Playing && Run->IsMember(Player) ? Run->FindUse(Target.Actor) : nullptr;
		if (Use)
		{
			FBCInteractOption Option;
			Option.Action = ActionUse;
			Option.Label = FText::FromString(Use->Label);
			Option.Hold = Use->Hold;
			Option.Range = Use->Range;
			Option.Payload = Run->Serial;
			Option.Clip = TEXT("use");
			Option.Order = -20;
			Out.Insert(Option, 0);
		}
	}
	const ABCMissionRun* Mine = FindRunOf(Player);
	const FBCMissionDef* MineDef = Mine ? Mine->GetDef() : nullptr;
	const FBCMissionOffer* Offer = Offers.FindByPredicate([&Target](const FBCMissionOffer& Item) { return Item.Giver && Item.Giver == Target.Actor; });
	const FBCMissionDef* Def = Offer && (!MineDef || MineDef->bEncounter) ? GetLibrary().Find(Offer->Id) : nullptr;
	if (Def)
	{
		FBCInteractOption Option;
		Option.Action = ActionOffer;
		Option.Label = FText::FromString(FString(TEXT("Talk")));
		Option.Refusal = FText::FromString(Offer->Refusal);
		Option.Range = 280.f;
		Option.Order = -15;
		Out.Insert(Option, 0);
	}
}

bool UBCMissionsComponent::RunAction(const FBCInteractTarget& Target, APawn* By, FName Action, int32 Payload, FText& OutMessage, bool& bOutWorked)
{
	bOutWorked = false;
	const APlayerState* Player = BCMissionWorld::PlayerOf(By);
	if (Action == ActionUse)
	{
		for (ABCMissionRun* Run : GetRuns())
		{
			if (Run->Serial == Payload && Run->IsMember(Player) && Run->FindUse(Target.Actor))
			{
				Run->HandleUse(Target.Actor, By);
				bOutWorked = true;
				return true;
			}
		}
		// A place, a thing to pick up or the task of a friend (ABCMissionProp) has the same action and answers itself.
		return false;
	}
	if (Action == ActionOffer)
	{
		const FBCMissionOffer* Offer = Offers.FindByPredicate([&Target](const FBCMissionOffer& Item) { return Item.Giver && Item.Giver == Target.Actor; });
		if (Offer && Player)
		{
			// They talk, and it begins. Whoever walks away while the first words are spoken has said no.
			bOutWorked = AcceptOffer(const_cast<APlayerState*>(Player), Offer->Id);
		}
		return true;
	}
	return false;
}

// ---------------------------------------------------------------- the interface

void UBCMissionsComponent::GetUIPrompts(const APlayerController* Player, TArray<FBCUIPrompt>& Out) const
{
	const APlayerState* State = StateOf(Player);
	const ABCMissionRun* Run = FindRunOf(State);
	const FBCStageDef* Stage = Run ? Run->GetStage() : nullptr;
	if (Stage && Stage->Type == EBCStageType::HoldUp && Run->Phase == EBCRunPhase::Playing && Run->Markers.Num() > 0 && !Run->IsListening())
	{
		const APawn* Person = BCMissionWorld::PersonOf(State);
		const FVector There = Run->Markers[0].Actor ? Run->Markers[0].Actor->GetActorLocation() : FVector(Run->Markers[0].Position);
		if (Person && FVector::Dist(Person->GetActorLocation(), There) < 1000.0)
		{
			FBCUIPrompt& Threat = Out.AddDefaulted_GetRef();
			Threat.InputAction = BCInput::Aim;
			// Without a mouse the key is tapped, and stays.
			const UBCUIServiceBase* Screen = UBCUIServiceBase::Get(Player);
			Threat.bHold = !Screen || Screen->GetSetting(TEXT("input.aim_toggle"), 0.f) < 0.5f || Screen->GetSetting(TEXT("input.mouse_now"), 0.f) > 0.5f;
			// The mark and the goal say at whom.
			Threat.Text = Run->Markers[0].Label.IsEmpty() ? FString(TEXT("Aim")) : TEXT("Aim at ") + Run->Markers[0].Label;
			Threat.Priority = 5;
		}
	}
	if (!Stage || Run->SkipSerial == 0)
	{
		return;
	}
	const bool bScene = Stage->Type == EBCStageType::Cutscene && Run->IsViewer(State);
	const bool bTalk = Run->IsListening();
	// In a car the key for "Go on" is the handbrake: nothing is promised there.
	if (bScene || (bTalk && !BCMissionWorld::VehicleOf(BCMissionWorld::PersonOf(State))))
	{
		FBCUIPrompt& Prompt = Out.AddDefaulted_GetRef();
		Prompt.InputAction = bScene ? BCInput::SkipScene : BCInput::Jump;
		Prompt.bHold = bScene;
		const bool bMine = Run->SkipVotes.Contains(State);
		Prompt.Text = bMine ? TEXT("Waiting for the others") : (bScene ? TEXT("Skip") : TEXT("Go on"));
		const int32 Voters = bScene ? Run->Scene.Viewers.Num() - Run->Scene.Away.Num() : Run->Members.Num();
		if (Voters > 1 && Run->SkipVotes.Num() > 0)
		{
			Prompt.Detail = FString::Printf(TEXT("%d of %d"), Run->SkipVotes.Num(), Voters / 2 + 1);
		}
		Prompt.bEnabled = !bMine;
		Prompt.Priority = -5;
	}
	if (Run->Members.Num() < 2)
	{
		return;
	}
	if (bTalk && !Run->IsInScene(State))
	{
		// Whoever has nothing to say need not stand still.
		FBCUIPrompt& Prompt = Out.AddDefaulted_GetRef();
		Prompt.Text = TEXT("You can walk around while they talk");
		Prompt.Priority = -6;
	}
}

FString UBCMissionsComponent::DateOf(const FBCMissionDef& Def) const
{
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	if (!State || Def.bQuiet || Def.bStory)
	{
		return Def.Date;
	}
	// Side jobs can be taken long after the month they were written for, and the small game begins on 29 May 1933. One card with another date, and nobody knows when this is:
	// so a job is dated on the day it is done. A chapter keeps the date of history.
	return BCDates::Text(BCDates::OfDay(State->GetDateDay()));
}

bool UBCMissionsComponent::GetUIObjective(const APlayerController* Player, FBCUIObjective& Out) const
{
	const APlayerState* State = StateOf(Player);
	const ABCMissionRun* Run = FindRunOf(State);
	const FBCMissionDef* Def = Run ? Run->GetDef() : nullptr;
	const FBCStageDef* Stage = Run ? Run->GetStage() : nullptr;
	if (!Def || !Stage || Run->Phase != EBCRunPhase::Playing)
	{
		return false;
	}
	const FString Text = Run->GetObjectiveText();
	if (Text.IsEmpty() || Run->IsViewer(State))
	{
		return false;
	}
	Out.Title = Run->Words(Def->Title);
	Out.Text = Text;
	Out.Count = Run->Count;
	Out.Needed = Run->Needed;
	Out.TimeLeft = Run->LeftBehind.IsNone() ? Run->GetTimeLeft() : FMath::Max(0.f, Run->BehindUntil - Run->GetServerTime());
	if (Run->Meter <= 200)
	{
		Out.Meter = Run->Meter / 200.f;
		Out.MeterLabel = Run->MeterLabel;
		Out.bMeterIsDanger = Run->MeterLabel == TEXT("Seen") || Run->MeterLabel == TEXT("Suspicion") || Run->MeterLabel == TEXT("Quiet: stand still") || Stage->FailIf.ContainsByPredicate([](const FBCFailDef& Condition) { return Condition.Kind == EBCFailKind::Fragile; });
	}
	if (Stage->bOptional)
	{
		Out.Extra.Add(TEXT("Optional"));
	}
	if (Run->bLate)
	{
		Out.Extra.Add(TEXT("You're late, but you can keep going."));
	}
	const IBCCombatantInterface* Arms = IBCCombatantInterface::Get(BCMissionWorld::PersonOf(State));
	if (Stage->Type == EBCStageType::Interact && !Stage->Key.IsNone() && Arms && !Arms->IsHolstered() && !Arms->GetEquipped().IsNone() && Arms->GetEquipped() != TEXT("fists") && Cast<IBCAIPerson>(Run->FindActor(Stage->Key)))
	{
		// Somebody is to be spoken to, and sees a gun.
		Out.Extra.Add(TEXT("Put your gun away first: {Weapon1}"));
	}
	// Tasks that no prompt explains. The interface puts the keys in.
	switch (Stage->Type)
	{
	case EBCStageType::Sneak:
		Out.Extra.Add(Stage->NoiseLoud > 0.f ? TEXT("Walk while it's loud. Stand still while it's quiet.") : Stage->bAmongPeople ? TEXT("They can see you, but if you don't rush, nobody will notice you.") : Stage->bInVehicle ? TEXT("Keep away from them.") : TEXT("Press {Crouch} to crouch. Stay out of sight."));
		break;
	default:
		break;
	}
	const ABCPlayerState* Me = Cast<ABCPlayerState>(State);
	if (Run->Members.Num() > 1 && !Run->Star.IsNone() && Me && Me->CastId == Run->Star)
	{
		Out.Extra.Add(TEXT("This part is yours"));
	}
	if (Stage->Type == EBCStageType::Minigame && Run->Members.Num() > 1)
	{
		const bool bSeats = Stage->Game == TEXT("poker") || Stage->Game == TEXT("dice") || Stage->Game == TEXT("sax");
		const bool bHelp = Stage->Game == TEXT("safecrack") || Stage->Game == TEXT("lockpick") || Stage->Game == TEXT("poem");
		if (bSeats || bHelp)
		{
			Out.Extra.Add(bSeats ? TEXT("There's room for you as well. Go up to them and press {Interact}.") : TEXT("One of you does it. Go up to them to help."));
		}
	}
	int32 Shown = 0;
	for (const FBCMissionFriendJob& Job : Run->FriendJobs)
	{
		if (Shown < 2 && Run->IsFriendJobFor(Job, State))
		{
			Out.Extra.Add(Job.bWatch && Job.There.Contains(State) ? FString(TEXT("You're keeping watch. Nobody can see you here.")) : TEXT("If you have time: ") + Job.Task);
			++Shown;
		}
	}
	const double Now = GetWorld()->GetTimeSeconds();
	if (Run->bHeld || Run->IsListening())
	{
		StuckSince = Now;
		return true;
	}
	// Something happened: another step, one more done, a bar that moves, or five metres nearer to the mark.
	const uint32 At = HashCombine(HashCombine(GetTypeHash(Run->Serial), GetTypeHash(Run->StageIndex)), HashCombine(GetTypeHash(Run->Count), GetTypeHash(Run->Meter)));
	const APawn* Person = BCMissionWorld::PersonOf(State);
	const double Near = Person && Run->Markers.Num() > 0 ? FVector::Dist2D(Person->GetActorLocation(), Run->Markers[0].Actor ? Run->Markers[0].Actor->GetActorLocation() : FVector(Run->Markers[0].Position)) : 0.0;
	if (At != StuckAt || Near < StuckNear - 500.0)
	{
		StuckAt = At;
		StuckSince = Now;
		StuckNear = Near;
	}
	// No second sentence: the mark and the line move once, and again after another half minute.
	const double Stuck = Now - StuckSince;
	Out.bNudge = Stuck > 30.0 && FMath::Fmod(Stuck, 30.0) < 1.2;
	return true;
}

FBCUIJobCard UBCMissionsComponent::GetCard(const FBCMissionDef& Def) const
{
	FBCUIJobCard Card;
	const bool bPair = IsPairPlaying();
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	Card.Title = Def.Words(Def.Title, bPair);
	Card.bStory = IsMainWork(Def);
	Card.About = FirstSentence(Def.Words(Def.Blurb, bPair));
	Card.Giver = Def.GiverName;
	if (Def.bHasGiver)
	{
		const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
		const FBCLocation* Place = Data && Def.GiverAt.Kind == FBCPlaceDef::EKind::Location ? Data->FindLocation(Def.GiverAt.Id) : nullptr;
		Card.Where = Def.GiverAt.Id == TEXT("grapevine_store") ? FString(TEXT("in front of the store in Main Street")) : Place ? TEXT("at the ") + Place->Name
			: Def.GiverAt.Ref == TEXT("grapevine_main_street_008") ? FString(TEXT("behind the newspaper in Main Street"))
			: Def.GiverAt.Kind == FBCPlaceDef::EKind::Point && BCTestMap::IsTownGame(GetWorld()) ? FString(TEXT("on the corner of Main Street and Dooley Street")) : FString();
		Card.How = FString::Printf(TEXT("Walk up to %s and press {Interact}."), *Def.GiverName);
	}
	else
	{
		Card.How = TEXT("Go to the mark.");
	}
	Card.Length = Def.Minutes > 0 ? FString::Printf(TEXT("about %d minutes"), Def.Minutes) : FString();
	Card.Pay = !Def.Pays.IsEmpty() ? Def.Pays : Def.Rewards.Money > 0.0 ? Dollars(FMath::RoundToInt64(Def.Rewards.Money * 100.0)) : FString();
	const FBCMissionOffer* Offer = Offers.FindByPredicate([&Def](const FBCMissionOffer& Item) { return Item.Id == Def.Id; });
	if (Offer && !Offer->Refusal.IsEmpty())
	{
		Card.WhyNot = Offer->Refusal;
	}
	else if (!Offer && BCTestMap::IsTownGame(GetWorld()) && !Card.bStory && !IsMissionDone(BCTestMap::GetSliceMission(GetWorld())))
	{
		Card.WhyNot = TEXT("Finish the bank job first.");
	}
	else if (State && Def.AfterDay > State->GetDateDay())
	{
		Card.WhyNot = FString::Printf(TEXT("Not before %s."), *BCDates::Text(BCDates::OfDay(Def.AfterDay)));
	}
	else if (!IsMissionHour(Def))
	{
		Card.WhyNot = FString::Printf(TEXT("Not at this hour. Come around %s, or say yes and wait there until then."), *BCMissionWorld::HourText(Def.Setup.Hour));
	}
	return Card;
}

void UBCMissionsComponent::GetUIMarkers(const APlayerController* Player, TArray<FBCUIMarker>& Out) const
{
	const APlayerState* State = StateOf(Player);
	const ABCMissionRun* Run = FindRunOf(State);
	const FBCMissionDef* MineDef = Run ? Run->GetDef() : nullptr;
	if (Run && Run->Phase == EBCRunPhase::Playing)
	{
		for (int32 Index = 0; Index < Run->Markers.Num(); ++Index)
		{
			const FBCMissionMarker& Marker = Run->Markers[Index];
			FBCUIMarker& Item = Out.AddDefaulted_GetRef();
			Item.Id = FName(*FString::Printf(TEXT("run%d_%d_%d"), Run->Serial, Run->StageIndex, Index));
			Item.Kind = MarkerIcon(Marker.Kind);
			Item.Position = Marker.Position;
			Item.Actor = Marker.Actor;
			Item.Radius = Marker.Radius > 14 ? Marker.Radius * 100.f : 0.f;
			Item.Label = Marker.Label;
			Item.bInWorld = true;
			Item.bEdge = Marker.Kind != EBCMarkerKind::Danger;
		}
	}
	if (Run && Run->Phase == EBCRunPhase::Playing && !Run->IsViewer(State))
	{
		int32 Shown = 0;
		for (int32 Index = 0; Index < Run->FriendJobs.Num(); ++Index)
		{
			const FBCMissionFriendJob& Job = Run->FriendJobs[Index];
			if (Shown >= 2 || !Run->IsFriendJobFor(Job, State))
			{
				continue;
			}
			++Shown;
			if (Job.Place.IsNearlyZero() || Job.There.Contains(State))
			{
				continue;
			}
			FBCUIMarker& Item = Out.AddDefaulted_GetRef();
			Item.Id = FName(*FString::Printf(TEXT("run%d_friend_%d"), Run->Serial, Index));
			Item.Kind = TEXT("person");
			Item.Position = Job.Place;
			Item.Label = Job.bWatch ? TEXT("Keep watch") : TEXT("If you have time");
			Item.bInWorld = true;
		}
	}
	if (MineDef && !MineDef->bEncounter)
	{
		return;
	}
	// The one that was chosen. In the small game always one: the chosen one, else the nearest.
	FName Lead = Offers.ContainsByPredicate([this](const FBCMissionOffer& Offer) { return Offer.Id == Tracked; }) ? Tracked : FName();
	const APawn* Me = BCMissionWorld::PersonOf(State);
	const bool bNearest = Lead.IsNone() && Me && BCTestMap::IsTownGame(GetWorld());
	double Best = TNumericLimits<double>::Max();
	for (const FBCMissionOffer& Offer : Offers)
	{
		const double Far = bNearest ? FVector::Dist2D(Me->GetActorLocation(), Offer.Position) : Best;
		if (Far < Best)
		{
			Best = Far;
			Lead = Offer.Id;
		}
	}
	for (const FBCMissionOffer& Offer : Offers)
	{
		const FBCMissionDef* Def = GetLibrary().Find(Offer.Id);
		if (!Def)
		{
			continue;
		}
		FBCUIMarker& Item = Out.AddDefaulted_GetRef();
		Item.Id = Offer.Id;
		Item.Kind = IsMainWork(*Def) ? TEXT("mission_story") : TEXT("mission_side");
		Item.Position = Offer.Position;
		Item.Actor = Offer.Giver;
		Item.Label = Def->GiverName.IsEmpty() ? Def->Title : Def->GiverName;
		Item.bInWorld = Offer.Giver != nullptr || Def->bStory || Lead == Offer.Id;
		Item.bEdge = Def->bStory || Lead == Offer.Id;
		Item.Card = GetCard(*Def);
	}
}

FString UBCMissionsComponent::MedalText(const FBCMissionDef& Def, int32 Index) const
{
	const FBCMissionRecord* Record = FindRecord(Def.Id);
	return FString::Printf(TEXT("%s%s"), *Def.Medals[Index].Text, Record && (Record->Medals & (1 << Index)) ? TEXT(" (won)") : TEXT(""));
}

void UBCMissionsComponent::GetUIJournal(const APlayerController* Player, TArray<FBCUIJournalEntry>& Out) const
{
	const ABCMissionRun* Run = FindRunOf(StateOf(Player));
	for (const TSharedPtr<FBCMissionDef>& Def : GetLibrary().GetMissions())
	{
		if (Def->bQuiet)
		{
			continue;
		}
		const FBCMissionRecord* Record = FindRecord(Def->Id);
		const bool bActive = Run && Run->MissionId == Def->Id;
		const FBCMissionOffer* Offer = Offers.FindByPredicate([&Def](const FBCMissionOffer& Item) { return Item.Id == Def->Id; });
		const ABCGameState* Calendar = GetWorld()->GetGameState<ABCGameState>();
		const bool bTown = BCTestMap::IsTownGame(GetWorld());
		// The small game lists all of its few jobs from the beginning, with the reason why one cannot be had yet.
		const bool bLater = bTown && !Record && !bActive && !Offer && (BCTestMap::IsOfferedHere(GetWorld(), Def->Id) || IsMainWork(*Def));
		// Everything is ready for it but the date. Chapters always, other work a month ahead.
		const bool bEarly = !bTown && !Record && !bActive && Calendar && Def->AfterDay > Calendar->GetDateDay() && (Def->bStory || Def->AfterDay - Calendar->GetDateDay() <= 30) && HasGrounds(*Def);
		if (!Record && !bActive && !Offer && Next.Id != Def->Id && !bEarly && !bLater)
		{
			continue;
		}
		FBCUIJournalEntry& Entry = Out.AddDefaulted_GetRef();
		Entry.Id = Def->Id;
		Entry.Kind = IsMainWork(*Def) ? EBCUIJournalKind::Story : EBCUIJournalKind::Side;
		Entry.State = bActive ? EBCUIJournalState::Active : (Record ? EBCUIJournalState::Done : EBCUIJournalState::Open);
		Entry.Title = Def->Title;
		Entry.Date = bEarly || Def->bStory ? Def->Date : Record ? FString() : DateOf(*Def);
		Entry.Body = Def->Blurb;
		if (bEarly)
		{
			Entry.Body = FString::Printf(TEXT("Opens on %s. A hideout is a good place to wait for it."), *BCDates::Text(BCDates::OfDay(Def->AfterDay)));
		}
		else if (!Record && !bActive && Def->Setup.Hour >= 0.f && !Def->bHasGiver)
		{
			Entry.Body += FString::Printf(TEXT("\n\nBest around %s."), *BCMissionWorld::HourText(Def->Setup.Hour));
		}
		else if (!Record && Def->bStory && Calendar && Calendar->IsDateWaiting())
		{
			Entry.Body += TEXT("\n\nThe date won't change until you've played this chapter.");
		}
		if (Record)
		{
			Entry.History = Def->History;
			FString Closing = Def->Epilogue;
			if (!Record->Ending.IsNone())
			{
				for (const FBCStageDef& Stage : Def->Stages)
				{
					if (Stage.Type == EBCStageType::Ending && Stage.EndingId == Record->Ending)
					{
						Closing = Stage.EndingText;
					}
				}
			}
			if (!Closing.IsEmpty())
			{
				Entry.Body += TEXT("\n\n") + Closing;
			}
		}
		if (!Record && !bActive && Def->bHasGiver)
		{
			Entry.Card = GetCard(*Def);
		}
		Entry.LocationId = Def->GiverAt.Kind == FBCPlaceDef::EKind::Location ? Def->GiverAt.Id : NAME_None;
		Entry.bTracked = Tracked == Def->Id || bActive;
		Entry.bCanReplay = Record && !Run && IsServer() && !IsReplay();
		for (int32 Index = 0; Index < Def->Medals.Num(); ++Index)
		{
			Entry.Medals.Add(MedalText(*Def, Index));
		}
	}
	const TArray<FBCCollectibleDef>& All = GetLibrary().GetCollectibles();
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		if (IsFound(Index))
		{
			FBCUIJournalEntry& Entry = Out.AddDefaulted_GetRef();
			Entry.Id = All[Index].Id;
			Entry.Kind = EBCUIJournalKind::Paper;
			Entry.State = EBCUIJournalState::Done;
			Entry.Title = All[Index].Title;
			Entry.Date = BCMissionWorld::NiceName(All[Index].Set);
			Entry.Body = All[Index].Text;
		}
	}
}

bool UBCMissionsComponent::GetUIMission(const APlayerController* Player, FBCUIMission& Out) const
{
	const APlayerState* State = StateOf(Player);
	if (!State)
	{
		return false;
	}
	const ABCMissionRun* Run = FindRunOf(State);
	const FBCMissionDef* Def = Run ? Run->GetDef() : nullptr;

	// ---- how it went
	if (Def && !Def->bEncounter && Run->Phase == EBCRunPhase::Passed && !SeenResults.Contains(Run->Serial))
	{
		Out.Id = Def->Id;
		Out.Title = Run->Words(Def->Title);
		Out.Date = DateOf(*Def);
		Out.Text = Run->Result.Text;
		Out.bFinished = true;
		for (int32 Index = 0; Index < Def->Medals.Num(); ++Index)
		{
			FBCUIMedal& Medal = Out.Medals.AddDefaulted_GetRef();
			Medal.Text = Def->Medals[Index].Text;
			const ABCPlayerState* Me = Cast<ABCPlayerState>(State);
			const bool bHurtMe = Def->Medals[Index].Kind == EBCMedalKind::NoDamage && Me && Run->Result.Hurt.Contains(Me->CastId);
			Medal.bWon = (Run->Result.Medals & (1 << Index)) != 0 && !bHurtMe;
		}
		Out.LineNames.Add(TEXT("Cash"));
		Out.LineValues.Add(Dollars(Run->Result.Cents));
		Out.LineNames.Add(TEXT("Time"));
		Out.LineValues.Add(ClockText(Run->Result.Seconds));
		Out.LineNames.Add(TEXT("People killed"));
		Out.LineValues.Add(FString::FromInt(Run->Result.Kills));
		Out.Revision = Run->Serial;
		return true;
	}
	if (Def && !Def->bEncounter && Run->Phase == EBCRunPhase::Failed)
	{
		Out.Id = Def->Id;
		Out.Title = Run->Words(Def->Title);
		Out.Date = DateOf(*Def);
		Out.Text = Run->Result.Text;
		if (BCTestMap::IsTownGame(GetWorld()))
		{
			// One word, as everybody knows it.
			Out.Text = Out.Text == TEXT("You were arrested.") ? FString(TEXT("Arrested")) : Out.Text == TEXT("You didn't make it.") || Out.Text == TEXT("Everybody was shot.") ? FString(TEXT("Dead")) : Out.Text;
		}
		Out.bFailed = true;
		Out.bCanPass = Run->Ballot.Options.Num() > 2;
		int32 Votes = 0;
		for (const FBCMissionVote& Vote : Run->Ballot.Votes)
		{
			Votes += Vote.Option == 0 ? 1 : 0;
			Out.bCanAnswer &= Vote.Player != State;
			if (Vote.Option == 0 && Vote.Player)
			{
				Out.Ready.Add(Vote.Player->GetPlayerId());
			}
		}
		if (Run->Members.Num() > 1)
		{
			Out.LineNames.Add(TEXT("Try again"));
			Out.LineValues.Add(FString::Printf(TEXT("%d of %d"), Votes, Run->Members.Num()));
			if (Run->Ballot.End > 0.f)
			{
				Out.LineNames.Add(TEXT("Decided in"));
				Out.LineValues.Add(ClockText(Run->Ballot.End - Run->GetServerTime()));
			}
		}
		Out.Revision = Run->Ballot.Serial * 16 + Run->Ballot.Votes.Num();
		return true;
	}
	if (Def && !Def->bEncounter)
	{
		return false;
	}

	// ---- work offered by the person in front of the player
	const FBCMissionOffer* Offer = LocalOffer.IsNone() ? nullptr : Offers.FindByPredicate([this](const FBCMissionOffer& Item) { return Item.Id == LocalOffer; });
	const FBCMissionDef* Offered = Offer ? GetLibrary().Find(Offer->Id) : nullptr;
	if (Offered)
	{
		Out.Id = Offered->Id;
		const bool bPair = IsPairPlaying();
		Out.Title = Offered->Words(Offered->Title, bPair);
		Out.Date = DateOf(*Offered);
		Out.Giver = Offered->GiverName;
		Out.Text = Offered->Words(Offered->Blurb, bPair);
		if (!Offer->Refusal.IsEmpty())
		{
			Out.Text += TEXT("\n\n") + Offer->Refusal;
			Out.bCanAnswer = false;
		}
		for (int32 Index = 0; Index < Offered->Medals.Num(); ++Index)
		{
			FBCUIMedal& Medal = Out.Medals.AddDefaulted_GetRef();
			Medal.Text = Offered->Medals[Index].Text;
		}
		if (Offer->Refusal.IsEmpty() && !IsMissionHour(*Offered))
		{
			Out.Text += FString::Printf(TEXT("\n\nNot now. Come back around %s, or wait here until then."), *BCMissionWorld::HourText(Offered->Setup.Hour));
			Out.LineNames.Add(TEXT("If you accept"));
			Out.LineValues.Add(TEXT("you wait here"));
		}
		const FBCUIJobCard Card = GetCard(*Offered);
		if (!Card.Length.IsEmpty())
		{
			Out.LineNames.Add(TEXT("Takes"));
			Out.LineValues.Add(Card.Length);
		}
		if (!Card.Pay.IsEmpty())
		{
			Out.LineNames.Add(TEXT("Pays"));
			Out.LineValues.Add(Card.Pay);
		}
		return true;
	}

	// ---- the next chapter
	const FBCMissionDef* Chapter = Next.Id.IsNone() || AnsweredChapter == Next.Id || Done.IsEmpty() ? nullptr : GetLibrary().Find(Next.Id);
	if (Chapter)
	{
		const float Left = Next.Start - static_cast<float>(GetWorld()->GetGameState()->GetServerWorldTimeSeconds());
		Out.Id = Chapter->Id;
		const bool bPair = IsPairPlaying();
		Out.Title = Chapter->Words(Chapter->Title, bPair);
		Out.Date = Chapter->Date;
		Out.Text = Chapter->Words(Chapter->Blurb, bPair);
		if (IsMissionHour(*Chapter))
		{
			Out.LineNames.Add(TEXT("Begins in"));
			Out.LineValues.Add(ClockText(Left));
		}
		else
		{
			Out.LineNames.Add(TEXT("Begins around"));
			Out.LineValues.Add(BCMissionWorld::HourText(Chapter->Setup.Hour));
			Out.Text += TEXT("\n\nSay yes to wait until then. Everybody has to agree.");
		}
		Out.bCanAnswer = !Next.Later.Contains(State);
		Out.Revision = FMath::CeilToInt32(Left / 5.f);
		return true;
	}

	// ---- friends at work
	for (const ABCMissionRun* Other : Runs)
	{
		const FBCMissionDef* OtherDef = IsValid(Other) && Other->Phase == EBCRunPhase::Playing && !Other->IsMember(State) && !AnsweredInvites.Contains(Other->Serial) ? Other->GetDef() : nullptr;
		if (OtherDef && !OtherDef->bEncounter)
		{
			Out.Id = OtherDef->Id;
			Out.Title = OtherDef->Title;
			Out.Date = DateOf(*OtherDef);
			Out.Giver = Other->Leader ? Other->Leader->GetPlayerName() : FString();
			Out.Text = TEXT("Your friends are in the middle of this. There's room for one more.");
			Out.Revision = Other->Serial;
			return true;
		}
	}
	return false;
}

bool UBCMissionsComponent::GetUIChoice(const APlayerController* Player, FBCUIChoice& Out) const
{
	const APlayerState* State = StateOf(Player);
	const ABCMissionRun* Run = FindRunOf(State);
	if (State && !WaitCall.Mission.IsNone() && !WaitCall.Agreed.Contains(State))
	{
		const AGameStateBase* Game = GetWorld()->GetGameState();
		Out.Id = FName(*FString::Printf(TEXT("wait_%d"), WaitCall.Serial));
		Out.Question = FString::Printf(TEXT("%s wants to wait until %s. Let the time pass for everybody?"), WaitCall.By ? *WaitCall.By->GetPlayerName() : TEXT("Somebody"), *BCMissionWorld::HourText(WaitCall.Hour));
		Out.Options = { TEXT("Let it pass"), TEXT("Not now") };
		Out.TimeLeft = Game ? FMath::Max(0.f, WaitCall.End - static_cast<float>(Game->GetServerWorldTimeSeconds())) : -1.f;
		Out.bCanAnswer = true;
		Out.Revision = WaitCall.Serial;
		return true;
	}
	if (!Run || Run->Phase != EBCRunPhase::Playing || (Run->Ballot.Kind != EBCBallotKind::Choice && Run->Ballot.Kind != EBCBallotKind::Wait))
	{
		return false;
	}
	const FBCMissionBallot& Ballot = Run->Ballot;
	Out.Id = FName(*FString::Printf(TEXT("mission_%d_%d"), Run->Serial, Ballot.Serial));
	Out.Question = Ballot.Question;
	Out.Options = Ballot.Options;
	Out.TimeLeft = Ballot.End > 0.f ? FMath::Max(0.f, Ballot.End - Run->GetServerTime()) : -1.f;
	int32 Mine = INDEX_NONE;
	int32 Sum = 0;
	if (Run->Members.Num() > 1)
	{
		Out.Votes.Init(0, Ballot.Options.Num());
		for (const FBCMissionVote& Vote : Ballot.Votes)
		{
			if (Out.Votes.IsValidIndex(Vote.Option))
			{
				++Out.Votes[Vote.Option];
				Sum = Sum * 7 + Vote.Option + 1;
			}
			Mine = Vote.Player == State ? Vote.Option : Mine;
		}
	}
	// A vote may be changed until everybody has decided.
	Out.bCanAnswer = true;
	Out.bStopsTheGame = Mine == INDEX_NONE;
	Out.Speaker = Mine != INDEX_NONE ? FString::Printf(TEXT("You chose %d"), Mine + 1) : FString();
	if (const APlayerState* Decider = Ballot.Decider)
	{
		const ABCPlayerState* Known = Cast<ABCPlayerState>(Decider);
		const bool bPart = Known && !Run->Star.IsNone() && Known->CastId == Run->Star;
		Out.bAdvice = Decider != State;
		Out.Speaker = !Out.bAdvice ? (bPart ? TEXT("You decide, because this part is yours. The numbers show what the others would do.") : TEXT("You decide, because you began this. The numbers show what the others would do."))
			: Decider->GetPlayerName() + (bPart ? TEXT(" decides, because this part is theirs.") : TEXT(" decides, because they began this.")) + (Mine != INDEX_NONE ? FString::Printf(TEXT(" Your advice: %d"), Mine + 1) : FString(TEXT(" Choose one to give advice.")));
	}
	Out.Revision = Ballot.Serial * 1000 + Sum % 1000;
	return true;
}

bool UBCMissionsComponent::RunUIAction(APlayerController* Player, FName Action, FName Id, int32 Amount)
{
	const APlayerState* State = StateOf(Player);
	UBCMissionPlayerComponent* Component = GetPlayerComponent(Player);
	if (!State || !Component)
	{
		return false;
	}
	const ABCMissionRun* Run = FindRunOf(State);
	if (Action == TEXT("choice.pick") && Id.ToString().StartsWith(TEXT("wait_")))
	{
		Component->ServerWait(WaitCall.Serial, Amount == 0);
		return true;
	}
	if (Action == TEXT("choice.pick"))
	{
		if (!Run || (Run->Ballot.Kind != EBCBallotKind::Choice && Run->Ballot.Kind != EBCBallotKind::Wait) || Id != FName(*FString::Printf(TEXT("mission_%d_%d"), Run->Serial, Run->Ballot.Serial)))
		{
			return false;
		}
		Component->ServerVote(Run->Serial, Run->Ballot.Serial, static_cast<uint8>(FMath::Clamp(Amount, 0, 255)));
		return true;
	}
	if (Action == TEXT("journal.track"))
	{
		if (!GetLibrary().Find(Id))
		{
			return false;
		}
		Tracked = Tracked == Id ? FName() : Id;
		return true;
	}
	if (Action == TEXT("journal.replay"))
	{
		UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(this);
		const FBCMissionDef* Def = GetLibrary().Find(Id);
		if (!Online || !Def || Def->bEncounter || Def->bQuiet || !FindRecord(Id))
		{
			return false;
		}
		if (!IsServer())
		{
			Online->OnNotice.Broadcast(TEXT("Only the host can start this again. Everybody plays it together."), false);
			return true;
		}
		for (const APlayerState* Friend : GetWorld()->GetGameState()->PlayerArray)
		{
			const ABCMissionRun* Theirs = Friend && !Friend->IsInactive() ? FindRunOf(Friend) : nullptr;
			if (Friend && !Friend->IsInactive() && (Theirs || !BCMissionWorld::IsAtLarge(Friend) || BCMissionWorld::HeatOf(Friend) >= 1.f))
			{
				Online->OnNotice.Broadcast(TEXT("Not now. Finish what you're doing and lose the police first."), false);
				return true;
			}
		}
		Online->StartReplay(Id);
		return true;
	}
	if (!Action.ToString().StartsWith(TEXT("mission.")) || !GetLibrary().Find(Id))
	{
		return false;
	}

	if (Run && Run->MissionId == Id)
	{
		if (Run->Phase == EBCRunPhase::Failed && (Action == TEXT("mission.retry") || Action == TEXT("mission.quit") || Action == TEXT("mission.pass")))
		{
			Component->ServerVote(Run->Serial, Run->Ballot.Serial, Action == TEXT("mission.retry") ? 0 : Action == TEXT("mission.pass") ? 2 : 1);
		}
		else if (Action == TEXT("mission.quit"))
		{
			// Not invited to the same thing again a moment later.
			AnsweredInvites.Add(Run->Serial);
			Component->ServerLeave(Run->Serial);
		}
		else if (Action == TEXT("mission.continue") || Action == TEXT("mission.accept") || Action == TEXT("mission.decline"))
		{
			SeenResults.Add(Run->Serial);
			Component->ServerSkip(Run->Serial, 0);
		}
		return true;
	}

	const bool bYes = Action == TEXT("mission.accept");
	if (LocalOffer == Id)
	{
		LocalOffer = NAME_None;
		if (bYes)
		{
			Component->ServerAccept(Id);
		}
		else
		{
			Component->ServerRefuse(Id);
		}
		return true;
	}
	if (Next.Id == Id)
	{
		AnsweredChapter = Id;
		Component->ServerChapter(bYes);
		return true;
	}
	for (const ABCMissionRun* Other : Runs)
	{
		if (IsValid(Other) && Other->MissionId == Id && !Other->IsMember(State))
		{
			AnsweredInvites.Add(Other->Serial);
			if (bYes)
			{
				Component->ServerJoin(Other->Serial);
			}
			return true;
		}
	}
	return true;
}

// ---------------------------------------------------------------- collectibles on this machine

void UBCMissionsComponent::OnRep_Found()
{
	const TArray<FBCCollectibleDef>& All = GetLibrary().GetCollectibles();
	if (bFoundKnown)
	{
		for (int32 Index = 0; Index < All.Num(); ++Index)
		{
			const bool bBefore = ShownFound.IsValidIndex(Index / 8) && (ShownFound[Index / 8] & (1 << (Index % 8))) != 0;
			if (!bBefore && IsFound(Index))
			{
				Raise(TEXT("BC.Event.Mission.Collectible"), All[Index].Id, 0.f);
				if (UBCUIServiceBase* UI = UBCUIServiceBase::Get(GetLocalPlayer()))
				{
					int32 InSet = 0;
					int32 Have = 0;
					for (int32 Other = 0; Other < All.Num(); ++Other)
					{
						InSet += All[Other].Set == All[Index].Set ? 1 : 0;
						Have += All[Other].Set == All[Index].Set && IsFound(Other) ? 1 : 0;
					}
					UI->ShowToast(FString::Printf(TEXT("%s  (%s, %d of %d)"), *All[Index].Title, *BCMissionWorld::NiceName(All[Index].Set), Have, InSet), EBCUITone::Good, TEXT("loot"));
				}
			}
		}
	}
	// What was found before we came in is no news.
	bFoundKnown = true;
	ShownFound = Found;
}

void UBCMissionsComponent::UpdateLocalCollectibles()
{
	const APlayerController* Player = GetLocalPlayer();
	const APawn* Person = BCMissionWorld::PersonOf(StateOf(Player));
	const TArray<FBCCollectibleDef>& All = GetLibrary().GetCollectibles();
	if (!Person || All.IsEmpty() || (Found.IsEmpty() && !IsServer()))
	{
		return;
	}
	const FVector Eye = Person->GetActorLocation();
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		const TObjectPtr<AStaticMeshActor>* Shown = LocalCollectibles.Find(Index);
		if (IsFound(Index))
		{
			if (Shown && IsValid(*Shown))
			{
				(*Shown)->Destroy();
			}
			LocalCollectibles.Remove(Index);
			continue;
		}
		if (!Shown)
		{
			FVector Where = BCMissionWorld::PlaceToWorld(GetWorld(), All[Index].At, FVector::ZeroVector);
			if (FVector::DistSquared2D(Where, Eye) > FMath::Square(7000.0))
			{
				continue;
			}
			float Yaw = 0.f;
			if (!BCMissionWorld::Ground(GetWorld(), Where, All[Index].At.Slot, Yaw, false))
			{
				continue;
			}
			const UBCMissionLook* Looks = UBCMissionSettings::Get().Look.LoadSynchronous();
			UStaticMesh* Mesh = nullptr;
			if (Looks)
			{
				const TSoftObjectPtr<UStaticMesh>* Found3D = Looks->Things.Find(All[Index].Set);
				Mesh = Found3D ? Found3D->LoadSynchronous() : Looks->AnyItem.LoadSynchronous();
			}
			if (!Mesh)
			{
				Mesh = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Plane.Plane"));
			}
			FActorSpawnParameters Parameters;
			Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Parameters.ObjectFlags |= RF_Transient;
			AStaticMeshActor* Actor = GetWorld()->SpawnActor<AStaticMeshActor>(AStaticMeshActor::StaticClass(), FTransform(FRotator(0.0, Index * 47.0, 0.0), Where + FVector(0.0, 0.0, 2.0)), Parameters);
			if (Actor)
			{
				// Only on this machine: the server knows the place from the same file.
				Actor->SetReplicates(false);
				Actor->SetMobility(EComponentMobility::Movable);
				Actor->GetStaticMeshComponent()->SetStaticMesh(Mesh);
				Actor->GetStaticMeshComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				LocalCollectibles.Add(Index, Actor);
			}
			continue;
		}
		AStaticMeshActor* Actor = *Shown;
		if (!IsValid(Actor))
		{
			LocalCollectibles.Remove(Index);
			continue;
		}
		const double Distance = FVector::Dist2D(Actor->GetActorLocation(), Eye);
		if (Distance > 9000.0)
		{
			Actor->Destroy();
			LocalCollectibles.Remove(Index);
		}
		else if (Distance < 170.0 && FMath::Abs(Actor->GetActorLocation().Z - Eye.Z) < 200.0 && !BCMissionWorld::VehicleOf(Person) && Now >= NextPickup)
		{
			// Walked up to it: the server has the last word.
			NextPickup = Now + 1.0;
			if (UBCMissionPlayerComponent* Component = GetPlayerComponent(Player))
			{
				Component->ServerCollect(Index);
			}
		}
	}
}
