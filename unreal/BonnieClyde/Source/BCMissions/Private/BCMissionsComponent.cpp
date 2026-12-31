// What the server keeps: offers, givers, the next chapter, effects, clean-up, saves. What this machine shows is in BCMissionsView.cpp.

#include "BCMissionsComponent.h"

#include "BCDataSubsystem.h"
#include "BCEncounterDirector.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCReady.h"
#include "BCSight.h"
#include "BCMissionPlayerComponent.h"
#include "BCMissionRun.h"
#include "BCMissionSettings.h"
#include "BCMissionWorld.h"
#include "BCTestMap.h"
#include "CoreGlobals.h"
#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TimerManager.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCLegendInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCRippleInterface.h"
#include "Interfaces/BCUIInterface.h"
#include "Interfaces/BCVehiclesInterface.h"
#include "Interfaces/BCWordInterface.h"
#include "Misc/ConfigCacheIni.h"
#include "Misc/Parse.h"
#include "Misc/CommandLine.h"
#include "Net/UnrealNetwork.h"
#include "Policies/CondensedJsonPrintPolicy.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

namespace
{
	const FName GiverReason = TEXT("mission_giver");
	// Further than anybody sees a person come (BCSight: 120 m).
	constexpr double GiverWake = 14000.0;
	constexpr double GiverSleep = 20000.0;
}

namespace
{
	/** What is different in the small game stands in "town" of a mission and of its stages (_steps.js) and takes the place of the fields with the same names. On copies: the data belongs to everybody. */
	TArray<TSharedPtr<FJsonValue>> InTown(const TArray<TSharedPtr<FJsonValue>>& Entries)
	{
		const auto Over = [](const TSharedPtr<FJsonObject>& From)
		{
			const TSharedPtr<FJsonObject> Copy = MakeShared<FJsonObject>(*From);
			const TSharedPtr<FJsonObject>* Town = nullptr;
			if (From->TryGetObjectField(TEXT("town"), Town))
			{
				for (const auto& Pair : (*Town)->Values)
				{
					Copy->Values.Add(Pair.Key, Pair.Value);
				}
			}
			return Copy;
		};
		TArray<TSharedPtr<FJsonValue>> Result;
		Result.Reserve(Entries.Num());
		for (const TSharedPtr<FJsonValue>& Entry : Entries)
		{
			const TSharedPtr<FJsonObject>* Mission = nullptr;
			if (!Entry.IsValid() || !Entry->TryGetObject(Mission) || !(*Mission)->HasField(TEXT("town")))
			{
				Result.Add(Entry);
				continue;
			}
			const TSharedPtr<FJsonObject> Copy = Over(*Mission);
			const TArray<TSharedPtr<FJsonValue>>* Stages = nullptr;
			// Its own list, when it has one.
			if (Copy->TryGetArrayField(TEXT("stages"), Stages))
			{
				TArray<TSharedPtr<FJsonValue>> Mine;
				for (const TSharedPtr<FJsonValue>& Stage : *Stages)
				{
					const TSharedPtr<FJsonObject>* Object = nullptr;
					if (Stage.IsValid() && Stage->TryGetObject(Object))
					{
						Mine.Add(MakeShared<FJsonValueObject>(Over(*Object)));
					}
				}
				Copy->SetArrayField(TEXT("stages"), Mine);
			}
			Result.Add(MakeShared<FJsonValueObject>(Copy));
		}
		return Result;
	}
}

UBCMissionsComponent::UBCMissionsComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickInterval = 0.2f;
	SetIsReplicatedByDefault(true);
}

UBCMissionsComponent* UBCMissionsComponent::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->FindComponentByClass<UBCMissionsComponent>() : nullptr;
}

const FBCMissionLibrary& UBCMissionsComponent::GetLibrary() const
{
	if (!Library.IsValid())
	{
		UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
		const TSharedPtr<FBCMissionLibrary> New = MakeShared<FBCMissionLibrary>();
		if (!Data)
		{
			// Too early: answer with nothing and try again next time.
			static const FBCMissionLibrary Empty;
			return Empty;
		}
		const bool bTown = BCTestMap::IsTownGame(GetWorld());
		New->Load([Data, bTown](FName Bucket) { return bTown && Bucket == TEXT("missions") ? InTown(Data->GetBucket(Bucket)) : Data->GetBucket(Bucket); });
		Library = New;
	}
	return *Library;
}

void UBCMissionsComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	// Changes a few times a minute at most.
	DOREPLIFETIME(UBCMissionsComponent, Done);
	DOREPLIFETIME(UBCMissionsComponent, Offers);
	DOREPLIFETIME(UBCMissionsComponent, Next);
	DOREPLIFETIME(UBCMissionsComponent, WaitCall);
	DOREPLIFETIME(UBCMissionsComponent, Fame);
	DOREPLIFETIME(UBCMissionsComponent, Sympathy);
	DOREPLIFETIME(UBCMissionsComponent, Found);
}

bool UBCMissionsComponent::IsServer() const
{
	return GetOwner() && GetOwner()->HasAuthority();
}

void UBCMissionsComponent::BeginPlay()
{
	Super::BeginPlay();
	GetLibrary();
	if (UBCInteractionServiceBase* Interaction = UBCInteractionServiceBase::Get(this))
	{
		Interaction->RegisterProvider(this);
	}
	BCReady::Watch(TEXT("jobs"), this, [this](FString& Words)
	{
		const FBCMissionLibrary& All = GetLibrary();
		const FName Wanted = BCTestMap::IsSlice(GetWorld()) ? BCTestMap::GetSliceMission(GetWorld()) : NAME_None;
		const bool bKnown = Wanted.IsNone() || All.Find(Wanted) != nullptr;
		Words = FString::Printf(TEXT("%d in the book, %d on offer, %d running, %d parts not understood, the job of this map: %s"), All.GetMissions().Num(), Offers.Num(), GetRuns().Num(), All.GetProblems().Num(),
			Wanted.IsNone() ? TEXT("any") : bKnown ? *Wanted.ToString() : TEXT("NOT IN THE BOOK"));
		return All.GetMissions().IsEmpty() || !bKnown || !All.GetProblems().IsEmpty() || (IsServer() && Listening.IsEmpty()) ? BCReady::EAnswer::No : BCReady::EAnswer::Yes;
	});
	// Runs that arrived before the game state did.
	for (TActorIterator<ABCMissionRun> It(GetWorld()); It; ++It)
	{
		RegisterRun(*It);
		It->Refresh();
	}
	const bool bSlice = BCTestMap::IsSlice(GetWorld());
	if (bSlice)
	{
		// Its marker is on the screen from the first moment.
		Tracked = BCTestMap::GetSliceMission(GetWorld());
	}
	if (!IsServer())
	{
		return;
	}
	const FBCMissionDef* Only = bSlice ? GetLibrary().Find(BCTestMap::GetSliceMission(GetWorld())) : nullptr;
	if (ABCGameState* State = Only ? GetWorld()->GetGameState<ABCGameState>() : nullptr)
	{
		// A Monday on which it can be had, a week late because the first one for Grapevine is the Fourth of July, at the hour it is written for.
		int32 First = FMath::Max(Only->AfterDay, 0) + 7;
		if (BCTestMap::IsTownGame(GetWorld()))
		{
			// Monday, 29 May 1933: all ten who can be played are alive and free on it, and the story of the big map leaves a gap there (docs/TIMELINE.md).
			// Jobs that open later stay hidden until then. A saved game brings its own date afterwards.
			int32 Wanted = 0;
			First = GConfig->GetInt(TEXT("TownGame"), TEXT("FirstDay"), Wanted, GGameIni) ? FMath::Max(First, Wanted) : First;
		}
		State->SetClock(Only->bStory ? FMath::Max(Only->AfterDay, 0) : First + (6 - First % 7 + 7) % 7, BCTestMap::IsTownGame(GetWorld()) && !GIsAutomationTesting ? 9.25f : Only->Setup.Hour >= 0.f ? Only->Setup.Hour : 9.f); // the bank across the street has just opened
		UE_LOG(LogBC, Display, TEXT("Slice: %s is offered by %s. The marker shows where."), *Only->Id.ToString(), *Only->GiverName);
	}
	if (Only)
	{
		// What has to come before it counts as done.
		TArray<FName> Before = Only->NeedMissions;
		for (int32 Index = 0; Index < Before.Num() && Index < 200; ++Index)
		{
			if (!FindRecord(Before[Index]))
			{
				Done.AddDefaulted_GetRef().Id = Before[Index];
				const FBCMissionDef* Earlier = GetLibrary().Find(Before[Index]);
				Before.Append(Earlier ? Earlier->NeedMissions : TArray<FName>());
			}
		}
	}
	if (const UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(this))
	{
		Replay = Online->GetReplay(ReplayCrew);
	}
	Found.SetNumZeroed(FMath::DivideAndRoundUp(GetLibrary().GetCollectibles().Num(), 8));
	Encounters = MakeShared<FBCEncounterDirector>(*this);
	// A new game travels to a new world, where no title page stands: the same short wait there as in ServerSecond.
	ChapterReady = GetWorld()->GetTimeSeconds() + (BCTestMap::IsTownGame(GetWorld()) ? 1.0 : static_cast<double>(UBCMissionSettings::Get().FirstSeconds));
	Listen(TEXT("BC.Event.Combat"));
	Listen(TEXT("BC.Event.Character"));
	Listen(TEXT("BC.Event.Robbery"));
	Listen(TEXT("BC.Event.Interaction"));
	Listen(TEXT("BC.Event.Player.Left"));
	Listen(TEXT("BC.Event.Economy.Slept"));
	Listen(TEXT("BC.Event.Law.Cleared"));
	Listen(TEXT("BC.Event.Law.Custody"));
	Listen(TEXT("BC.Event.Life.FileDone"));
}

void UBCMissionsComponent::EndPlay(const EEndPlayReason::Type Reason)
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		for (const TPair<FGameplayTag, FDelegateHandle>& Pair : Listening)
		{
			Events->StopListening(Pair.Key, Pair.Value);
		}
	}
	Listening.Reset();
	if (UBCInteractionServiceBase* Interaction = UBCInteractionServiceBase::Get(this))
	{
		Interaction->UnregisterProvider(this);
	}
	Super::EndPlay(Reason);
}

void UBCMissionsComponent::Listen(const TCHAR* TagName)
{
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(TagName, false);
	if (Events && Tag.IsValid())
	{
		Listening.Emplace(Tag, Events->Listen(Tag, FBCEventDelegate::FDelegate::CreateUObject(this, &UBCMissionsComponent::OnEvent)));
	}
}

void UBCMissionsComponent::Raise(const TCHAR* TagName, FName Name, float Amount, AActor* Instigator, const FVector& Position) const
{
	const FGameplayTag Tag = FGameplayTag::RequestGameplayTag(TagName, false);
	UBCEventSubsystem* Events = UBCEventSubsystem::Get(this);
	if (Events && Tag.IsValid())
	{
		Events->Broadcast(Tag, Instigator, nullptr, Position, Name, Amount);
	}
}

void UBCMissionsComponent::OnEvent(const FBCEvent& Event)
{
	if (Event.Id.GetTagName() == TEXT("BC.Event.Player.Left"))
	{
		if (APlayerState* Player = Cast<APlayerState>(Event.Instigator))
		{
			for (ABCMissionRun* Run : GetRuns())
			{
				Run->RemoveMember(Player);
			}
		}
		return;
	}
	if (Event.Id.GetTagName() == TEXT("BC.Event.Economy.Slept") || Event.Id.GetTagName() == TEXT("BC.Event.Law.Cleared") || Event.Id.GetTagName() == TEXT("BC.Event.Law.Custody"))
	{
		// Waking up, a chase that is over, a cell: a moment to look round first.
		const float Short = UBCMissionSettings::Get().ShortRestSeconds;
		APlayerState* Player = Event.Instigator ? const_cast<APlayerState*>(BCMissionWorld::PlayerOf(Event.Instigator)) : nullptr;
		if (Player && Encounters.IsValid())
		{
			QuietUntil = FMath::Max(QuietUntil, GetWorld()->GetTimeSeconds() + Short);
			Encounters->Rest(Player, Short);
		}
		return;
	}
	if (Event.Id.GetTagName() == TEXT("BC.Event.Robbery.Done"))
	{
		CountOwnRobbery(Event);
	}
	// A copy: what happens may end a run.
	for (ABCMissionRun* Run : GetRuns())
	{
		if (IsValid(Run))
		{
			Run->HandleEvent(Event);
		}
	}
}

void UBCMissionsComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const double Now = GetWorld()->GetTimeSeconds();
	if (IsServer() && Now >= NextSecond)
	{
		NextSecond = Now + 1.0;
		ServerSecond();
	}
	else if (IsServer() && !IsReplay() && IsOpeningDue())
	{
		// It is dark until the first scene: not up to a second more.
		UpdateOpening();
	}
	if (GetNetMode() != NM_DedicatedServer && Now >= NextLocal)
	{
		if (Next.Id.IsNone())
		{
			// Asked again the next time a chapter is due.
			AnsweredChapter = NAME_None;
		}
		NextLocal = Now + 0.4;
		UpdateLocalCollectibles();
	}
}

// ---------------------------------------------------------------- runs

const TArray<ABCMissionRun*> UBCMissionsComponent::GetRuns() const
{
	TArray<ABCMissionRun*> Result;
	for (ABCMissionRun* Run : Runs)
	{
		if (IsValid(Run))
		{
			Result.Add(Run);
		}
	}
	return Result;
}

void UBCMissionsComponent::RegisterRun(ABCMissionRun* Run)
{
	Runs.AddUnique(Run);
}

void UBCMissionsComponent::UnregisterRun(ABCMissionRun* Run)
{
	Runs.Remove(Run);
}

ABCMissionRun* UBCMissionsComponent::FindRunOf(const APlayerState* Player) const
{
	ABCMissionRun* Encounter = nullptr;
	for (ABCMissionRun* Run : Runs)
	{
		if (IsValid(Run) && !Run->IsOver() && Run->IsMember(Player))
		{
			const FBCMissionDef* Def = Run->GetDef();
			if (Def && !Def->bEncounter)
			{
				return Run;
			}
			Encounter = Run;
		}
	}
	return Encounter;
}

