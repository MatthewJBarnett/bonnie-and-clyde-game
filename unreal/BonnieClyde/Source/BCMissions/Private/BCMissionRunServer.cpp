// The course of a mission on the server: phases, stages, votes, checkpoints, speech and what is given back at the end.

#include "BCMissionRun.h"

#include "BCCollision.h"
#include "BCCoordinates.h"
#include "BCDataSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCGroundRescue.h"
#include "BCTestMap.h"
#include "BCVoiceLines.h"
#include "BCLog.h"
#include "BCMissionCrew.h"
#include "BCMissionProp.h"
#include "BCMissionSettings.h"
#include "BCMissionWorld.h"
#include "BCMissionsComponent.h"
#include "Components/CapsuleComponent.h"
#include "Dom/JsonObject.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/Controller.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCRippleInterface.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCWordInterface.h"
#include "Interfaces/BCLifeInterface.h"

/** Takes a person out of a mission without taking the ground away from under them: they still stand on the world, but nobody sees, touches or hits them. */
namespace BCHidePerson
{
	static void Set(AActor* Person, bool bHide)
	{
		if (!Person)
		{
			return;
		}
		Person->SetActorHiddenInGame(bHide);
		if (const ACharacter* Character = Cast<ACharacter>(Person))
		{
			const ACharacter* Usual = Character->GetClass()->GetDefaultObject<ACharacter>();
			UCapsuleComponent* Capsule = Character->GetCapsuleComponent();
			for (const ECollisionChannel Channel : { ECC_Pawn, ECC_Vehicle, BCCollision::Weapon })
			{
				Capsule->SetCollisionResponseToChannel(Channel, bHide ? ECR_Ignore : Usual->GetCapsuleComponent()->GetCollisionResponseToChannel(Channel));
			}
		}
	}

	static void Hide(AActor* Person) { Set(Person, true); }
	static void Show(AActor* Person) { Set(Person, false); }
}

namespace
{
	const FName LockSource = TEXT("mission");
	constexpr float ResultSeconds = 9.f;
	/** A run without anybody waits this long for a friend who lost the connection. */
	constexpr float EmptySeconds = 75.f;
}

void ABCMissionRun::Begin(UBCMissionsComponent* InOwner, const FBCMissionDef& InDef, int32 InSerial, APlayerState* Starter, const TArray<APlayerState*>& Crew, const FVector& InAnchor,
	const FBCMissionCheckpoint* Saved)
{
	Owning = InOwner;
	Def = &InDef;
	MissionId = InDef.Id;
	Serial = InSerial;
	Leader = Starter;
	Anchor = InAnchor;
	for (APlayerState* Player : Crew)
	{
		if (Player)
		{
			Members.AddUnique(Player);
		}
	}
	// Two of six playing something does not move the sun for the other four.
	bOwnsWorld = !Def->bEncounter && Members.Num() >= BCMissionWorld::CountPlayers(GetWorld()) && Owning->ClaimWorld(this);
	bBegun = true;
	PhaseSince = GetWorld()->GetTimeSeconds();
	Music = NAME_None;
	Raise(TEXT("BC.Event.Mission.Started"), MissionId, 0.f, Starter);
	ApplySetup(Saved != nullptr);
	if (Saved)
	{
		Checkpoint = *Saved;
		Checkpoint.bValid = true;
		OnRep_Members();
		Restore();
		return;
	}
	ResetPlaces();
	AddSpawns(Def->Spawns, false);
	SetPhase(EBCRunPhase::Playing);
	OnRep_Members();
	GoTo(0);
}

void ABCMissionRun::Raise(const TCHAR* Tag, FName Name, float Amount, AActor* EventInstigator) const
{
	if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
	{
		const APawn* Person = Leader ? BCMissionWorld::PersonOf(Leader) : nullptr;
		Events->Broadcast(FGameplayTag::RequestGameplayTag(Tag, false), EventInstigator ? EventInstigator : Leader.Get(), nullptr, Person ? Person->GetActorLocation() : Anchor, Name, Amount);
	}
}

void ABCMissionRun::SetPhase(EBCRunPhase NewPhase)
{
	Phase = NewPhase;
	PhaseSince = GetWorld()->GetTimeSeconds();
	Dirty();
	OnRep_Phase();
}

void ABCMissionRun::Dirty()
{
	ForceNetUpdate();
}

void ABCMissionRun::ApplySetup(bool bResuming)
{
	const FBCSetupDef& Setup = Def->Setup;
	// A mission never touches the clock or the date: they belong to everybody. Setup.Hour is when it may begin, see UBCMissionsComponent::IsMissionHour.
	if (bOwnsWorld && !Setup.Weather.IsNone())
	{
		Weather = Setup.Weather;
		// At once means that the screen goes dark for two seconds (ABCEnvironmentRig::WaitForBlack). In Grapevine a job begins with somebody who speaks, and that is no moment for it.
		ApplyWeather(bResuming || Setup.Teleport.IsSet() || !BCTestMap::IsTownGame(GetWorld()));
	}
	if (Setup.Heat >= 0.f && !bResuming)
	{
		for (const APlayerState* Player : Members)
		{
			BCMissionWorld::SetHeat(Player, Setup.Heat);
		}
	}
	if (!Setup.Character.IsNone())
	{
		SwitchTo(Setup.Character);
	}
	if (Setup.bSolo)
	{
		SetHidePartner(true);
	}
	if (bResuming)
	{
		// Places, guns and companions come from the checkpoint and the saved game.
		return;
	}
	if (Setup.Teleport.IsSet())
	{
		TeleportMembers(Setup.Teleport);
	}
	else if (Owning->IsReplay() && Def->bHasGiver)
	{
		// Nobody walked up to the one who gives it.
		TeleportMembers(Def->GiverAt);
	}
	if (Setup.bDisarm)
	{
		SetDisarmed(true);
	}
	if (Setup.Weapons.Num() > 0)
	{
		GiveWeapons(Setup.Weapons);
	}
	for (const FName Companion : Setup.Companions)
	{
		AddCompanion(Companion);
	}
}

void ABCMissionRun::ApplyWeather(bool bInstant)
{
	const APawn* Person = NearestPerson(Anchor, nullptr, false);
	BCMissionWorld::SetWeather(GetWorld(), Weather, Person ? Person->GetActorLocation() : Anchor, bInstant);
}

// ---------------------------------------------------------------- stages

void ABCMissionRun::GoTo(int32 Index)
{
	for (int32 Guard = 0; Guard < 1000; ++Guard)
	{
		if (!Def->Stages.IsValidIndex(Index))
		{
			Pass();
			return;
		}
		const FBCStageDef& Stage = Def->Stages[Index];
		if (Stage.Type == EBCStageType::Label)
		{
			++Index;
		}
		else if (Stage.Type == EBCStageType::Jump)
		{
			const int32 Target = Stage.IfFlag.IsNone() || IsFlagSet(Stage.IfFlag) ? Def->FindLabel(Stage.To) : INDEX_NONE;
			Index = Target != INDEX_NONE ? Target : Index + 1;
		}
		else if (Stage.Type == EBCStageType::Ending)
		{
			Ending = Stage.EndingId;
			EndingText = Words(Stage.EndingText);
			AddEffects(Stage.OnDone);
			++Index;
		}
		else
		{
			OpenStage(Index);
			return;
		}
	}
	UE_LOG(LogBC, Error, TEXT("Mission %s goes round in circles at stage %d."), *MissionId.ToString(), Index);
	Pass();
}

bool ABCMissionRun::ShouldWaitFor(const FBCStageDef& Stage) const
{
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	const auto IsDay = [](float Hour) { return Hour >= 6.f && Hour < 18.f; };
	if (State && BCTestMap::IsTownGame(GetWorld()) && IsDay(State->Hour) && IsDay(Stage.Hour))
	{
		// Its bank job can be begun all day (IsMissionHour), so at two in the afternoon nobody is asked to wait for next noon.
		return false;
	}
	// With others on the server who are busy elsewhere the story goes on at the hour it is.
	return Stage.Hour >= 0.f && State && !bTesting && !Def->bEncounter && FMath::Abs(BCMissionWorld::HoursApart(State->Hour, Stage.Hour)) > 1.f && Members.Num() >= BCMissionWorld::CountPlayers(GetWorld());
}

void ABCMissionRun::OpenStage(int32 Index)
{
	const FBCStageDef& Stage = Def->Stages[Index];
	bStageLost = false;
	if (AskedHour != Index && ShouldWaitFor(Stage))
	{
		// This goes on at another hour. The crew decides whether to let the time pass; the clock never jumps by itself.
		AskedHour = Index;
		WaitingStage = Index;
		OpenBallot(EBCBallotKind::Wait, FString::Printf(TEXT("It's %s. Wait until %s?"), *BCMissionWorld::HourText(GetWorld()->GetGameState<ABCGameState>()->Hour), *BCMissionWorld::HourText(Stage.Hour)),
			{ TEXT("Wait"), TEXT("Go on now") }, Members.Num() > 1 ? UBCMissionSettings::Get().VoteLongest : 0.f);
		return;
	}
	AskedHour = INDEX_NONE;
	WaitingStage = INDEX_NONE;
	if (Stage.bCheckpoint || bCheckpointNext || !Checkpoint.bValid)
	{
		bCheckpointNext = false;
		TakeCheckpoint(Index);
	}

	StageIndex = static_cast<int16>(Index);
	StageSince = GetWorld()->GetTimeSeconds();
	bClosing = false;
	Step = 0;
	Clock = 0.f;
	Clock2 = 0.f;
	UseDone = 0;
	UsedBy.Reset();
	Gates.Reset();
	GateOf.Reset();
	TaskKeys.Reset();
	Waves = 0;
	GameState = 0;
	GameLosses = 0;
	Picked = NAME_None;
	StageKills = 0;
	bSeenNow = false;
	FarFor = 0.f;
	LoadStrain = 0.f;
	bLoadKnown = false;
	bLate = false;
	LookReach = 0.f;
	NobodyFor = 0.f;
	bWasNear = false;
	FirstGap = -1.0;
	SetCount(0, 0);
	SetMeter(-1.f, TEXT(""));
	TimerEnd = 0.f;
	SkipVotes.Reset();
	SkipSerial = 0;

	if (bOwnsWorld && !Stage.Weather.IsNone())
	{
		Weather = Stage.Weather;
		ApplyWeather(Stage.Type == EBCStageType::Cutscene || Stage.Teleport.IsSet());
	}
	for (const FName Key : Stage.Remove)
	{
		TArray<FBCMissionSlot*> Found;
		FindSlots(Key, Found);
		for (FBCMissionSlot* Slot : Found)
		{
			Dismiss(*Slot, true);
			Slot->State = FBCMissionSlot::EState::Gone;
		}
	}
	if (Stage.Teleport.IsSet())
	{
		TeleportMembers(Stage.Teleport);
	}
	if (Stage.bMusic)
	{
		Music = Stage.Music;
		OnRep_Music();
	}
	if (Stage.bHush || Music == TEXT("sorrow"))
	{
		// Each sad stage begins the minute again. A chase right after a death does not end it.
		HushUntil = GetServerTime() + 60.f;
	}
	if (!Stage.Grade.IsNone())
	{
		Grade = Stage.Grade;
	}
	SetLimping(Stage.bLimp);
	if (Stage.bDisarm)
	{
		SetDisarmed(true);
	}
	if (Stage.Weapons.Num() > 0)
	{
		SetDisarmed(false);
		GiveWeapons(Stage.Weapons);
	}
	for (const TPair<FName, FName>& Pair : Stage.Outfits)
	{
		if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(FindCast(Pair.Key)))
		{
			Person->SetOutfit(Pair.Value == TEXT("default") ? NAME_None : Pair.Value);
			if (Pair.Value == TEXT("default"))
			{
				Dressed.Remove(Pair.Key);
			}
			else
			{
				Dressed.AddUnique(Pair.Key);
			}
		}
	}
	AddSpawns(Stage.Spawns, false);
	for (const TPair<FName, FName>& Door : Stage.Doors)
	{
		OrderDoor(Door.Key, Door.Value);
	}
	for (const TPair<FName, FBCPlaceDef>& Move : Stage.Moves)
	{
		if (FBCMissionSlot* Slot = FindSlot(Move.Key))
		{
			OrderPath(*Slot, { Move.Value }, 1.4f, false);
		}
	}
	if (Stage.bFriends)
	{
		OpenFriends(Index);
	}
	else if (Stage.Teleport.IsSet())
	{
		OpenFriends(INDEX_NONE);
	}
	TrainOrders(Stage);
	if (Stage.Heat >= 0.f)
	{
		for (const APlayerState* Player : Members)
		{
			// A stage that raises the alarm never calls off a worse one.
			BCMissionWorld::SetHeat(Player, Stage.Heat <= 0.f ? 0.f : FMath::Max(Stage.Heat, BCMissionWorld::HeatOf(Player)));
		}
	}
	if (Stage.Type == EBCStageType::Cutscene || Stage.Type == EBCStageType::Dialogue)
	{
		// What was still to be said is out of date. The sentence of the moment is finished first: TickScene and the queue wait for it.
		Queue.Reset();
	}
	else if (!Stage.SpeaksAfterwards())
	{
		QueueLines(Stage.Say);
	}
	if (Stage.TimeLimit > 0.f && Stage.Type != EBCStageType::Choice)
	{
		SetTimer(Stage.TimeLimit);
	}
	if (Stage.bOptional)
	{
		SkipSerial = static_cast<uint16>(++LastSerial);
	}
	StartTask(Stage);
	AllowTime(Stage);
	BringSpeaker(Stage);
	// From here on a gun pointed at the guard begins the robbery: the money has to be where the story says.
	if (const FBCStageDef* Ahead = Def->FindRobberyAhead(Index))
	{
		if (IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this))
		{
			Economy->PrepareRobbery(Ahead->At.Id, FMath::RoundToInt64(Ahead->MinMoney * 100.0), HoldsPlace(Ahead->At.Id), Ahead->Till);
		}
	}
	NextMarkerRefresh = 0.0;
	RefreshMarkers();
	Raise(TEXT("BC.Event.Mission.Stage"), MissionId, static_cast<float>(Index));
	Dirty();
	OnRep_Stage();
}

