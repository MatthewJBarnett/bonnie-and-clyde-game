#include "BCMissionRun.h"

#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCMissionCrew.h"
#include "BCTestMap.h"
#include "BCMissionWorld.h"
#include "BCMissionsComponent.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Net/UnrealNetwork.h"

ABCMissionRun::ABCMissionRun()
{
	bReplicates = true;
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(10.f);
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickInterval = 0.1f;
}

void ABCMissionRun::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// One small actor per mission: compared ten times a second at most, so that no change can be forgotten.
	DOREPLIFETIME(ABCMissionRun, MissionId);
	DOREPLIFETIME(ABCMissionRun, Serial);
	DOREPLIFETIME(ABCMissionRun, Phase);
	DOREPLIFETIME(ABCMissionRun, StageIndex);
	DOREPLIFETIME(ABCMissionRun, Members);
	DOREPLIFETIME(ABCMissionRun, Leader);
	DOREPLIFETIME(ABCMissionRun, Star);
	DOREPLIFETIME(ABCMissionRun, Markers);
	DOREPLIFETIME(ABCMissionRun, Uses);
	DOREPLIFETIME(ABCMissionRun, FriendJobs);
	DOREPLIFETIME(ABCMissionRun, Count);
	DOREPLIFETIME(ABCMissionRun, Needed);
	DOREPLIFETIME(ABCMissionRun, TimerEnd);
	DOREPLIFETIME(ABCMissionRun, bLate);
	DOREPLIFETIME(ABCMissionRun, bHeld);
	DOREPLIFETIME(ABCMissionRun, Meter);
	DOREPLIFETIME(ABCMissionRun, MeterLabel);
	DOREPLIFETIME(ABCMissionRun, LeftBehind);
	DOREPLIFETIME(ABCMissionRun, BehindUntil);
	DOREPLIFETIME(ABCMissionRun, Speech);
	DOREPLIFETIME(ABCMissionRun, Ballot);
	DOREPLIFETIME(ABCMissionRun, Scene);
	DOREPLIFETIME(ABCMissionRun, SkipVotes);
	DOREPLIFETIME(ABCMissionRun, SkipSerial);
	DOREPLIFETIME(ABCMissionRun, Music);
	DOREPLIFETIME(ABCMissionRun, HushUntil);
	DOREPLIFETIME(ABCMissionRun, Grade);
	DOREPLIFETIME(ABCMissionRun, Result);
}

void ABCMissionRun::BeginPlay()
{
	Super::BeginPlay();
	if (UBCMissionsComponent* Component = UBCMissionsComponent::Get(this))
	{
		Component->RegisterRun(this);
	}
	if (!HasAuthority())
	{
		// Clients only answer to what arrives.
		SetActorTickEnabled(false);
		Refresh();
	}
}

void ABCMissionRun::Refresh()
{
	OnRep_Phase();
	OnRep_Stage();
	OnRep_Members();
}

void ABCMissionRun::EndPlay(const EEndPlayReason::Type Reason)
{
	if (HasAuthority() && Reason == EEndPlayReason::Destroyed && Phase != EBCRunPhase::Over)
	{
		ReleaseEverybody();
		ReleaseEverything(true);
	}
	if (UBCMissionsComponent* Component = UBCMissionsComponent::Get(this))
	{
		Component->UnregisterRun(this);
	}
	Super::EndPlay(Reason);
}

void ABCMissionRun::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority() && bBegun)
	{
		ServerTick(DeltaSeconds);
	}
}

float ABCMissionRun::GetServerTime() const
{
	const AGameStateBase* State = GetWorld() ? GetWorld()->GetGameState() : nullptr;
	return State ? static_cast<float>(State->GetServerWorldTimeSeconds()) : 0.f;
}

const FBCMissionDef* ABCMissionRun::GetDef() const
{
	if (Def)
	{
		return Def;
	}
	const UBCMissionsComponent* Component = UBCMissionsComponent::Get(this);
	return Component ? Component->GetLibrary().Find(MissionId) : nullptr;
}

const FBCStageDef* ABCMissionRun::GetStage() const
{
	const FBCMissionDef* Data = GetDef();
	return Data && Data->Stages.IsValidIndex(StageIndex) ? &Data->Stages[StageIndex] : nullptr;
}

bool ABCMissionRun::IsMember(const APlayerState* Player) const
{
	return Player && Members.Contains(Player);
}

const FBCMissionUse* ABCMissionRun::FindUse(const AActor* Actor) const
{
	return Actor ? Uses.FindByPredicate([Actor](const FBCMissionUse& Use) { return Use.Actor == Actor; }) : nullptr;
}