bool UBCMissionsComponent::IsRunning(FName Mission) const
{
	return Runs.ContainsByPredicate([Mission](const ABCMissionRun* Run) { return IsValid(Run) && !Run->IsOver() && Run->MissionId == Mission; });
}

bool UBCMissionsComponent::IsMissionActor(const AActor* Actor) const
{
	if (!Actor)
	{
		return false;
	}
	for (const ABCMissionRun* Run : Runs)
	{
		if (IsValid(Run) && Run->Owns(Actor))
		{
			return true;
		}
	}
	return Givers.ContainsByPredicate([Actor](const FGiver& Giver) { return Giver.Actor == Actor; }) || Leftovers.ContainsByPredicate([Actor](const FLeftover& Item) { return Item.Actor == Actor; });
}

bool UBCMissionsComponent::IsGiver(const AActor* Actor) const
{
	if (!Actor)
	{
		return false;
	}
	return Offers.ContainsByPredicate([Actor](const FBCMissionOffer& Offer) { return Offer.Giver == Actor; }) || Runs.ContainsByPredicate([Actor](const ABCMissionRun* Run)
	{
		const FBCStageDef* Stage = IsValid(Run) ? Run->GetStage() : nullptr;
		if (Stage && Run->IsWaitingGiver(Actor))
		{
			return true;
		}
		return Stage && Stage->Type == EBCStageType::Dialogue && Run->Markers.ContainsByPredicate([Actor](const FBCMissionMarker& Marker) { return Marker.Actor == Actor; });
	});
}

bool UBCMissionsComponent::IsFightingCrooks(const AActor* Shooter) const
{
	return Runs.ContainsByPredicate([Shooter](ABCMissionRun* Run) { return IsValid(Run) && Run->IsFightingCrooks(Shooter); });
}

bool UBCMissionsComponent::HoldsPlace(FName Place) const
{
	return Runs.ContainsByPredicate([Place](const ABCMissionRun* Run) { return IsValid(Run) && Run->HoldsPlace(Place); });
}

bool UBCMissionsComponent::KeepsOpen(FName Place) const
{
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	// In the small game a minute is an hour: whoever looks round first would stand before a locked bank with "Go to the bank".
	return (State && ((State->Hour >= 7.f && State->Hour < 20.f) || BCTestMap::IsTownGame(GetWorld())) && HoldsPlace(Place)) || Runs.ContainsByPredicate([Place](const ABCMissionRun* Run) { return IsValid(Run) && Run->LeadsInside(Place); });
}

bool UBCMissionsComponent::WantsRobbery(FName Place) const
{
	return Runs.ContainsByPredicate([Place](const ABCMissionRun* Run) { return IsValid(Run) && Run->WantsRobbery(Place); });
}

ABCMissionRun* UBCMissionsComponent::StartRun(const FBCMissionDef& Def, APlayerState* Starter, const TArray<APlayerState*>& Crew, const FVector& Anchor, const FBCMissionCheckpoint* Saved)
{
	if (!IsServer() || !Starter || IsRunning(Def.Id))
	{
		return nullptr;
	}
	// An encounter gives way to a mission.
	for (APlayerState* Player : Crew)
	{
		if (ABCMissionRun* Old = FindRunOf(Player))
		{
			const FBCMissionDef* OldDef = Old->GetDef();
			if (OldDef && OldDef->bEncounter && !Def.bEncounter)
			{
				if (Old->Members.Num() > 1)
				{
					Old->RemoveMember(Player, true);
				}
				else
				{
					Old->GiveUp();
				}
			}
			else
			{
				return nullptr;
			}
		}
	}
	ReleaseGivers(Def.Id);
	FActorSpawnParameters Parameters;
	Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABCMissionRun* Run = GetWorld()->SpawnActor<ABCMissionRun>(ABCMissionRun::StaticClass(), FTransform::Identity, Parameters);
	if (Run)
	{
		Run->Begin(this, Def, ++LastSerial, Starter, Crew, Anchor, Saved);
		UpdateOffers();
	}
	return Run;
}

bool UBCMissionsComponent::StartMission(FName MissionId, APlayerState* By)
{
	const FBCMissionDef* Def = GetLibrary().Find(MissionId);
	const APawn* Person = BCMissionWorld::PersonOf(By);
	FString Refusal;
	if (!IsServer() || !Def || !Person || !IsAvailable(*Def, By, Refusal) || !Refusal.IsEmpty() || !BCMissionWorld::IsAtLarge(By))
	{
		return false;
	}
	const ABCMissionRun* Mine = FindRunOf(By);
	const FBCMissionDef* MineDef = Mine ? Mine->GetDef() : nullptr;
	if (MineDef && !MineDef->bEncounter)
	{
		return false;
	}
	int32 Running = 0;
	bool bStoryRuns = false;
	for (const ABCMissionRun* Run : Runs)
	{
		const FBCMissionDef* Other = IsValid(Run) && !Run->IsOver() ? Run->GetDef() : nullptr;
		Running += Other && !Other->bEncounter ? 1 : 0;
		bStoryRuns |= Other && Other->bStory;
	}
	if (Running >= UBCMissionSettings::Get().MaxMissions || (Def->bStory && bStoryRuns))
	{
		return false;
	}

	TArray<APlayerState*> Crew = { By };
	for (APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		const APawn* Friend = Player && Player != By && !Player->IsInactive() ? BCMissionWorld::PersonOf(Player) : nullptr;
		const ABCMissionRun* Theirs = Friend ? FindRunOf(Player) : nullptr;
		const FBCMissionDef* TheirDef = Theirs ? Theirs->GetDef() : nullptr;
		if (!Friend || (TheirDef && !TheirDef->bEncounter))
		{
			continue;
		}
		// Nobody is pulled out of a chase, a cell or their own blood. They are invited, and can follow.
		const IBCLawInterface* Law = IBCLawInterface::Get(this);
		// In Grapevine everybody is in the same job, however they are just now.
		if (!BCTestMap::IsTownGame(GetWorld()) && (!BCMissionWorld::IsAble(Friend) || BCMissionWorld::HeatOf(Player) >= 1.f || (Law && Law->GetCustody(Player) != EBCCustody::Free)))
		{
			continue;
		}
		// The story belongs to everybody; other work to those who are there.
		if (Def->bStory || BCTestMap::IsTownGame(GetWorld()) || FVector::Dist(Friend->GetActorLocation(), Person->GetActorLocation()) < UBCMissionSettings::Get().StartRadius * 100.0)
		{
			Crew.Add(Player);
		}
	}
	return StartRun(*Def, By, Crew, Person->GetActorLocation()) != nullptr;
}

bool UBCMissionsComponent::JoinRun(APlayerState* Player, int32 Serial)
{
	const ABCMissionRun* Old = FindRunOf(Player);
	for (ABCMissionRun* Run : GetRuns())
	{
		if (Run->Serial == Serial && Run != Old && !Run->IsOver())
		{
			if (Old)
			{
				const FBCMissionDef* OldDef = Old->GetDef();
				if (!OldDef || !OldDef->bEncounter)
				{
					return false;
				}
				const_cast<ABCMissionRun*>(Old)->RemoveMember(Player, true);
			}
			return Run->AddMember(Player);
		}
	}
	return false;
}

bool UBCMissionsComponent::ClaimWorld(ABCMissionRun* Run)
{
	if (WorldOwner.IsValid() && WorldOwner != Run && !WorldOwner->IsOver())
	{
		return false;
	}
	WorldOwner = Run;
	return true;
}

void UBCMissionsComponent::ReleaseWorld(ABCMissionRun* Run)
{
	if (WorldOwner == Run)
	{
		WorldOwner.Reset();
	}
}

void UBCMissionsComponent::OnCheckpoint(ABCMissionRun* Run)
{
	// ExportSave asks the run for it; nothing to keep here. Only encounters are not worth remembering.
	UE_LOG(LogBC, Verbose, TEXT("%s: checkpoint at stage %d"), *Run->MissionId.ToString(), Run->GetCheckpoint().Stage);
	const FBCMissionDef* Def = Run->GetDef();
	UBCOnlineServiceBase* Keeper = Def && !Def->bEncounter ? UBCOnlineServiceBase::Get(this) : nullptr;
	if (Keeper)
	{
		Keeper->SaveSoon();
	}
}

bool UBCMissionsComponent::IsListening(const APlayerState* Player) const
{
	const ABCMissionRun* Run = Player ? FindRunOf(Player) : nullptr;
	return Run && Run->IsListening() && !BCMissionWorld::VehicleOf(BCMissionWorld::PersonOf(Player));
}

bool UBCMissionsComponent::IsHushed(const FVector& Where) const
{
	constexpr double Reach = 6000.0;
	if (GetWorld()->GetTimeSeconds() < HushedUntil && FVector::DistSquared(Where, HushedAt) < FMath::Square(Reach))
	{
		return true;
	}
	for (const ABCMissionRun* Run : Runs)
	{
		if (!IsValid(Run) || !Run->IsHushed())
		{
			continue;
		}
		for (const APlayerState* Player : Run->Members)
		{
			const APawn* Person = Player ? BCMissionWorld::PersonOf(Player) : nullptr;
			if (Person && FVector::DistSquared(Where, Person->GetActorLocation()) < FMath::Square(Reach))
			{
				return true;
			}
		}
	}
	return false;
}

void UBCMissionsComponent::OnRunOver(ABCMissionRun* Run, bool bPassed)
{
	const APawn* Mourner = Run->IsHushed() && Run->Members.Num() > 0 && Run->Members[0] ? BCMissionWorld::PersonOf(Run->Members[0]) : nullptr;
	if (Mourner)
	{
		HushedUntil = GetWorld()->GetTimeSeconds() + 60.0;
		HushedAt = Mourner->GetActorLocation();
	}
	if (IsReplay())
	{
		// Finished or given up: back to the game itself.
		ReplayEnds = GetWorld()->GetTimeSeconds() + 2.0;
		return;
	}
	const FBCMissionDef* Def = Run->GetDef();
	if (Def && !bPassed)
	{
		// Given up is turned down.
		RefuseOffer(Def->Id);
		AloneAfter = GetWorld()->GetTimeSeconds() + 60.0;
	}
	if (Def && Def->bEncounter && Encounters.IsValid())
	{
		Encounters->OnOver(*Run, bPassed);
		const float Short = UBCMissionSettings::Get().ShortRestSeconds;
		QuietUntil = FMath::Max(QuietUntil, GetWorld()->GetTimeSeconds() + Short);
		for (APlayerState* Player : Run->Members)
		{
			if (Player)
			{
				Encounters->Rest(Player, Short * 2.f);
			}
		}
	}
	else
	{
		ChapterReady = GetWorld()->GetTimeSeconds() + 12.0;
		QuietUntil = GetWorld()->GetTimeSeconds() + UBCMissionSettings::Get().RestSeconds;
		for (APlayerState* Player : Run->Members)
		{
			if (Player && Encounters.IsValid())
			{
				// Two to three minutes of the open world, before the world comes to them.
				Encounters->Rest(Player, UBCMissionSettings::Get().RestSeconds + FMath::FRandRange(50.f, 110.f));
			}
		}
		if (Def && !bPassed && Def->bStory)
		{
			// Given up: no nagging.
			Postponed = Def->Id;
			PostponedUntil = GetWorld()->GetTimeSeconds() + UBCMissionSettings::Get().PostponeSeconds;
			// Its hour is not what it waits for now.
			bPostponedForHour = false;
		}
		if (UBCOnlineServiceBase* Keeper = bPassed ? UBCOnlineServiceBase::Get(this) : nullptr)
		{
			// The job and its money are never lost again.
			Keeper->SaveSoon();
		}
	}
	UpdateOffers();
}

void UBCMissionsComponent::OweWeapons(const FBCOwedWeapons& Weapons)
{
	OwedWeapons.Add(Weapons);
	PayWeapons();
}

void UBCMissionsComponent::PayWeapons()
{
	for (int32 Index = OwedWeapons.Num() - 1; Index >= 0; --Index)
	{
		const FBCOwedWeapons& Owed = OwedWeapons[Index];
		IBCCombatantInterface* Combatant = nullptr;
		for (TActorIterator<APawn> It(GetWorld()); It && !Combatant; ++It)
		{
			const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(*It);
			if (!Person || !Person->IsPlayerSide() || Person->GetCastId() != Owed.CastId)
			{
				continue;
			}
			const APlayerState* Player = BCMissionWorld::PlayerOf(*It);
			const ABCMissionRun* Run = Player ? FindRunOf(Player) : nullptr;
			if (!Run || !Run->IsDisarmed())
			{
				Combatant = IBCCombatantInterface::Get(*It);
			}
		}
		if (!Combatant)
		{
			continue;
		}
		// What they found meanwhile stays with them.
		TArray<FBCLoadoutEntry> Loadout = Owed.Loadout;
		TArray<FBCLoadoutEntry> Extra;
		Combatant->GetLoadout(Extra);
		for (const FBCLoadoutEntry& Entry : Extra)
		{
			FBCLoadoutEntry* Same = Loadout.FindByPredicate([&Entry](const FBCLoadoutEntry& Item) { return Item.Weapon == Entry.Weapon; });
			if (Same)
			{
				Same->Reserve += Entry.Clip + Entry.Reserve;
			}
			else
			{
				Loadout.Add(Entry);
			}
		}
		Combatant->SetLoadout(Loadout, Owed.Equipped);
		OwedWeapons.RemoveAt(Index);
	}
}

// ---------------------------------------------------------------- what missions change

const FBCMissionRecord* UBCMissionsComponent::FindRecord(FName Id) const
{
	return Done.FindByPredicate([Id](const FBCMissionRecord& Record) { return Record.Id == Id; });
}

void UBCMissionsComponent::RecordDone(const FBCMissionDef& Def, FName Ending, uint8 Medals, float Seconds, APlayerState* Leader)
{
	if (Def.bEncounter)
	{
		return;
	}
	FBCMissionRecord* Record = Done.FindByPredicate([&Def](const FBCMissionRecord& Item) { return Item.Id == Def.Id; });
	if (!Record)
	{
		Record = &Done.AddDefaulted_GetRef();
		Record->Id = Def.Id;
	}
	Record->Ending = Ending;
	if (Leader && !Def.bStory)
	{
		const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
		LastSide = Def.Id;
		LastSideHours = State ? State->GetTotalHours() : 0.0;
	}
	else if (Leader)
	{
		LastSide = NAME_None;
	}
	Record->Medals |= Medals;
	const uint16 Time = static_cast<uint16>(FMath::Clamp(Seconds, 1.f, 65535.f));
	Record->BestSeconds = Record->BestSeconds == 0 ? Time : FMath::Min(Record->BestSeconds, Time);
}