void ABCMissionRun::CloseStage(FName Label)
{
	if (Phase != EBCRunPhase::Playing || bClosing || !Def->Stages.IsValidIndex(StageIndex))
	{
		return;
	}
	bClosing = true;
	const int32 Index = StageIndex;
	bRobbed |= Def->Stages[Index].Type == EBCStageType::Rob;
	LeaveMarks(Def->Stages[Index]);
	StopTask();
	AddEffects(Def->Stages[Index].OnDone);
	const int32 Target = Label.IsNone() ? INDEX_NONE : Def->FindLabel(Label);
	GoTo(Target != INDEX_NONE ? Target : Index + 1);
}

void ABCMissionRun::BringSpeaker(const FBCStageDef& Stage)
{
	if (Stage.Type != EBCStageType::Interact || !Stage.Key.IsNone() || Stage.At.Slot != EBCPlaceSlot::Mark || Stage.Say.IsEmpty())
	{
		return;
	}
	FBCMissionSlot* Slot = FindSlot(Stage.Say[0].Speaker);
	const AActor* Speaker = Slot && Slot->State == FBCMissionSlot::EState::Live && !Slot->bPlayed && !Slot->bHostile ? Slot->Actor.Get() : nullptr;
	if (!Speaker || !BCMissionWorld::IsAble(Speaker) || !Cast<IBCAIPerson>(Speaker) || Cast<IBCAIPerson>(Speaker)->GetBehavior() == EBCAIBehavior::Combat)
	{
		return;
	}
	const FVector Gap = Speaker->GetActorLocation() - Goal;
	if (Gap.Size2D() < 250.0 || Gap.Size2D() > 2500.0)
	{
		return;
	}
	// Beside it, on the side they come from: the players need the front.
	Slot->Order = FBCMissionSlot::EOrder::Path;
	Slot->Pace = 1.4f;
	Slot->bWaitForUs = false;
	Slot->bArrived = false;
	Slot->RouteStep = 0;
	Slot->Route.Reset();
	Slot->BestGap = -1.0;
	Slot->Route.Add(BCMissionWorld::FreeSpot(GetWorld(), Goal + FVector(-Gap.Y, Gap.X, 0.0).GetSafeNormal2D() * 110.0, Speaker));
	Slot->NextThink = 0.0;
}

void ABCMissionRun::LeaveMarks(const FBCStageDef& Stage)
{
	APawn* By = UsedBy.IsValid() ? UsedBy.Get() : NearestPerson(Goal, nullptr, false);
	if (!Stage.CutLine.IsNone())
	{
		if (IBCLawInterface* Law = IBCLawInterface::Get(this))
		{
			Law->CutPhoneLine(By, Stage.CutLine);
		}
	}
	OpenPicked(Stage);
	if (Stage.Type == EBCStageType::Minigame && !Stage.At.Door.IsNone())
	{
		const FName House = Stage.At.Ref.IsNone() ? Stage.At.Id : Stage.At.Ref;
		OrderDoor(FName(*(House.ToString() + TEXT("/") + Stage.At.Door.ToString())), TEXT("open"));
	}
	FBCMissionSlot* Slot = FindSlot(Stage.Across);
	AActor* Car = Slot ? Slot->Actor.Get() : nullptr;
	if (const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Car))
	{
		bool bTaken = false;
		for (int32 Seat = 0; Seat < Vehicle->GetNumSeats(); ++Seat)
		{
			bTaken |= Vehicle->GetOccupant(Seat) != nullptr;
		}
		FVector Where = Goal;
		float Yaw = static_cast<float>(Car->GetActorRotation().Yaw);
		if (!bTaken && BCMissionWorld::Ground(GetWorld(), Where, EBCPlaceSlot::Road, Yaw, true))
		{
			// Made anew, so that a parked car that sleeps on the network turns for everybody.
			FBCVehicleRecord Record;
			Vehicle->WriteRecord(Record);
			Record.Transform = FTransform(FRotator(0.0, Yaw + 90.0, 0.0), Where + FVector(0.0, 0.0, 25.0));
			Car->Destroy();
			UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
			Slot->Actor = Vehicles ? Vehicles->RestoreVehicle(Record) : nullptr;
			if (IBCAIService* AI = IBCAIService::Get(this))
			{
				// Until somebody finds the man who owns it.
				AI->CloseRoad(Where, 700.f, 240.f);
			}
		}
	}
}

void ABCMissionRun::OpenPicked(const FBCStageDef& Stage)
{
	if (Stage.Type != EBCStageType::Minigame || Stage.Game != TEXT("lockpick") || !Stage.At.Door.IsNone())
	{
		return;
	}
	const FVector Hands = UsedBy.IsValid() ? UsedBy->GetActorLocation() : Goal;
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	const FBCPlace* Place = Things ? Things->FindPlaceAt(Hands, 600.f) : nullptr;
	TSet<FName> Kinds;
	for (int32 Index = 0; Place && Index < Place->Doors.Num(); ++Index)
	{
		const FBCDoorInfo& Door = Place->Doors[Index];
		// The vault has a lock of its own, and nobody has found the hidden one.
		if (Door.Kind != TEXT("vault") && Door.Kind != TEXT("hidden") && (Door.bOutside || Door.bLocked))
		{
			Kinds.Add(Door.bMain ? FName(TEXT("main")) : Door.Kind);
		}
	}
	for (const FName Kind : Kinds)
	{
		OrderDoor(FName(*(Place->Id.ToString() + TEXT("/") + Kind.ToString())), TEXT("unlocked"));
	}
}

FName ABCMissionRun::GetWiredCar(const FBCStageDef& Stage) const
{
	if (Stage.Game != TEXT("hotwire"))
	{
		return NAME_None;
	}
	FString Named;
	if (Stage.GameOptions.IsValid() && Stage.GameOptions->TryGetStringField(TEXT("vehicle"), Named) && FindSlot(FName(*Named)))
	{
		return FName(*Named);
	}
	// "Start her", then "take the Ford": the same car.
	int32 Looked = 0;
	for (int32 Index = StageIndex + 1; Def && Index < Def->Stages.Num() && Looked < 3; ++Index)
	{
		const FBCStageDef& Next = Def->Stages[Index];
		Looked += Next.IsControl() ? 0 : 1;
		if ((Next.Type == EBCStageType::Steal || Next.Type == EBCStageType::Enter) && FindSlot(Next.Vehicle))
		{
			return Next.Vehicle;
		}
	}
	FName Best;
	double Reach = FMath::Square(4000.0);
	const APawn* Person = NearestPerson(Goal.IsZero() ? Anchor : Goal);
	for (const FBCMissionSlot& Slot : Slots)
	{
		if (Person && Slot.Def && Slot.Def->Type == EBCSpawnType::Vehicle && Slot.State == FBCMissionSlot::EState::Live && Slot.Actor.IsValid())
		{
			const double Gap = FVector::DistSquared(Slot.Actor->GetActorLocation(), Person->GetActorLocation());
			if (Gap < Reach)
			{
				Reach = Gap;
				Best = Slot.Key;
			}
		}
	}
	return Best;
}

void ABCMissionRun::OrderDoor(FName Key, FName What)
{
	FString House;
	FString Kind;
	UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	const FBCPlace* Place = Things && Key.ToString().Split(TEXT("/"), &House, &Kind) ? Things->FindPlace(FName(*House)) : nullptr;
	if (!Place)
	{
		return;
	}
	DoorOrders.Add(Key, What);
	const FName Wanted(*Kind);
	for (const FBCDoorInfo& Door : Place->Doors)
	{
		if (Wanted == TEXT("main") ? !Door.bMain : Door.Kind != Wanted)
		{
			continue;
		}
		if (!DoorsBefore.Contains(Door.Id))
		{
			DoorsBefore.Add(Door.Id, Door.bLocked);
		}
		if (What == TEXT("open"))
		{
			// Unlocks too, and waits for doors that have not loaded yet.
			Things->SetDoorOpen(Door.Id, true, nullptr);
		}
		else if (What == TEXT("shut"))
		{
			Things->SetDoorOpen(Door.Id, false, nullptr);
		}
		else
		{
			Things->SetDoorLocked(Door.Id, What == TEXT("locked"));
		}
	}
}

void ABCMissionRun::PutDoorsBack(bool bEvenIfNear)
{
	if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this))
	{
		for (const TPair<uint32, bool>& Pair : DoorsBefore)
		{
			const FBCDoorInfo* Door = Things->FindDoor(Pair.Key);
			if (Door && (bEvenIfNear || BCMissionWorld::DistanceToPlayers(GetWorld(), Door->Location) > 2500.0))
			{
				Things->SetDoorOpen(Door->Id, false, nullptr);
				Things->SetDoorLocked(Door->Id, Pair.Value);
			}
		}
	}
	DoorsBefore.Reset();
	DoorOrders.Reset();
}

void ABCMissionRun::ResetPlaces()
{
	if (IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this))
	{
		for (const FName Place : Def->Setup.Holds)
		{
			Economy->ResetRobbery(Place);
		}
	}
}

void ABCMissionRun::DebugCompleteStage(int32 Option)
{
	const FBCStageDef* Stage = GetStage();
	if (!Stage || Phase != EBCRunPhase::Playing)
	{
		return;
	}
	if (Stage->Type == EBCStageType::Choice && Stage->Options.Num() > 0)
	{
		const FBCOptionDef& Chosen = Stage->Options[FMath::Clamp(Option, 0, Stage->Options.Num() - 1)];
		CloseBallot();
		AddEffects(Chosen.Effects);
		CloseStage(Chosen.Goto);
		return;
	}
	// What the players would have in their hands or behind them by now.
	for (const FName Key : Stage->Keys)
	{
		TArray<FBCMissionSlot*> Found;
		FindSlots(Key, Found);
		for (FBCMissionSlot* Slot : Found)
		{
			if (Stage->Type == EBCStageType::Collect || Stage->Type == EBCStageType::Eliminate || Stage->Type == EBCStageType::Destroy)
			{
				if (Stage->Type == EBCStageType::Collect && Slot->Def)
				{
					Carried.FindOrAdd(Slot->Def->What) += 1;
				}
				Dismiss(*Slot, true);
				Slot->State = Stage->Type == EBCStageType::Collect ? FBCMissionSlot::EState::Gone : FBCMissionSlot::EState::Lost;
			}
		}
	}
	CloseStage(NAME_None);
}

int32 ABCMissionRun::CountMissing() const
{
	int32 Missing = 0;
	for (const FBCMissionSlot& Slot : Slots)
	{
		Missing += Slot.State == FBCMissionSlot::EState::Waiting ? 1 : 0;
	}
	return Missing;
}

void ABCMissionRun::ServerTick(float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (Phase == EBCRunPhase::Over)
	{
		return;
	}

	for (int32 Index = Members.Num() - 1; Index >= 0; --Index)
	{
		if (!IsValid(Members[Index]) || Members[Index]->IsInactive())
		{
			// Whoever loses the line has no character any more when we hear of it.
			const FName Who = CastOf.FindRef(Members[Index]);
			if (!Who.IsNone())
			{
				LostMembers.Add(Who);
			}
			Members.RemoveAt(Index);
		}
	}
	for (APlayerState* Player : Members)
	{
		const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
		if (Member && !Member->CastId.IsNone())
		{
			CastOf.Add(Player, Member->CastId);
		}
	}
	if (!Def->Setup.Limp.IsEmpty() && Limping.IsEmpty() && Phase == EBCRunPhase::Playing)
	{
		// Bonnie's burnt leg after June 1933. For looks only.
		for (const FName Id : Def->Setup.Limp)
		{
			APawn* Person = Cast<APawn>(FindCast(Id));
			if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
			{
				Character->SetLimp(true);
				Limping.Add(Person);
			}
		}
	}
	if (!Leader || !Members.Contains(Leader))
	{
		Leader = Members.Num() > 0 ? Members[0] : nullptr;
	}
	if (Members.IsEmpty() && !bTesting)
	{
		EmptyFor += DeltaSeconds;
		if (EmptyFor > (Def->bEncounter ? 5.f : EmptySeconds))
		{
			GiveUp();
		}
		return;
	}
	EmptyFor = 0.f;

	if (GoOnWithoutGiver())
	{
		return;
	}
	TickSlots(DeltaSeconds);
	SeatRiders();
	TickTrain();
	TickSpeech(static_cast<float>(Now));
	if (!WantedStar.IsNone() && Now >= NextSwitch)
	{
		TrySwitch();
	}

	if (Phase == EBCRunPhase::Failed)
	{
		const IBCLawInterface* Police = IBCLawInterface::Get(this);
		if (Police && Members.ContainsByPredicate([Police](const APlayerState* Player) { return Player && Police->GetCustody(Player) != EBCCustody::Free; }))
		{
			// Out of a cell nobody is put back into the job: the police would call it an escape. The answer counts when the last of them is free.
			return;
		}
		const int32 Choice = CountBallot();
		if (Choice == 0 || Choice == 2)
		{
			CloseBallot();
			PassUntil = Choice == 2 ? LostStage : INDEX_NONE;
			Restore();
		}
		else if (Choice > 0)
		{
			CloseBallot();
			GiveUp();
		}
		return;
	}
	if (Phase == EBCRunPhase::Passed)
	{
		if (Now - PhaseSince > ResultSeconds)
		{
			Finish(true);
		}
		return;
	}

	if (WaitingStage != INDEX_NONE)
	{
		const int32 Choice = CountBallot();
		if (Choice != INDEX_NONE)
		{
			CloseBallot();
			const int32 Index = WaitingStage;
			// Somebody may have joined the server while they were thinking.
			if (Choice == 0 && Def->Stages.IsValidIndex(Index) && ShouldWaitFor(Def->Stages[Index]))
			{
				BCMissionWorld::PassTimeTo(GetWorld(), Def->Stages[Index].Hour);
			}
			OpenStage(Index);
		}
		return;
	}

	const FBCStageDef* Stage = GetStage();
	if (!Stage)
	{
		return;
	}
	const bool bTalk = Stage->Type == EBCStageType::Cutscene || Stage->Type == EBCStageType::Dialogue || Stage->Type == EBCStageType::Choice;
	if (!bTalk)
	{
		Seconds += DeltaSeconds;
	}
	for (const APlayerState* Player : Members)
	{
		const APawn* Person = BCMissionWorld::PersonOf(Player);
		if (const APawn* Car = BCMissionWorld::IsDriving(Person) ? BCMissionWorld::VehicleOf(Person) : nullptr)
		{
			CarHealth = BCMissionWorld::VehicleHealth(Car);
			LastCar = const_cast<APawn*>(Car);
		}
	}
	if (Now > NextMarkerRefresh)
	{
		NextMarkerRefresh = Now + 1.0;
		RefreshMarkers();
	}
	if (PassUntil != INDEX_NONE && PassLostStage(Now))
	{
		return;
	}
	if (WaitOutArrest(DeltaSeconds))
	{
		return;
	}
	if (!bTesting && TickGun())
	{
		return;
	}
	if (!bTesting && StageIndex == 0 && Def->bHasGiver && Def->Stages[0].Type == EBCStageType::Dialogue && Markers.Num() > 0)
	{
		// To walk away from the first words is to say no.
		const FVector Speaker = Markers[0].Actor ? Markers[0].Actor->GetActorLocation() : FVector(Markers[0].Position);
		TArray<APawn*> Listeners;
		GetPeople(Listeners, false);
		if (Listeners.Num() > 0 && !Listeners.ContainsByPredicate([&Speaker](const APawn* Person) { return FVector::Dist2D(Person->GetActorLocation(), Speaker) < 1200.0; }))
		{
			GiveUp();
			return;
		}
	}
	if (bTesting || CheckFailures(DeltaSeconds))
	{
		if (bStageLost)
		{
			LoseStage();
		}
		return;
	}
	TickFriends();
	const bool bTaskDone = TickTask(*Stage, DeltaSeconds);
	if (bStageLost)
	{
		LoseStage();
		return;
	}
	if (bTaskDone)
	{
		if (Phase == EBCRunPhase::Playing)
		{
			CloseStage(Picked);
		}
		return;
	}
	if (Phase != EBCRunPhase::Playing)
	{
		return;
	}
	if (Stage->bOptional && IsSkipped(SkipSerial))
	{
		if (Stage->bGoesOnWhenLost)
		{
			LoseStage();
			return;
		}
		CloseStage(NAME_None);
		return;
	}
	if (TimerEnd > 0.f && GetServerTime() > TimerEnd && Stage->TimeLimit > 0.f && Stage->bArriveLate)
	{
		BeLate(*Stage);
	}
	else if (TimerEnd > 0.f && GetServerTime() > TimerEnd && Stage->TimeLimit > 0.f)
	{
		if (Stage->bGoesOnWhenLost)
		{
			LoseStage();
		}
		else if (Stage->bOptional)
		{
			CloseStage(NAME_None);
		}
		else
		{
			Fail(Stage->FailMessage.IsEmpty() ? TEXT("Too late.") : Stage->FailMessage);
		}
	}
}