bool ABCMissionRun::HoldsPlace(FName Place) const
{
	const FBCMissionDef* Mission = Phase != EBCRunPhase::Over ? GetDef() : nullptr;
	return Mission && !Place.IsNone() && Mission->Setup.Holds.Contains(Place);
}

bool ABCMissionRun::LeadsInside(FName Place) const
{
	const FBCMissionDef* Mission = Phase == EBCRunPhase::Playing ? GetDef() : nullptr;
	if (!Mission || Place.IsNone() || !Mission->Stages.IsValidIndex(StageIndex))
	{
		return false;
	}
	const auto IsIn = [Place](const FBCPlaceDef& At)
	{
		return (At.Slot == EBCPlaceSlot::Inside || At.Slot == EBCPlaceSlot::Top || At.Slot == EBCPlaceSlot::Mark) && (At.Ref == Place || (At.Ref.IsNone() && At.Kind == FBCPlaceDef::EKind::Location && At.Id == Place));
	};
	const FBCStageDef& Stage = Mission->Stages[StageIndex];
	if (Stage.Type == EBCStageType::Minigame && Stage.Game == TEXT("lockpick"))
	{
		// This lock is the task.
		return false;
	}
	if (IsIn(Stage.At) || (Stage.Type == EBCStageType::Buy && Stage.At.Kind == FBCPlaceDef::EKind::Location && Stage.At.Id == Place))
	{
		return true;
	}
	TArray<FName> Wanted = Stage.Keys;
	Wanted.Add(Stage.Key);
	Wanted.Add(Stage.With);
	Wanted.Add(Stage.Ped);
	for (int32 Index = 0; Index <= StageIndex; ++Index)
	{
		for (const FBCSpawnDef& Spawn : Mission->Stages[Index].Spawns)
		{
			if (Wanted.Contains(Spawn.Key) && IsIn(Spawn.At))
			{
				return true;
			}
		}
	}
	// The scene or the task of a moment ago was in there: nobody is locked in, and nobody is locked out who ran for the car too early.
	for (int32 Index = StageIndex - 1; Index >= 0; --Index)
	{
		if (!Mission->Stages[Index].IsControl())
		{
			return IsIn(Mission->Stages[Index].At);
		}
	}
	return false;
}

bool ABCMissionRun::WantsRobbery(FName Place) const
{
	const FBCMissionDef* Mission = Phase == EBCRunPhase::Playing ? GetDef() : nullptr;
	const FBCStageDef* Ahead = Mission ? Mission->FindRobberyAhead(StageIndex) : nullptr;
	const FBCStageDef* Now = Mission ? GetStage() : nullptr;
	return (Ahead && Ahead->At.Id == Place) || (Now && !Now->Gun.IsNone() && Mission->Setup.Holds.Contains(Place));
}

void ABCMissionRun::GetParty(TArray<FName>& Out) const
{
	Out.Reset();
	for (const APlayerState* Member : Members)
	{
		const ABCPlayerState* Player = Cast<ABCPlayerState>(Member);
		if (Player && !Player->CastId.IsNone())
		{
			Out.AddUnique(Player->CastId);
		}
	}
	if (Out.Num() == 1)
	{
		TArray<APawn*> Partners;
		BCMissionWorld::GetPartners(GetWorld(), Partners);
		for (const APawn* Partner : Partners)
		{
			const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Partner);
			if (Person && !Person->GetCastId().IsNone())
			{
				Out.AddUnique(Person->GetCastId());
			}
		}
	}
}

FString ABCMissionRun::Words(const FString& Text) const
{
	const FBCMissionDef* Mission = GetDef();
	if (!Mission || Mission->CrewText.IsEmpty() || Text.IsEmpty())
	{
		return Text;
	}
	TArray<FName> Party;
	GetParty(Party);
	return Mission->Words(Text, Party.IsEmpty() || BCMissionCrew::IsPair(Party));
}

bool ABCMissionRun::IsInScene(const APlayerState* Player) const
{
	const ABCPlayerState* Me = Cast<ABCPlayerState>(Player);
	const FBCStageDef* Stage = GetStage();
	if (!Me || !Stage || Me->CastId.IsNone())
	{
		return false;
	}
	const auto IsMe = [&](FName Key)
	{
		if (Key.IsNone())
		{
			return false;
		}
		if (Key == Me->CastId)
		{
			return true;
		}
		// "The man in the beans" is Clyde, and Clyde may be a player.
		for (const FBCStageDef& Any : Def->Stages)
		{
			if (Any.Spawns.ContainsByPredicate([&](const FBCSpawnDef& Spawn) { return Spawn.Key == Key && Spawn.Type == EBCSpawnType::Person && Spawn.What == Me->CastId; }))
			{
				return true;
			}
		}
		return false;
	};
	const auto Speaks = [&](const TArray<FBCLineDef>& Lines) { return Lines.ContainsByPredicate([&](const FBCLineDef& Line) { return IsMe(Line.Speaker); }); };
	const auto IsActor = [&](const FBCPlaceDef& Place) { return Place.Kind == FBCPlaceDef::EKind::Actor && IsMe(Place.Id); };
	return Speaks(Stage->Lines) || Stage->Marks.ContainsByPredicate([&](const FBCMarkDef& Mark) { return IsMe(Mark.Key); })
		|| Stage->Shots.ContainsByPredicate([&](const FBCShotDef& Shot) { return Speaks(Shot.Lines) || IsActor(Shot.At) || IsActor(Shot.Look); });
}