int32 UBCMissionsComponent::ApplyEffects(const FBCEffectsDef& Effects, const TArray<TObjectPtr<APlayerState>>& Members, APlayerState* Leader)
{
	if (!IsServer())
	{
		return 0;
	}
	for (const TPair<FName, FString>& Pair : Effects.Flags)
	{
		SetFlag(Pair.Key, Pair.Value);
	}
	AddFame(Effects.Fame);
	AddSympathy(Effects.Sympathy);

	const int32 Heads = FMath::Max(1, Members.Num());
	const double Factor = (1.0 + UBCMissionSettings::Get().ShareBonus * (Heads - 1)) / Heads;
	const int64 Each = FMath::RoundToInt64(Effects.Money * 100.0 * (Effects.Money >= 0.0 ? Factor : 1.0 / Heads));
	int32 Turn = 0;
	for (APlayerState* Player : Members)
	{
		if (ABCPlayerState* Member = Cast<ABCPlayerState>(Player))
		{
			if (!Member->AddMoney(Each) && Each < 0)
			{
				// Not enough: everything they have.
				Member->AddMoney(-Member->Money);
			}
		}
		if (Effects.Heat != 0.f)
		{
			BCMissionWorld::SetHeat(Player, FMath::Clamp(BCMissionWorld::HeatOf(Player) + Effects.Heat, 0.f, 5.f));
		}
		if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(BCMissionWorld::PersonOf(Player)))
		{
			for (const FName Weapon : Effects.Weapons)
			{
				Combatant->GiveWeapon(Weapon, Weapon == TEXT("dynamite") || Weapon == TEXT("molotov") || Weapon == TEXT("tear_gas") ? 3 : 60, false);
			}
		}
	}
	for (const TPair<FName, int32>& Pair : Effects.Items)
	{
		// Handed round one by one.
		for (int32 Index = 0; Members.Num() > 0 && Index < FMath::Min(Pair.Value, 50); ++Index)
		{
			BCMissionWorld::ChangeItem(Members[Turn++ % Members.Num()], Pair.Key, 1);
		}
	}
	if (IBCLifeInterface* Life = IBCLifeInterface::Get(this))
	{
		for (const TPair<FName, float>& Pair : Effects.Opinions)
		{
			for (const APlayerState* Player : Members)
			{
				const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
				if (Member)
				{
					Life->AddOpinion(Pair.Key, Member->CastId, Pair.Value);
				}
			}
		}
	}
	for (const TPair<FName, TMap<FName, float>>& Pair : Effects.Places)
	{
		BCMissionWorld::ChangePlace(GetWorld(), Pair.Key, Pair.Value);
	}
	for (const FName Safehouse : Effects.Safehouses)
	{
		if (IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this))
		{
			Economy->GiveSafehouse(Safehouse);
		}
		Raise(TEXT("BC.Event.Mission.Unlocked"), Safehouse, 0.f, Leader);
	}
	const APawn* Person = BCMissionWorld::PersonOf(Leader);
	for (const FName Model : Effects.Vehicles)
	{
		UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
		if (Vehicles && Person)
		{
			// It stands at the kerb, with the keys in it.
			FVector Where = Person->GetActorLocation() + Person->GetActorRightVector() * 900.0;
			float Yaw = 0.f;
			BCMissionWorld::Ground(GetWorld(), Where, EBCPlaceSlot::Road, Yaw, true);
			FBCVehicleSpawn Spawn;
			Spawn.Model = Model;
			Spawn.Transform = FTransform(FRotator(0.0, Yaw, 0.0), Where + FVector(0.0, 0.0, 30.0));
			Spawn.Owner = TEXT("player");
			Spawn.Fuel = 1.f;
			Vehicles->SpawnVehicle(Spawn);
		}
		Raise(TEXT("BC.Event.Mission.Unlocked"), Model, 1.f, Leader);
	}
	return static_cast<int32>(FMath::Clamp<int64>(Each, -100000000, 100000000));
}

void UBCMissionsComponent::SetFlag(FName Flag, const FString& Value)
{
	if (!IsServer() || Flag.IsNone())
	{
		return;
	}
	if (Value.IsEmpty() || Value == TEXT("false"))
	{
		Flags.Remove(Flag);
	}
	else
	{
		const bool bNew = !Flags.Contains(Flag);
		Flags.Add(Flag, Value);
		// What was chosen in a chance meeting is remembered by the people it concerns, as a finished mission is.
		IBCLifeInterface* Life = bNew && Flag.ToString().StartsWith(TEXT("enc_")) ? IBCLifeInterface::Get(this) : nullptr;
		if (Life)
		{
			Life->NotifyMissionDone(Flag, NAME_None);
		}
	}
}

bool UBCMissionsComponent::IsFlagOn(FName Flag, const FString& Wanted) const
{
	const FString Value = Flags.FindRef(Flag);
	const bool bOn = !Value.IsEmpty() && Value != TEXT("0");
	if (Wanted.IsEmpty() || Wanted == TEXT("true"))
	{
		return bOn;
	}
	return Wanted == TEXT("false") ? !bOn : Value == Wanted;
}

void UBCMissionsComponent::AddFame(float Points)
{
	if (IsServer() && Points != 0.f)
	{
		Fame = FMath::Clamp(Fame + Points, 0.f, 100.f);
		SendMood();
	}
}

void UBCMissionsComponent::AddSympathy(float Points)
{
	if (IsServer() && Points != 0.f)
	{
		Sympathy = FMath::Clamp(Sympathy + Points, 0.f, 100.f);
		SendMood();
	}
}

void UBCMissionsComponent::SendMood()
{
	IBCAIService* AI = IBCAIService::Get(this);
	const AGameStateBase* State = GetWorld()->GetGameState();
	if (!AI || !State)
	{
		return;
	}
	float Heat = 0.f;
	for (const APlayerState* Player : State->PlayerArray)
	{
		Heat = FMath::Max(Heat, BCMissionWorld::HeatOf(Player));
	}
	// What people think comes from what they have heard. Fame and Sympathy stay as conditions of missions, and as the mood where there is no legend.
	float Known = Fame / 100.f;
	float Liked = Sympathy / 100.f;
	if (const IBCLegendInterface* Legend = IBCLegendInterface::Get(this))
	{
		Legend->GetPublicMood(Known, Liked);
	}
	AI->SetPublicMood(Known, Liked, FMath::FloorToInt32(Heat));
}

void UBCMissionsComponent::SetEncountersBlocked(FName Source, bool bBlocked)
{
	if (bBlocked)
	{
		EncounterBlocks.Add(Source);
	}
	else
	{
		EncounterBlocks.Remove(Source);
	}
}

// ---------------------------------------------------------------- once a second

void UBCMissionsComponent::ServerSecond()
{
	AddPlayerComponents();
	if (const UBCUIServiceBase* Screen = GetNetMode() != NM_DedicatedServer ? UBCUIServiceBase::Get(GetLocalPlayer()) : nullptr; Screen && Screen->IsInTitle() && (!BCTestMap::IsSlice(GetWorld()) || BCTestMap::IsTownGame(GetWorld())))
	{
		// The world behind the title page is a picture. The story does not begin under it.
		// The first scene of the small game waits by itself until everybody in it is there (TickScene): no three seconds of dark on top.
		ChapterReady = FMath::Max(ChapterReady, GetWorld()->GetTimeSeconds() + (BCTestMap::IsTownGame(GetWorld()) ? 1.0 : static_cast<double>(UBCMissionSettings::Get().FirstSeconds)));
		return;
	}
	UpdateCrews();
	UpdateLeftovers();
	if (IsReplay())
	{
		PayWeapons();
		UpdateReplay();
		return;
	}
	TakeReplayMedals();
	UpdateOffers();
	UpdateGivers();
	GoOnWithoutGiver();
	UpdateDate();
	UpdateOpening();
	UpdateChapter();
	UpdateWait();
	PayWeapons();
	// A crew that is spread out goes on living while a chapter waits; a mission takes over from an encounter anyway.
	if (EncounterBlocks.IsEmpty() && (!BCTestMap::IsSlice(GetWorld()) || BCTestMap::IsTownGame(GetWorld())) && (Next.Id.IsNone() || BCMissionWorld::CountPlayers(GetWorld()) > 1))
	{
		Encounters->Update();
	}
}

void UBCMissionsComponent::AddPlayerComponents()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Player = It->Get();
		if (Player && !Player->FindComponentByClass<UBCMissionPlayerComponent>())
		{
			UBCMissionPlayerComponent* Component = NewObject<UBCMissionPlayerComponent>(Player, TEXT("MissionPlayer"));
			Component->RegisterComponent();
		}
	}
}

void UBCMissionsComponent::TellBegunAgain()
{
	UBCInteractionServiceBase* Things = BegunAgain.IsEmpty() ? nullptr : UBCInteractionServiceBase::Get(this);
	const AGameStateBase* State = GetWorld()->GetGameState();
	if (!Things || !State)
	{
		return;
	}
	bool bTold = false;
	for (const APlayerState* Player : State->PlayerArray)
	{
		if (APawn* Person = Player && !Player->IsInactive() ? BCMissionWorld::PersonOf(Player) : nullptr)
		{
			for (const FString& Title : BegunAgain)
			{
				Things->Notify(Person, FText::FromString(FString::Printf(TEXT("Start this job over: %s"), *Title)), false);
			}
			bTold = true;
		}
	}
	if (bTold)
	{
		BegunAgain.Reset();
	}
}

void UBCMissionsComponent::UpdateCrews()
{
	TellBegunAgain();
	const AGameStateBase* State = GetWorld()->GetGameState();
	for (APlayerState* Player : State->PlayerArray)
	{
		const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
		if (!Member || Member->IsInactive() || !BCMissionWorld::PersonOf(Member))
		{
			continue;
		}
		const bool bNew = !KnownPlayers.Contains(TWeakObjectPtr<APlayerState>(Player));
		if (bNew)
		{
			KnownPlayers.Add(TWeakObjectPtr<APlayerState>(Player));
		}
		if (FindRunOf(Player))
		{
			continue;
		}
		// Somebody who comes back to a job of their own that is waiting for them is not new to it, and goes there and nowhere else.
		const bool bExpected = Resuming.ContainsByPredicate([Member](const FResuming& Item) { return Item.Crew.Contains(Member->CastId); });
		for (ABCMissionRun* Run : GetRuns())
		{
			const FBCMissionDef* Def = Run->GetDef();
			if (!Def || Run->IsOver())
			{
				continue;
			}
			// Back after a lost line, or new in the game: straight into the work that is going on beside them.
			const APawn* Person = BCMissionWorld::PersonOf(Player);
			bool bBesideFriend = false;
			for (const APlayerState* Other : Run->Members)
			{
				const APawn* Friend = BCMissionWorld::PersonOf(Other);
				bBesideFriend |= Friend && Person && FVector::Dist(Friend->GetActorLocation(), Person->GetActorLocation()) < 8000.0;
			}
			const bool bTogether = BCTestMap::IsTownGame(GetWorld()) && !bExpected && !Def->bEncounter && !Run->HasLeft(Member->CastId);
			if (Run->WantsBack(Member->CastId) || bTogether || (bNew && !bExpected && !Def->bEncounter && (Def->bStory || bBesideFriend || BCTestMap::IsTownGame(GetWorld()))))
			{
				Run->AddMember(Player);
				break;
			}
		}
	}

	for (int32 Index = Resuming.Num() - 1; Index >= 0; --Index)
	{
		const FBCMissionDef* Def = GetLibrary().Find(Resuming[Index].Id);
		const double Waited = GetWorld()->GetTimeSeconds() - Resuming[Index].Since;
		// The crew it belongs to. If none of them comes back the story goes on with whoever is here, and other work is dropped.
		const bool bAnybody = Resuming[Index].Crew.IsEmpty() || Waited > 90.0;
		TArray<APlayerState*> Crew;
		for (APlayerState* Player : State->PlayerArray)
		{
			const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
			const ABCMissionRun* Busy = FindRunOf(Player);
			const bool bFree = !Busy || (Busy->GetDef() && Busy->GetDef()->bEncounter && Def && !Def->bEncounter);
			if (Member && bFree && !Member->IsInactive() && BCMissionWorld::PersonOf(Player) && (bAnybody || Resuming[Index].Crew.Contains(Member->CastId)))
			{
				Crew.Add(Player);
			}
		}
		if (!Def || IsRunning(Resuming[Index].Id) || (Waited > 90.0 && !Def->bStory))
		{
			Resuming.RemoveAt(Index);
		}
		else if (Crew.Num() > 0)
		{
			const TSharedPtr<FBCMissionCheckpoint> Saved = Resuming[Index].Point;
			if (StartRun(*Def, Crew[0], Crew, BCMissionWorld::PersonOf(Crew[0])->GetActorLocation(), Saved.Get()))
			{
				Resuming.RemoveAt(Index);
			}
		}
	}
}

void UBCMissionsComponent::PrepareReplay(const FBCMissionDef& Def)
{
	// What was decided in it the first time is not decided yet. What was decided before it stays.
	auto Forget = [this](const FBCEffectsDef& Effects)
	{
		for (const TPair<FName, FString>& Pair : Effects.Flags)
		{
			Flags.Remove(Pair.Key);
		}
	};
	Forget(Def.Rewards);
	for (const FBCStageDef& Stage : Def.Stages)
	{
		Forget(Stage.OnDone);
		Forget(Stage.OnFail);
		for (const FBCOptionDef& Option : Stage.Options)
		{
			Forget(Option.Effects);
		}
	}
	if (ABCGameState* State = GetWorld()->GetGameState<ABCGameState>())
	{
		// The days that were lived go on, or everything that waits for an hour would be confused. Only the calendar goes back.
		const float Hour = Def.Setup.Hour >= 0.f ? Def.Setup.Hour : 10.f;
		State->SetClock(State->Day + (Hour < State->Hour ? 1 : 0), Hour);
		State->SetDate(Def.RememberedDay < 0 ? Def.RememberedDay : FMath::Max(Def.AfterDay, 0));
	}
}