// ---------------------------------------------------------------- what counts

bool ABCMissionRun::IsFlagSet(FName Flag) const
{
	// "cast_buck" is true while somebody of the party is Buck.
	FString Who = Flag.ToString();
	if (Who.RemoveFromStart(TEXT("cast_")))
	{
		TArray<FName> Party;
		GetParty(Party);
		return Party.Contains(FName(*Who));
	}
	const FString* Mine = Pending.Flags.Find(Flag);
	const FString Value = Mine ? *Mine : Owning->GetFlag(Flag);
	return !Value.IsEmpty() && Value != TEXT("false") && Value != TEXT("0");
}

void ABCMissionRun::AddEffects(const FBCEffectsDef& Effects)
{
	if (Effects.Heat != 0.f)
	{
		for (const APlayerState* Player : Members)
		{
			BCMissionWorld::SetHeat(Player, FMath::Clamp(BCMissionWorld::HeatOf(Player) + Effects.Heat, 0.f, 5.f));
		}
	}
	FBCEffectsDef Later = Effects;
	Later.Heat = 0.f;
	Pending.Append(Later);
}

bool ABCMissionRun::WaitOutArrest(float DeltaSeconds)
{
	// While all of them are in cuffs or behind bars the job stands still. An encounter does not wait for anybody.
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	int32 Taken = 0;
	for (const APlayerState* Player : Members)
	{
		Taken += Law && Player && Law->GetCustody(Player) != EBCCustody::Free ? 1 : 0;
	}
	if (!bTesting && !Def->bEncounter && Members.Num() > 0 && Taken == Members.Num())
	{
		HeldFor += DeltaSeconds;
		AllDownFor = 0.f;
		if (!bHeld)
		{
			bHeld = true;
			Dirty();
		}
		return true;
	}
	if (!bHeld)
	{
		return false;
	}
	bHeld = false;
	TimerEnd += TimerEnd > 0.f ? HeldFor : 0.f;
	Ballot.End += Ballot.End > 0.f ? HeldFor : 0.f;
	StageSince += HeldFor;
	HeldFor = 0.f;
	FarFor = 0.f;
	// Whoever climbed out of the window has left the guns at the desk. The job gives them another, once more what it began with.
	UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	TArray<APawn*> People;
	GetPeople(People, false);
	for (APawn* Person : People)
	{
		IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
		TArray<FBCLoadoutEntry> Guns;
		if (Combatant)
		{
			Combatant->GetLoadout(Guns);
		}
		for (const TPair<FName, int32>& Pair : Def->Setup.Weapons)
		{
			const FName Gun = Pair.Key;
			if (Combatant && !bDisarmed && !Guns.ContainsByPredicate([Gun](const FBCLoadoutEntry& Entry) { return Entry.Weapon == Gun; }))
			{
				Combatant->GiveWeapon(Pair.Key, Pair.Value, false);
			}
		}
		if (Things)
		{
			Things->Notify(Person, FText::FromString(FString(TEXT("The job goes on"))), false);
		}
	}
	RefreshMarkers();
	Dirty();
	return false;
}

bool ABCMissionRun::IsPaidByGiver() const
{
	return Def && BCTestMap::IsTownGame(GetWorld()) && !Def->GiverResident.IsNone() && Def->Rewards.Money > 0.0 && Def->Setup.Holds.IsEmpty();
}

bool ABCMissionRun::GoOnWithoutGiver()
{
	const FBCStageDef* Stage = GetStage();
	const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	if (!Stage || !Life || bTesting || Phase != EBCRunPhase::Playing || WaitingStage != INDEX_NONE || !BCTestMap::IsTownGame(GetWorld()) || Def->GiverResident.IsNone() || !Life->IsResidentDead(Def->GiverResident))
	{
		return false;
	}
	if (IsPaidByGiver())
	{
		// Nobody is left who wants the picture or pays for it. "Try again" brings them back, see Restore.
		Fail(Def->GiverName + TEXT(" is dead."), true);
		return true;
	}
	const FName Dead = Def->GiverResident;
	for (FBCMissionSlot& Slot : Slots)
	{
		if (Slot.Def && Slot.Def->Resident == Dead && Slot.State == FBCMissionSlot::EState::Waiting)
		{
			// Nobody who looks like them comes in their place.
			Slot.State = FBCMissionSlot::EState::Gone;
		}
	}
	const FBCMissionSlot* With = Stage->Type == EBCStageType::Dialogue ? FindSlot(Stage->With) : nullptr;
	const bool bTalk = With && With->Def && With->Def->Resident == Dead;
	const bool bToThem = Stage->Type == EBCStageType::Goto && Stage->Spawns.ContainsByPredicate([Dead](const FBCSpawnDef& Spawn) { return Spawn.Resident == Dead; });
	if (!bTalk && !bToThem)
	{
		return false;
	}
	// Why nobody waits for them any more.
	if (UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this))
	{
		TArray<APawn*> People;
		GetPeople(People, false);
		for (const APawn* Person : People)
		{
			Things->Notify(Person, FText::FromString(Def->GiverName + TEXT(" is dead.")), false);
		}
	}
	if (StageIndex == 0)
	{
		StopTask();
		StopSpeech();
		bCheckpointNext = true;
		GoTo(1);
	}
	else
	{
		Pass();
	}
	return true;
}

void ABCMissionRun::FindSacks(TArray<AActor*>& Out) const
{
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	TArray<AActor*> All;
	if (Things && Def)
	{
		Things->GetBags(All);
	}
	for (AActor* One : All)
	{
		const IBCBagInterface* Bag = Cast<IBCBagInterface>(One);
		if (Bag && Bag->GetBagContents().Job != 0 && Def->Setup.Holds.Contains(Bag->GetBagContents().Source))
		{
			Out.Add(One);
		}
	}
}

void ABCMissionRun::BringSack(bool bArrested)
{
	UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	APawn* Person = Members.Num() > 0 ? BCMissionWorld::PersonOf(Members[0]) : nullptr;
	if (!Things || !Person || !bRobbed)
	{
		return;
	}
	TArray<AActor*> Sacks;
	FindSacks(Sacks);
	FBCBagContents Money;
	for (AActor* Sack : Sacks)
	{
		IBCBagInterface* Bag = Cast<IBCBagInterface>(Sack);
		const AActor* Holder = Bag ? Bag->GetBagHolder() : nullptr;
		FBCBagContents Found;
		if (Bag && !IsMember(BCMissionWorld::PlayerOf(Cast<APawn>(Holder))) && Bag->TakeBag(Found))
		{
			Money.Cents += Found.Cents;
			Money.Weight += Found.Weight;
			Money.Items.Append(Found.Items);
			Money.Source = Found.Source;
			Money.Job = Found.Job;
		}
	}
	if (Sacks.IsEmpty() && bArrested && Checkpoint.SackCents > 0)
	{
		// The police took it with the guns. The guns come back as well.
		Money.Cents = Checkpoint.SackCents;
		Money.Weight = Checkpoint.SackWeight;
		Money.Job = Checkpoint.SackJob;
		Money.Source = Def->Setup.Holds[0];
	}
	if (Money.Job != 0)
	{
		Things->SpawnBag(Money, Person->GetActorLocation(), Person);
	}
}

bool ABCMissionRun::TickGun()
{
	const FBCStageDef* Stage = GetStage();
	const int32 Label = Stage && !Stage->Gun.IsNone() && UseDone != 1 && !Def->Setup.Holds.IsEmpty() ? Def->FindLabel(Stage->Gun) : INDEX_NONE;
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	const FBCPlace* House = Label != INDEX_NONE && Things ? Things->FindPlace(Def->Setup.Holds[0]) : nullptr;
	if (!House)
	{
		return false;
	}
	TArray<APawn*> People;
	GetPeople(People, true);
	for (APawn* Person : People)
	{
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
		if (!Combatant || Combatant->IsHolstered() || Combatant->GetClip() + Combatant->GetReserve() <= 0)
		{
			continue;
		}
		const bool bInside = House->Contains(Person->GetActorLocation(), 0.f);
		if (!bInside && Stage->Type != EBCStageType::Choice)
		{
			continue;
		}
		StopTask();
		StopSpeech();
		bCheckpointNext = true;
		GoTo(Label);
		const FBCStageDef* Robbery = Def->FindRobberyAhead(StageIndex);
		if (IBCEconomyInterface* Economy = bInside && Robbery ? IBCEconomyInterface::Get(this) : nullptr)
		{
			Economy->StartRobbery(Robbery->At.Id, Person, EBCRobberyMode::HoldUp, FMath::RoundToInt64(Robbery->MinMoney * 100.0));
		}
		return true;
	}
	return false;
}

void ABCMissionRun::WarnBehind(FName Key, bool bFar, float Left)
{
	if (bFar == (LeftBehind == Key))
	{
		return;
	}
	if (bFar)
	{
		LeftBehind = Key;
		BehindUntil = GetServerTime() + Left;
		if (!Markers.ContainsByPredicate([Key](const FBCMissionMarker& Marker) { return Marker.Key == Key; }))
		{
			MarkKey(Key, EBCMarkerKind::Person, FString());
			bBehindMarked = true;
		}
	}
	else
	{
		LeftBehind = NAME_None;
		BehindUntil = 0.f;
		if (bBehindMarked)
		{
			Markers.RemoveAll([Key](const FBCMissionMarker& Marker) { return Marker.Key == Key; });
			bBehindMarked = false;
		}
	}
	Dirty();
}

bool ABCMissionRun::CheckFailures(float DeltaSeconds)
{
	const FBCStageDef* Stage = GetStage();
	auto FailWith = [&](const FString& Text)
	{
		Fail(Stage->FailMessage.IsEmpty() ? Text : Stage->FailMessage);
		return true;
	};
	// On a stage with a time limit the failMessage is about the time. "Too late" is the wrong thing to say about somebody who was shot.
	auto FailPlainly = [&](const FString& Text)
	{
		Fail(Stage->FailMessage.IsEmpty() || Stage->TimeLimit > 0.f ? Text : Stage->FailMessage);
		return true;
	};

	if (Stage->Type != EBCStageType::Cutscene)
	{
		AllDownFor = IsAnyoneAble() ? 0.f : AllDownFor + DeltaSeconds;
		if (AllDownFor > 2.5f)
		{
			Fail(Members.Num() > 1 ? TEXT("Everybody was shot.") : TEXT("You didn't make it."), true);
			return true;
		}
	}

	for (const FBCFailDef& Condition : Stage->FailIf)
	{
		switch (Condition.Kind)
		{
		case EBCFailKind::Dead:
		{
			TArray<FBCMissionSlot*> Found;
			FindSlots(Condition.Key, Found);
			for (const FBCMissionSlot* Slot : Found)
			{
				if (!IsSlotFine(*Slot) && !Slot->bPlayed)
				{
					return FailPlainly(SpeakerName(Condition.Key) + TEXT(" is dead."));
				}
			}
			break;
		}
		case EBCFailKind::VehicleDestroyed:
			if (const FBCMissionSlot* Slot = FindSlot(Condition.Key))
			{
				if (!IsSlotFine(*Slot))
				{
					return FailPlainly(TEXT("The car is wrecked."));
				}
			}
			break;
		case EBCFailKind::HeatAbove:
			for (const APlayerState* Player : Members)
			{
				if (BCMissionWorld::HeatOf(Player) > Condition.Value + 0.01f)
				{
					return FailWith(TEXT("Too many police came, and the job is off."));
				}
			}
			break;
		case EBCFailKind::Distance:
		{
			const FBCMissionSlot* Slot = FindSlot(Condition.Key);
			double Distance = 0.0;
			if (Slot && Slot->Actor.IsValid() && NearestPerson(Slot->Actor->GetActorLocation(), &Distance))
			{
				const double Limit = Condition.Value * 100.0;
				FirstGap = FirstGap < 0.0 ? Distance : FirstGap;
				bWasNear |= Distance < Limit;
				if (!bWasNear && GetWorld()->GetTimeSeconds() - StageSince < 20.0 + FirstGap / 250.0)
				{
					// Still on the way to each other.
					break;
				}
				FarFor = Distance > Limit ? FarFor + DeltaSeconds : 0.f;
				WarnBehind(Condition.Key, FarFor > 0.5f, 19.5f);
				if (FarFor > 20.f)
				{
					return FailWith(TEXT("You lost ") + SpeakerName(Condition.Key) + TEXT("."));
				}
			}
			break;
		}
		case EBCFailKind::Detected:
			// Only what happened during this stage: being seen earlier has had its price.
			if (bSeenNow)
			{
				return FailWith(TEXT("You were seen."));
			}
			break;
		case EBCFailKind::Kills:
			if (StageKills >= FMath::Max(1, FMath::RoundToInt32(Condition.Value)))
			{
				return FailWith(TEXT("Nobody was supposed to die."));
			}
			break;
		case EBCFailKind::Fragile:
			if (const FBCMissionSlot* Slot = FindSlot(Condition.Key); Slot && Slot->Actor.IsValid() && DeltaSeconds > 0.f)
			{
				// A person suffers what the car does that they sit in.
				const AActor* Ride = BCMissionWorld::VehicleOf(Slot->Actor.Get());
				const FVector Velocity = Ride ? Ride->GetVelocity() : Slot->Actor->GetVelocity();
				// A guest's car stands still to the bit when their packets stay away, and goes on at full speed with the next one. That is the line and not the driver.
				const bool bLineHeld = Velocity.IsZero() != LoadVelocity.IsZero() && FMath::Max(Velocity.SizeSquared2D(), LoadVelocity.SizeSquared2D()) > FMath::Square(200.f);
				if (bLoadKnown && !bLineHeld)
				{
					// Sharp turns, hard brakes and blows. What an easy driver does, up to 600 cm/s2, costs nothing.
					const float Force = static_cast<float>((Velocity - LoadVelocity).Size2D()) / DeltaSeconds;
					LoadStrain = FMath::Max(0.f, LoadStrain + (FMath::Clamp((Force - 600.f) / 600.f, 0.f, 12.f) * 0.5f - 0.02f) * DeltaSeconds);
				}
				LoadVelocity = Velocity;
				bLoadKnown = true;
				SetMeter(FMath::Min(LoadStrain, 1.f), Condition.Label.IsEmpty() ? TEXT("Slipping") : *Condition.Label);
				if (LoadStrain >= 1.f)
				{
					return Condition.Message.IsEmpty() ? FailWith(TEXT("The load is broken.")) : FailPlainly(Condition.Message);
				}
			}
			break;
		case EBCFailKind::Everybody:
			// The rule above covers it.
			break;
		}
	}
	return false;
}