bool ABCMissionRun::IsFriendJobFor(const FBCMissionFriendJob& Job, const APlayerState* Player) const
{
	const ABCPlayerState* Me = Cast<ABCPlayerState>(Player);
	if (!Me || Job.bDone || Members.Num() < Job.Party || (!Job.Not.IsNone() && Me->CastId == Job.Not))
	{
		return false;
	}
	return Job.Who.IsNone() ? Star.IsNone() || Me->CastId != Star : Me->CastId == Job.Who;
}

FString ABCMissionRun::GetObjectiveText() const
{
	const FBCStageDef* Stage = GetStage();
	if (!Stage || Phase != EBCRunPhase::Playing)
	{
		return FString();
	}
	if (bHeld)
	{
		// Five seconds in handcuffs need no goal. Only the big game has a jail.
		return BCTestMap::IsTownGame(GetWorld()) ? FString() : FString(TEXT("Get out of *jail* first"));
	}
	if (!LeftBehind.IsNone())
	{
		return FString::Printf(TEXT("Go back to *%s*"), *SpeakerName(LeftBehind));
	}
	if (!Stage->Objective.IsEmpty())
	{
		return Words(Stage->Objective);
	}
	switch (Stage->Type)
	{
	case EBCStageType::Dialogue: return Markers.Num() > 0 && !Markers[0].Label.IsEmpty() ? TEXT("Talk to ") + Markers[0].Label : FString();
	case EBCStageType::Choice: return Stage->Prompt;
	case EBCStageType::Interact: return Stage->Prompt;
	case EBCStageType::Enter: return TEXT("Get in the car");
	case EBCStageType::Escape: return TEXT("Lose the law");
	case EBCStageType::Goto: return TEXT("Go to the marked place");
	default: return FString();
	}
}

void ABCMissionRun::OnRep_Phase()
{
	if (Phase == SeenPhase || !HasActorBegunPlay())
	{
		return;
	}
	const bool bFirst = SeenPhase == EBCRunPhase::Over;
	SeenPhase = Phase;
	if (UBCMissionsComponent* Component = UBCMissionsComponent::Get(this))
	{
		Component->OnRunPhase(this, bFirst);
	}
}

void ABCMissionRun::OnRep_Stage()
{
	if (StageIndex == SeenStage || !HasActorBegunPlay())
	{
		return;
	}
	const bool bFirst = SeenStage == INDEX_NONE;
	SeenStage = StageIndex;
	if (UBCMissionsComponent* Component = UBCMissionsComponent::Get(this))
	{
		Component->OnRunStage(this, bFirst);
	}
}

void ABCMissionRun::OnRep_Members()
{
	if (!HasActorBegunPlay())
	{
		return;
	}
	// The music and the line of the moment belong to somebody who has only just joined, too.
	HeardMusic = NAME_None;
	OnRep_Music();
	OnRep_Speech();
	OnRep_Phase();
}

void ABCMissionRun::OnRep_Speech()
{
	if (!HasActorBegunPlay())
	{
		return;
	}
	UBCMissionsComponent* Component = UBCMissionsComponent::Get(this);
	if (!Component || !Component->IsLocalMember(this))
	{
		return;
	}
	if (Speech.Serial == HeardSpeech)
	{
		return;
	}
	HeardSpeech = Speech.Serial;
	Component->OnRunSpeech(this);
}

void ABCMissionRun::OnRep_Music()
{
	UBCMissionsComponent* Component = UBCMissionsComponent::Get(this);
	const bool bMember = Component && Component->IsLocalMember(this);
	const FName Wanted = bMember && Phase != EBCRunPhase::Over ? Music : NAME_None;
	if (!HasActorBegunPlay() || (Wanted == HeardMusic && bMember == bWasMember))
	{
		return;
	}
	// Somebody else's mission makes no sound here.
	if (bMember || bWasMember)
	{
		if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
		{
			Events->Broadcast(FGameplayTag::RequestGameplayTag(TEXT("BC.Event.MissionFX.Music"), false), this, nullptr, FVector::ZeroVector, Wanted);
		}
	}
	HeardMusic = Wanted;
	bWasMember = bMember;
}