void UBCMissionsComponent::UpdateReplay()
{
	const double Now = GetWorld()->GetTimeSeconds();
	UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(this);
	const FBCMissionDef* Def = GetLibrary().Find(Replay);
	if (!Online)
	{
		return;
	}
	if (ReplayEnds > 0.0 || !Def)
	{
		if (Now >= ReplayEnds)
		{
			// Once. If the way back fails, it is tried again after a while.
			ReplayEnds = Now + 30.0;
			Online->EndReplay(ReplayMedals, ReplaySeconds);
		}
		return;
	}
	TArray<APlayerState*> Free;
	for (APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		if (Player && !Player->IsInactive() && BCMissionWorld::PersonOf(Player) && !FindRunOf(Player))
		{
			Free.Add(Player);
		}
	}
	ABCMissionRun* Running = nullptr;
	for (ABCMissionRun* Run : GetRuns())
	{
		Running = Run->MissionId == Replay && !Run->IsOver() ? Run : Running;
	}
	if (Running)
	{
		// Also after another machine has taken over and the run went on from its checkpoint.
		bReplayBegun = true;
		for (APlayerState* Player : Free)
		{
			Running->AddMember(Player);
		}
		return;
	}
	// The friends need a moment longer than the host to load.
	if (bReplayBegun || !Resuming.IsEmpty() || Free.IsEmpty() || (Free.Num() < ReplayCrew && Now < 45.0))
	{
		return;
	}
	PrepareReplay(*Def);
	bReplayBegun = StartRun(*Def, Free[0], Free, BCMissionWorld::PersonOf(Free[0])->GetActorLocation()) != nullptr;
	if (UBCInteractionServiceBase* Things = bReplayBegun ? UBCInteractionServiceBase::Get(this) : nullptr)
	{
		for (const APlayerState* Player : Free)
		{
			Things->Notify(BCMissionWorld::PersonOf(Player), FText::FromString(TEXT("Replay: you only keep new medals")), false);
		}
	}
}

void UBCMissionsComponent::TakeReplayMedals()
{
	UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(this);
	FName Id;
	uint8 Medals = 0;
	float Seconds = 0.f;
	if (!Online || !Online->TakeReplayResult(Id, Medals, Seconds))
	{
		return;
	}
	const FBCMissionDef* Def = GetLibrary().Find(Id);
	const FBCMissionRecord* Record = Def ? FindRecord(Id) : nullptr;
	if (Record)
	{
		// The ending stays the one of the story.
		RecordDone(*Def, FName(Record->Ending), Medals, Seconds, nullptr);
	}
}

void UBCMissionsComponent::AddLeftover(AActor* Actor)
{
	if (Actor && !Leftovers.ContainsByPredicate([Actor](const FLeftover& Item) { return Item.Actor == Actor; }))
	{
		FLeftover& Item = Leftovers.AddDefaulted_GetRef();
		Item.Actor = Actor;
		Item.Since = GetWorld()->GetTimeSeconds();
	}
}

void UBCMissionsComponent::UpdateLeftovers()
{
	const UBCMissionSettings& Settings = UBCMissionSettings::Get();
	const double Now = GetWorld()->GetTimeSeconds();
	for (int32 Index = Leftovers.Num() - 1; Index >= 0; --Index)
	{
		AActor* Actor = Leftovers[Index].Actor.Get();
		if (!Actor)
		{
			Leftovers.RemoveAt(Index);
			continue;
		}
		if (const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Actor))
		{
			bool bUsed = false;
			for (int32 Seat = 0; Seat < Car->GetNumSeats(); ++Seat)
			{
				bUsed |= BCMissionWorld::PlayerOf(Car->GetOccupant(Seat)) != nullptr;
			}
			if (bUsed)
			{
				// A player drives it: it is theirs now.
				Leftovers.RemoveAt(Index);
				continue;
			}
		}
		const double Distance = BCMissionWorld::DistanceToPlayers(GetWorld(), Actor->GetActorLocation());
		const bool bFar = Distance > Settings.CleanDistance * 100.0 && !BCMissionWorld::IsSeen(GetWorld(), Actor->GetActorLocation());
		const bool bOld = Now - Leftovers[Index].Since > Settings.CleanSeconds && Distance > 2500.0 && !BCMissionWorld::IsSeen(GetWorld(), Actor->GetActorLocation());
		if (bFar || bOld)
		{
			if (const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Actor))
			{
				// People inside go with it.
				for (int32 Seat = 0; Seat < Car->GetNumSeats(); ++Seat)
				{
					if (APawn* Rider = Car->GetOccupant(Seat))
					{
						Rider->Destroy();
					}
				}
			}
			Leftovers.RemoveAt(Index);
			Actor->Destroy();
		}
	}
}

// ---------------------------------------------------------------- offers

bool UBCMissionsComponent::IsStillHere(const FBCMissionDef& Def) const
{
	// Work with one of the gang does not lapse with the calendar while that person is alive in this playthrough. It ends with the chapter in which they are lost.
	static const TPair<const TCHAR*, const TCHAR*> LostIn[] = {
		TPair<const TCHAR*, const TCHAR*>(TEXT("sm_gang_ray_"), TEXT("st_10_red_beans")),
		TPair<const TCHAR*, const TCHAR*>(TEXT("sm_gang_wd_"), TEXT("st_24_cumies_birthday")),
		TPair<const TCHAR*, const TCHAR*>(TEXT("sm_gang_buck_"), TEXT("st_23_dexfield_park")),
		TPair<const TCHAR*, const TCHAR*>(TEXT("sm_gang_blanche_"), TEXT("st_23_dexfield_park")),
		TPair<const TCHAR*, const TCHAR*>(TEXT("sm_gang_third_july"), TEXT("st_23_dexfield_park")) };
	const FString Id = Def.Id.ToString();
	for (const TPair<const TCHAR*, const TCHAR*>& Entry : LostIn)
	{
		if (Id.StartsWith(Entry.Key))
		{
			return !IsMissionDone(Entry.Value);
		}
	}
	return false;
}

bool UBCMissionsComponent::IsMissionHour(const FBCMissionDef& Def) const
{
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	if (State && BCTestMap::IsTownGame(GetWorld()) && (Def.Id == BCTestMap::GetSliceMission(GetWorld()) || BCTestMap::IsOfferedHere(GetWorld(), Def.Id)) && State->Hour >= 5.5f && State->Hour < 19.f)
	{
		// The jobs of the small game: whoever looks round first is not sent away for them. A minute is an hour here.
		return true;
	}
	return Def.bEncounter || Def.Setup.Hour < 0.f || !State || FMath::Abs(BCMissionWorld::HoursApart(State->Hour, Def.Setup.Hour)) <= 3.f;
}

int32 UBCMissionsComponent::GetNextStoryDay() const
{
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	int32 Best = INDEX_NONE;
	if (State && State->GetDateDay() < 0)
	{
		// 1930: the next chapter does not wait for a day.
		return Best;
	}
	// The date stops there, so nobody can lie low until something that comes later.
	const FBCMissionDef* Chapter = BCTestMap::HasStory(GetWorld()) ? FindNextChapter() : nullptr;
	const int32 Limit = Chapter ? Chapter->AfterDay : MAX_int32;
	int32 SinceChapter = 0;
	for (int32 Index = Done.Num() - 1; Index >= 0; --Index)
	{
		const FBCMissionDef* Last = GetLibrary().Find(Done[Index].Id);
		if (Last && Last->bStory)
		{
			break;
		}
		++SinceChapter;
	}
	int32 Jobs = 0;
	for (const FBCMissionOffer& Offer : Offers)
	{
		const FBCMissionDef* Offered = GetLibrary().Find(Offer.Id);
		Jobs += Offered && !Offered->bStory ? 1 : 0;
	}
	for (const TSharedPtr<FBCMissionDef>& Def : GetLibrary().GetMissions())
	{
		// Also a job that is tied to its day, such as the last night before beer is legal: whoever lies low hears of it in time.
		const bool bLapses = Def->BeforeDay >= 0 && Def->bHasGiver && !IsStillHere(*Def) && BCTestMap::IsPlaceHere(GetWorld(), Def->GiverAt.Id) && !BCTestMap::IsTownGame(GetWorld());
		// Nobody has work for them now: a new job is news as well, but after four jobs the story is. Otherwise they would sleep from June to August and find eleven of them.
		const bool bWork = Jobs == 0 && SinceChapter < 4 && Def->bHasGiver && !Def->bQuiet;
		if (State && (Def->bStory || bLapses || bWork) && !IsMissionDone(Def->Id) && Def->AfterDay > State->GetDateDay() && Def->AfterDay <= Limit && HasGrounds(*Def) && (Best == INDEX_NONE || Def->AfterDay < Best))
		{
			Best = Def->AfterDay;
		}
	}
	return Best;
}

FString UBCMissionsComponent::GetRememberedDate() const
{
	if (!BCTestMap::HasStory(GetWorld()))
	{
		return FString();
	}
	for (const TSharedPtr<FBCMissionDef>& Def : GetLibrary().GetMissions())
	{
		if (Def->bStory && !IsMissionDone(Def->Id))
		{
			// The chapter that is running, or the one that comes next.
			return Def->AfterDay < 0 && Def->RememberedDay == 0 && HasGrounds(*Def) ? Def->Date : FString();
		}
	}
	return FString();
}

bool UBCMissionsComponent::HasGrounds(const FBCMissionDef& Def) const
{
	for (const FName Mission : Def.NeedMissions)
	{
		if (!IsMissionDone(Mission))
		{
			return false;
		}
	}
	for (const TPair<FName, FString>& Pair : Def.NeedFlags)
	{
		if (!IsFlagOn(Pair.Key, Pair.Value))
		{
			return false;
		}
	}
	return true;
}

void UBCMissionsComponent::CallWait(FName Mission, APlayerState* By)
{
	const FBCMissionDef* Def = GetLibrary().Find(Mission);
	const AGameStateBase* State = GetWorld()->GetGameState();
	if (!Def || !By || !State || !WaitCall.Mission.IsNone())
	{
		return;
	}
	WaitCall = FBCWaitCall();
	WaitCall.Mission = Mission;
	WaitCall.Hour = Def->Setup.Hour;
	WaitCall.Serial = static_cast<uint16>(++LastSerial);
	WaitCall.By = By;
	WaitCall.Agreed.Add(By);
	WaitCall.End = static_cast<float>(State->GetServerWorldTimeSeconds()) + 30.f;
	UpdateWait();
}

void UBCMissionsComponent::AnswerWait(APlayerState* Player, int32 Serial, bool bAgree)
{
	if (WaitCall.Mission.IsNone() || Serial != WaitCall.Serial || !Player)
	{
		return;
	}
	if (!bAgree)
	{
		// One who is busy is enough: it is their day as well.
		WaitCall = FBCWaitCall();
		return;
	}
	WaitCall.Agreed.AddUnique(Player);
	UpdateWait();
}

void UBCMissionsComponent::UpdateWait()
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	if (WaitCall.Mission.IsNone() || !State)
	{
		return;
	}
	bool bAll = true;
	for (const APlayerState* Player : State->PlayerArray)
	{
		bAll &= !Player || Player->IsInactive() || !BCMissionWorld::PersonOf(Player) || WaitCall.Agreed.Contains(Player);
	}
	if (bAll)
	{
		const FBCWaitCall Call = WaitCall;
		WaitCall = FBCWaitCall();
		if (const FBCMissionDef* Def = GetLibrary().Find(Call.Mission); Def && !IsMissionHour(*Def))
		{
			BCMissionWorld::PassTimeTo(GetWorld(), Call.Hour);
		}
		StartMission(Call.Mission, Call.By);
	}
	else if (State->GetServerWorldTimeSeconds() > WaitCall.End || !IsValid(WaitCall.By))
	{
		WaitCall = FBCWaitCall();
	}
}

bool UBCMissionsComponent::IsAvailable(const FBCMissionDef& Def, const APlayerState* For, FString& OutRefusal) const
{
	OutRefusal.Reset();
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	if ((!Def.bEncounter && IsMissionDone(Def.Id)) || IsRunning(Def.Id) || !State)
	{
		return false;
	}
	for (const FName Mission : Def.NeedMissions)
	{
		if (!IsMissionDone(Mission))
		{
			return false;
		}
	}
	for (const TPair<FName, FString>& Pair : Def.NeedFlags)
	{
		if (!IsFlagOn(Pair.Key, Pair.Value))
		{
			return false;
		}
	}
	if (State->GetDateDay() < 0 && !Def.bStory && !Def.bQuiet)
	{
		// In 1930 there is only the story: all other work belongs to 1932 and later.
		return false;
	}
	if ((Def.AfterDay >= 0 && State->GetDateDay() < Def.AfterDay) || (Def.BeforeDay >= 0 && State->GetDateDay() > Def.BeforeDay && !IsStillHere(Def)))
	{
		return false;
	}
	if (const IBCEconomyInterface* Economy = BCTestMap::IsTownGame(GetWorld()) ? IBCEconomyInterface::Get(this) : nullptr;
		Economy && Economy->GetRobberies().ContainsByPredicate([&Def](const FBCRobberyView& View) { return View.Taken > 0 && View.Phase != EBCRobberyPhase::Over && Def.Setup.Holds.Contains(View.Place); }))
	{
		// They are robbing it already, or getting away with the money. Begun now, the job would fill the drawers again. Either it counts as done soon (CountOwnRobbery), or it is offered again.
		return false;
	}
	float Heat = 0.f;
	int32 Players = 0;
	bool bWanted = Def.NeedCast.IsEmpty();
	for (const APlayerState* Player : State->PlayerArray)
	{
		if (Player && !Player->IsInactive())
		{
			++Players;
			Heat = FMath::Max(Heat, BCMissionWorld::HeatOf(Player));
			const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
			bWanted |= Member && Def.NeedCast.Contains(Member->CastId);
		}
	}
	if (For && Players > 1)
	{
		Heat = BCMissionWorld::HeatOf(For);
	}
	if (!bWanted && Players == 1)
	{
		TArray<APawn*> Partners;
		BCMissionWorld::GetPartners(GetWorld(), Partners);
		for (const APawn* Partner : Partners)
		{
			const IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(Partner);
			bWanted |= Person && Def.NeedCast.Contains(Person->GetCastId());
		}
	}
	if (!bWanted)
	{
		OutRefusal = FString::Printf(TEXT("Only %s can do this."), *BCMissionWorld::NiceName(Def.NeedCast[0]));
	}
	else if (Def.HeatMax >= 0.f && Heat > Def.HeatMax)
	{
		OutRefusal = TEXT("You can't do this while the police are after you.");
	}
	else if (!Def.NeedCharacter.IsNone() && Players == 1 && For)
	{
		const ABCPlayerState* Player = Cast<ABCPlayerState>(For);
		if (Player && Player->CastId != Def.NeedCharacter)
		{
			OutRefusal = FString::Printf(TEXT("They want to talk to %s."), *BCMissionWorld::NiceName(Def.NeedCharacter));
		}
	}
	return true;
}