void ABCMissionRun::HandleEvent(const FBCEvent& Event)
{
	if (Phase != EBCRunPhase::Playing)
	{
		return;
	}
	const FName Tag = Event.Id.GetTagName();
	const APlayerState* By = Event.Instigator ? BCMissionWorld::PlayerOf(Event.Instigator) : nullptr;
	const bool bOurs = IsMember(By);
	// Players shoot each other too, also ones outside of this mission. That is a quarrel and neither a murder nor good aim.
	const IBCCharacterInterface* Struck = Cast<IBCCharacterInterface>(Event.Target);
	const bool bFriendly = Struck && Struck->IsPlayerSide();

	if (Tag == TEXT("BC.Event.Combat.Death"))
	{
		if (bOurs && Event.Target && !bFriendly)
		{
			++Kills;
			++StageKills;
		}
	}
	else if (Tag == TEXT("BC.Event.Combat.Shot"))
	{
		Shots += bOurs ? 1 : 0;
	}
	else if (Tag == TEXT("BC.Event.Combat.Damage"))
	{
		if (bOurs && Event.Target && !bFriendly && Event.Target != Event.Instigator)
		{
			++Hits;
		}
		if (Event.Target && IsMember(BCMissionWorld::PlayerOf(Event.Target)) && Event.Amount > 0.f)
		{
			// From a saved game it is known that somebody was hurt, but not who. Then the list stays empty, and nobody gets the medal.
			const ABCPlayerState* Victim = !bHurt || HurtOnes.Num() > 0 ? Cast<ABCPlayerState>(BCMissionWorld::PlayerOf(Event.Target)) : nullptr;
			bHurt = true;
			if (Victim)
			{
				HurtOnes.AddUnique(Victim->CastId);
			}
		}
	}
	else if (Tag == TEXT("BC.Event.Character.Respawned"))
	{
		// Alone, waking up at the doctor's means that it went wrong. Together, the others carry on.
		// An arrest only stops it for a while.
		// Not in Grapevine: no stars any more, so an arrest would count as having got away. There it is "Try again", as after a death.
		const bool bTakenAll = Event.Amount > 0.f && BCTestMap::IsTownGame(GetWorld()) && Event.Target && (Members.Num() == 1 ? Event.Target == BCMissionWorld::PersonOf(Members[0])
			: bHeld && Members.ContainsByPredicate([&Event](const APlayerState* Player) { return Event.Target == BCMissionWorld::PersonOf(Player); }));
		// One after the other is the same as all at once: when everybody has been taken or shot while they were to lose the police, nobody has got away.
		if (const APlayerState* Fell = Members.Num() > 1 && Event.Target && BCTestMap::IsTownGame(GetWorld()) ? BCMissionWorld::PlayerOf(Cast<APawn>(Event.Target)) : nullptr; Fell && IsMember(Fell))
		{
			FallenSince.AddUnique(TWeakObjectPtr<const APlayerState>(Fell));
		}
		const FBCStageDef* Running = GetStage();
		bool bAllFell = Members.Num() > 1 && Running && (Running->Type == EBCStageType::Escape || (Running->Type == EBCStageType::Enter && bRobbed)) && Event.Target
			&& Hunted.Contains(TWeakObjectPtr<const APlayerState>(BCMissionWorld::PlayerOf(Cast<APawn>(Event.Target))));
		for (const APlayerState* Player : Members)
		{
			const TWeakObjectPtr<const APlayerState> One(Player);
			bAllFell &= FallenSince.Contains(One) || !Hunted.Contains(One);
		}
		if (bTakenAll || bAllFell)
		{
			bHeld = false;
			HeldFor = 0.f;
			Fail(Event.Amount > 0.f ? TEXT("You were arrested.") : TEXT("Everybody was shot."), true);
		}
		else if (Members.Num() == 1 && Event.Target && Event.Target == BCMissionWorld::PersonOf(Members[0]) && (Event.Amount <= 0.f || Def->bEncounter))
		{
			Fail(Event.Amount > 0.f ? TEXT("You were arrested.") : TEXT("You didn't make it."), true);
		}
	}
	else if (const FBCStageDef* Stage = GetStage())
	{
		if (Stage->Type == EBCStageType::Rob && bOurs && Tag.ToString().StartsWith(TEXT("BC.Event.Robbery")))
		{
			// Started, bag, done: only the end counts, and only at this place.
			if (Tag.ToString().EndsWith(TEXT("Done")) && (Event.Name == Stage->At.Id || Event.Name.IsNone()))
			{
				UseDone = 1;
			}
		}
		else if (Tag == TEXT("BC.Event.Life.FileDone") && Stage->Type == EBCStageType::Interact && bOurs && !Stage->Desk.IsNone() && Event.Name == Stage->Desk && UseDone != 1)
		{
			static const FName What[] = { TEXT("file_left"), TEXT("file_took"), TEXT("file_changed"), TEXT("file_planted") };
			const IBCWordInterface* Word = IBCWordInterface::Get(this);
			FBCEffectsDef Read;
			// All of them, so that nothing is left of an earlier time.
			const int32 Done = FMath::Clamp(FMath::RoundToInt32(Event.Amount), 0, 3);
			for (int32 Index = 0; Index < 4; ++Index)
			{
				Read.Flags.Add(What[Index], Index == Done ? TEXT("true") : TEXT("false"));
			}
			Read.Flags.Add(TEXT("file_empty"), Word && Word->GetDesk().Notes.IsEmpty() ? TEXT("true") : TEXT("false"));
			AddEffects(Read);
			UseDone = 1;
		}
		else if (Tag == TEXT("BC.Event.Interaction.BagTaken") && Stage->Type == EBCStageType::Rob && bOurs && Event.Name == Stage->At.Id)
		{
			Clock2 += Event.Amount / 100.f;
		}
	}
}

// ---------------------------------------------------------------- failing, passing, ending

void ABCMissionRun::LoseStage()
{
	bStageLost = false;
	if (Phase != EBCRunPhase::Playing || bClosing || !Def->Stages.IsValidIndex(StageIndex))
	{
		return;
	}
	bClosing = true;
	++LostParts;
	const int32 Index = StageIndex;
	const FBCStageDef& Stage = Def->Stages[Index];
	StopTask();
	StopSpeech();
	AddEffects(Stage.OnFail);
	const int32 Target = Stage.FailGoto.IsNone() ? INDEX_NONE : Def->FindLabel(Stage.FailGoto);
	// Whoever tries again later tries from this side of the turn.
	bCheckpointNext = true;
	GoTo(Target != INDEX_NONE ? Target : Index + 1);
}

void ABCMissionRun::BeLate(const FBCStageDef& Stage)
{
	if (bLate)
	{
		return;
	}
	bLate = true;
	SetTimer(0.f);
	AddEffects(Stage.OnFail);
	Dirty();
}

void ABCMissionRun::Fail(const FString& Reason, bool bFinal)
{
	if (Phase != EBCRunPhase::Playing || bStageLost)
	{
		return;
	}
	const FBCStageDef* Lost = GetStage();
	if (!bFinal && Lost && Lost->bGoesOnWhenLost && !Lost->bArriveLate)
	{
		// Left at the end of this tick: whoever called still works on this stage.
		bStageLost = true;
		return;
	}
	++Failures;
	LostTimes = LostStage == StageIndex ? LostTimes + 1 : 1;
	LostStage = StageIndex;
	PassUntil = INDEX_NONE;
	StopTask();
	StopSpeech();
	Result = FBCMissionResult();
	Result.Text = Reason;
	Result.Seconds = Seconds;
	SetPhase(EBCRunPhase::Failed);
	Raise(TEXT("BC.Event.Mission.Failed"), MissionId, 0.f);
	if (Def->bEncounter)
	{
		GiveUp();
		return;
	}
	TArray<FString> Ways = { TEXT("Try again"), TEXT("Give up") };
	if (LostTimes >= 3)
	{
		// Nobody is locked out of the rest of a story by one task. It costs the medals, which are gone by now anyway.
		Ways.Add(TEXT("Skip this part"));
	}
	OpenBallot(EBCBallotKind::Retry, Reason, Ways, Members.Num() > 1 ? UBCMissionSettings::Get().RetrySeconds : 0.f);
}

void ABCMissionRun::Pass()
{
	StopTask();
	StopSpeech();

	Result = FBCMissionResult();
	Result.Seconds = Seconds;
	Result.Kills = static_cast<uint8>(FMath::Clamp(Kills, 0, 255));
	Result.Text = EndingText.IsEmpty() ? Words(Def->Epilogue) : EndingText;
	const float Accuracy = Shots > 0 ? 100.f * FMath::Min(Hits, Shots) / Shots : 0.f;
	for (int32 Index = 0; Index < Def->Medals.Num() && Index < 8; ++Index)
	{
		const FBCMedalDef& Medal = Def->Medals[Index];
		bool bWon = false;
		switch (Medal.Kind)
		{
		case EBCMedalKind::Time: bWon = Seconds < Medal.Value; break;
		case EBCMedalKind::NoKills: bWon = Kills == 0; break;
		case EBCMedalKind::NoDamage:
			// Each for themselves. The journal, which belongs to all, remembers it when one of them managed it.
			bWon = !bHurt || (HurtOnes.Num() > 0 && Members.ContainsByPredicate([this](const APlayerState* Player)
			{
				const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
				return Member && !HurtOnes.Contains(Member->CastId);
			}));
			Result.Hurt = HurtOnes;
			break;
		case EBCMedalKind::Stealth: bWon = !bDetected; break;
		case EBCMedalKind::Accuracy: bWon = Shots > 0 && Accuracy > Medal.Value; break;
		case EBCMedalKind::VehicleHealth: bWon = CarHealth * 100.f > Medal.Value; break;
		}
		// A checkpoint forgives a mistake, but a medal is for doing it in one go.
		if (bWon && Failures == 0)
		{
			Result.Medals |= static_cast<uint8>(1 << Index);
		}
	}

	FBCEffectsDef All = Pending;
	All.Append(Def->Rewards);
	/** Each one's part of what lay in the sacks. The title at the end says it, or a bank would end with "Done" instead of the money. */
	int64 FromSacks = 0;
	// Things picked up on the way that are of use afterwards. A ledger or a wedding ring belongs to the story, not in the pockets.
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	for (const FBCMissionSlot& Slot : Slots)
	{
		if (Slot.Def && Slot.Def->Type == EBCSpawnType::Pickup && Slot.State == FBCMissionSlot::EState::Gone && !Slot.Def->bQuest)
		{
			FBCItemInfo Info;
			if (!Economy || !Economy->GetItemInfo(Slot.Def->What, Info) || Info.Kind == EBCItemKind::Story || BCMissionWorld::IsWeapon(Slot.Def->What))
			{
				// Weapons were handed over when they were picked up.
				continue;
			}
			if (int32* Have = Carried.Find(Slot.Def->What))
			{
				if (*Have > 0)
				{
					--*Have;
					All.Items.FindOrAdd(Slot.Def->What) += 1;
				}
			}
		}
	}
	if (Owning->IsReplay())
	{
		// Played again: no money, no fame, nothing remembered but the medals.
		Owning->KeepReplay(Result.Medals, Seconds);
	}
	else
	{
		// The sacks first: whoever gave ten percent has to have something in the pocket, and nobody should carry the money about after "Split the money".
		if (BCTestMap::IsTownGame(GetWorld()))
		{
			// The sack of one who fell on the way lies somewhere in the street. It is shared as well.
			BringSack(false);
		}
		if (IBCEconomyInterface* Till = IBCEconomyInterface::Get(this))
		{
			TArray<APlayerState*> Crew;
			for (APlayerState* Player : Members)
			{
				Crew.Add(Player);
			}
			for (const FBCStageDef& Stage : Def->Stages)
			{
				if (Stage.Type == EBCStageType::Rob && !Stage.At.Id.IsNone())
				{
					const int64 Shared = Till->ShareSacks(Stage.At.Id, Crew);
					FromSacks += Shared / FMath::Max(1, Crew.Num());
					UE_LOG(LogBC, Display, TEXT("%s: %.2f dollars from %s shared among %d"), *MissionId.ToString(), Shared / 100.0, *Stage.At.Id.ToString(), Crew.Num());
				}
			}
		}
		Result.Cents = Owning->ApplyEffects(All, Members, Leader) + static_cast<int32>(FromSacks);
		Owning->RecordDone(*Def, Ending, Result.Medals, Seconds, Leader);
	}
	Pending = FBCEffectsDef();
	SetPhase(EBCRunPhase::Passed);
	Raise(TEXT("BC.Event.Mission.Passed"), MissionId, Seconds);
	if (Def->bEncounter || Def->bQuiet)
	{
		Finish(true);
	}
}