bool UBCMissionsComponent::IsOpeningDue() const
{
	static const bool bNoOpening = FParse::Param(FCommandLine::Get(), TEXT("BCNoOpening"));
	return GetOwner()->HasAuthority() && !bOpeningSettled && OpeningWaits <= 0.0 && !bNoOpening && !GIsAutomationTesting && Done.IsEmpty() && Resuming.IsEmpty()
		&& BCTestMap::IsTownGame(GetWorld()) && !BCTestMap::IsLeftOut(GetWorld(), TEXT("intro"));
}

FVector UBCMissionsComponent::GiverPlace(const FBCMissionDef& Def) const
{
	if (Def.bHasGiver && Def.GiverAt.IsSet())
	{
		FVector Where = BCMissionWorld::PlaceToWorld(GetWorld(), Def.GiverAt, FVector::ZeroVector);
		float Yaw = 0.f;
		if (Def.GiverAt.Kind == FBCPlaceDef::EKind::Point)
		{
			// A bare point has no height, and the town lies sixty metres up: without this the mark would be deep in the ground until somebody is near.
			BCMissionWorld::Ground(GetWorld(), Where, Def.GiverAt.Slot, Yaw, false);
		}
		return Where;
	}
	if (Def.Setup.Teleport.IsSet())
	{
		return BCMissionWorld::PlaceToWorld(GetWorld(), Def.Setup.Teleport, FVector::ZeroVector);
	}
	for (const FBCStageDef& Stage : Def.Stages)
	{
		if (Stage.At.Kind == FBCPlaceDef::EKind::Location || Stage.At.Kind == FBCPlaceDef::EKind::Point)
		{
			return BCMissionWorld::PlaceToWorld(GetWorld(), Stage.At, FVector::ZeroVector);
		}
	}
	return FVector::ZeroVector;
}

AActor* UBCMissionsComponent::FindGiver(FName Mission) const
{
	const FGiver* Giver = Givers.FindByPredicate([Mission](const FGiver& Item) { return Item.Mission == Mission; });
	return Giver ? Giver->Actor.Get() : nullptr;
}

bool UBCMissionsComponent::IsTooAlike(const FBCMissionDef& Def) const
{
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	const FBCMissionDef* Last = LastSide.IsNone() || Def.Alike.IsEmpty() ? nullptr : GetLibrary().Find(LastSide);
	if (!State || !Last || BCTestMap::IsSlice(GetWorld()) || State->GetTotalHours() - LastSideHours > 24.0)
	{
		return false;
	}
	return Def.Alike.ContainsByPredicate([Last](const FName Word) { return Last->Alike.Contains(Word); });
}

void UBCMissionsComponent::LimitOffers(TArray<FBCMissionOffer>& InOut)
{
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	const UBCMissionSettings& Settings = UBCMissionSettings::Get();
	if (!State || BCTestMap::IsSlice(GetWorld()) || Settings.MaxOffers <= 0)
	{
		return;
	}
	TArray<const FBCMissionDef*> Side;
	for (const FBCMissionOffer& Offer : InOut)
	{
		const FBCMissionDef* Def = GetLibrary().Find(Offer.Id);
		if (Def && !Def->bStory)
		{
			Side.Add(Def);
		}
	}
	const double Now = State->GetTotalHours();
	if (Side.Num() > Settings.MaxOffers)
	{
		for (const FBCMissionDef* Def : Side)
		{
			const double* Since = OfferedSince.Find(Def->Id);
			if (Since && Def->BeforeDay < 0 && Now - *Since > Settings.OfferHours)
			{
				// It has had its time. To the end of the queue.
				OfferedSince.Remove(Def->Id);
				StoodBack.Remove(Def->Id);
				StoodBack.Add(Def->Id);
			}
		}
	}
	auto Rank = [this](const FBCMissionDef& Def)
	{
		const int32 Back = StoodBack.Find(Def.Id);
		return Def.BeforeDay >= 0 ? -1 : Back != INDEX_NONE ? 100000 + Back : Def.Turn > 0 ? Def.Turn : 1000 + FMath::Max(Def.AfterDay, 0);
	};
	Side.StableSort([&Rank](const FBCMissionDef& A, const FBCMissionDef& B) { return Rank(A) < Rank(B); });
	// Whatever is offered already stays, or a marker would vanish on the way to it.
	Side.StableSort([this](const FBCMissionDef& A, const FBCMissionDef& B) { return OfferedSince.Contains(A.Id) && !OfferedSince.Contains(B.Id); });
	Side.StableSort([](const FBCMissionDef& A, const FBCMissionDef& B) { return A.BeforeDay >= 0 && B.BeforeDay < 0; });
	TSet<FName> Kept;
	for (int32 Index = 0; Index < FMath::Min(Side.Num(), Settings.MaxOffers); ++Index)
	{
		Kept.Add(Side[Index]->Id);
		OfferedSince.FindOrAdd(Side[Index]->Id, Now);
	}
	InOut.RemoveAll([this, &Kept](const FBCMissionOffer& Offer)
	{
		const FBCMissionDef* Def = GetLibrary().Find(Offer.Id);
		return Def && !Def->bStory && !Kept.Contains(Offer.Id);
	});
	for (auto It = OfferedSince.CreateIterator(); It; ++It)
	{
		if (!Kept.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}
}

void UBCMissionsComponent::UpdateOffers()
{
	if (IsReplay())
	{
		return;
	}
	TArray<FBCMissionOffer> New;
	TSet<FName> Busy;
	const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	// The story first, then the side missions in the order of the files.
	TArray<const FBCMissionDef*> Ordered;
	for (const bool bStory : { true, false })
	{
		for (const TSharedPtr<FBCMissionDef>& Def : GetLibrary().GetMissions())
		{
			if (Def->bStory == bStory)
			{
				Ordered.Add(Def.Get());
			}
		}
	}
	const FName SliceMission = BCTestMap::IsSlice(GetWorld()) ? BCTestMap::GetSliceMission(GetWorld()) : NAME_None;
	if (BCTestMap::IsTownGame(GetWorld()))
	{
		// Opal Reeves has one job in the morning and another in the evening. Of two with the same person, the one whose hour it is.
		Ordered.StableSort([this](const FBCMissionDef& A, const FBCMissionDef& B) { return IsMissionHour(A) && !IsMissionHour(B); });
	}
	const bool bOpen = IsWorldOpen();
	for (const FBCMissionDef* Def : Ordered)
	{
		if (!SliceMission.IsNone() && Def->Id != SliceMission && (!bOpen || !BCTestMap::IsOfferedHere(GetWorld(), Def->Id)))
		{
			continue;
		}
		FString Refusal;
		const bool bWaiting = Def->bAuto && Def->Id == Postponed;
		if ((!Def->bHasGiver && !bWaiting) || !IsAvailable(*Def, nullptr, Refusal))
		{
			continue;
		}
		// One matter at a time with each person.
		const FName Who = !Def->GiverResident.IsNone() ? Def->GiverResident : FName(*Def->GiverName);
		if (Def->bHasGiver)
		{
			// The dead do not take their matter with them: whoever has come after them knows of it. The story waits for nobody.
			const IBCRippleInterface* Ripples = IBCRippleInterface::Get(this);
			FBCStandIn Heir;
			const bool bGone = !Def->bStory && Life && !Def->GiverResident.IsNone() && Life->IsResidentDead(Def->GiverResident) && !(!BCTestMap::IsTownGame(GetWorld()) && Ripples && Ripples->GetStandIn(Def->GiverResident, Heir) && Heir.bHere);
			if (Busy.Contains(Who) || bGone)
			{
				continue;
			}
			Busy.Add(Who);
		}
		FBCMissionOffer& Offer = New.AddDefaulted_GetRef();
		Offer.Id = Def->Id;
		Offer.Refusal = Refusal.IsEmpty() && IsTooAlike(*Def) ? FString(TEXT("Come back tomorrow.")) : Refusal;
		Offer.Giver = FindGiver(Def->Id);
		Offer.Position = Offer.Giver ? Offer.Giver->GetActorLocation() : GiverPlace(*Def);
	}
	LimitOffers(New);
	bool bSame = New.Num() == Offers.Num();
	for (int32 Index = 0; bSame && Index < New.Num(); ++Index)
	{
		const FBCMissionOffer& Old = Offers[Index];
		bSame = Old.Id == New[Index].Id && Old.Giver == New[Index].Giver && Old.Refusal == New[Index].Refusal && FVector::DistSquared(Old.Position, New[Index].Position) < FMath::Square(200.0);
	}
	if (!bSame)
	{
		Offers = MoveTemp(New);
	}
}

void UBCMissionsComponent::ReleaseGiver(FGiver& Giver)
{
	AActor* Actor = Giver.Actor.Get();
	if (!Giver.Resident.IsNone())
	{
		if (IBCLifeInterface* Life = IBCLifeInterface::Get(this))
		{
			if (Actor)
			{
				if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Actor))
				{
					Mind->ReleaseCommand();
				}
			}
			Life->ReturnResident(Giver.Resident, GiverReason);
		}
	}
	else if (Actor)
	{
		if (BCMissionWorld::IsSeen(GetWorld(), Actor->GetActorLocation()))
		{
			AddLeftover(Actor);
		}
		else
		{
			Actor->Destroy();
		}
	}
	Giver.Actor.Reset();
}

void UBCMissionsComponent::ReleaseGivers(FName Mission)
{
	for (int32 Index = Givers.Num() - 1; Index >= 0; --Index)
	{
		if (Givers[Index].Mission == Mission)
		{
			// The mission brings its own people: a stranger would stand there twice.
			if (Givers[Index].Resident.IsNone() && Givers[Index].Actor.IsValid())
			{
				// The job takes them over when it needs the same person, see TakeGiver. Otherwise they go after a moment, as before.
				Parting.Add(Givers[Index]);
				FTimerHandle Handle;
				GetWorld()->GetTimerManager().SetTimer(Handle, FTimerDelegate::CreateWeakLambda(this, [this, Left = Givers[Index].Actor]()
				{
					const int32 Still = Parting.IndexOfByPredicate([&Left](const FGiver& One) { return One.Actor == Left; });
					if (Still != INDEX_NONE)
					{
						Parting.RemoveAt(Still);
						if (Left.IsValid())
						{
							Left->Destroy();
						}
					}
				}), 1.f, false);
			}
			else
			{
				ReleaseGiver(Givers[Index]);
			}
			Givers.RemoveAt(Index);
		}
	}
}

APawn* UBCMissionsComponent::TakeGiver(FName Mission, const FBCAISpawn& Wanted)
{
	const FBCMissionDef* Def = GetLibrary().Find(Mission);
	const int32 Index = Parting.IndexOfByPredicate([Mission](const FGiver& One) { return One.Mission == Mission; });
	APawn* Person = Parting.IsValidIndex(Index) ? Cast<APawn>(Parting[Index].Actor.Get()) : nullptr;
	// The same person, without a gun, who stands where the job wants them.
	if (!Def || !Person || Wanted.Look != Def->GiverPreset || Wanted.Name != Def->GiverName || Wanted.Role != EBCAIRole::Civilian || !Wanted.Weapon.IsNone() || !BCMissionWorld::IsAble(Person)
		|| FVector::Dist2D(Person->GetActorLocation(), Wanted.Transform.GetLocation()) > 400.0)
	{
		return nullptr;
	}
	Parting.RemoveAt(Index);
	return Person;
}