void ABCMissionRun::GiveUp()
{
	if (Phase != EBCRunPhase::Over)
	{
		if (Def->bEncounter && Phase == EBCRunPhase::Playing && !Pending.IsEmpty() && Members.Num() > 0)
		{
			// In an encounter every choice stands on its own: walking away afterwards does not undo it.
			Owning->ApplyEffects(Pending, Members, Leader);
			Pending = FBCEffectsDef();
		}
		Finish(Phase == EBCRunPhase::Passed);
	}
}

void ABCMissionRun::Finish(bool bPassed)
{
	StopTask();
	StopSpeech();
	CloseBallot();
	Music = NAME_None;
	Grade = NAME_None;
	StageIndex = INDEX_NONE;
	ReleaseEverybody();
	ReleaseEverything(false);
	PutDoorsBack(false);
	SetPhase(EBCRunPhase::Over);
	OnRep_Music();
	Raise(TEXT("BC.Event.Mission.Ended"), MissionId, bPassed ? 1.f : 0.f);
	Owning->OnRunOver(this, bPassed);
	// Long enough for everybody to hear of it.
	SetLifeSpan(3.f);
}

void ABCMissionRun::ReleaseEverybody()
{
	LockViewers(false);
	SetLimping(false);
	for (const TWeakObjectPtr<APawn>& Person : Limping)
	{
		if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person.Get()))
		{
			Character->SetLimp(false);
		}
	}
	Limping.Reset();
	SetDisarmed(false);
	SetHidePartner(false);
	for (const FName Character : Dressed)
	{
		if (IBCCharacterInterface* Person = Cast<IBCCharacterInterface>(FindCast(Character)))
		{
			Person->SetOutfit(NAME_None);
		}
	}
	Dressed.Reset();
	if (bOwnsWorld)
	{
		if (!Weather.IsNone())
		{
			BCMissionWorld::ReleaseWeather(GetWorld());
			Weather = NAME_None;
		}
		if (Owning)
		{
			Owning->ReleaseWorld(this);
		}
		bOwnsWorld = false;
	}
}

// ---------------------------------------------------------------- checkpoints

void ABCMissionRun::TakeCheckpoint(int32 Index)
{
	Checkpoint = FBCMissionCheckpoint();
	Checkpoint.bValid = true;
	Checkpoint.Stage = Index;
	Checkpoint.Pending = Pending;
	Checkpoint.Carried = Carried;
	Checkpoint.Ending = Ending;
	Checkpoint.EndingText = EndingText;
	Checkpoint.Music = Music;
	Checkpoint.Grade = Grade;
	Checkpoint.Weather = Weather;
	Checkpoint.Seconds = Seconds;
	Checkpoint.Kills = Kills;
	Checkpoint.Shots = Shots;
	Checkpoint.Hits = Hits;
	Checkpoint.CarHealth = CarHealth;
	Checkpoint.bHurt = bHurt;
	Checkpoint.bDetected = bDetected;
	Checkpoint.bLimp = bLimping;
	Checkpoint.bDisarmed = bDisarmed;
	Checkpoint.TakenWeapons = TakenWeapons;
	Checkpoint.TakenEquipped = TakenEquipped;
	Checkpoint.Star = Star;
	Checkpoint.FriendStage = FriendStage;
	Checkpoint.Doors = DoorOrders;
	Checkpoint.bRobbed = bRobbed;
	if (bRobbed)
	{
		TArray<AActor*> Sacks;
		FindSacks(Sacks);
		for (AActor* Sack : Sacks)
		{
			const FBCBagContents& Inside = Cast<IBCBagInterface>(Sack)->GetBagContents();
			Checkpoint.SackCents += Inside.Cents;
			Checkpoint.SackWeight += Inside.Weight;
			Checkpoint.SackJob = Inside.Job;
		}
	}
	for (const APlayerState* Player : Members)
	{
		Checkpoint.Heat = FMath::Max(Checkpoint.Heat, BCMissionWorld::HeatOf(Player));
	}

	auto KeyOfCar = [this](const AActor* Person)
	{
		const APawn* Car = BCMissionWorld::VehicleOf(Person);
		const FBCMissionSlot* Slot = Car ? Slots.FindByPredicate([Car](const FBCMissionSlot& Item) { return Item.Actor == Car; }) : nullptr;
		return Slot ? Slot->Key : NAME_None;
	};
	auto SeatIn = [](const AActor* Person)
	{
		const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Person));
		return Car ? Car->FindSeatOf(Cast<APawn>(Person)) : INDEX_NONE;
	};

	for (const FBCMissionSlot& Slot : Slots)
	{
		FBCMissionSlot Copy = Slot;
		Copy.Actor.Reset();
		Copy.Leader.Reset();
		Copy.Order = FBCMissionSlot::EOrder::None;
		Copy.Route.Reset();
		Copy.bArrived = false;
		Copy.bDriverIn = Slot.State == FBCMissionSlot::EState::Live && Slot.bDriverIn;
		Copy.Suspicion = 0.f;
		Copy.NearSince = -1.0;
		if (Slot.State == FBCMissionSlot::EState::Live)
		{
			const AActor* Actor = Slot.Actor.Get();
			if (!IsSlotFine(Slot) || !Actor)
			{
				Copy.State = FBCMissionSlot::EState::Lost;
			}
			else
			{
				Copy.State = Slot.bPlayed ? FBCMissionSlot::EState::Live : FBCMissionSlot::EState::Waiting;
				Copy.Actor = Slot.bPlayed ? Slot.Actor : nullptr;
				FVector Origin = Actor->GetActorLocation();
				if (!Slot.Def || Slot.Def->Type == EBCSpawnType::Person)
				{
					Origin.Z -= 90.0;
				}
				Copy.Place = Origin;
				Copy.bExact = true;
				Copy.Yaw = static_cast<float>(Actor->GetActorRotation().Yaw);
				if (const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Actor))
				{
					Car->WriteRecord(Copy.Record);
					Copy.bHasRecord = true;
				}
				Copy.RideKey = KeyOfCar(Actor);
				Copy.RideSeat = SeatIn(Actor);
			}
		}
		Checkpoint.Slots.Add(MoveTemp(Copy));
	}

	for (const APlayerState* Player : Members)
	{
		const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
		const APawn* Person = BCMissionWorld::PersonOf(Player);
		if (!Member || !Person)
		{
			continue;
		}
		FBCMissionCheckpoint::FPerson& Saved = Checkpoint.People.AddDefaulted_GetRef();
		Saved.CastId = Member->CastId;
		Saved.Transform = FTransform(FRotator(0.0, Person->GetActorRotation().Yaw, 0.0), Person->GetActorLocation());
		Saved.VehicleKey = KeyOfCar(Person);
		Saved.Seat = SeatIn(Person);
		if (Saved.VehicleKey.IsNone())
		{
			// A car of their own comes back as well.
			if (const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Person)))
			{
				Saved.OwnCar = BCMissionWorld::VehicleOf(Person);
				Car->WriteRecord(Saved.OwnRecord);
			}
		}
		if (const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person))
		{
			Combatant->GetLoadout(Saved.Loadout);
			Saved.Equipped = Combatant->GetEquipped();
		}
	}
	FallenSince.Reset();
	Hunted.Reset();
	Owning->OnCheckpoint(this);
}

void ABCMissionRun::Restore()
{
	if (IBCLifeInterface* Life = IsPaidByGiver() ? IBCLifeInterface::Get(this) : nullptr; Life && Life->IsResidentDead(Def->GiverResident))
	{
		Life->BringBack(Def->GiverResident);
	}
	FallenSince.Reset();
	Hunted.Reset();
	StopTask();
	StopSpeech();
	ReleaseEverything(true);
	LockViewers(false);
	// The money is back in the drawers, and what was forced or picked since is shut again. Everybody is moved away in this same moment.
	bRobbed = Checkpoint.bRobbed;
	if (!bRobbed)
	{
		ResetPlaces();
	}
	PutDoorsBack(true);
	const TMap<FName, FName> Wanted = Checkpoint.Doors;
	for (const TPair<FName, FName>& Door : Wanted)
	{
		OrderDoor(Door.Key, Door.Value);
	}

	Pending = Checkpoint.Pending;
	Carried = Checkpoint.Carried;
	Ending = Checkpoint.Ending;
	EndingText = Checkpoint.EndingText;
	Seconds = Checkpoint.Seconds;
	Kills = Checkpoint.Kills;
	Shots = Checkpoint.Shots;
	Hits = Checkpoint.Hits;
	CarHealth = Checkpoint.CarHealth;
	bHurt = Checkpoint.bHurt;
	HurtOnes.Reset();
	bDetected = Checkpoint.bDetected;
	Music = Checkpoint.Music;
	Grade = Checkpoint.Grade;
	AllDownFor = 0.f;
	Slots = Checkpoint.Slots;
	if (Checkpoint.People.IsEmpty() && Checkpoint.Stage > 0 && Def->Stages.IsValidIndex(0) && BCTestMap::IsTownGame(GetWorld()))
	{
		// A game saved before the people of the bank came with the first talk: without them the bank would be empty.
		for (const FBCSpawnDef& Spawn : Def->Stages[0].Spawns)
		{
			if (Spawn.Type == EBCSpawnType::Person && Spawn.bEssential && Spawn.Count <= 0
				&& !Slots.ContainsByPredicate([&Spawn](const FBCMissionSlot& Known) { return Known.Key == Spawn.Key || (Known.Def && !Spawn.Name.IsEmpty() && Known.Def->Name == Spawn.Name); }))
			{
				AddSlot(Spawn, Spawn.Key, 0, 1);
			}
		}
	}
	OpenFriends(Checkpoint.FriendStage);
	const bool bArrested = Result.Text == TEXT("You were arrested.");
	Result = FBCMissionResult();
	OnRep_Music();

	if (bOwnsWorld)
	{
		if (!Checkpoint.Weather.IsNone())
		{
			Weather = Checkpoint.Weather;
			ApplyWeather(true);
		}
	}

	SeatWishes.Reset();
	// Everybody out first, then the cars back to where they stood.
	TArray<APawn*> People;
	GetPeople(People, false);
	for (APawn* Person : People)
	{
		if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Person)))
		{
			Car->TryExit(Person, true);
		}
	}
	// As the one they were, before the places and guns of that person are given back.
	const FName Who = Checkpoint.Star.IsNone() && Members.Num() == 1 && Checkpoint.People.Num() == 1 ? Checkpoint.People[0].CastId : Checkpoint.Star;
	if (!Who.IsNone())
	{
		const FName Before = Checkpoint.Star;
		SwitchTo(Who);
		Star = Before;
	}
	if (Checkpoint.People.IsEmpty())
	{
		// From a saved game: the guns are with the component, which hands them out when this is over.
		SetDisarmed(Checkpoint.bDisarmed);
	}
	else
	{
		// Together with the loadouts below. Guns that came back after this point were given twice before, or lost.
		bDisarmed = Checkpoint.bDisarmed;
		TakenWeapons = Checkpoint.TakenWeapons;
		TakenEquipped = Checkpoint.TakenEquipped;
	}
	// By number plate: driver and passengers each remember the same car.
	TMap<FString, TWeakObjectPtr<AActor>> Replaced;
	for (FBCMissionCheckpoint::FPerson& Saved : Checkpoint.People)
	{
		AActor* Old = Saved.OwnCar.Get();
		UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
		if (Saved.OwnRecord.Model.IsNone() || !Vehicles)
		{
			continue;
		}
		if (const TWeakObjectPtr<AActor>* Same = Replaced.Find(Saved.OwnRecord.Plate))
		{
			Saved.OwnCar = *Same;
			continue;
		}
		if (!Old)
		{
			// Sold, hidden in a garage or gone: it does not come back while the money stays.
			Saved.OwnCar.Reset();
			continue;
		}
		if (const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Old))
		{
			bool bTaken = false;
			for (int32 Seat = 0; Seat < Car->GetNumSeats(); ++Seat)
			{
				bTaken |= Car->GetOccupant(Seat) != nullptr;
			}
			if (bTaken)
			{
				// Somebody outside the mission drives it now.
				Saved.OwnCar.Reset();
				continue;
			}
		}
		FBCVehicleRecord Record = Saved.OwnRecord;
		Record.Transform = FTransform(Record.Transform.GetRotation(), Record.Transform.GetLocation() + FVector(0.0, 0.0, 25.0));
		if (Old)
		{
			Old->Destroy();
		}
		AActor* New = Vehicles->RestoreVehicle(Record);
		Replaced.Add(Saved.OwnRecord.Plate, New);
		Saved.OwnCar = New;
	}
	for (int32 Index = 0; Index < Members.Num(); ++Index)
	{
		const ABCPlayerState* Member = Cast<ABCPlayerState>(Members[Index]);
		APawn* Person = BCMissionWorld::PersonOf(Members[Index]);
		if (!Member || !Person)
		{
			continue;
		}
		BCMissionWorld::SetHeat(Member, Checkpoint.Heat);
		const FBCMissionCheckpoint::FPerson* Mine = Checkpoint.People.FindByPredicate([Member](const FBCMissionCheckpoint::FPerson& Saved) { return Saved.CastId == Member->CastId; });
		const FBCMissionCheckpoint::FPerson* Place = Mine ? Mine : (Checkpoint.People.Num() > 0 ? &Checkpoint.People[0] : nullptr);
		IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
		if (Combatant)
		{
			if (Combatant->GetCondition() != EBCCondition::Able)
			{
				Combatant->Revive(Combatant->GetMaxHealth());
			}
			Combatant->Heal(Combatant->GetMaxHealth());
			if (Mine)
			{
				Combatant->SetLoadout(Mine->Loadout, Mine->Equipped);
			}
		}
		if (Place)
		{
			FVector Where = Place->Transform.GetLocation();
			if (!Mine)
			{
				Where += FRotator(0.0, 70.0 * Index, 0.0).Vector() * 160.0;
			}
			if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
			{
				Character->TeleportCharacter(Where, Place->Transform.Rotator());
			}
			else
			{
				Person->TeleportTo(Where, Place->Transform.Rotator());
			}
		}
		if (Mine && (!Mine->VehicleKey.IsNone() || Mine->OwnCar.IsValid()))
		{
			FSeatWish& Wish = SeatWishes.AddDefaulted_GetRef();
			Wish.Person = Person;
			Wish.Car = Mine->OwnCar;
			Wish.CarKey = Mine->VehicleKey;
			Wish.Seat = FMath::Max(0, Mine->Seat);
		}
	}
	BringSack(bArrested);
	SetPhase(EBCRunPhase::Playing);
	const int32 Index = Checkpoint.Stage;
	// The snapshot stays as it is: starting the stage must not take it again from half-loaded surroundings.
	const FBCMissionCheckpoint Keep = Checkpoint;
	// They have waited, or not, the first time.
	WaitingStage = INDEX_NONE;
	AskedHour = Index;
	GoTo(Index);
	if (StageIndex == Index)
	{
		Checkpoint = Keep;
	}
}