void UBCMissionsComponent::UpdateGivers()
{
	for (int32 Index = Givers.Num() - 1; Index >= 0; --Index)
	{
		FGiver& Giver = Givers[Index];
		const bool bOffered = Offers.ContainsByPredicate([&Giver](const FBCMissionOffer& Offer) { return Offer.Id == Giver.Mission; });
		const AActor* Actor = Giver.Actor.Get();
		if (!bOffered || !Actor || BCMissionWorld::IsDead(Actor) || BCMissionWorld::DistanceToPlayers(GetWorld(), Actor->GetActorLocation()) > GiverSleep)
		{
			ReleaseGiver(Giver);
			Givers.RemoveAt(Index);
		}
		else if (!Giver.Greeting.IsEmpty() && BCMissionWorld::DistanceToPlayers(GetWorld(), Actor->GetActorLocation()) < 700.0)
		{
			if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Giver.Actor.Get()))
			{
				Mind->Say(Giver.Greeting);
			}
			Giver.Greeting.Reset();
		}
	}
	int32 Made = 0;
	// A copy: a giver who appears raises events, and the end of a chance meeting makes the list anew.
	const TArray<FBCMissionOffer> Known = Offers;
	for (const FBCMissionOffer& Offer : Known)
	{
		const FBCMissionDef* Def = GetLibrary().Find(Offer.Id);
		if (Made > 0 || !Def || !Def->bHasGiver || FindGiver(Offer.Id))
		{
			continue;
		}
		FVector Where = GiverPlace(*Def);
		if (BCMissionWorld::DistanceToPlayers(GetWorld(), Where) > GiverWake)
		{
			continue;
		}
		float Yaw = 0.f;
		if (!BCMissionWorld::Ground(GetWorld(), Where, Def->GiverAt.Slot, Yaw, false))
		{
			continue;
		}
		Yaw = Def->bGiverYaw ? Def->GiverYaw : Yaw;
		Where = BCMissionWorld::FreeSpot(GetWorld(), Where, nullptr);
		// Somebody looks there already: they come out of the nearest house and walk over.
		const FVector Stands = Where;
		if (!BCSight::IsStarting(GetWorld()) && BCSight::IsSeen(GetWorld(), Where))
		{
			TArray<const FBCBuildingInfo*> Houses;
			if (const UBCBuildingService* Buildings = UBCBuildingService::Get(this))
			{
				Buildings->GetBuildingsNear(Where, 5000.f, Houses);
			}
			double Nearest = FMath::Square(5000.0);
			for (const FBCBuildingInfo* House : Houses)
			{
				FVector Doorstep = House->Entrance.GetLocation();
				const double Away = FVector::DistSquared(Doorstep, Stands);
				if (Away < Nearest && BCMissionWorld::HasFloor(GetWorld(), Doorstep))
				{
					Nearest = Away;
					Where = Doorstep;
				}
			}
		}
		FGiver Giver;
		Giver.Mission = Def->Id;
		IBCLifeInterface* Life = IBCLifeInterface::Get(this);
		const bool bDead = Life && !Def->GiverResident.IsNone() && Life->IsResidentDead(Def->GiverResident);
		if (Life && !bDead && !Def->GiverResident.IsNone() && Life->IsResident(Def->GiverResident))
		{
			APawn* Resident = Life->BorrowResident(Def->GiverResident, GiverReason, FTransform(FRotator(0.0, Yaw, 0.0), Where));
			if (!Resident)
			{
				continue;
			}
			Giver.Resident = Def->GiverResident;
			Giver.Actor = Resident;
			if (FVector::Dist2D(Resident->GetActorLocation(), Stands) > (Stands == Where ? 1500.0 : 150.0))
			{
				if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Resident))
				{
					Mind->CommandMove(Stands, false, TFunction<void(bool)>());
				}
			}
		}
		else if (IBCAIService* AI = IBCAIService::Get(this))
		{
			FBCAISpawn Spawn;
			Spawn.Transform = FTransform(FRotator(0.0, Yaw, 0.0), Where);
			Spawn.Look = Def->GiverPreset;
			Spawn.Name = Def->GiverName;
			for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
			{
				const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
				if (Member && !Member->IsInactive() && Member->CastId == Def->GiverPreset)
				{
					// A friend is Buck, so nobody else can be: W.D. knows of the matter as well, and in the mission the friend has the part.
					Spawn.Look = TEXT("wd_jones");
					Spawn.Name = TEXT("W.D. Jones");
				}
			}
			Spawn.Id = FName(*(TEXT("giver_") + Def->Id.ToString()));
			Spawn.Seed = static_cast<int32>(GetTypeHash(Def->GiverName) & 0x7fffffff) | 1;
			Spawn.bEssential = true;
			const IBCRippleInterface* Ripples = bDead ? IBCRippleInterface::Get(this) : nullptr;
			FBCStandIn Heir;
			if (Ripples && Ripples->GetStandIn(Def->GiverResident, Heir) && Heir.bHere)
			{
				Spawn.Look = Heir.bFemale ? FName(TEXT("woman_town")) : FName(TEXT("man_town"));
				Spawn.Name = Heir.Name;
				Spawn.Seed = Heir.Seed;
				Giver.Greeting = Heir.Line;
			}
			Giver.Actor = AI->SpawnNPC(Spawn);
			IBCAIPerson* Mind = Stands != Where ? Cast<IBCAIPerson>(Giver.Actor.Get()) : nullptr;
			if (Mind)
			{
				Mind->CommandMove(Stands, false, TFunction<void(bool)>());
			}
		}
		if (Giver.Actor.IsValid())
		{
			Givers.Add(Giver);
			++Made;
		}
	}
	if (Made > 0)
	{
		UpdateOffers();
	}
}

void UBCMissionsComponent::CountOwnRobbery(const FBCEvent& Event)
{
	const FName Id = IsServer() && BCTestMap::IsTownGame(GetWorld()) ? BCTestMap::GetSliceMission(GetWorld()) : NAME_None;
	const FBCMissionDef* Def = Id.IsNone() ? nullptr : GetLibrary().Find(Id);
	if (!Def || IsReplay() || IsMissionDone(Id) || IsRunning(Id) || Event.Name.IsNone() || !Def->Setup.Holds.Contains(Event.Name))
	{
		return;
	}
	// The bank is robbed, and nobody had to be asked first. To be sent there once more would make no sense.
	RecordDone(*Def, NAME_None, 0, 600.f, nullptr);
	for (const TPair<FName, FString>& Pair : Def->Rewards.Flags)
	{
		SetFlag(Pair.Key, Pair.Value);
	}
	UpdateOffers();
	if (UBCOnlineServiceBase* Keeper = UBCOnlineServiceBase::Get(this))
	{
		Keeper->SaveSoon();
	}
}

void UBCMissionsComponent::GoOnWithoutGiver()
{
	const FName Id = BCTestMap::IsTownGame(GetWorld()) ? BCTestMap::GetSliceMission(GetWorld()) : NAME_None;
	const FBCMissionDef* Def = Id.IsNone() ? nullptr : GetLibrary().Find(Id);
	const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	if (!Def || !Life || Def->GiverResident.IsNone() || !Life->IsResidentDead(Def->GiverResident) || IsMissionDone(Id) || IsRunning(Id) || GetWorld()->GetTimeSeconds() < AloneAfter)
	{
		return;
	}
	// Nobody is left who could speak of the bank. As soon as the police are off, "Go to the bank" is the goal all the same, also for somebody who once walked away from him.
	// Whoever leaves it has a minute for something else.
	for (APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		if (Player && !Player->IsInactive() && !FindRunOf(Player) && StartMission(Id, Player))
		{
			return;
		}
	}
}

bool UBCMissionsComponent::AcceptOffer(APlayerState* Player, FName Id)
{
	const FBCMissionOffer* Offer = Offers.FindByPredicate([Id](const FBCMissionOffer& Item) { return Item.Id == Id; });
	const APawn* Person = BCMissionWorld::PersonOf(Player);
	if (!Offer || !Person || !Offer->Refusal.IsEmpty() || !BCMissionWorld::IsAble(Person))
	{
		return false;
	}
	// The one who gives it, or the place where a postponed chapter waits.
	const double Reach = Offer->Giver ? 800.0 : 2500.0;
	const FVector Where = Offer->Giver ? Offer->Giver->GetActorLocation() : FVector(Offer->Position);
	if (FVector::Dist2D(Person->GetActorLocation(), Where) > Reach)
	{
		return false;
	}
	const FBCMissionDef* Def = GetLibrary().Find(Id);
	if (Def && IsTooAlike(*Def))
	{
		return false;
	}
	if (Def && !IsMissionHour(*Def))
	{
		// Too early or too late. They said they would wait here: with others on the server everybody has to agree.
		CallWait(Id, Player);
		return true;
	}
	return StartMission(Id, Player);
}

void UBCMissionsComponent::RefuseOffer(FName Id)
{
	if (IsServer() && BCTestMap::IsTownGame(GetWorld()) && Id == BCTestMap::GetSliceMission(GetWorld()))
	{
		SetFlag(TEXT("town_open"), TEXT("true"));
	}
}

bool UBCMissionsComponent::IsWorldOpen() const
{
	return !BCTestMap::IsTownGame(GetWorld()) || GIsAutomationTesting || IsMissionDone(BCTestMap::GetSliceMission(GetWorld())) || Flags.Contains(TEXT("town_open"));
}

bool UBCMissionsComponent::IsMainWork(const FBCMissionDef& Def) const
{
	return Def.bStory || (BCTestMap::IsTownGame(GetWorld()) && Def.Id == BCTestMap::GetSliceMission(GetWorld()));
}

const FBCMissionDef* UBCMissionsComponent::FindNextChapter() const
{
	const FBCMissionDef* Best = nullptr;
	for (const TSharedPtr<FBCMissionDef>& Def : GetLibrary().GetMissions())
	{
		if (Def->bStory && !IsMissionDone(Def->Id) && HasGrounds(*Def) && (!Best || Def->AfterDay < Best->AfterDay))
		{
			Best = Def.Get();
		}
	}
	return Best;
}

void UBCMissionsComponent::GoToHourOf(const FBCMissionDef& Chapter)
{
	ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	if (!State || Chapter.Setup.Hour < 0.f || Done.IsEmpty())
	{
		return;
	}
	// An hour before: a minute to look round.
	const float Hour = FMath::Max(0.f, Chapter.Setup.Hour - 1.f);
	State->SetClock(State->Day + (Hour < State->Hour ? 1 : 0), Hour);
}

void UBCMissionsComponent::UpdateDate()
{
	ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	if (!State || !BCTestMap::HasStory(GetWorld()) || !Resuming.IsEmpty())
	{
		return;
	}
	// Up to the day of the chapter that comes next, or that is being played, and not beyond it.
	const FBCMissionDef* Chapter = FindNextChapter();
	if (Chapter && Chapter->RememberedDay < 0)
	{
		// 1930: from one chapter to the next, weeks pass that nobody plays. So nobody has to wait for the hour either.
		if (State->GetDateDay() != Chapter->RememberedDay)
		{
			GoToHourOf(*Chapter);
		}
		State->SetDate(Chapter->RememberedDay);
		return;
	}
	if (State->GetDateDay() < 0)
	{
		// Two years in prison are told by a card, not lived.
		if (Chapter)
		{
			GoToHourOf(*Chapter);
		}
		State->SetDate(0);
	}
	State->SetDateLimit(Chapter ? Chapter->AfterDay : MAX_int32);
}

FString UBCMissionsComponent::GetDateNote() const
{
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	const FBCMissionDef* Chapter = State && State->IsDateWaiting() ? FindNextChapter() : nullptr;
	if (!Chapter || Chapter->AfterDay < 0)
	{
		return FString();
	}
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const FBCLocation* Where = Chapter->bHasGiver && Data ? Data->FindLocation(Chapter->GiverAt.Id) : nullptr;
	const FString Start = Where ? FString::Printf(TEXT("Talk to %s at %s to start it."), *Chapter->GiverName, *Where->Name) : FString(TEXT("It starts by itself when the police aren't after you."));
	return FString::Printf(TEXT("The story continues with \"%s\". The date won't change until you've played it. %s"), *Chapter->Title, *Start);
}

void UBCMissionsComponent::UpdateOpening()
{
	static const FName Opening = TEXT("gv_opening");
	const double Now = GetWorld()->GetTimeSeconds();
	// Measurements stand at fixed places from the first second and want no scene: -BCNoOpening.
	static const bool bNoOpening = FParse::Param(FCommandLine::Get(), TEXT("BCNoOpening"));
	if (bOpeningSettled || bNoOpening || !BCTestMap::IsTownGame(GetWorld()) || GIsAutomationTesting)
	{
		return;
	}
	const FBCMissionDef* Def = GetLibrary().Find(Opening);
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	if (!Def || !Done.IsEmpty() || !Resuming.IsEmpty() || !State)
	{
		bOpeningSettled = true;
		return;
	}
	const UBCUIServiceBase* Screen = GetNetMode() != NM_DedicatedServer ? UBCUIServiceBase::Get(GetLocalPlayer()) : nullptr;
	if (Screen && Screen->GetPage() != EBCUIPage::None)
	{
		// The host is still choosing who to be. ChapterReady was last pushed on by the title page: a moment for the next page to open.
		ChapterReady = FMath::Max(ChapterReady, Now + 0.3);
		return;
	}
	if (Now < ChapterReady)
	{
		return;
	}
	// Friends who are in and still look at the page of the characters would have it over the scene. Half a minute, no more.
	TArray<FBCCrewMember> Friends;
	if (const UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(this))
	{
		Online->GetCrew(Friends);
	}
	const int32 Choosing = Friends.FilterByPredicate([](const FBCCrewMember& Friend) { return Friend.bChoosing; }).Num();
	OpeningWaits = Choosing > 0 && OpeningWaits <= 0.0 ? Now : OpeningWaits;
	if (Choosing > 0 && Now - OpeningWaits < 30.0)
	{
		if (UBCUIServiceBase* Host = Now >= NextWaitLine && GetNetMode() != NM_DedicatedServer ? UBCUIServiceBase::Get(GetLocalPlayer()) : nullptr)
		{
			// The same words again keep the note on the screen.
			NextWaitLine = Now + 2.0;
			Host->ShowToast(Choosing == 1 ? TEXT("Waiting for your friend to choose a character") : TEXT("Waiting for your friends to choose their characters"), EBCUITone::Plain, TEXT("person"), TEXT("waiting"));
		}
		return;
	}
	for (APlayerState* Player : State->PlayerArray)
	{
		const APawn* Person = Player && !Player->IsInactive() ? BCMissionWorld::PersonOf(Player) : nullptr;
		if (!Person || !BCMissionWorld::IsAble(Person))
		{
			continue;
		}
		if (BCMissionWorld::HeatOf(Player) >= 1.f || FindRunOf(Player))
		{
			// The game has begun without it.
			bOpeningSettled = true;
			return;
		}
		const UBCDataSubsystem* Data = bOpeningAgain ? UBCDataSubsystem::Get(this) : nullptr;
		const FBCLocation* Bank = Data ? Data->FindLocation(TEXT("grapevine_bank")) : nullptr;
		if (Bank && FVector::Dist2D(Bank->Position, Person->GetActorLocation()) > 15000.0)
		{
			// An older save, from before there was an opening: they have been on their way for long.
			bOpeningSettled = true;
			return;
		}
		if (BCTestMap::IsLeftOut(GetWorld(), TEXT("intro")))
		{
			// No scene: the name of the town over the street for four seconds, for everybody, and then one plays. Counts as seen, so that a saved game does not begin with it.
			bOpeningSettled = true;
			Done.AddDefaulted_GetRef().Id = Opening;
			for (const APlayerState* Member : State->PlayerArray)
			{
				if (UBCMissionPlayerComponent* Component = Member ? GetPlayerComponent(Member->GetPlayerController()) : nullptr)
				{
					Component->ClientTownTitle();
				}
			}
			TellTowns();
			UpdateOffers();
			return;
		}
		if (StartMission(Opening, Player))
		{
			bOpeningSettled = true;
			TellTowns();
			return;
		}
	}
}