// ---------------------------------------------------------------- votes

void ABCMissionRun::OpenBallot(EBCBallotKind Kind, const FString& Question, const TArray<FString>& Options, float Limit)
{
	Ballot = FBCMissionBallot();
	Ballot.Kind = Kind;
	Ballot.Serial = static_cast<uint16>(++LastSerial);
	Ballot.Decider = Kind == EBCBallotKind::Choice && Members.Num() > 1 ? PickDecider() : nullptr;
	Ballot.Question = Question;
	Ballot.Options = Options;
	Ballot.End = Limit > 0.f ? GetServerTime() + Limit : 0.f;
	Dirty();
}

APlayerState* ABCMissionRun::PickDecider() const
{
	for (APlayerState* Player : Members)
	{
		const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
		if (Member && !Star.IsNone() && Member->CastId == Star)
		{
			return Player;
		}
	}
	return IsMember(Leader) ? Leader.Get() : Members.Num() > 0 ? Members[0].Get() : nullptr;
}

void ABCMissionRun::CastVote(APlayerState* Player, int32 BallotSerial, int32 Option)
{
	if (Ballot.Kind == EBCBallotKind::None || BallotSerial != Ballot.Serial || !IsMember(Player) || !Ballot.Options.IsValidIndex(Option))
	{
		return;
	}
	FBCMissionVote* Mine = Ballot.Votes.FindByPredicate([Player](const FBCMissionVote& Vote) { return Vote.Player.Get() == Player; });
	if (!Mine)
	{
		Mine = &Ballot.Votes.AddDefaulted_GetRef();
		Mine->Player = Player;
	}
	Mine->Option = static_cast<uint8>(Option);
	const float Soon = GetServerTime() + UBCMissionSettings::Get().VoteSeconds;
	if (Members.Num() > 1 && !Ballot.Decider && (Ballot.End <= 0.f || Ballot.End > Soon))
	{
		Ballot.End = Soon;
	}
	// Advice hurries nobody. But when all the others have spoken, one who has gone from the keyboard must not stop the mission for ever.
	else if (Ballot.Decider && Player != Ballot.Decider && Ballot.End <= 0.f && Ballot.Votes.Num() >= Members.Num() - 1)
	{
		Ballot.End = GetServerTime() + 4.f * UBCMissionSettings::Get().VoteSeconds;
	}
	Dirty();
}

int32 ABCMissionRun::CountBallot()
{
	if (Ballot.Kind == EBCBallotKind::None || Ballot.Options.IsEmpty())
	{
		return 0;
	}
	Ballot.Votes.RemoveAll([this](const FBCMissionVote& Vote) { return !IsMember(Vote.Player); });
	const bool bTimeUp = Ballot.End > 0.f && GetServerTime() > Ballot.End;
	if (Ballot.Kind == EBCBallotKind::Retry && BCTestMap::IsTownGame(GetWorld()) && (Ballot.Votes.ContainsByPredicate([](const FBCMissionVote& Vote) { return Vote.Option == 0; }) || (bTimeUp && Ballot.Votes.IsEmpty())))
	{
		// One who says "Try again" is enough, and silence means the same: nobody waits for the other to find the button.
		return 0;
	}
	if (Ballot.Decider && !IsMember(Ballot.Decider))
	{
		// They have left: the next one decides.
		Ballot.Decider = PickDecider();
		Dirty();
	}
	if (Ballot.Decider)
	{
		if (const FBCMissionVote* Word = Ballot.Votes.FindByPredicate([this](const FBCMissionVote& Vote) { return Vote.Player == Ballot.Decider; }))
		{
			return Word->Option;
		}
		if (!bTimeUp)
		{
			return INDEX_NONE;
		}
	}
	if (Ballot.Votes.Num() < Members.Num() && !bTimeUp)
	{
		return INDEX_NONE;
	}
	if (Ballot.Votes.IsEmpty())
	{
		return Ballot.Kind == EBCBallotKind::Retry ? 1 : 0;
	}
	TArray<int32> Counts;
	Counts.Init(0, Ballot.Options.Num());
	int32 LeaderOption = INDEX_NONE;
	for (const FBCMissionVote& Vote : Ballot.Votes)
	{
		++Counts[Vote.Option];
		LeaderOption = Vote.Player == Leader ? Vote.Option : LeaderOption;
	}
	int32 Best = 0;
	for (int32 Index = 1; Index < Counts.Num(); ++Index)
	{
		if (Counts[Index] > Counts[Best] || (Counts[Index] == Counts[Best] && Index == LeaderOption))
		{
			Best = Index;
		}
	}
	return Best;
}

void ABCMissionRun::CloseBallot()
{
	if (Ballot.Kind != EBCBallotKind::None)
	{
		Ballot = FBCMissionBallot();
		Dirty();
	}
}

void ABCMissionRun::VoteSkip(APlayerState* Player, int32 ForSerial)
{
	if (Phase == EBCRunPhase::Playing && SkipSerial != 0 && ForSerial == SkipSerial && IsMember(Player) && !SkipVotes.Contains(Player))
	{
		SkipVotes.Add(Player);
		Dirty();
	}
	else if (Phase == EBCRunPhase::Passed && IsMember(Player) && Player == Leader.Get())
	{
		// "Continue" on the result page.
		PhaseSince = -1000.0;
	}
}

void ABCMissionRun::StepOut(APlayerState* Player, bool bOut)
{
	APawn* Person = BCMissionWorld::PersonOf(Player);
	IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
	if (Phase != EBCRunPhase::Playing || Scene.Serial == 0 || !Character || !Scene.Viewers.Contains(Player) || Scene.Away.Contains(Player) == bOut)
	{
		return;
	}
	if (bOut)
	{
		const bool bActor = Scene.Shots.ContainsByPredicate([Person](const FBCMissionShot& Shot) { return Shot.At == Person || Shot.Look == Person; });
		if (bActor || IsInScene(Player) || BCMissionWorld::VehicleOf(Person))
		{
			return;
		}
		Scene.Away.Add(Player);
		SkipVotes.Remove(Player);
	}
	else
	{
		Scene.Away.Remove(Player);
	}
	// Only the feet: they stay unseen by the law and unhurt, like everybody in the scene.
	Character->SetMovementLocked(LockSource, !bOut);
	Dirty();
}

void ABCMissionRun::KeepNear()
{
	const TArray<TObjectPtr<APlayerState>> Out = Scene.Away;
	for (APlayerState* Player : Out)
	{
		const APawn* Person = BCMissionWorld::PersonOf(Player);
		if (Person && Scene.Shots.Num() > 0 && FVector::Dist2D(Person->GetActorLocation(), Scene.Shots[0].AtPosition) > UBCMissionSettings::Get().SceneDistance * 100.0)
		{
			StepOut(Player, false);
		}
	}
}

bool ABCMissionRun::IsSkipped(int32 ForSerial) const
{
	if (ForSerial == 0 || ForSerial != SkipSerial)
	{
		return false;
	}
	const TArray<TObjectPtr<APlayerState>>& Voters = Scene.Serial != 0 && Scene.Viewers.Num() > 0 ? Scene.Viewers : Members;
	int32 Present = 0;
	int32 For = 0;
	for (const APlayerState* Player : Voters)
	{
		if (IsMember(Player) && !Scene.Away.Contains(Player))
		{
			++Present;
			For += SkipVotes.Contains(Player) ? 1 : 0;
		}
	}
	return For > 0 && For * 2 > Present;
}

// ---------------------------------------------------------------- the crew

bool ABCMissionRun::AddMember(APlayerState* Player)
{
	if (!Player || Phase == EBCRunPhase::Over || Phase == EBCRunPhase::Passed || Members.Contains(Player))
	{
		return false;
	}
	Members.Add(Player);
	if (Scene.Serial != 0)
	{
		LateViewers.AddUnique(TWeakObjectPtr<APlayerState>(Player));
	}
	if (const ABCPlayerState* Member = Cast<ABCPlayerState>(Player))
	{
		LostMembers.Remove(Member->CastId);
		LeftByWish.Remove(Member->CastId);
		// A copy of the character they play steps aside.
		for (FBCMissionSlot& Slot : Slots)
		{
			const FName Who = Slot.Def ? Slot.Def->What : Slot.Key;
			if (Who == Member->CastId && !Slot.bHostile && (!Slot.Def || Slot.Def->Type == EBCSpawnType::Person) && !Slot.bPlayed)
			{
				Dismiss(Slot, true);
				Slot.bPlayed = true;
				Slot.State = FBCMissionSlot::EState::Live;
				Slot.Actor = BCMissionWorld::PersonOf(Player);
			}
		}
	}
	if (bLimping || bDisarmed)
	{
		const bool bLimp = bLimping;
		const bool bDisarm = bDisarmed;
		bLimping = false;
		SetLimping(bLimp);
		if (bDisarm)
		{
			bDisarmed = false;
			SetDisarmed(true);
		}
	}
	Dirty();
	OnRep_Members();
	return true;
}

void ABCMissionRun::RemoveMember(APlayerState* Player, bool bWished)
{
	const int32 Index = Members.IndexOfByKey(Player);
	if (Index == INDEX_NONE)
	{
		return;
	}
	const ABCPlayerState* Gone = Cast<ABCPlayerState>(Player);
	const FName Who = Gone && !Gone->CastId.IsNone() ? Gone->CastId : CastOf.FindRef(Player);
	if (!Who.IsNone())
	{
		if (bWished)
		{
			LostMembers.Remove(Who);
			LeftByWish.Add(Who);
		}
		else
		{
			LostMembers.Add(Who);
		}
		ReturnWeapons(Who);
	}
	if (APawn* Person = BCMissionWorld::PersonOf(Player))
	{
		if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
		{
			Character->SetMovementLocked(LockSource, false);
			Character->SetSpeedScale(LockSource, 1.f);
			if (Slowed.Remove(Person) > 0)
			{
				Character->SetSpeedScale(TEXT("mission"), 1.f);
				Character->SetEmotion(EBCEmotion::Neutral);
			}
		}
		if (IBCCombatantInterface* Combatant = Locked.Contains(Person) ? IBCCombatantInterface::Get(Person) : nullptr)
		{
			Combatant->SetDamageTakenScale(LockSource, 1.f);
		}
		Locked.Remove(Person);
	}
	if (Unseen.Contains(TWeakObjectPtr<APlayerState>(Player)))
	{
		Unseen.Remove(TWeakObjectPtr<APlayerState>(Player));
		if (IBCLawInterface* Law = IBCLawInterface::Get(this))
		{
			Law->SetSuppressed(LockSource, false, Player);
		}
	}
	Members.RemoveAt(Index);
	Scene.Viewers.Remove(Player);
	Scene.Away.Remove(Player);
	SkipVotes.Remove(Player);
	Dirty();
	OnRep_Members();
}

void ABCMissionRun::GetPeople(TArray<APawn*>& Out, bool bAbleOnly) const
{
	for (const APlayerState* Player : Members)
	{
		APawn* Person = BCMissionWorld::PersonOf(Player);
		if (Person && (!bAbleOnly || BCMissionWorld::IsAble(Person)))
		{
			Out.Add(Person);
		}
	}
}

APawn* ABCMissionRun::NearestPerson(const FVector& To, double* OutDistance, bool bAbleOnly) const
{
	TArray<APawn*> People;
	GetPeople(People, bAbleOnly);
	APawn* Best = nullptr;
	double BestDistance = TNumericLimits<double>::Max();
	for (APawn* Person : People)
	{
		const double Distance = FVector::Dist(Person->GetActorLocation(), To);
		if (Distance < BestDistance)
		{
			Best = Person;
			BestDistance = Distance;
		}
	}
	if (OutDistance)
	{
		*OutDistance = BestDistance;
	}
	return Best;
}

bool ABCMissionRun::IsAnyoneAble() const
{
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	TArray<APawn*> Fallen;
	bool bSomebody = false;
	for (const APlayerState* Player : Members)
	{
		APawn* Person = BCMissionWorld::PersonOf(Player);
		if (!Person)
		{
			// Between two bodies: neither standing nor beaten.
			return true;
		}
		bSomebody = true;
		const bool bJailed = Law && Law->GetCustody(Player) == EBCCustody::Jailed;
		if (!bJailed && BCMissionWorld::IsAble(Person))
		{
			return true;
		}
		if (!bJailed && BCMissionWorld::ConditionOf(Person) == EBCCondition::Down)
		{
			Fallen.Add(Person);
		}
	}
	if (!bSomebody)
	{
		return true;
	}
	// Somebody on their side may still help them up.
	if (Fallen.Num() > 0)
	{
		TArray<APawn*> Partners;
		BCMissionWorld::GetPartners(GetWorld(), Partners);
		for (const APawn* Partner : Partners)
		{
			for (const APawn* Person : Fallen)
			{
				if (BCMissionWorld::IsAble(Partner) && !Partner->IsHidden() && FVector::DistSquared(Partner->GetActorLocation(), Person->GetActorLocation()) < FMath::Square(4000.0))
				{
					return true;
				}
			}
		}
	}
	return false;
}

bool ABCMissionRun::PassLostStage(double Now)
{
	const FBCStageDef* Stage = GetStage();
	if (!Stage || StageIndex > PassUntil)
	{
		PassUntil = INDEX_NONE;
		return false;
	}
	if (Stage->Type == EBCStageType::Choice)
	{
		// They still decide for themselves.
		return false;
	}
	if (Now - PhaseSince < 2.5 || Now - StageSince < 0.4)
	{
		// Bodies and cars are still being put back.
		return true;
	}
	const bool bLast = StageIndex == PassUntil;
	const FBCPlaceDef To = Stage->Type == EBCStageType::Race && Stage->Path.Num() > 0 ? Stage->Path.Last() : (Stage->Deliver.IsSet() ? Stage->Deliver : Stage->At);
	if (bLast)
	{
		PassUntil = INDEX_NONE;
		LostStage = INDEX_NONE;
		LostTimes = 0;
		if (To.IsSet() && To.Kind != FBCPlaceDef::EKind::Actor)
		{
			TeleportMembers(To);
		}
	}
	DebugCompleteStage(0);
	return true;
}

FName ABCMissionRun::GetLeftBehind() const
{
	for (int32 Index = StageIndex + 1; Def && StageIndex >= 0 && Index < Def->Stages.Num(); ++Index)
	{
		const FBCStageDef& Next = Def->Stages[Index];
		if (Next.IsControl())
		{
			continue;
		}
		const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
		const AActor* Person = Next.Type == EBCStageType::Rescue && Data && Data->GetCastIds().Contains(Next.Key) ? FindCast(Next.Key) : nullptr;
		return Person && FVector::Dist2D(Person->GetActorLocation(), GroundOf(Next.At)) < 15000.0 ? Next.Key : NAME_None;
	}
	return NAME_None;
}

void ABCMissionRun::TeleportMembers(const FBCPlaceDef& Place)
{
	if (bPaper)
	{
		// The test of the story on a part of the map: nobody is sent to where there is no ground.
		EBCPlaceSlot There = EBCPlaceSlot::Open;
		FVector Point = PlaceOf(Place, &There);
		float Turn = 0.f;
		if (!BCMissionWorld::Ground(GetWorld(), Point, There, Turn, false))
		{
			return;
		}
	}
	const FName Behind = GetLeftBehind();
	EBCPlaceSlot Slot = EBCPlaceSlot::Open;
	FVector Where = PlaceOf(Place, &Slot);
	float Yaw = 0.f;
	BCMissionWorld::Ground(GetWorld(), Where, Slot, Yaw, true);

	TArray<APawn*> People;
	GetPeople(People, false);
	if (const IBCLawInterface* Law = IBCLawInterface::Get(this))
	{
		// Out of a cell the law would call it a jailbreak. They follow when they are free.
		People.RemoveAll([Law](const APawn* Person)
		{
			const APlayerState* Player = BCMissionWorld::PlayerOf(Person);
			return Player && Law->GetCustody(Player) != EBCCustody::Free;
		});
	}
	TArray<APawn*> Partners;
	BCMissionWorld::GetPartners(GetWorld(), Partners);
	for (APawn* Partner : Partners)
	{
		// Only the partner of a lone player: companions of the gang have places of their own.
		if (Cast<IBCCharacterInterface>(Partner) && Members.Num() == 1)
		{
			People.Add(Partner);
		}
	}
	if (!Behind.IsNone())
	{
		// "Find him in the fog": he is where he was, and waits.
		AActor* Lost = FindCast(Behind);
		People.RemoveAll([Lost](const APawn* Person) { return Person == Lost; });
		const APawn* Body = Cast<APawn>(Lost);
		if (IBCPartnerBrain* Mind = Body && !Body->IsPlayerControlled() ? Cast<IBCPartnerBrain>(Body->GetController()) : nullptr)
		{
			Mind->GiveOrder(EBCPartnerOrder::Wait, Body->GetActorLocation());
		}
	}
	for (int32 Index = 0; Index < People.Num(); ++Index)
	{
		APawn* Person = People[Index];
		if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Person)))
		{
			Car->TryExit(Person, true);
		}
		FVector Spot = Where;
		if (Index > 0)
		{
			Spot += FRotator(0.0, Yaw + 180.0 + (Index % 2 ? 40.0 : -40.0) * ((Index + 1) / 2), 0.0).Vector() * 150.0;
		}
		Spot = BCMissionWorld::FreeSpot(GetWorld(), Spot, Person) + FVector(0.0, 0.0, 95.0);
		if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
		{
			Character->TeleportCharacter(Spot, FRotator(0.0, Yaw, 0.0));
		}
		else if (BCGroundRescue::HasFooting(GetWorld(), Spot, 90.0, Person))
		{
			Person->TeleportTo(Spot, FRotator(0.0, Yaw, 0.0));
		}
	}
}

void ABCMissionRun::SwitchTo(FName Character)
{
	Star = Character;
	WantedStar = NAME_None;
	if (Members.Num() != 1 || Character.IsNone())
	{
		return;
	}
	WantedStar = Character;
	WantedUntil = GetWorld()->GetTimeSeconds() + 14.0;
	SwitchCar.Reset();
	TrySwitch();
}

void ABCMissionRun::TrySwitch()
{
	const double Now = GetWorld()->GetTimeSeconds();
	NextSwitch = Now + 0.4;
	const FName Character = WantedStar;
	const ABCPlayerState* Player = Members.Num() == 1 ? Cast<ABCPlayerState>(Members[0]) : nullptr;
	APlayerController* Controller = Player ? Player->GetPlayerController() : nullptr;
	IBCPlayerInterface* Asking = Cast<IBCPlayerInterface>(Controller);
	APawn* Old = BCMissionWorld::PersonOf(Player);
	const auto IsThem = [Player, Character]()
	{
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(BCMissionWorld::PersonOf(Player));
		return (Body ? Body->GetCastId() : Player->CastId) == Character;
	};
	if (!Asking || IsThem())
	{
		WantedStar = NAME_None;
		return;
	}
	TArray<APawn*> Partners;
	BCMissionWorld::GetPartners(GetWorld(), Partners);
	APawn** Known = Partners.FindByPredicate([Character](const APawn* Pawn)
	{
		const IBCCharacterInterface* Partner = Cast<IBCCharacterInterface>(Pawn);
		return Partner && Partner->GetCastId() == Character;
	});
	APawn* Next = Known ? *Known : nullptr;
	if (Next && Old)
	{
		if (HiddenPartners.Contains(TWeakObjectPtr<AActor>(Next)) && FVector::Dist2D(Next->GetActorLocation(), Old->GetActorLocation()) > 3000.0)
		{
			// Out of the way since the mission began, perhaps in another town: to where the scene showed them, or to the one who was played until now.
			FVector Spot = Old->GetActorLocation() - Old->GetActorForwardVector() * 150.0 - FVector(0.0, 0.0, 95.0);
			const FBCStageDef* Stage = GetStage();
			const FBCMarkDef* Mark = Stage ? Stage->Marks.FindByPredicate([Character](const FBCMarkDef& Item) { return Item.Key == Character && Item.At.IsSet(); }) : nullptr;
			if (Mark && FVector::Dist2D(GroundOf(Mark->At), Old->GetActorLocation()) < 15000.0)
			{
				Spot = GroundOf(Mark->At);
			}
			Cast<IBCCharacterInterface>(Next)->TeleportCharacter(BCMissionWorld::FreeSpot(GetWorld(), Spot, Next) + FVector(0.0, 0.0, 95.0), Old->GetActorRotation());
		}
		for (APawn* Person : { Old, Next })
		{
			// Nobody changes places at the wheel. They stop, and afterwards the one who is played now drives.
			APawn* Car = BCMissionWorld::IsDriving(Person) ? BCMissionWorld::VehicleOf(Person) : nullptr;
			if (!Car)
			{
				continue;
			}
			if (BCMissionWorld::SpeedOf(Car) > 500.f && Now < WantedUntil - 6.0)
			{
				return;
			}
			SwitchCar = Car;
			Cast<IBCVehicleInterface>(Car)->TryExit(Person, true);
		}
		IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Next);
		if (Combatant && (Combatant->GetCondition() == EBCCondition::Down || Combatant->GetCondition() == EBCCondition::KnockedOut))
		{
			Combatant->Revive(60.f);
		}
	}
	// The story may do it where a player may not.
	if (Next)
	{
		Asking->ChangeForStory(Character, true);
	}
	else
	{
		Asking->ChangeForStory(Character, false);
	}
	if (!IsThem())
	{
		if (Now > WantedUntil)
		{
			UE_LOG(LogBC, Warning, TEXT("%s: the player could not become %s and goes on as they are"), *MissionId.ToString(), *Character.ToString());
			WantedStar = NAME_None;
		}
		return;
	}
	WantedStar = NAME_None;
	APawn* Person = BCMissionWorld::PersonOf(Player);
	if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(SwitchCar.Get()); Car && Person)
	{
		if (BCMissionWorld::VehicleOf(Person) == SwitchCar.Get())
		{
			Car->TrySwitchSeat(Person, 0);
		}
		else
		{
			FSeatWish& Wish = SeatWishes.AddDefaulted_GetRef();
			Wish.Person = Person;
			Wish.Car = SwitchCar;
			Wish.Seat = 0;
		}
	}
	SwitchCar.Reset();
	if (bPartnerHidden)
	{
		// The one who was hidden is the player now.
		bPartnerHidden = false;
		for (const TWeakObjectPtr<AActor>& Hidden : HiddenPartners)
		{
			if (Hidden.IsValid())
			{
				BCHidePerson::Show(Hidden.Get());
			}
		}
		HiddenPartners.Reset();
		SetHidePartner(true);
	}
}

void ABCMissionRun::GiveWeapons(const TMap<FName, int32>& Weapons)
{
	TArray<APawn*> People;
	GetPeople(People, false);
	for (const APawn* Person : People)
	{
		if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person))
		{
			for (const TPair<FName, int32>& Pair : Weapons)
			{
				Combatant->GiveWeapon(Pair.Key, Pair.Value, false);
			}
		}
	}
}

void ABCMissionRun::SetDisarmed(bool bOn)
{
	if (bOn == bDisarmed)
	{
		return;
	}
	bDisarmed = bOn;
	TArray<APawn*> People;
	GetPeople(People, false);
	for (const APawn* Person : People)
	{
		const ABCPlayerState* Player = Cast<ABCPlayerState>(BCMissionWorld::PlayerOf(Person));
		IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
		if (!Player || !Combatant)
		{
			continue;
		}
		if (bOn)
		{
			// Whoever already gave up their guns keeps the first list: the second would be empty.
			if (!TakenWeapons.Contains(Player->CastId))
			{
				Combatant->GetLoadout(TakenWeapons.Add(Player->CastId));
				TakenEquipped.Add(Player->CastId, Combatant->GetEquipped());
			}
			Combatant->SetLoadout(TArray<FBCLoadoutEntry>(), NAME_None);
		}
	}
	if (!bOn)
	{
		ReturnWeapons();
	}
}

void ABCMissionRun::GetTakenWeapons(TArray<FBCOwedWeapons>& Out) const
{
	for (const TPair<FName, TArray<FBCLoadoutEntry>>& Pair : TakenWeapons)
	{
		FBCOwedWeapons& Owed = Out.AddDefaulted_GetRef();
		Owed.CastId = Pair.Key;
		Owed.Loadout = Pair.Value;
		Owed.Equipped = TakenEquipped.FindRef(Pair.Key);
	}
}

void ABCMissionRun::ReturnWeapons(FName Only)
{
	for (auto It = TakenWeapons.CreateIterator(); It; ++It)
	{
		if (!Only.IsNone() && It.Key() != Only)
		{
			continue;
		}
		// Also for somebody whose line dropped: the body gets them, or whoever plays this person next.
		FBCOwedWeapons Owed;
		Owed.CastId = It.Key();
		Owed.Loadout = It.Value();
		Owed.Equipped = TakenEquipped.FindRef(It.Key());
		TakenEquipped.Remove(It.Key());
		It.RemoveCurrent();
		Owning->OweWeapons(Owed);
	}
}

void ABCMissionRun::SetLimping(bool bOn)
{
	if (bOn == bLimping)
	{
		return;
	}
	bLimping = bOn;
	if (bOn)
	{
		TArray<APawn*> People;
		GetPeople(People, false);
		for (APawn* Person : People)
		{
			Slowed.AddUnique(Person);
		}
	}
	for (const TWeakObjectPtr<APawn>& Person : Slowed)
	{
		if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person.Get()))
		{
			Character->SetSpeedScale(TEXT("mission"), bOn ? 0.55f : 1.f);
			Character->SetEmotion(bOn ? EBCEmotion::Pain : EBCEmotion::Neutral);
		}
	}
	if (!bOn)
	{
		Slowed.Reset();
	}
}

void ABCMissionRun::SetHidePartner(bool bOn)
{
	if (bOn == bPartnerHidden)
	{
		return;
	}
	bPartnerHidden = bOn;
	if (bOn)
	{
		TArray<APawn*> Partners;
		BCMissionWorld::GetPartners(GetWorld(), Partners);
		for (APawn* Partner : Partners)
		{
			if (Cast<IBCCharacterInterface>(Partner) && Members.Num() == 1)
			{
				BCHidePerson::Hide(Partner);
				if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Partner))
				{
					Character->SetMovementLocked(LockSource, true);
				}
				HiddenPartners.Add(Partner);
			}
		}
		return;
	}
	for (const TWeakObjectPtr<AActor>& Hidden : HiddenPartners)
	{
		if (AActor* Partner = Hidden.Get())
		{
			BCHidePerson::Show(Partner);
			if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Partner))
			{
				Character->SetMovementLocked(LockSource, false);
				double Distance = 0.0;
				// Somebody may have joined as this person in the meantime: then they stay where they are.
				const APawn* Body = Cast<APawn>(Partner);
				const APawn* Friend = Body && Body->IsPlayerControlled() ? nullptr : NearestPerson(Partner->GetActorLocation(), &Distance, false);
				if (Friend)
				{
					if (Distance > 3000.0)
					{
						Character->TeleportCharacter(Friend->GetActorLocation() - Friend->GetActorForwardVector() * 200.0, Friend->GetActorRotation());
					}
				}
			}
		}
	}
	HiddenPartners.Reset();
}