void UBCMissionsComponent::TellTowns() const
{
	// On this day the Barrows have been in the newspapers for six weeks (docs/TIMELINE.md): their names are known, their faces hardly. So now and then somebody
	// in the street knows them, and each town makes up its own mind. Nobody has heard of the other six, and no police office gets a note.
	const TArray<FName> Barrows = { TEXT("clyde"), TEXT("bonnie"), TEXT("buck"), TEXT("blanche") };
	bool bHere = false;
	for (const APlayerState* Player : GetWorld()->GetGameState()->PlayerArray)
	{
		const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
		bHere |= Member && Barrows.Contains(Member->CastId);
	}
	IBCWordInterface* Word = IBCWordInterface::Get(this);
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	const FBCLocation* Joplin = Data ? Data->FindLocation(TEXT("joplin_hideout")) : nullptr;
	if (!bHere || !Word || !Joplin)
	{
		return;
	}
	FBCWordNote Note;
	Note.Kind = EBCWordKind::Report;
	Note.Crime = TEXT("escape");
	Note.Names = Barrows;
	Note.Place = TEXT("joplin_hideout");
	Note.Position = Joplin->Position;
	Note.Who = TEXT("the newspapers");
	Note.Weight = 0.3f;
	for (const TCHAR* Town : { TEXT("town_dallas"), TEXT("town_west_dallas") })
	{
		// As from the radio: that is not passed on again.
		Word->Learn(Note, Town, EBCWordChannel::Radio);
	}
}

void UBCMissionsComponent::UpdateChapter()
{
	const bool bSlice = BCTestMap::IsSlice(GetWorld());
	const FBCMissionDef* Opening = bSlice ? GetLibrary().Find(BCTestMap::GetSliceMission(GetWorld())) : nullptr;
	if (bSlice && (!Opening || !Opening->bStory))
	{
		// The story needs the whole country.
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	APlayerState* First = nullptr;
	int32 Present = 0;
	int32 Calm = 0;
	bool bStoryRuns = false;
	for (APlayerState* Player : State->PlayerArray)
	{
		const APawn* Person = Player && !Player->IsInactive() ? BCMissionWorld::PersonOf(Player) : nullptr;
		if (!Person)
		{
			continue;
		}
		++Present;
		const ABCMissionRun* Run = FindRunOf(Player);
		const FBCMissionDef* RunDef = Run ? Run->GetDef() : nullptr;
		bStoryRuns |= RunDef && RunDef->bStory;
		if (BCMissionWorld::IsAble(Person) && BCMissionWorld::IsAtLarge(Player) && BCMissionWorld::HeatOf(Player) < 1.f && !Run)
		{
			++Calm;
			First = First ? First : Player;
		}
	}
	// Half of them is enough: with six people in six places somebody is always in trouble.
	const bool bCalm = Resuming.IsEmpty() && !bStoryRuns && Calm > 0 && Calm * 2 >= Present;

	if (!Next.Id.IsNone())
	{
		const FBCMissionDef* Def = GetLibrary().Find(Next.Id);
		FString Refusal;
		if (!Def || !bCalm || !First || !IsAvailable(*Def, First, Refusal))
		{
			// Something came up. It waits for quieter times.
			Next = FBCNextChapter();
			ChapterReady = Now + 30.0;
			return;
		}
		int32 Later = 0;
		int32 Players = 0;
		for (const APlayerState* Player : State->PlayerArray)
		{
			Players += Player && !Player->IsInactive() ? 1 : 0;
			Later += Next.Later.Contains(Player) ? 1 : 0;
		}
		if (Later * 2 >= Players && Later > 0)
		{
			Postponed = Next.Id;
			PostponedUntil = Now + UBCMissionSettings::Get().PostponeSeconds;
			Next = FBCNextChapter();
			UpdateOffers();
			return;
		}
		if (State->GetServerWorldTimeSeconds() >= Next.Start)
		{
			const FName Id = Next.Id;
			const bool bAllReady = Next.Ready.Num() >= Players;
			Next = FBCNextChapter();
			Postponed = NAME_None;
			// The very first scene opens the game, whatever the clock says.
			if (!IsMissionHour(*Def) && !Done.IsEmpty())
			{
				if (!bAllReady)
				{
					// Nobody wants to wait for the hour. It comes back when the hour has come, or after a while.
					Postponed = Id;
					PostponedUntil = Now + UBCMissionSettings::Get().PostponeSeconds;
					bPostponedForHour = true;
					UpdateOffers();
					return;
				}
				BCMissionWorld::PassTimeTo(GetWorld(), Def->Setup.Hour);
			}
			if (!StartMission(Id, First))
			{
				ChapterReady = Now + 30.0;
			}
		}
		return;
	}
	if (!bCalm || !First || Now < ChapterReady)
	{
		return;
	}
	for (const TSharedPtr<FBCMissionDef>& Def : GetLibrary().GetMissions())
	{
		FString Refusal;
		const bool bHourCame = bPostponedForHour && IsMissionHour(*Def);
		// A slice has room for the chapter it was opened for.
		if ((bSlice && Def.Get() != Opening) || !Def->bAuto || (Def->Id == Postponed && Now < PostponedUntil && !bHourCame) || !IsAvailable(*Def, First, Refusal) || !Refusal.IsEmpty())
		{
			continue;
		}
		if (!bSlice && !Done.IsEmpty() && !IsMissionHour(*Def))
		{
			// Its hour has not come. Until then the time is theirs, and nobody is called in vain: it stands in the journal, and comes by itself.
			Postponed = Def->Id;
			PostponedUntil = Now + UBCMissionSettings::Get().PostponeSeconds;
			bPostponedForHour = true;
			if (ToldHourOf != Def->Id)
			{
				ToldHourOf = Def->Id;
				UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
				for (const APlayerState* Player : State->PlayerArray)
				{
					if (APawn* Person = Things && Player && !Player->IsInactive() ? BCMissionWorld::PersonOf(Player) : nullptr)
					{
						Things->Notify(Person, FText::FromString(FString::Printf(TEXT("The story continues around %s"), *BCMissionWorld::HourText(Def->Setup.Hour))), false);
					}
				}
			}
			UpdateOffers();
			return;
		}
		// The title of the next chapter never appears while the minute after a death lasts.
		if (!Done.IsEmpty() && (Now < QuietUntil || Now < HushedUntil))
		{
			return;
		}
		bPostponedForHour = false;
		Next.Id = Def->Id;
		Next.Later.Reset();
		Next.Ready.Reset();
		// The very first scene is the beginning of the game: nobody has to be asked.
		Next.Start = static_cast<float>(State->GetServerWorldTimeSeconds()) + (Done.IsEmpty() ? 1.f : UBCMissionSettings::Get().ChainSeconds);
		return;
	}
}

void UBCMissionsComponent::AnswerChapter(APlayerState* Player, bool bNow)
{
	if (Next.Id.IsNone() || !Player)
	{
		return;
	}
	if (bNow)
	{
		Next.Later.Remove(Player);
		Next.Ready.AddUnique(Player);
		// Only when everybody has said so; otherwise the time runs on.
		bool bAll = true;
		for (const APlayerState* Other : GetWorld()->GetGameState()->PlayerArray)
		{
			bAll &= !Other || Other->IsInactive() || !BCMissionWorld::PersonOf(Other) || Next.Ready.Contains(Other);
		}
		if (bAll)
		{
			Next.Start = static_cast<float>(GetWorld()->GetGameState()->GetServerWorldTimeSeconds());
		}
	}
	else
	{
		Next.Ready.Remove(Player);
		Next.Later.AddUnique(Player);
	}
}

// ---------------------------------------------------------------- collectibles

void UBCMissionsComponent::MarkFound(int32 Index)
{
	if (!Found.IsValidIndex(Index / 8))
	{
		Found.SetNumZeroed(Index / 8 + 1);
	}
	Found[Index / 8] |= static_cast<uint8>(1 << (Index % 8));
}

void UBCMissionsComponent::Collect(APlayerState* Player, int32 Index)
{
	const TArray<FBCCollectibleDef>& All = GetLibrary().GetCollectibles();
	const APawn* Person = BCMissionWorld::PersonOf(Player);
	if (!Person || !All.IsValidIndex(Index) || IsFound(Index))
	{
		return;
	}
	const FBCCollectibleDef& Def = All[Index];
	FVector Where = BCMissionWorld::PlaceToWorld(GetWorld(), Def.At, FVector::ZeroVector);
	float Yaw = 0.f;
	BCMissionWorld::Ground(GetWorld(), Where, Def.At.Slot, Yaw, false);
	if (FVector::Dist2D(Person->GetActorLocation(), Where) > 450.0 || FMath::Abs(Person->GetActorLocation().Z - Where.Z) > 600.0)
	{
		return;
	}
	MarkFound(Index);
	const TArray<TObjectPtr<APlayerState>> Finder = { Player };
	ApplyEffects(Def.Reward, Finder, Player);

	// The last one of a set is worth something to everybody.
	bool bWhole = true;
	int32 Size = 0;
	for (int32 Other = 0; Other < All.Num(); ++Other)
	{
		if (All[Other].Set == Def.Set)
		{
			++Size;
			bWhole &= IsFound(Other);
		}
	}
	if (bWhole)
	{
		FBCEffectsDef Prize;
		Prize.Money = Size * 6.0;
		Prize.Fame = 3.f;
		Prize.Sympathy = 4.f;
		Prize.Flags.Add(FName(*(TEXT("set_") + Def.Set.ToString())), TEXT("true"));
		TArray<TObjectPtr<APlayerState>> Everybody;
		for (APlayerState* Friend : GetWorld()->GetGameState()->PlayerArray)
		{
			if (Friend && !Friend->IsInactive())
			{
				Everybody.Add(Friend);
			}
		}
		ApplyEffects(Prize, Everybody, Player);
	}
	OnRep_Found();
}

// ---------------------------------------------------------------- saves

FString UBCMissionsComponent::ExportSave() const
{
	const TSharedRef<FJsonObject> Root = MakeShared<FJsonObject>();

	FBCEffectsDef FlagsOnly;
	FlagsOnly.Flags = Flags;
	Root->SetObjectField(TEXT("state"), FlagsOnly.ToJson());
	Root->SetNumberField(TEXT("fame"), Fame);
	Root->SetNumberField(TEXT("sympathy"), Sympathy);
	Root->SetStringField(TEXT("postponed"), Postponed.ToString());

	TArray<TSharedPtr<FJsonValue>> DoneValues;
	for (const FBCMissionRecord& Record : Done)
	{
		const TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("id"), Record.Id.ToString());
		Object->SetStringField(TEXT("ending"), Record.Ending.ToString());
		Object->SetNumberField(TEXT("medals"), Record.Medals);
		Object->SetNumberField(TEXT("best"), Record.BestSeconds);
		DoneValues.Add(MakeShared<FJsonValueObject>(Object));
	}
	Root->SetArrayField(TEXT("done"), DoneValues);

	// By name: the next version may have more of them.
	TArray<TSharedPtr<FJsonValue>> FoundValues;
	const TArray<FBCCollectibleDef>& All = GetLibrary().GetCollectibles();
	for (int32 Index = 0; Index < All.Num(); ++Index)
	{
		if (IsFound(Index))
		{
			FoundValues.Add(MakeShared<FJsonValueString>(All[Index].Id.ToString()));
		}
	}
	Root->SetArrayField(TEXT("found"), FoundValues);

	if (Encounters.IsValid())
	{
		const TSharedRef<FJsonObject> Met = MakeShared<FJsonObject>();
		TArray<FName> Keys;
		Encounters->Last.GetKeys(Keys);
		Keys.Sort(FNameLexicalLess());
		for (const FName Key : Keys)
		{
			Met->SetNumberField(Key.ToString(), FMath::RoundToDouble(Encounters->Last[Key]));
		}
		Root->SetObjectField(TEXT("encounters"), Met);
	}

	TArray<FBCOwedWeapons> Owed = OwedWeapons;
	for (const ABCMissionRun* Run : Runs)
	{
		if (IsValid(Run))
		{
			Run->GetTakenWeapons(Owed);
		}
	}
	TArray<TSharedPtr<FJsonValue>> OwedValues;
	for (const FBCOwedWeapons& Weapons : Owed)
	{
		const TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("cast"), Weapons.CastId.ToString());
		Object->SetStringField(TEXT("equipped"), Weapons.Equipped.ToString());
		TArray<TSharedPtr<FJsonValue>> Guns;
		for (const FBCLoadoutEntry& Gun : Weapons.Loadout)
		{
			const TSharedRef<FJsonObject> GunObject = MakeShared<FJsonObject>();
			GunObject->SetStringField(TEXT("id"), Gun.Weapon.ToString());
			GunObject->SetNumberField(TEXT("clip"), Gun.Clip);
			GunObject->SetNumberField(TEXT("reserve"), Gun.Reserve);
			GunObject->SetNumberField(TEXT("mods"), Gun.Mods);
			Guns.Add(MakeShared<FJsonValueObject>(GunObject));
		}
		Object->SetArrayField(TEXT("guns"), Guns);
		OwedValues.Add(MakeShared<FJsonValueObject>(Object));
	}
	Root->SetArrayField(TEXT("owed"), OwedValues);

	TArray<TSharedPtr<FJsonValue>> RunValues;
	const auto WriteRun = [&RunValues](const FBCMissionDef* Def, const FBCMissionCheckpoint& Point, const TArray<FName>& Crew)
	{
		const TSharedRef<FJsonObject> Object = MakeShared<FJsonObject>();
		Object->SetStringField(TEXT("id"), Def->Id.ToString());
		Object->SetNumberField(TEXT("stage"), Point.Stage);
		// If the files change between versions the number may point elsewhere: then the mission starts again.
		Object->SetNumberField(TEXT("stages"), Def->Stages.Num());
		Object->SetObjectField(TEXT("pending"), Point.Pending.ToJson());
		Object->SetStringField(TEXT("ending"), Point.Ending.ToString());
		Object->SetStringField(TEXT("endingText"), Point.EndingText);
		Object->SetStringField(TEXT("music"), Point.Music.ToString());
		Object->SetStringField(TEXT("grade"), Point.Grade.ToString());
		Object->SetStringField(TEXT("weather"), Point.Weather.ToString());
		Object->SetNumberField(TEXT("seconds"), FMath::RoundToFloat(Point.Seconds));
		Object->SetNumberField(TEXT("kills"), Point.Kills);
		Object->SetBoolField(TEXT("hurt"), Point.bHurt);
		Object->SetBoolField(TEXT("detected"), Point.bDetected);
		Object->SetNumberField(TEXT("heat"), Point.Heat);
		FBCEffectsDef Carried;
		Carried.Items = Point.Carried;
		Object->SetObjectField(TEXT("carried"), Carried.ToJson());
		TArray<TSharedPtr<FJsonValue>> SlotValues;
		for (const FBCMissionSlot& Slot : Point.Slots)
		{
			const TSharedRef<FJsonObject> SlotObject = MakeShared<FJsonObject>();
			SlotObject->SetStringField(TEXT("key"), Slot.Key.ToString());
			SlotObject->SetNumberField(TEXT("state"), static_cast<int32>(Slot.State));
			SlotObject->SetNumberField(TEXT("x"), FMath::RoundToDouble(Slot.Place.X));
			SlotObject->SetNumberField(TEXT("y"), FMath::RoundToDouble(Slot.Place.Y));
			SlotObject->SetNumberField(TEXT("z"), FMath::RoundToDouble(Slot.Place.Z));
			SlotObject->SetNumberField(TEXT("yaw"), FMath::RoundToFloat(Slot.Yaw));
			SlotObject->SetBoolField(TEXT("exact"), Slot.bExact);
			SlotValues.Add(MakeShared<FJsonValueObject>(SlotObject));
		}
		Object->SetArrayField(TEXT("slots"), SlotValues);
		TArray<TSharedPtr<FJsonValue>> CrewValues;
		for (const FName Person : Crew)
		{
			CrewValues.Add(MakeShared<FJsonValueString>(Person.ToString()));
		}
		Object->SetArrayField(TEXT("crew"), CrewValues);
		const TSharedRef<FJsonObject> DoorValues = MakeShared<FJsonObject>();
		TArray<FName> DoorKeys;
		Point.Doors.GetKeys(DoorKeys);
		DoorKeys.Sort(FNameLexicalLess());
		for (const FName Door : DoorKeys)
		{
			DoorValues->SetStringField(Door.ToString(), Point.Doors[Door].ToString());
		}
		Object->SetObjectField(TEXT("doors"), DoorValues);
		Object->SetBoolField(TEXT("robbed"), Point.bRobbed);
		Object->SetBoolField(TEXT("disarmed"), Point.bDisarmed);
		Object->SetStringField(TEXT("star"), Point.Star.ToString());
		RunValues.Add(MakeShared<FJsonValueObject>(Object));
	};
	for (const ABCMissionRun* Run : Runs)
	{
		const FBCMissionDef* Def = IsValid(Run) && !Run->IsOver() && Run->Phase != EBCRunPhase::Passed ? Run->GetDef() : nullptr;
		if (Def && !Def->bEncounter && Run->GetCheckpoint().bValid)
		{
			TArray<FName> Crew;
			for (const FBCMissionCheckpoint::FPerson& Person : Run->GetCheckpoint().People)
			{
				Crew.Add(Person.CastId);
			}
			WriteRun(Def, Run->GetCheckpoint(), Crew);
		}
	}
	// Loaded, but its crew is not here yet: saving again must not forget it.
	for (const FResuming& Waiting : Resuming)
	{
		const FBCMissionDef* Def = GetLibrary().Find(Waiting.Id);
		if (Def && Waiting.Point.IsValid())
		{
			WriteRun(Def, *Waiting.Point, Waiting.Crew);
		}
	}
	Root->SetArrayField(TEXT("runs"), RunValues);

	FString Text;
	const TSharedRef<TJsonWriter<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>> Writer = TJsonWriterFactory<TCHAR, TCondensedJsonPrintPolicy<TCHAR>>::Create(&Text);
	FJsonSerializer::Serialize(Root, Writer);
	return Text;
}

bool UBCMissionsComponent::ImportSave(const FString& Json)
{
	TSharedPtr<FJsonObject> Root;
	const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Json);
	if (!IsServer() || !FJsonSerializer::Deserialize(Reader, Root) || !Root.IsValid())
	{
		return false;
	}
	for (ABCMissionRun* Run : GetRuns())
	{
		Run->GiveUp();
	}
	auto NameOf = [](const TSharedPtr<FJsonObject>& Object, const TCHAR* Field)
	{
		FString Text;
		Object->TryGetStringField(Field, Text);
		return Text.IsEmpty() ? FName() : FName(*Text);
	};
	auto NumberOf = [](const TSharedPtr<FJsonObject>& Object, const TCHAR* Field, double Default)
	{
		double Number = Default;
		Object->TryGetNumberField(Field, Number);
		return Number;
	};
	auto FlagOf = [](const TSharedPtr<FJsonObject>& Object, const TCHAR* Field)
	{
		bool bValue = false;
		Object->TryGetBoolField(Field, bValue);
		return bValue;
	};

	// Whoever left before its end gets it again: UpdateOpening looks whether anything has been done, or is going on, in this game.
	bOpeningSettled = false;
	bOpeningAgain = true;
	const TSharedPtr<FJsonObject>* Child = nullptr;
	Flags.Reset();
	if (Root->TryGetObjectField(TEXT("state"), Child))
	{
		Flags = FBCEffectsDef::FromJson(*Child).Flags;
	}
	Fame = static_cast<float>(FMath::Clamp(NumberOf(Root, TEXT("fame"), 0.0), 0.0, 100.0));
	Sympathy = static_cast<float>(FMath::Clamp(NumberOf(Root, TEXT("sympathy"), 20.0), 0.0, 100.0));
	Postponed = NameOf(Root, TEXT("postponed"));
	PostponedUntil = Postponed.IsNone() ? 0.0 : GetWorld()->GetTimeSeconds() + UBCMissionSettings::Get().PostponeSeconds;
	// It may come at its hour, also when that is sooner.
	bPostponedForHour = !Postponed.IsNone();
	ToldHourOf = Postponed;
	Next = FBCNextChapter();

	Done.Reset();
	const TArray<TSharedPtr<FJsonValue>>* Values = nullptr;
	if (Root->TryGetArrayField(TEXT("done"), Values))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (Value.IsValid() && Value->TryGetObject(Object))
			{
				FBCMissionRecord& Record = Done.AddDefaulted_GetRef();
				Record.Id = NameOf(*Object, TEXT("id"));
				Record.Ending = NameOf(*Object, TEXT("ending"));
				Record.Medals = static_cast<uint8>(NumberOf(*Object, TEXT("medals"), 0.0));
				Record.BestSeconds = static_cast<uint16>(NumberOf(*Object, TEXT("best"), 0.0));
			}
		}
	}

	Found.Reset();
	const TArray<FBCCollectibleDef>& All = GetLibrary().GetCollectibles();
	Found.SetNumZeroed(FMath::DivideAndRoundUp(All.Num(), 8));
	if (Root->TryGetArrayField(TEXT("found"), Values))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			FString Text;
			const int32 Index = Value.IsValid() && Value->TryGetString(Text) ? All.IndexOfByPredicate([&Text](const FBCCollectibleDef& Def) { return Def.Id == FName(*Text); }) : INDEX_NONE;
			if (Index != INDEX_NONE)
			{
				MarkFound(Index);
			}
		}
	}
	bFoundKnown = false;
	OnRep_Found();

	if (Encounters.IsValid() && Root->TryGetObjectField(TEXT("encounters"), Child))
	{
		Encounters->Last.Reset();
		for (const auto& Pair : (*Child)->Values)
		{
			double Hour = 0.0;
			if (Pair.Value.IsValid() && Pair.Value->TryGetNumber(Hour))
			{
				Encounters->Last.Add(FName(*FString(*Pair.Key)), Hour);
			}
		}
	}

	OwedWeapons.Reset();
	if (Root->TryGetArrayField(TEXT("owed"), Values))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			const TArray<TSharedPtr<FJsonValue>>* Guns = nullptr;
			if (!Value.IsValid() || !Value->TryGetObject(Object) || !(*Object)->TryGetArrayField(TEXT("guns"), Guns))
			{
				continue;
			}
			FBCOwedWeapons& Owed = OwedWeapons.AddDefaulted_GetRef();
			Owed.CastId = NameOf(*Object, TEXT("cast"));
			Owed.Equipped = NameOf(*Object, TEXT("equipped"));
			for (const TSharedPtr<FJsonValue>& Gun : *Guns)
			{
				const TSharedPtr<FJsonObject>* GunObject = nullptr;
				if (Gun.IsValid() && Gun->TryGetObject(GunObject))
				{
					FBCLoadoutEntry& Entry = Owed.Loadout.AddDefaulted_GetRef();
					Entry.Weapon = NameOf(*GunObject, TEXT("id"));
					Entry.Clip = static_cast<int32>(NumberOf(*GunObject, TEXT("clip"), 0.0));
					Entry.Reserve = static_cast<int32>(NumberOf(*GunObject, TEXT("reserve"), 0.0));
					Entry.Mods = static_cast<int32>(NumberOf(*GunObject, TEXT("mods"), 0.0));
				}
			}
		}
	}

	Resuming.Reset();
	BegunAgain.Reset();
	TArray<TSharedPtr<FJsonObject>> SavedRuns;
	if (Root->TryGetArrayField(TEXT("runs"), Values))
	{
		for (const TSharedPtr<FJsonValue>& Value : *Values)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (Value.IsValid() && Value->TryGetObject(Object))
			{
				SavedRuns.Add(*Object);
			}
		}
	}
	else if (Root->TryGetObjectField(TEXT("run"), Child))
	{
		// Written before there could be two.
		SavedRuns.Add(*Child);
	}
	for (const TSharedPtr<FJsonObject>& Run : SavedRuns)
	{
		const FBCMissionDef* Def = GetLibrary().Find(NameOf(Run, TEXT("id")));
		const int32 Stage = static_cast<int32>(NumberOf(Run, TEXT("stage"), 0.0));
		if (Def && (static_cast<int32>(NumberOf(Run, TEXT("stages"), 0.0)) != Def->Stages.Num() || !Def->Stages.IsValidIndex(Stage)))
		{
			BegunAgain.AddUnique(Def->Title);
		}
		else if (Def)
		{
			const TSharedPtr<FBCMissionCheckpoint> Point = MakeShared<FBCMissionCheckpoint>();
			Point->bValid = true;
			Point->Stage = Stage;
			const TSharedPtr<FJsonObject>* Part = nullptr;
			if (Run->TryGetObjectField(TEXT("pending"), Part))
			{
				Point->Pending = FBCEffectsDef::FromJson(*Part);
			}
			if (Run->TryGetObjectField(TEXT("carried"), Part))
			{
				Point->Carried = FBCEffectsDef::FromJson(*Part).Items;
			}
			if (Run->TryGetObjectField(TEXT("doors"), Part))
			{
				for (const auto& Pair : (*Part)->Values)
				{
					FString What;
					if (Pair.Value.IsValid() && Pair.Value->TryGetString(What))
					{
						Point->Doors.Add(FName(*FString(*Pair.Key)), FName(*What));
					}
				}
			}
			Point->Ending = NameOf(Run, TEXT("ending"));
			Run->TryGetStringField(TEXT("endingText"), Point->EndingText);
			Point->Music = NameOf(Run, TEXT("music"));
			Point->Grade = NameOf(Run, TEXT("grade"));
			Point->Weather = NameOf(Run, TEXT("weather"));
			Point->Seconds = static_cast<float>(NumberOf(Run, TEXT("seconds"), 0.0));
			Point->Kills = static_cast<int32>(NumberOf(Run, TEXT("kills"), 0.0));
			Point->bHurt = FlagOf(Run, TEXT("hurt"));
			Point->bRobbed = FlagOf(Run, TEXT("robbed"));
			Point->bDisarmed = FlagOf(Run, TEXT("disarmed"));
			Point->Star = NameOf(Run, TEXT("star"));
			Point->bDetected = FlagOf(Run, TEXT("detected"));
			Point->Heat = static_cast<float>(NumberOf(Run, TEXT("heat"), 0.0));
			if (Run->TryGetArrayField(TEXT("slots"), Values))
			{
				for (const TSharedPtr<FJsonValue>& Value : *Values)
				{
					const TSharedPtr<FJsonObject>* Object = nullptr;
					if (!Value.IsValid() || !Value->TryGetObject(Object))
					{
						continue;
					}
					FBCMissionSlot Slot;
					Slot.Key = NameOf(*Object, TEXT("key"));
					Slot.Def = Def->FindSpawn(Slot.Key);
					if (!Slot.Def && !Def->Setup.Companions.Contains(Slot.Key))
					{
						continue;
					}
					Slot.State = static_cast<FBCMissionSlot::EState>(FMath::Clamp(static_cast<int32>(NumberOf(*Object, TEXT("state"), 0.0)), 0, 3));
					if (Slot.State == FBCMissionSlot::EState::Live)
					{
						// Somebody played this person: the run finds out who does now.
						Slot.bPlayed = true;
					}
					Slot.Place = FVector(NumberOf(*Object, TEXT("x"), 0.0), NumberOf(*Object, TEXT("y"), 0.0), NumberOf(*Object, TEXT("z"), 0.0));
					Slot.Yaw = static_cast<float>(NumberOf(*Object, TEXT("yaw"), 0.0));
					Slot.bExact = FlagOf(*Object, TEXT("exact"));
					Slot.Resident = Slot.Def ? Slot.Def->Resident : NAME_None;
					Slot.Surface = Slot.Def ? Slot.Def->At.Slot : EBCPlaceSlot::Open;
					Slot.bHostile = Slot.Def && Slot.Def->Behavior == TEXT("hostile");
					Point->Slots.Add(MoveTemp(Slot));
				}
			}
			FResuming& Waiting = Resuming.AddDefaulted_GetRef();
			if (Run->TryGetArrayField(TEXT("crew"), Values))
			{
				for (const TSharedPtr<FJsonValue>& Value : *Values)
				{
					FString Text;
					if (Value.IsValid() && Value->TryGetString(Text))
					{
						Waiting.Crew.Add(FName(*Text));
					}
				}
			}
			Waiting.Id = Def->Id;
			Waiting.Point = Point;
			Waiting.Since = GetWorld()->GetTimeSeconds();
		}
	}
	ChapterReady = GetWorld()->GetTimeSeconds() + 20.0;
	SendMood();
	return true;
}