void ABCMissionRun::LockViewers(bool bOn)
{
	IBCLawInterface* Law = IBCLawInterface::Get(this);
	if (bOn)
	{
		for (APlayerState* Player : Scene.Viewers)
		{
			APawn* Person = BCMissionWorld::PersonOf(Player);
			if (!Person)
			{
				continue;
			}
			// For these players only: whoever plays on outside the scene is still wanted.
			if (Law && !Unseen.Contains(TWeakObjectPtr<APlayerState>(Player)))
			{
				Law->SetSuppressed(LockSource, true, Player);
				Unseen.Add(TWeakObjectPtr<APlayerState>(Player));
			}
			if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
			{
				// Called again when somebody comes late: whoever walks about beside the scene goes on walking.
				Character->SetMovementLocked(LockSource, !Scene.Away.Contains(Player));
			}
			if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person))
			{
				Combatant->SetDamageTakenScale(LockSource, 0.f);
			}
			Locked.AddUnique(Person);
		}
		// The partner of somebody who plays alone stands still as well, instead of walking to their place behind the player.
		APawn* Partner = Def->bQuiet ? Cast<APawn>(FindActor(TEXT("partner"))) : nullptr;
		IBCCharacterInterface* Beside = Cast<IBCCharacterInterface>(Partner);
		if (Beside && !BCMissionWorld::PlayerOf(Partner) && !BCMissionWorld::VehicleOf(Partner))
		{
			Beside->SetMovementLocked(LockSource, true);
			Locked.AddUnique(Partner);
		}
		return;
	}
	for (const TWeakObjectPtr<APawn>& Weak : Locked)
	{
		APawn* Person = Weak.Get();
		if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
		{
			Character->SetMovementLocked(LockSource, false);
			Character->SetGazeTarget(nullptr);
			Character->SetEmotion(EBCEmotion::Neutral);
		}
		if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person))
		{
			Combatant->SetDamageTakenScale(LockSource, 1.f);
		}
	}
	Locked.Reset();
	for (const TWeakObjectPtr<APlayerState>& Player : Unseen)
	{
		if (Law && Player.IsValid())
		{
			Law->SetSuppressed(LockSource, false, Player.Get());
		}
	}
	Unseen.Reset();
}

// ---------------------------------------------------------------- speech

/** What has a recording is heard; the rest is only written, without a sound and without a moving mouth. tools/voice-check.mjs --must fails when a line of the small game has none. */
static void BCMarkVoiced(TArray<TArray<FBCLineDef>>& Parts)
{
	for (TArray<FBCLineDef>& Part : Parts)
	{
		for (FBCLineDef& Line : Part)
		{
			Line.bVoiced = BCVoiceLines::Find(Line.Text, Line.Speaker) != nullptr;
		}
	}
}

float ABCMissionRun::LineSeconds(const FBCLineDef& Line) const
{
	if (const FBCVoiceLine* Voice = Line.bVoiced ? BCVoiceLines::Find(Line.Text, Line.Speaker) : nullptr)
	{
		return Voice->Seconds;
	}
	const FString& Text = Line.Text;
	const UBCMissionSettings& Settings = UBCMissionSettings::Get();
	return FMath::Clamp(0.8f + Text.Len() * Settings.LetterSeconds, Settings.LineMin, Settings.LineMax);
}

FString ABCMissionRun::SpeakerName(FName Speaker) const
{
	if (Speaker.IsNone())
	{
		return FString();
	}
	if (const FBCSpawnDef* Spawn = Def->FindSpawn(Speaker))
	{
		const IBCLifeInterface* Town = Spawn->Resident.IsNone() ? nullptr : IBCLifeInterface::Get(this);
		const IBCRippleInterface* Ripples = Town && Town->IsResidentDead(Spawn->Resident) ? IBCRippleInterface::Get(this) : nullptr;
		FBCStandIn Next;
		if (Ripples && Ripples->GetStandIn(Spawn->Resident, Next) && Next.bHere)
		{
			return Next.Name;
		}
		if (!Spawn->Name.IsEmpty())
		{
			return Spawn->Name;
		}
	}
	const FString Text = Speaker.ToString();
	if (Text.Contains(TEXT(" ")) || (Text.Len() > 0 && FChar::IsUpper(Text[0])))
	{
		return Text;
	}
	if (UBCDataSubsystem* Data = UBCDataSubsystem::Get(this))
	{
		for (const FName Bucket : { FName(TEXT("cast")), FName(TEXT("residents")) })
		{
			const TSharedPtr<FJsonObject> Entry = Data->FindEntry(Bucket, Speaker);
			FString Full;
			if (Entry.IsValid() && Entry->TryGetStringField(TEXT("name"), Full))
			{
				// "Clyde", not "Clyde Barrow", for the family.
				FString First;
				return Full.Split(TEXT(" "), &First, nullptr) && First.Equals(Text, ESearchCase::IgnoreCase) ? First : Full;
			}
		}
	}
	return BCMissionWorld::NiceName(Speaker);
}

void ABCMissionRun::QueueLines(const TArray<FBCLineDef>& Lines)
{
	TArray<TArray<FBCLineDef>> Said;
	ResolveLines(Lines, Said.AddDefaulted_GetRef());
	BCMarkVoiced(Said);
	Queue.Append(MoveTemp(Said[0]));
}

void ABCMissionRun::PrepareSceneLines(const FBCStageDef& Stage)
{
	SceneLines.Reset();
	for (const FBCShotDef& Shot : Stage.Shots)
	{
		ResolveLines(Shot.Lines, SceneLines.AddDefaulted_GetRef());
	}
	BCMarkVoiced(SceneLines);
}

void ABCMissionRun::ResolveLines(const TArray<FBCLineDef>& Written, TArray<FBCLineDef>& Out)
{
	if (!CrewMemory.IsValid())
	{
		CrewMemory = MakeShared<FBCCrewMemory>();
	}
	TArray<FName> Party;
	GetParty(Party);
	for (const FBCLineDef& One : Written)
	{
		FBCLineDef Line = One;
		if (BCMissionCrew::Resolve(Line, Party, *CrewMemory, [this](FName Id) { return FindSlot(Id) != nullptr; }))
		{
			Out.Add(MoveTemp(Line));
		}
	}
}

void ABCMissionRun::TickSpeech(float Now)
{
	if (bTalking && Now < SpeechEnd)
	{
		if (Scene.Serial != 0 || !IsSilenced(Speech.Speaker))
		{
			return;
		}
		// Shot in the middle of the sentence. The words go as well.
		const TArray<FBCLineDef> Rest = Queue;
		StopSpeech();
		Queue = Rest;
	}
	if (bTalking)
	{
		bTalking = false;
		if (AActor* Speaker = Talking.Get())
		{
			FBCMissionSlot* Slot = Slots.FindByPredicate([Speaker](const FBCMissionSlot& Item) { return Item.Actor == Speaker; });
			if (bGesturing && Slot && Slot->Order == FBCMissionSlot::EOrder::None && !Slot->bHostile && Scene.Serial == 0)
			{
				ApplyBehavior(*Slot);
			}
		}
		Talking.Reset();
		bGesturing = false;
	}
	if (Queue.Num() > 0 && Phase == EBCRunPhase::Playing)
	{
		while (Scene.Serial == 0 && Queue.Num() > 0 && IsSilenced(Queue[0].Speaker))
		{
			Queue.RemoveAt(0);
		}
		if (Queue.Num() > 0)
		{
			const FBCLineDef Line = Queue[0];
			Queue.RemoveAt(0);
			Speak(Line);
		}
	}
}

bool ABCMissionRun::IsSilenced(FName Speaker)
{
	if (const FBCMissionSlot* Slot = Speaker.IsNone() ? nullptr : FindSlot(Speaker); Slot && Slot->State == FBCMissionSlot::EState::Lost && Slot->Def && Slot->Def->Type == EBCSpawnType::Person)
	{
		// FindActor no longer finds the dead, and without a body anybody may speak.
		return true;
	}
	const IBCCombatantInterface* Body = Speaker.IsNone() ? nullptr : IBCCombatantInterface::Get(FindActor(Speaker));
	// Somebody who bleeds can still speak; so can a voice on the telephone, which has no body.
	return Body && (Body->GetCondition() == EBCCondition::Dead || Body->GetCondition() == EBCCondition::KnockedOut);
}

void ABCMissionRun::Speak(const FBCLineDef& Line)
{
	AActor* Speaker = FindActor(Line.Speaker);
	const float Length = LineSeconds(Line);
	const float Lead = GetSpeechLead();
	Speech.Serial = static_cast<uint16>(++LastSerial);
	Speech.Speaker = Line.Speaker;
	Speech.Name = SpeakerName(Line.Speaker);
	Speech.Text = Line.Text;
	Speech.Actor = Speaker;
	Speech.Start = GetServerTime() + Lead;
	Speech.Duration = Length;
	Speech.bVoiced = Line.bVoiced;
	bTalking = true;
	SpeechEnd = GetWorld()->GetTimeSeconds() + Lead + Length + SpeechGap;
	Talking = Speaker;

	if (Speaker)
	{
		APawn* Listener = NearestPerson(Speaker->GetActorLocation(), nullptr, false);
		if (Listener == Speaker)
		{
			Listener = nullptr;
		}
		const bool bScene = Scene.Serial != 0;
		FBCMissionSlot* Slot = Slots.FindByPredicate([Speaker](const FBCMissionSlot& Item) { return Item.Actor == Speaker; });
		bool bBusy = Slot && (Slot->bHostile || Slot->Order != FBCMissionSlot::EOrder::None);
		if (const IBCAIPerson* Mind = bScene ? nullptr : Cast<IBCAIPerson>(Speaker))
		{
			// Whoever sits, cowers or has their hands up says it that way: a robbery is not over because somebody speaks.
			switch (Mind->GetBehavior())
			{
			case EBCAIBehavior::Sit:
			case EBCAIBehavior::Surrender:
			case EBCAIBehavior::Cower:
			case EBCAIBehavior::Held:
			case EBCAIBehavior::Flee:
			case EBCAIBehavior::Combat:
				bBusy = true;
				break;
			default:
				break;
			}
		}
		bGesturing = false;
		if (!bBusy && Line.bVoiced && BCMissionWorld::IsAble(Speaker) && !BCMissionWorld::VehicleOf(Speaker))
		{
			Gesture(Speaker, TEXT("talk"), bScene ? nullptr : Listener);
			bGesturing = true;
		}
		// Whoever takes part looks at the one who speaks, and the face follows the words.
		if (IBCCharacterInterface* Face = Cast<IBCCharacterInterface>(Speaker))
		{
			const bool bLoud = Line.Text.EndsWith(TEXT("!"));
			const bool bTense = Music == TEXT("chase") || Music == TEXT("shootout") || Music == TEXT("tension");
			EBCEmotion Emotion = EBCEmotion::Neutral;
			if (Music == TEXT("sorrow"))
			{
				Emotion = EBCEmotion::Sad;
			}
			else if (bLoud)
			{
				Emotion = bTense ? EBCEmotion::Angry : EBCEmotion::Happy;
			}
			else if (bTense)
			{
				Emotion = EBCEmotion::Determined;
			}
			Face->SetEmotion(Emotion);
		}
		if (bScene || (GetStage() && GetStage()->Type == EBCStageType::Dialogue))
		{
			TArray<APawn*> People;
			GetPeople(People, true);
			for (APawn* Person : People)
			{
				IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person);
				if (Character && Person != Speaker && FVector::DistSquared(Person->GetActorLocation(), Speaker->GetActorLocation()) < FMath::Square(1500.0))
				{
					Character->SetGazeTarget(Speaker);
				}
			}
			if (bScene && Def->bQuiet && Scene.Shots.IsValidIndex(SceneShot))
			{
				// Who speaks looks at the other, who looks ahead: one whole face in the picture at any time. In the picture of somebody else both look at that one.
				AActor* Shown = Scene.Shots[SceneShot].Look;
				AActor* Two[] = { FindActor(TEXT("player")), FindActor(TEXT("partner")) };
				for (int32 Index = 0; Index < 2; ++Index)
				{
					if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Two[Index]))
					{
						Character->SetGazeTarget(Shown && Shown != Two[0] && Shown != Two[1] ? Shown : Two[Index] == Speaker ? Two[1 - Index] : nullptr);
					}
				}
			}
		}
	}
	Dirty();
	OnRep_Speech();
}

void ABCMissionRun::StopSpeech()
{
	Queue.Reset();
	SpeechEnd = 0.0;
	if (bTalking && Speech.Serial != 0)
	{
		Speech.Text.Reset();
		Speech.Actor = nullptr;
		Speech.Duration = 0.f;
		Speech.Serial = static_cast<uint16>(++LastSerial);
		OnRep_Speech();
	}
	bTalking = false;
	Talking.Reset();
	TArray<APawn*> People;
	GetPeople(People, false);
	for (APawn* Person : People)
	{
		if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
		{
			Character->SetGazeTarget(nullptr);
		}
	}
}

void ABCMissionRun::Gesture(AActor* Actor, FName Clip, AActor* Facing)
{
	if (!Actor || Clip.IsNone())
	{
		return;
	}
	if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Actor))
	{
		static const TSet<FName> Whole = { TEXT("die_back"), TEXT("die_front"), TEXT("sleep"), TEXT("sit"), TEXT("dance"), TEXT("crawl"), TEXT("run"), TEXT("walk"), TEXT("cower") };
		const bool bWhole = Whole.Contains(Clip);
		const bool bLoop = bWhole && Clip != TEXT("die_back") && Clip != TEXT("die_front");
		Character->PlayClip(Clip, !bWhole, bLoop || Clip == TEXT("hands_up"), 1.f);
		return;
	}
	if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Actor))
	{
		if (Clip == TEXT("nod"))
		{
			Mind->PlayPairClip(Clip, static_cast<float>(Actor->GetActorRotation().Yaw), true);
			return;
		}
		EBCAIBehavior Behavior = EBCAIBehavior::Idle;
		if (Clip == TEXT("talk") || Clip == TEXT("wave") || Clip == TEXT("point")) { Behavior = EBCAIBehavior::Talk; }
		else if (Clip == TEXT("hands_up")) { Behavior = EBCAIBehavior::Surrender; }
		else if (Clip == TEXT("cower") || Clip == TEXT("crawl")) { Behavior = EBCAIBehavior::Cower; }
		else if (Clip == TEXT("sit") || Clip == TEXT("sleep")) { Behavior = EBCAIBehavior::Sit; }
		else if (Clip == TEXT("work") || Clip == TEXT("write")) { Behavior = EBCAIBehavior::Work; }
		else if (Clip == TEXT("die_back") || Clip == TEXT("die_front")) { Behavior = EBCAIBehavior::Down; }
		Mind->CommandBehavior(Behavior, Facing);
	}
}
