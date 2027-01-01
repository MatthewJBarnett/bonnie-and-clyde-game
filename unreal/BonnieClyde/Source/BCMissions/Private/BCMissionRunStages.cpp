// The tasks: what every stage type of the content format asks for, and when it is done.

#include "BCMissionRun.h"

#include "BCDataSubsystem.h"
#include "BCLog.h"
#include "BCGroundRescue.h"
#include "BCGameFramework.h"
#include "BCMissionProp.h"
#include "BCMissionSettings.h"
#include "BCMissionWorld.h"
#include "BCTestMap.h"
#include "BCMissionsComponent.h"
#include "Engine/World.h"
#include "GameFramework/Controller.h"
#include "Camera/PlayerCameraManager.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCAudioInterface.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCEconomyInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCOnlineInterface.h"
#include "Interfaces/BCWordInterface.h"
#include "TimerManager.h"

namespace
{
	constexpr double Metre = 100.0;

	FName GetVehicleModel(const AActor* Actor)
	{
		FBCVehicleReadout Readout;
		if (const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Actor))
		{
			Car->GetReadout(Readout);
		}
		return Readout.Model;
	}
}

// ---------------------------------------------------------------- markers, prompts, counters

void ABCMissionRun::ClearMarkers()
{
	Markers.Reset();
	LeftBehind = NAME_None;
	BehindUntil = 0.f;
	bBehindMarked = false;
}

void ABCMissionRun::MarkPlace(const FVector& Where, float RadiusMetres, EBCMarkerKind Kind, const FString& Label)
{
	FBCMissionMarker& Marker = Markers.AddDefaulted_GetRef();
	Marker.Position = Where;
	Marker.Radius = static_cast<uint8>(FMath::Clamp(RadiusMetres, 0.f, 255.f));
	Marker.Kind = Kind;
	Marker.Label = Label;
}

void ABCMissionRun::MarkKey(FName Key, EBCMarkerKind Kind, const FString& Label)
{
	TArray<FBCMissionSlot*> Found;
	FindSlots(Key, Found);
	for (const FBCMissionSlot* Slot : Found)
	{
		FBCMissionMarker& Marker = Markers.AddDefaulted_GetRef();
		Marker.Key = Slot->Key;
		Marker.Kind = Kind;
		Marker.Position = Slot->Place;
		Marker.Label = Label.IsEmpty() && Slot->Def ? Slot->Def->Name : Label;
	}
	if (Found.IsEmpty())
	{
		if (AActor* Actor = FindActor(Key))
		{
			FBCMissionMarker& Marker = Markers.AddDefaulted_GetRef();
			Marker.Key = Key;
			Marker.Kind = Kind;
			Marker.Actor = Actor;
			Marker.Position = Actor->GetActorLocation();
			Marker.Label = Label.IsEmpty() ? SpeakerName(Key) : Label;
		}
	}
}

void ABCMissionRun::RefreshMarkers()
{
	for (int32 Index = Markers.Num() - 1; Index >= 0; --Index)
	{
		FBCMissionMarker& Marker = Markers[Index];
		if (Marker.Key.IsNone())
		{
			continue;
		}
		const FBCMissionSlot* Slot = FindSlot(Marker.Key);
		if (Slot && (Slot->State == FBCMissionSlot::EState::Lost || Slot->State == FBCMissionSlot::EState::Gone || (Marker.Kind == EBCMarkerKind::Danger && IsSlotBeaten(*Slot))))
		{
			Markers.RemoveAt(Index);
			continue;
		}
		AActor* Actor = FindActor(Marker.Key);
		if (Marker.Actor.Get() != Actor)
		{
			Marker.Actor = Actor;
		}
		const FVector Where = Actor ? Actor->GetActorLocation() : (Slot ? Slot->Place : FVector(Marker.Position));
		if (FVector::DistSquared(Marker.Position, Where) > FMath::Square(3.0 * Metre))
		{
			Marker.Position = Where;
		}
	}
	// "Go to whoever stands there": the place moves with them.
	const FBCStageDef* Stage = GetStage();
	if (Stage && Stage->Type == EBCStageType::Goto && Stage->At.Kind == FBCPlaceDef::EKind::Actor)
	{
		Goal = PlaceOf(Stage->At);
		if (Markers.Num() > 0 && Markers[0].Key.IsNone() && FVector::DistSquared(Markers[0].Position, Goal) > FMath::Square(2.0 * Metre))
		{
			Markers[0].Position = Goal;
		}
	}
}

void ABCMissionRun::SetTimer(float FromNow)
{
	TimerEnd = FromNow > 0.f ? GetServerTime() + FromNow : 0.f;
}

void ABCMissionRun::SetMeter(float Value, const TCHAR* Label)
{
	Meter = Value < 0.f ? 255 : static_cast<uint8>(FMath::RoundToInt32(FMath::Clamp(Value, 0.f, 1.f) * 20.f) * 10);
	if (MeterLabel != Label)
	{
		MeterLabel = Label;
	}
}

void ABCMissionRun::SetCount(int32 NewCount, int32 NewNeeded)
{
	Count = static_cast<int16>(NewCount);
	Needed = static_cast<int16>(NewNeeded);
}

void ABCMissionRun::OfferUse(FName Key, const FVector& Where, const FString& Label, float Hold, float Range)
{
	if (!Key.IsNone())
	{
		AActor* Actor = FindActor(Key);
		if (Actor && !FindUse(Actor))
		{
			Uses.Reset();
			FBCMissionUse& Use = Uses.AddDefaulted_GetRef();
			Use.Id = static_cast<uint8>(++LastSerial);
			Use.Actor = Actor;
			Use.Label = Label;
			Use.Hold = Hold;
			Use.Range = Range;
			Dirty();
		}
		return;
	}
	if (IsValid(UsePoint))
	{
		return;
	}
	const FTransform Transform(Where);
	UsePoint = GetWorld()->SpawnActorDeferred<ABCMissionProp>(ABCMissionProp::StaticClass(), Transform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (UsePoint)
	{
		UsePoint->Setup(this, EBCMissionPropKind::Prompt, NAME_None, Label, Hold, Range);
		UsePoint->FinishSpawning(Transform);
	}
}

void ABCMissionRun::ClearUses()
{
	Uses.Reset();
	if (IsValid(UsePoint))
	{
		UsePoint->Destroy();
	}
	UsePoint = nullptr;
}

// ---------------------------------------------------------------- second tasks

void ABCMissionRun::OpenFriends(int32 Stage)
{
	for (ABCMissionProp* Point : FriendPoints)
	{
		if (IsValid(Point))
		{
			Point->Destroy();
		}
	}
	FriendPoints.Reset();
	FriendSteps.Reset();
	FriendJobs.Reset();
	NextFriendLook = 0.0;
	FriendStage = Def && Def->Stages.IsValidIndex(Stage) ? Stage : INDEX_NONE;
	if (FriendStage != INDEX_NONE)
	{
		for (const FBCFriendDef& Friend : Def->Stages[FriendStage].Friends)
		{
			FBCMissionFriendJob& Job = FriendJobs.AddDefaulted_GetRef();
			Job.Task = Words(Friend.Task);
			Job.Who = Friend.Who;
			Job.Not = Friend.Not;
			Job.Party = static_cast<uint8>(FMath::Clamp(Friend.Party, 2, 6));
			Job.bWatch = Friend.bWatch;
		}
		FriendPoints.SetNum(FriendJobs.Num());
		FriendSteps.SetNumZeroed(FriendJobs.Num());
	}
	Dirty();
}

void ABCMissionRun::TickFriends()
{
	const double Now = GetWorld()->GetTimeSeconds();
	if (FriendJobs.IsEmpty() || Now < NextFriendLook || !Def->Stages.IsValidIndex(FriendStage))
	{
		return;
	}
	NextFriendLook = Now + 0.4;
	const TArray<FBCFriendDef>& Friends = Def->Stages[FriendStage].Friends;
	for (int32 Index = 0; Index < FriendJobs.Num() && Friends.IsValidIndex(Index); ++Index)
	{
		FBCMissionFriendJob& Job = FriendJobs[Index];
		const FBCFriendDef& Friend = Friends[Index];
		const bool bOpen = !Job.bDone && Friend.Steps.IsValidIndex(FriendSteps[Index]) && Members.ContainsByPredicate([&](const APlayerState* Player) { return IsFriendJobFor(Job, Player); });
		ABCMissionProp* Point = FriendPoints[Index];
		if (!bOpen)
		{
			if (IsValid(Point))
			{
				Point->Destroy();
			}
			FriendPoints[Index] = nullptr;
			Job.There.Reset();
			continue;
		}
		const FBCFriendStepDef& Part = Friend.Steps[FriendSteps[Index]];
		if (!IsValid(Point))
		{
			// The ground may only have loaded now, and people walk about.
			const FVector Place = GroundOf(Part.At);
			if (!Job.Place.Equals(Place, 40.0))
			{
				Job.Place = Place;
				Dirty();
			}
		}
		if (Job.bWatch)
		{
			TArray<TObjectPtr<APlayerState>> There;
			for (APlayerState* Player : Members)
			{
				const APawn* Person = BCMissionWorld::PersonOf(Player);
				if (Person && IsFriendJobFor(Job, Player) && BCMissionWorld::IsAble(Person) && FVector::Dist2D(Person->GetActorLocation(), Job.Place) < Friend.Radius * Metre && FMath::Abs(Person->GetActorLocation().Z - Job.Place.Z) < 350.0)
				{
					There.Add(Player);
				}
			}
			if (There != Job.There)
			{
				Job.There = There;
				Dirty();
			}
			continue;
		}
		if (!IsValid(Point) && (Friend.Distract <= 0.f || Now >= NextDistraction) && BCMissionWorld::DistanceToPlayers(GetWorld(), Job.Place) < 60.0 * Metre)
		{
			const FTransform Transform(Job.Place);
			Point = GetWorld()->SpawnActorDeferred<ABCMissionProp>(ABCMissionProp::StaticClass(), Transform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
			if (Point)
			{
				Point->Setup(this, EBCMissionPropKind::Prompt, NAME_None, Words(Part.Prompt), Part.Hold, 260.f);
				Point->FinishSpawning(Transform);
				FriendPoints[Index] = Point;
			}
		}
	}
}

bool ABCMissionRun::UseFriendPoint(const AActor* Thing)
{
	const int32 Index = FriendPoints.IndexOfByPredicate([Thing](const ABCMissionProp* Point) { return Point && Point == Thing; });
	if (Index == INDEX_NONE || !FriendJobs.IsValidIndex(Index) || !Def->Stages.IsValidIndex(FriendStage) || !Def->Stages[FriendStage].Friends.IsValidIndex(Index))
	{
		return false;
	}
	const FBCFriendDef& Friend = Def->Stages[FriendStage].Friends[Index];
	if (Friend.Distract > 0.f)
	{
		const double Now = GetWorld()->GetTimeSeconds();
		DistractedUntil = Now + Friend.Distract;
		NextDistraction = DistractedUntil + 20.0;
	}
	FriendPoints[Index]->Destroy();
	FriendPoints[Index] = nullptr;
	NextFriendLook = 0.0;
	if (Friend.Distract <= 0.f && ++FriendSteps[Index] >= Friend.Steps.Num())
	{
		FriendJobs[Index].bDone = true;
		AddEffects(Friend.OnDone);
		if (Friend.Time > 0.f && TimerEnd > 0.f)
		{
			TimerEnd += Friend.Time;
		}
	}
	Dirty();
	return true;
}

bool ABCMissionRun::IsOnWatch(const APawn* Person) const
{
	const APlayerState* Player = BCMissionWorld::PlayerOf(Person);
	return Player && FriendJobs.ContainsByPredicate([Player](const FBCMissionFriendJob& Job) { return Job.bWatch && Job.There.Contains(Player); });
}

bool ABCMissionRun::IsFightingCrooks(const AActor* Shooter)
{
	const APawn* Person = Cast<APawn>(Shooter);
	if (!Person || !Def || Phase != EBCRunPhase::Playing || !BCTestMap::IsTownGame(GetWorld()) || !IsMember(BCMissionWorld::PlayerOf(Person)))
	{
		return false;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	for (const FBCStageDef& Stage : Def->Stages)
	{
		if (Stage.Type != EBCStageType::Eliminate)
		{
			continue;
		}
		for (const FName Key : Stage.Keys)
		{
			const FBCMissionSlot* Slot = FindSlot(Key);
			const AActor* Crook = Slot && Slot->Def && Slot->Def->Faction == TEXT("criminal") && Slot->State == FBCMissionSlot::EState::Live ? Slot->Actor.Get() : nullptr;
			if (Crook && !BCMissionWorld::IsOut(Crook) && FVector::Dist2D(Crook->GetActorLocation(), Person->GetActorLocation()) < 60.0 * Metre)
			{
				CrooksUntil = Now + 3.0;
				return true;
			}
		}
	}
	return Now < CrooksUntil;
}

void ABCMissionRun::MulticastPicture_Implementation(APawn* By)
{
	UBCAudioServiceBase* Audio = UBCAudioServiceBase::Get(GetWorld());
	if (!By || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	// Until the shutter is imported: the click of an empty gun, higher, is as short and as dry.
	const bool bOwn = Audio && (Audio->HasSound(TEXT("camera_press")) || Audio->HasSound(TEXT("camera")));
	const FName Click = bOwn ? FName(TEXT("camera_press")) : FName(TEXT("gun_dry"));
	const float Pitch = bOwn ? 1.f : 1.5f;
	const APlayerController* Mine = By->IsLocallyControlled() ? Cast<APlayerController>(By->GetController()) : nullptr;
	if (!Mine)
	{
		if (Audio)
		{
			Audio->PlayAt(Click, By->GetPawnViewLocation(), 1.f, Pitch);
		}
		return;
	}
	if (Audio)
	{
		Audio->PlayFlat(Click, 1.f, Pitch);
	}
	if (Mine->PlayerCameraManager)
	{
		Mine->PlayerCameraManager->StartCameraFade(0.9f, 0.f, 0.35f, FLinearColor::White, false, false);
	}
}

bool ABCMissionRun::IsWaitingGiver(const AActor* Actor) const
{
	return Actor && Def && !Def->GiverResident.IsNone() && BCTestMap::IsTownGame(GetWorld()) && Slots.ContainsByPredicate([this, Actor](const FBCMissionSlot& Slot)
	{
		return Slot.Actor.Get() == Actor && Slot.Def && Slot.Def->Resident == Def->GiverResident;
	});
}

void ABCMissionRun::HandleUse(AActor* Thing, APawn* By)
{
	if (Phase != EBCRunPhase::Playing || !Thing || !IsMember(BCMissionWorld::PlayerOf(By)))
	{
		return;
	}
	if (UseFriendPoint(Thing))
	{
		return;
	}
	const FBCStageDef* Stage = GetStage();
	FBCMissionSlot* Slot = Slots.FindByPredicate([Thing](const FBCMissionSlot& Item) { return Item.Actor == Thing; });
	if (Slot && Slot->Def && Slot->Def->Type == EBCSpawnType::Pickup && Slot->State == FBCMissionSlot::EState::Live)
	{
		Slot->State = FBCMissionSlot::EState::Gone;
		Slot->Actor.Reset();
		if (BCMissionWorld::IsWeapon(Slot->Def->What) && !Slot->Def->bQuest)
		{
			if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(By))
			{
				const bool bThrown = Slot->Def->What == TEXT("dynamite") || Slot->Def->What == TEXT("molotov") || Slot->Def->What == TEXT("tear_gas");
				Combatant->GiveWeapon(Slot->Def->What, bThrown ? 2 : 30, false);
			}
		}
		Carried.FindOrAdd(Slot->Def->What) += 1;
		Thing->Destroy();
		NextMarkerRefresh = 0.0;
		return;
	}
	if (Thing != UsePoint.Get() && !FindUse(Thing))
	{
		return;
	}
	if (Stage && Stage->Type == EBCStageType::Destroy)
	{
		if (ABCMissionProp* Prop = Cast<ABCMissionProp>(Thing))
		{
			Prop->Break(By);
		}
		else if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Thing))
		{
			if (IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(GetWorld()))
			{
				Combat->StartFire(Thing->GetActorLocation(), 260.f, 20.f, By);
			}
			// The one who lit it gets a few steps away.
			const TWeakObjectPtr<AActor> Burning = Thing;
			const TWeakObjectPtr<APawn> Culprit = By;
			FTimerHandle Fuse;
			GetWorldTimerManager().SetTimer(Fuse, FTimerDelegate::CreateWeakLambda(this, [Burning, Culprit]()
			{
				if (IBCVehicleInterface* Wreck = Cast<IBCVehicleInterface>(Burning.Get()))
				{
					Wreck->Explode(Culprit.Get());
				}
			}), 6.f, false);
		}
		ClearUses();
		return;
	}
	if (Stage && Stage->Type == EBCStageType::Photograph && UseDone != 1)
	{
		MulticastPicture(By);
	}
	UseDone = 1;
	UsedBy = By;
}

bool ABCMissionRun::HasItem(FName Item, int32 Wanted) const
{
	int32 Have = Carried.FindRef(Item);
	for (const APlayerState* Player : Members)
	{
		Have += BCMissionWorld::CountItem(Player, Item);
	}
	return Have >= Wanted;
}

void ABCMissionRun::SpendItem(FName Item, int32 Wanted)
{
	if (int32* Have = Carried.Find(Item))
	{
		const int32 Used = FMath::Min(*Have, Wanted);
		*Have -= Used;
		Wanted -= Used;
	}
	for (APlayerState* Player : Members)
	{
		const int32 Used = FMath::Min(BCMissionWorld::CountItem(Player, Item), Wanted);
		if (Used > 0 && BCMissionWorld::ChangeItem(Player, Item, -Used))
		{
			Wanted -= Used;
		}
	}
}

bool ABCMissionRun::IsArrived(const FVector& Where, float RadiusMetres, bool bInVehicle, bool bOnFoot) const
{
	TArray<APawn*> People;
	GetPeople(People, true);
	for (const APawn* Person : People)
	{
		const FVector Gap = Person->GetActorLocation() - Where;
		const bool bCar = BCMissionWorld::VehicleOf(Person) != nullptr;
		// Floors matter when the circle is small.
		const double Height = RadiusMetres > 8.f ? 2500.0 : 320.0;
		if (FVector2D(Gap.X, Gap.Y).Size() <= RadiusMetres * Metre && FMath::Abs(Gap.Z - 92.0) < Height && (!bInVehicle || bCar) && (!bOnFoot || !bCar))
		{
			return true;
		}
	}
	return false;
}

// ---------------------------------------------------------------- beginning a task

void ABCMissionRun::StartTask(const FBCStageDef& Stage)
{
	ClearMarkers();
	ClearUses();
	const float Radius = Stage.Radius > 0.f ? FMath::Max(2.5f, Stage.Radius) : 0.f;
	if (Stage.At.IsSet())
	{
		const bool bByCar = (Stage.bInVehicle && Stage.Type != EBCStageType::Interact) || Stage.Type == EBCStageType::Deliver;
		Goal = bByCar ? CarGoal(Stage.At, Stage.Type == EBCStageType::Deliver ? FMath::Max(12.f, Stage.Radius) : (Stage.Radius > 0.f ? FMath::Max(2.5f, Stage.Radius) : 8.f)) : GroundOf(Stage.At);
	}
	BringCompany(Stage);
	EnsureCar(Stage);

	switch (Stage.Type)
	{
	case EBCStageType::Goto:
	case EBCStageType::Sneak:
		MarkPlace(Goal, Radius > 0.f ? Radius : 5.f, EBCMarkerKind::Goal, FString());
		for (const FName Key : Stage.Detectors)
		{
			MarkKey(Key, EBCMarkerKind::Danger, FString());
		}
		break;

	case EBCStageType::Cutscene:
		StopSpeech();
		break;

	case EBCStageType::Dialogue:
		if (!Stage.With.IsNone())
		{
			MarkKey(Stage.With, EBCMarkerKind::Person, SpeakerName(Stage.With));
		}
		break;

	case EBCStageType::Choice:
		// Asked when everybody has finished speaking: alone, the question stops the game, and whatever was still to be said would never be heard.
		if (bTalking || !Queue.IsEmpty())
		{
			SkipVotes.Reset();
			SkipSerial = static_cast<uint16>(++LastSerial);
		}
		else
		{
			AskChoice(Stage);
		}
		break;

	case EBCStageType::Enter:
	case EBCStageType::Steal:
		if (APawn* Own = Stage.Vehicle == TEXT("any") ? FindOwnCar() : nullptr)
		{
			// Any car will do, and theirs has the mark.
			MarkPlace(Own->GetActorLocation(), 0.f, EBCMarkerKind::Vehicle, FString());
			Markers.Last().Actor = Own;
			break;
		}
		MarkKey(Stage.Vehicle, EBCMarkerKind::Vehicle, FString());
		break;

	case EBCStageType::Deliver:
		MarkPlace(Goal, Radius > 0.f ? Radius : 8.f, EBCMarkerKind::Goal, FString());
		if (!Stage.Vehicle.IsNone())
		{
			MarkKey(Stage.Vehicle, EBCMarkerKind::Vehicle, FString());
		}
		if (!Stage.Ped.IsNone())
		{
			MarkKey(Stage.Ped, EBCMarkerKind::Person, FString());
		}
		break;

	case EBCStageType::Collect:
		for (const FName Key : Stage.Keys)
		{
			MarkKey(Key, EBCMarkerKind::Pickup, FString());
		}
		break;

	case EBCStageType::Eliminate:
	case EBCStageType::Destroy:
		for (const FName Key : Stage.Keys)
		{
			MarkKey(Key, EBCMarkerKind::Danger, FString());
		}
		break;

	case EBCStageType::Defend:
		if (!Stage.Key.IsNone())
		{
			MarkKey(Stage.Key, EBCMarkerKind::Person, FString());
			Goal = PlaceOf(FBCPlaceDef{ FBCPlaceDef::EKind::Actor, Stage.Key });
		}
		else
		{
			MarkPlace(Goal, 60.f, EBCMarkerKind::Goal, FString());
		}
		SetTimer(Stage.Seconds);
		break;

	case EBCStageType::Survive:
		SetTimer(Stage.Seconds);
		break;

	case EBCStageType::Lose:
		MarkKey(Stage.Key, EBCMarkerKind::Danger, FString());
		break;

	case EBCStageType::Chase:
	case EBCStageType::Follow:
		MarkKey(Stage.Key, Stage.Type == EBCStageType::Chase ? EBCMarkerKind::Danger : EBCMarkerKind::Person, FString());
		break;

	case EBCStageType::Escort:
	case EBCStageType::Rescue:
		MarkKey(Stage.Key, EBCMarkerKind::Person, FString());
		MarkPlace(Goal, Radius > 0.f ? Radius : 8.f, EBCMarkerKind::Goal, FString());
		break;

	case EBCStageType::Rob:
	{
		// At the till itself, and not in the middle of the house.
		const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
		const FBCPlace* Shop = Things ? Things->FindPlace(Stage.At.Id) : nullptr;
		const FBCMark* Till = Shop ? Shop->Marks.FindByPredicate([](const FBCMark& Mark) { return Mark.Kind == TEXT("register"); }) : nullptr;
		Till = Shop && !Till ? Shop->Marks.FindByPredicate([](const FBCMark& Mark) { return Mark.Kind == TEXT("counter"); }) : Till;
		MarkPlace(Till ? Till->Location : Goal, Till ? 0.f : 6.f, EBCMarkerKind::Goal, FString());
		break;
	}

	case EBCStageType::Race:
		for (int32 Lap = 0; Lap < Stage.Laps; ++Lap)
		{
			for (const FBCPlaceDef& Place : Stage.Path)
			{
				Gates.Add(GroundOf(Place));
			}
		}
		if (Gates.Num() > 0)
		{
			MarkPlace(Gates[0], Stage.bOnFoot ? 5.f : 12.f, EBCMarkerKind::Gate, FString());
		}
		StartRivals(Stage);
		SetCount(0, Gates.Num());
		break;

	case EBCStageType::Interact:
	case EBCStageType::Photograph:
	case EBCStageType::HoldUp:
		if (!Stage.Key.IsNone())
		{
			MarkKey(Stage.Key, EBCMarkerKind::Person, FString());
		}
		else
		{
			MarkPlace(Goal, 0.f, EBCMarkerKind::Goal, FString());
		}
		break;

	case EBCStageType::Plant:
		MarkPlace(Goal, 0.f, EBCMarkerKind::Goal, FString());
		break;

	case EBCStageType::Buy:
		if (Stage.At.IsSet())
		{
			MarkPlace(Goal, 0.f, EBCMarkerKind::Goal, BCMissionWorld::ItemName(GetWorld(), Stage.Item));
		}
		for (const APlayerState* Player : Members)
		{
			Step += BCMissionWorld::CountItem(Player, Stage.Item);
		}
		break;

	case EBCStageType::Switch:
		SwitchTo(Stage.To);
		break;

	case EBCStageType::Minigame:
		if (Stage.At.IsSet())
		{
			MarkPlace(Goal, 0.f, EBCMarkerKind::Goal, FString());
		}
		break;

	default:
		break;
	}
}

void ABCMissionRun::StopTask()
{
	if (Scene.Serial != 0)
	{
		EndScene();
	}
	const FBCStageDef* Stage = Def && Def->Stages.IsValidIndex(StageIndex) ? &Def->Stages[StageIndex] : nullptr;
	if (Stage && Stage->Type == EBCStageType::Rob)
	{
		if (IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this))
		{
			Economy->PrepareRobbery(Stage->At.Id, 0);
		}
	}
	if (Stage && (Stage->Type == EBCStageType::Chase || Stage->Type == EBCStageType::Follow || Stage->Type == EBCStageType::Lose))
	{
		if (FBCMissionSlot* Slot = FindSlot(Stage->Key))
		{
			if (Slot->Order == FBCMissionSlot::EOrder::Path)
			{
				Slot->Order = FBCMissionSlot::EOrder::None;
			}
		}
	}
	++GameToken;
	if (GameSession)
	{
		AActor* Session = GameSession;
		GameSession = nullptr;
		if (IBCMinigameService* Games = IBCMinigameService::Get(this))
		{
			Games->CancelMinigame(Session);
		}
	}
	for (const TWeakObjectPtr<APawn>& Rival : Rivals)
	{
		if (Rival.IsValid() && Owning)
		{
			Owning->AddLeftover(Rival.Get());
		}
	}
	Rivals.Reset();
	RivalGates.Reset();
	CloseBallot();
	ClearMarkers();
	ClearUses();
	TimerEnd = 0.f;
	SetMeter(-1.f, TEXT(""));
	SetCount(0, 0);
}

// ---------------------------------------------------------------- the task itself

bool ABCMissionRun::TickTask(const FBCStageDef& Stage, float DeltaSeconds)
{
	switch (Stage.Type)
	{
	case EBCStageType::Goto:
		if (Stage.bStealth && TickSneak(Stage, DeltaSeconds))
		{
			return true;
		}
		return IsArrived(Goal, Stage.Radius > 0.f ? FMath::Max(2.5f, Stage.Radius) : 8.f, Stage.bInVehicle, Stage.bOnFoot);

	case EBCStageType::Sneak:
		return TickSneak(Stage, DeltaSeconds);

	case EBCStageType::Cutscene:
		return TickScene(Stage);

	case EBCStageType::Dialogue:
		return TickDialogue(Stage);

	case EBCStageType::Choice:
	{
		if (Ballot.Kind == EBCBallotKind::None)
		{
			if (TickTalk())
			{
				SkipVotes.Reset();
				SkipSerial = 0;
				AskChoice(Stage);
			}
			return false;
		}
		if (Stage.bGoesOnWhenLost && Ballot.End > 0.f && GetServerTime() > Ballot.End && Ballot.Votes.IsEmpty())
		{
			// Nobody said a word in time, and that is an answer too.
			Fail(TEXT("Too late."));
			return false;
		}
		const int32 Chosen = CountBallot();
		if (Chosen == INDEX_NONE || !Stage.Options.IsValidIndex(Chosen))
		{
			return Stage.Options.IsEmpty();
		}
		const FBCOptionDef& Option = Stage.Options[Chosen];
		CloseBallot();
		AddEffects(Option.Effects);
		Raise(TEXT("BC.Event.Mission.Choice"), Option.Id, static_cast<float>(Chosen));
		Picked = Option.Goto;
		return true;
	}

	case EBCStageType::Enter:
		return TickEnter(Stage, DeltaSeconds);

	case EBCStageType::Steal:
		if (Step == 0)
		{
			const FBCMissionSlot* Slot = FindSlot(Stage.Vehicle);
			if (Slot && Slot->State == FBCMissionSlot::EState::Lost)
			{
				Fail(TEXT("The car is wrecked."));
				return false;
			}
			if (!TickEnter(Stage, DeltaSeconds))
			{
				return false;
			}
			if (!Stage.Deliver.IsSet())
			{
				return true;
			}
			Step = 1;
			Goal = CarGoal(Stage.Deliver, 13.f);
			ClearMarkers();
			MarkPlace(Goal, 12.f, EBCMarkerKind::Goal, FString());
			MarkKey(Stage.Vehicle, EBCMarkerKind::Vehicle, FString());
			Dirty();
			return false;
		}
		if (const FBCMissionSlot* Slot = FindSlot(Stage.Vehicle); Slot && Slot->State == FBCMissionSlot::EState::Lost)
		{
			Fail(TEXT("The car is wrecked."));
			return false;
		}
		// Falls through to "bring the car there".
		if (const AActor* Car = FindActor(Stage.Vehicle))
		{
			return FVector::Dist2D(Car->GetActorLocation(), Goal) < 13.0 * Metre && BCMissionWorld::SpeedOf(Car) < 250.f;
		}
		return false;

	case EBCStageType::Deliver:
		if (!Stage.Vehicle.IsNone())
		{
			if (const FBCMissionSlot* Slot = FindSlot(Stage.Vehicle); Slot && Slot->State == FBCMissionSlot::EState::Lost)
			{
				Fail(TEXT("The car is wrecked."));
				return false;
			}
			const AActor* Car = FindActor(Stage.Vehicle);
			return Car && FVector::Dist2D(Car->GetActorLocation(), Goal) < FMath::Max(12.f, Stage.Radius) * Metre && BCMissionWorld::SpeedOf(Car) < 250.f;
		}
		if (!Stage.Ped.IsNone())
		{
			return TickEscort(Stage.Ped, Stage.At, DeltaSeconds);
		}
		if (IsArrived(Goal, FMath::Max(4.5f, Stage.Radius), false, false))
		{
			// Something the data never lets anybody find cannot be asked for.
			const bool bCanHave = Def->Stages.ContainsByPredicate([&Stage](const FBCStageDef& Other)
			{
				return Other.Spawns.ContainsByPredicate([&Stage](const FBCSpawnDef& Spawn) { return Spawn.Type == EBCSpawnType::Pickup && Spawn.What == Stage.Item; });
			});
			if (HasItem(Stage.Item, Stage.Count) || !bCanHave)
			{
				SpendItem(Stage.Item, Stage.Count);
				return true;
			}
		}
		return false;

	case EBCStageType::Collect:
	{
		if (Stage.Keys.IsEmpty())
		{
			return HasItem(Stage.Item, Stage.Count);
		}
		int32 Total = 0;
		int32 Done = 0;
		for (const FName Key : Stage.Keys)
		{
			TArray<FBCMissionSlot*> Found;
			FindSlots(Key, Found);
			for (const FBCMissionSlot* Slot : Found)
			{
				++Total;
				Done += Slot->State == FBCMissionSlot::EState::Gone || Slot->State == FBCMissionSlot::EState::Lost ? 1 : 0;
			}
		}
		SetCount(Done, Total > 1 ? Total : 0);
		return Done >= Total;
	}

	case EBCStageType::Eliminate:
	case EBCStageType::Destroy:
	{
		int32 Total = 0;
		int32 Done = 0;
		const FBCMissionSlot* Near = nullptr;
		double NearDistance = 6.0 * Metre;
		for (const FName Key : Stage.Keys)
		{
			TArray<FBCMissionSlot*> Found;
			FindSlots(Key, Found);
			for (const FBCMissionSlot* Slot : Found)
			{
				++Total;
				const bool bDone = Stage.Type == EBCStageType::Eliminate ? IsSlotBeaten(*Slot) : (Slot->State == FBCMissionSlot::EState::Lost || Slot->State == FBCMissionSlot::EState::Gone);
				Done += bDone ? 1 : 0;
				double Distance = 0.0;
				if (!bDone && Slot->Actor.IsValid() && NearestPerson(Slot->Actor->GetActorLocation(), &Distance) && Distance < NearDistance)
				{
					Near = Slot;
					NearDistance = Distance;
				}
			}
		}
		if (Stage.Type == EBCStageType::Destroy && Near && Uses.IsEmpty())
		{
			// Hands and matches do when there is no dynamite.
			const bool bCar = Cast<IBCVehicleInterface>(Near->Actor.Get()) != nullptr;
			OfferUse(Near->Key, FVector::ZeroVector, bCar ? TEXT("Set it alight") : TEXT("Smash it"), 2.5f, 260.f);
		}
		SetCount(Done, Total > 1 ? Total : 0);
		return Done >= Total;
	}

	case EBCStageType::Defend:
		return TickDefend(Stage, DeltaSeconds);

	case EBCStageType::Escape:
	{
		Clock += DeltaSeconds;
		if (Clock < 3.f && !BCTestMap::IsTownGame(GetWorld()))
		{
			return false;
		}
		// In the small game at once: whoever has got away on foot already would read "Lose the police" for three seconds with nobody there.
		float Worst = 0.f;
		for (const APlayerState* Player : Members)
		{
			const float Heat = BCMissionWorld::HeatOf(Player);
			Worst = FMath::Max(Worst, Heat);
			if (Heat >= Stage.HeatBelow)
			{
				Hunted.AddUnique(TWeakObjectPtr<const APlayerState>(Player));
			}
		}
		return Worst < Stage.HeatBelow;
	}

	case EBCStageType::Lose:
	case EBCStageType::Chase:
		return TickChase(Stage, DeltaSeconds);

	case EBCStageType::Follow:
		return TickFollow(Stage, DeltaSeconds);

	case EBCStageType::Escort:
		return TickEscort(Stage.Key, Stage.At, DeltaSeconds);

	case EBCStageType::Rescue:
		if (Step == 0)
		{
			const FBCMissionSlot* Slot = FindSlot(Stage.Key);
			AActor* Person = FindActor(Stage.Key);
			if (Slot && Slot->State == FBCMissionSlot::EState::Lost)
			{
				Fail(SpeakerName(Stage.Key) + TEXT(" is dead."));
				return false;
			}
			if (IsNobodyThere(Stage.Key, DeltaSeconds))
			{
				// Without a partner, and nobody playing them, there is nobody to fetch: the way out is the task.
				Step = 1;
				return false;
			}
			if (Person)
			{
				OfferUse(Stage.Key, FVector::ZeroVector, TEXT("Get ") + SpeakerName(Stage.Key) + TEXT(" out"), 1.2f, 250.f);
			}
			// A friend who plays them only has to be found.
			const bool bFriend = Person && BCMissionWorld::PlayerOf(Person);
			TArray<APawn*> Finders;
			GetPeople(Finders, true);
			const bool bFound = bFriend && Finders.ContainsByPredicate([Person](const APawn* Finder) { return Finder != Person && FVector::Dist(Finder->GetActorLocation(), Person->GetActorLocation()) < 600.0; });
			if (UseDone == 1 || bFound || (bFriend && Members.Num() == 1))
			{
				ClearUses();
				Step = 1;
				const APawn* Body = Cast<APawn>(Person);
				if (IBCPartnerBrain* Mind = Body && !Body->IsPlayerControlled() ? Cast<IBCPartnerBrain>(Body->GetController()) : nullptr)
				{
					Mind->GiveOrder(EBCPartnerOrder::Follow, Body->GetActorLocation());
				}
				if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person))
				{
					if (Combatant->GetCondition() == EBCCondition::Down || Combatant->GetCondition() == EBCCondition::KnockedOut)
					{
						Combatant->Revive(60.f);
					}
				}
			}
			return false;
		}
		return TickEscort(Stage.Key, Stage.At, DeltaSeconds);

	case EBCStageType::Rob:
		return TickRob(Stage, DeltaSeconds);

	case EBCStageType::Race:
		return TickRace(Stage, DeltaSeconds);

	case EBCStageType::Minigame:
		return TickMinigame(Stage, DeltaSeconds);

	case EBCStageType::Survive:
		Clock += DeltaSeconds;
		return Clock >= Stage.Seconds;

	case EBCStageType::Wait:
		Clock += DeltaSeconds;
		return Clock >= Stage.Seconds && Queue.IsEmpty() && !bTalking;

	case EBCStageType::Interact:
	{
		if (UseDone == 1)
		{
			return TickAfterUse(Stage);
		}
		const FBCMissionSlot* Slot = FindSlot(Stage.Key);
		if ((Slot && !IsSlotFine(*Slot)) || IsNobodyThere(Stage.Key, DeltaSeconds))
		{
			return true;
		}
		if (Stage.bInVehicle)
		{
			if (IsArrived(Goal, FMath::Max(10.f, Stage.Radius), true, false))
			{
				UseDone = 1;
			}
			return false;
		}
		if (!Stage.Desk.IsNone())
		{
			// The desk has a prompt of its own, which opens the real file. Without one, after a while, an ordinary prompt: a mission must never stand still.
			const IBCWordInterface* Word = IBCWordInterface::Get(this);
			FVector Place;
			if (Word && Word->GetDeskPlace(Stage.Desk, Place))
			{
				ClearUses();
				if (!Goal.Equals(Place, 20.0))
				{
					Goal = Place;
					Markers.Reset();
					MarkPlace(Goal, 0.f, EBCMarkerKind::Goal, FString());
				}
				return false;
			}
			Clock += DeltaSeconds;
			if (Clock < 6.f)
			{
				return false;
			}
		}
		const bool bPersonFar = Stage.Key.IsNone() && BCMissionWorld::DistanceToPlayers(GetWorld(), Goal) > 60.0 * Metre;
		if (!bPersonFar)
		{
			if (Stage.Key.IsNone() && !IsValid(UsePoint))
			{
				// The ground may only have loaded now.
				Goal = GroundOf(Stage.At);
			}
			OfferUse(Stage.Key, Goal, Stage.Prompt.IsEmpty() ? FString(TEXT("Use")) : Words(Stage.Prompt), Stage.Hold, 260.f);
		}
		return false;
	}

	case EBCStageType::Photograph:
		return TickPhotograph(Stage, DeltaSeconds);

	case EBCStageType::HoldUp:
		return TickHoldUp(Stage, DeltaSeconds);

	case EBCStageType::Buy:
	{
		if (UseDone == 1)
		{
			return TickAfterUse(Stage);
		}
		int32 Have = 0;
		for (const APlayerState* Player : Members)
		{
			Have += BCMissionWorld::CountItem(Player, Stage.Item);
		}
		// Selling some meanwhile must not make the task endless.
		Step = FMath::Min(Step, Have);
		SetCount(FMath::Min(Have - Step, Stage.Count), Stage.Count > 1 ? Stage.Count : 0);
		if (Have - Step >= Stage.Count)
		{
			UseDone = 1;
		}
		else if (Stage.At.IsSet() && !IBCEconomyInterface::Get(this))
		{
			OfferUse(NAME_None, Goal, TEXT("Buy ") + BCMissionWorld::ItemName(GetWorld(), Stage.Item), 1.f, 260.f);
		}
		return false;
	}

	case EBCStageType::Plant:
	{
		if (UseDone == 1)
		{
			if (Step == 0)
			{
				Step = 1;
				ClearUses();
				SpendItem(Stage.Item, 1);
				APawn* By = UsedBy.Get();
				IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(GetWorld());
				if (Combat && Stage.Item == TEXT("dynamite"))
				{
					Combat->PlantDynamite(Goal + FVector(0.0, 0.0, 8.0), FRotator::ZeroRotator, Stage.Fuse > 0.f ? Stage.Fuse : 12.f, By);
				}
				else if (Combat && Stage.Item == TEXT("molotov"))
				{
					Combat->StartFire(Goal, 260.f, 25.f, By);
				}
			}
			return TickAfterUse(Stage);
		}
		if (BCMissionWorld::DistanceToPlayers(GetWorld(), Goal) < 60.0 * Metre)
		{
			const FString Label = Stage.Prompt.IsEmpty() ? TEXT("Leave the ") + BCMissionWorld::ItemName(GetWorld(), Stage.Item).ToLower() : Words(Stage.Prompt);
			OfferUse(NAME_None, Goal, Label, 2.f, 260.f);
		}
		return false;
	}

	case EBCStageType::Switch:
		// A moment for the body to change, longer when they still sit at the wheel or the ground has to load.
		Clock += DeltaSeconds;
		return Clock > 0.6f && WantedStar.IsNone();

	default:
		return true;
	}
}

bool ABCMissionRun::IsNobodyThere(FName Key, float DeltaSeconds)
{
	if (Key.IsNone())
	{
		return false;
	}
	const FBCMissionSlot* Slot = FindSlot(Key);
	const AActor* Person = FindActor(Key);
	if (Slot && Slot->State == FBCMissionSlot::EState::Gone)
	{
		return true;
	}
	if (Person && Members.Num() == 1 && Person == BCMissionWorld::PersonOf(Members[0]))
	{
		return true;
	}
	// A body may be changing hands: some seconds before anybody gives up.
	NobodyFor = !Slot && !Person ? NobodyFor + DeltaSeconds : 0.f;
	return NobodyFor > 8.f;
}

bool ABCMissionRun::TickAfterUse(const FBCStageDef& Stage)
{
	if (Step < 100)
	{
		Step = 100;
		ClearUses();
		ClearMarkers();
		TimerEnd = 0.f;
		QueueLines(Stage.Say);
		if (!Stage.bOptional && !Stage.Say.IsEmpty())
		{
			// The job waits for these words, so they can be hurried like any other talk. An optional stage uses the same number for "leave it".
			SkipVotes.Reset();
			SkipSerial = static_cast<uint16>(++LastSerial);
			Dirty();
		}
		return Stage.Say.IsEmpty();
	}
	return Stage.bOptional ? Queue.IsEmpty() && !bTalking : TickTalk();
}

void ABCMissionRun::AskChoice(const FBCStageDef& Stage)
{
	TArray<FString> Texts;
	for (const FBCOptionDef& Option : Stage.Options)
	{
		Texts.Add(Words(Option.Text));
	}
	OpenBallot(EBCBallotKind::Choice, Words(Stage.Prompt), Texts, Stage.TimeLimit > 0.f ? Stage.TimeLimit : (Members.Num() > 1 ? UBCMissionSettings::Get().VoteLongest : 0.f));
}

bool ABCMissionRun::TickTalk()
{
	if (IsSkipped(SkipSerial))
	{
		// One press, one line.
		SkipVotes.Reset();
		SkipSerial = static_cast<uint16>(++LastSerial);
		SpeechEnd = 0.0;
		if (Queue.IsEmpty())
		{
			StopSpeech();
			return true;
		}
		Dirty();
	}
	return Queue.IsEmpty() && !bTalking;
}

bool ABCMissionRun::IsListening() const
{
	const FBCStageDef* Stage = GetStage();
	return Stage && Phase == EBCRunPhase::Playing && SkipSerial != 0 && Scene.Serial == 0 && Stage->Type != EBCStageType::Cutscene && !Stage->bOptional;
}

bool ABCMissionRun::TickDialogue(const FBCStageDef& Stage)
{
	if (Step == 0)
	{
		AActor* With = FindActor(Stage.With);
		const FBCMissionSlot* Slot = FindSlot(Stage.With);
		const bool bNobody = Stage.With.IsNone() || (Slot && (!IsSlotFine(*Slot) || Slot->State == FBCMissionSlot::EState::Gone)) || (!Slot && !With);
		if (!bNobody)
		{
			double Distance = 0.0;
			APawn* Near = With ? NearestPerson(With->GetActorLocation(), &Distance) : nullptr;
			// In a car together, or a few steps away.
			const APawn* Ride = Near ? BCMissionWorld::VehicleOf(Near) : nullptr;
			// Pulled up beside them: a car at the kerb is further off than a pair of feet.
			const bool bPulledUp = Ride && Distance < 9.0 * Metre && BCMissionWorld::SpeedOf(Ride) < 250.f;
			const bool bTogether = Near && (bPulledUp || Distance < 4.5 * Metre || (BCMissionWorld::VehicleOf(Near) && BCMissionWorld::VehicleOf(Near) == BCMissionWorld::VehicleOf(With)));
			if (!bTogether)
			{
				return false;
			}
		}
		Step = 1;
		ClearMarkers();
		QueueLines(Stage.Lines);
		SkipVotes.Reset();
		SkipSerial = static_cast<uint16>(++LastSerial);
		Dirty();
		return Stage.Lines.IsEmpty();
	}
	return TickTalk();
}

bool ABCMissionRun::TickEnter(const FBCStageDef& Stage, float DeltaSeconds)
{
	const AActor* Wanted = Stage.Vehicle == TEXT("any") ? nullptr : FindActor(Stage.Vehicle);
	const FBCMissionSlot* Slot = FindSlot(Stage.Vehicle);
	const bool bModel = !Slot && Stage.Vehicle != TEXT("any");
	TArray<APawn*> People;
	GetPeople(People, true);
	const APawn* Car = nullptr;
	for (const APawn* Person : People)
	{
		const APawn* Vehicle = BCMissionWorld::VehicleOf(Person);
		if (Vehicle && (Stage.Vehicle == TEXT("any") || Vehicle == Wanted || (bModel && GetVehicleModel(Vehicle) == Stage.Vehicle)))
		{
			Car = Vehicle;
			break;
		}
	}
	if (Members.Num() > 1 && Wanted)
	{
		ParkSpareCars(Wanted);
	}
	if (!Car && !bTesting && Stage.Type == EBCStageType::Enter && Stage.Vehicle == TEXT("any") && BCTestMap::IsTownGame(GetWorld()))
	{
		const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
		const FBCPlace* House = Things && Def->Setup.Holds.Num() > 0 ? Things->FindPlace(Def->Setup.Holds[0]) : nullptr;
		for (const APlayerState* Player : Members)
		{
			if (BCMissionWorld::HeatOf(Player) >= 1.f)
			{
				Hunted.AddUnique(TWeakObjectPtr<const APlayerState>(Player));
			}
		}
		const bool bWanted = Members.ContainsByPredicate([](const APlayerState* Player) { return BCMissionWorld::HeatOf(Player) >= 1.f; });
		const bool bNear = !House || People.ContainsByPredicate([House](const APawn* Person) { return FVector::Dist2D(Person->GetActorLocation(), House->Transform.GetLocation()) < 60.0 * Metre; });
		if (!bWanted && !bNear && !People.IsEmpty())
		{
			// Got away on foot. Nobody needs a car for that.
			return true;
		}
		// Theirs has been burnt or stolen: another one, and the mark goes there.
		Clock2 += DeltaSeconds;
		const AActor* Marked = Markers.Num() > 0 ? Markers[0].Actor.Get() : nullptr;
		if (Clock2 > 2.f && (!Marked || BCMissionWorld::IsWrecked(Marked)))
		{
			Clock2 = 0.f;
			ClearMarkers();
			EnsureCar(Stage);
			if (APawn* Own = FindOwnCar())
			{
				MarkPlace(Own->GetActorLocation(), 0.f, EBCMarkerKind::Vehicle, FString());
				Markers.Last().Actor = Own;
			}
		}
	}
	if (!Car)
	{
		Clock = 0.f;
		// A car that is gone for good: any other will have to do.
		if (Slot && (Slot->State == FBCMissionSlot::EState::Lost || Slot->State == FBCMissionSlot::EState::Gone) && Stage.Type == EBCStageType::Enter)
		{
			return People.ContainsByPredicate([](const APawn* Person) { return BCMissionWorld::VehicleOf(Person) != nullptr; });
		}
		return false;
	}
	// The others get a few seconds to climb in.
	Clock += DeltaSeconds;
	for (const APawn* Person : People)
	{
		if (Clock < 8.f && !BCMissionWorld::VehicleOf(Person) && FVector::Dist(Person->GetActorLocation(), Car->GetActorLocation()) < 25.0 * Metre)
		{
			return false;
		}
	}
	return true;
}

// ---------------------------------------------------------------- scenes

/** Left: degrees past them to the left, so that whoever is looked at stands clear of the player's own shoulder. */
static void BCTurnTo(AActor* Person, const AActor* Shown, double Left = 0.0)
{
	if (IBCCharacterInterface* Body = Shown ? Cast<IBCCharacterInterface>(Person) : nullptr)
	{
		Body->TeleportCharacter(Person->GetActorLocation(), FRotator(0.0, (Shown->GetActorLocation() - Person->GetActorLocation()).Rotation().Yaw - Left, 0.0));
	}
}

void ABCMissionRun::StartScene(const FBCStageDef& Stage)
{
	const FVector First = Stage.Shots.Num() > 0 ? GroundOf(Stage.Shots[0].At) : Anchor;

	// Everybody who is spoken of or looked at has to be there.
	auto Need = [&](FName Key)
	{
		if (!Key.IsNone() && !FindActor(Key) && !FindSlot(Key))
		{
			StandIn(Key, BCMissionWorld::FreeSpot(GetWorld(), First + FVector(140.0 * (StandIns.Num() + 1), 90.0, 0.0), nullptr));
		}
	};
	for (const FBCMarkDef& Mark : Stage.Marks)
	{
		Need(Mark.Key);
	}
	for (const FBCShotDef& Shot : Stage.Shots)
	{
		Need(Shot.At.Kind == FBCPlaceDef::EKind::Actor ? Shot.At.Id : NAME_None);
		Need(Shot.Look.Kind == FBCPlaceDef::EKind::Actor ? Shot.Look.Id : NAME_None);
	}
	// A known face that was left behind on the way: beside the players, not two miles off with the camera on them.
	const UBCDataSubsystem* Faces = UBCDataSubsystem::Get(this);
	auto Fetch = [&](const FBCPlaceDef& Place)
	{
		AActor* Person = Place.Kind == FBCPlaceDef::EKind::Actor ? FindActor(Place.Id) : nullptr;
		FBCMissionSlot* Slot = Person ? Slots.FindByPredicate([Person](const FBCMissionSlot& Item) { return Item.Actor == Person; }) : nullptr;
		IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
		if (!Slot || !Body || !Slot->Def || Slot->bPlayed || Slot->bHostile || !Faces || !Faces->GetCastIds().Contains(Slot->Def->What) || Stage.Marks.ContainsByPredicate([Slot](const FBCMarkDef& Mark) { return Mark.Key == Slot->Key && Mark.At.IsSet(); }))
		{
			return;
		}
		double Distance = 0.0;
		const APawn* Near = NearestPerson(Person->GetActorLocation(), &Distance);
		if (!Near || Distance < 60.0 * Metre)
		{
			return;
		}
		if (IBCVehicleInterface* Seat = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Person)))
		{
			Seat->TryExit(Cast<APawn>(Person), true);
		}
		const FVector Spot = BCMissionWorld::FreeSpot(GetWorld(), Near->GetActorLocation() + Near->GetActorRightVector() * 260.0 - FVector(0.0, 0.0, 95.0), Person);
		Body->TeleportCharacter(Spot + FVector(0.0, 0.0, 95.0), FRotator(0.0, Near->GetActorRotation().Yaw, 0.0));
		Slot->Place = Spot;
	};
	for (const FBCShotDef& Shot : Stage.Shots)
	{
		Fetch(Shot.At);
		Fetch(Shot.Look);
	}
	for (const FBCMarkDef& Mark : Stage.Marks)
	{
		AActor* Actor = FindActor(Mark.Key);
		if (!Actor || !Mark.At.IsSet())
		{
			continue;
		}
		const FVector Spot = BCMissionWorld::FreeSpot(GetWorld(), GroundOf(Mark.At), Actor);
		const FVector Toward = Mark.Face.IsSet() ? PlaceOf(Mark.Face) - Spot : First - Spot;
		const FRotator Facing(0.0, Toward.IsNearlyZero() ? Actor->GetActorRotation().Yaw : Toward.Rotation().Yaw, 0.0);
		if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Actor)))
		{
			if (Cast<IBCCharacterInterface>(Actor))
			{
				Car->TryExit(Cast<APawn>(Actor), true);
			}
			else if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Actor))
			{
				Mind->SetVehicle(nullptr, INDEX_NONE);
			}
		}
		if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Actor))
		{
			Character->TeleportCharacter(Spot + FVector(0.0, 0.0, 95.0), Facing);
		}
		else if (FVector Feet = Spot + FVector(0.0, 0.0, 95.0); BCGroundRescue::HasFooting(GetWorld(), Feet, 90.0, Actor))
		{
			Actor->TeleportTo(Feet, Facing);
		}
		else
		{
			UE_LOG(LogBC, Warning, TEXT("No floor: %s was to be put at %s for a scene of %s and stays."), *Mark.Key.ToString(), *Spot.ToCompactString(), *MissionId.ToString());
		}
		if (FBCMissionSlot* Slot = FindSlot(Mark.Key))
		{
			Slot->Order = FBCMissionSlot::EOrder::None;
			Slot->Place = Spot;
		}
		if (!Def->bQuiet || !Mark.Clip.IsNone())
		{
			// Without a clip they stand there in their own way: every character has one.
			Gesture(Actor, Mark.Clip.IsNone() ? FName(TEXT("idle")) : Mark.Clip, FindActor(Mark.Face.Id));
		}
	}

	Scene = FBCMissionScene();
	Scene.Serial = static_cast<uint16>(++LastSerial);
	// A quiet one opens out of the dark, when everybody has come to rest on the ground: UBCMissionCinema::Tick.
	Scene.Start = GetServerTime() + (Def->bQuiet ? 1.f : 0.15f);
	Scene.Title = Words(Stage.Title);
	Scene.Flash = Stage.Flash;
	Scene.Fade = Stage.Fade;
	Scene.Ambient = Stage.bSilence ? FName(TEXT("silence")) : Stage.Ambient;
	PrepareSceneLines(Stage);
	for (const FBCShotDef& Data : Stage.Shots)
	{
		if (Def->bQuiet && !Data.ActKey.IsNone() && !FindActor(Data.ActKey))
		{
			// Whoever this last picture is about has not come: better none than a picture of the bare ground.
			SceneLines.SetNum(Scene.Shots.Num());
			break;
		}
		const TArray<FBCLineDef>& Said = SceneLines[Scene.Shots.Num()];
		FBCMissionShot& Shot = Scene.Shots.AddDefaulted_GetRef();
		Shot.At = Data.At.Kind == FBCPlaceDef::EKind::Actor ? FindActor(Data.At.Id) : nullptr;
		Shot.Look = Data.Look.Kind == FBCPlaceDef::EKind::Actor ? FindActor(Data.Look.Id) : nullptr;
		Shot.AtPosition = GroundOf(Data.At) - (Shot.At ? FVector::ZeroVector : FVector(0.0, 0.0, Data.At.Offset.Z));
		Shot.LookPosition = GroundOf(Data.Look);
		Shot.LookUp = static_cast<float>(Shot.Look ? 0.0 : Data.Look.Offset.Z);
		Shot.From = Data.From;
		Shot.Move = Data.Move;
		Shot.Fov = Data.Fov;
		float Spoken = 0.f;
		for (const FBCLineDef& Line : Said)
		{
			// This actor thinks ten times a second, so each line begins up to a tenth late.
			Spoken += GetSpeechLead() + LineSeconds(Line) + SpeechGap + PrimaryActorTick.TickInterval;
		}
		// Words are never cut off, and a shot is never shorter than the author wished.
		Shot.Duration = FMath::Max(Data.Duration, Spoken > 0.f ? Spoken + 0.35f : 0.f);
	}
	FetchViewers(First);
	for (APlayerState* Player : Members)
	{
		const APawn* Person = BCMissionWorld::PersonOf(Player);
		if (Person && (Stage.Teleport.IsSet() || FVector::Dist2D(Person->GetActorLocation(), First) < UBCMissionSettings::Get().SceneDistance * Metre))
		{
			Scene.Viewers.Add(Player);
		}
	}
	if (IBCAIService* Street = IBCAIService::Get(this))
	{
		// Nobody has parked between the camera and the people.
		const float Length = Scene.GetLength() + 30.f;
		for (const FBCMissionShot& Shot : Scene.Shots)
		{
			const FVector From = (Shot.At ? Shot.At->GetActorLocation() : FVector(Shot.AtPosition)) + FVector(Shot.From);
			const FVector To = Shot.Look ? Shot.Look->GetActorLocation() : FVector(Shot.LookPosition);
			// A view over a whole street keeps its cars, only the lens and the subject stay free.
			const float Reach = static_cast<float>(FMath::Clamp(FVector::Dist2D(From, To) * 0.6, 500.0, 900.0));
			Street->KeepParkingFree(From, Reach, Length, Scene.Viewers);
			Street->KeepParkingFree(To, Reach, Length, Scene.Viewers);
			if (Def->bQuiet)
			{
				// Nobody stands before the lens, or behind the two like a third head: from the camera to six metres behind whoever it shows.
				Street->KeepPictureFree(From, To + (To - From).GetSafeNormal2D() * 600.0, 260.f, Scene.GetLength() + 2.f);
			}
			if (Def->bQuiet && Shot.Look)
			{
				// Nobody drives through the picture of a person.
				Street->CloseRoad((From + To) * 0.5, static_cast<float>(FMath::Clamp(FVector::Dist2D(From, To) * 0.5, 600.0, 1200.0)), Scene.GetLength());
			}
		}
	}
	SceneShot = INDEX_NONE;
	SkipVotes.Reset();
	SkipSerial = Scene.Serial;
	LockViewers(true);
	Dirty();
}

void ABCMissionRun::FetchViewers(const FVector& First)
{
	const double Reach = UBCMissionSettings::Get().SceneDistance * Metre;
	const APawn* Near = NearestPerson(First, nullptr, true);
	if (!Def->bStory || Members.Num() < 2 || bPaper || !Near || FVector::Dist2D(Near->GetActorLocation(), First) >= Reach)
	{
		return;
	}
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	int32 Number = 0;
	for (const APlayerState* Player : Members)
	{
		APawn* Person = BCMissionWorld::PersonOf(Player);
		IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
		if (!Body || Person == Near || !BCMissionWorld::IsAble(Person) || (Law && Law->GetCustody(Player) != EBCCustody::Free) || FVector::Dist2D(Person->GetActorLocation(), First) < Reach)
		{
			continue;
		}
		if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(BCMissionWorld::VehicleOf(Person)))
		{
			// Nobody else is thrown out of a moving car, or left in one without a driver.
			if (BCMissionWorld::SpeedOf(Person) > 100.f)
			{
				continue;
			}
			Car->TryExit(Person, true);
		}
		const FVector Side = FRotator(0.0, Near->GetActorRotation().Yaw + 90.0 + 45.0 * Number, 0.0).Vector();
		const FVector Spot = BCMissionWorld::FreeSpot(GetWorld(), Near->GetActorLocation() + Side * 220.0 - FVector(0.0, 0.0, 95.0), Person);
		Body->TeleportCharacter(Spot + FVector(0.0, 0.0, 95.0), FRotator(0.0, Near->GetActorRotation().Yaw, 0.0));
		++Number;
	}
}

void ABCMissionRun::SeatLateViewers(float SecondsLeft)
{
	if (LateViewers.IsEmpty() || SecondsLeft < 2.f)
	{
		return;
	}
	TArray<FBCCrewMember> Crew;
	if (const UBCOnlineServiceBase* Online = UBCOnlineServiceBase::Get(this))
	{
		Online->GetCrew(Crew);
	}
	bool bNew = false;
	for (int32 Index = LateViewers.Num() - 1; Index >= 0; --Index)
	{
		APlayerState* Player = LateViewers[Index].Get();
		const APawn* Person = BCMissionWorld::PersonOf(Player);
		if (!Player || !IsMember(Player))
		{
			LateViewers.RemoveAt(Index);
		}
		else if (Person && !Crew.ContainsByPredicate([Player](const FBCCrewMember& Friend) { return Friend.PlayerState == Player && Friend.bChoosing; }))
		{
			// Not before the page of the characters is closed: it would lie over the picture, and their vote to skip would be missing.
			LateViewers.RemoveAt(Index);
			if (FVector::Dist2D(Person->GetActorLocation(), Scene.Shots[0].AtPosition) < UBCMissionSettings::Get().SceneDistance * Metre)
			{
				Scene.Viewers.AddUnique(Player);
				bNew = true;
			}
		}
	}
	if (bNew)
	{
		LockViewers(true);
		Dirty();
	}
}

bool ABCMissionRun::TickScene(const FBCStageDef& Stage)
{
	if (Stage.Shots.IsEmpty())
	{
		return true;
	}
	if (Scene.Serial == 0)
	{
		if (Step != 0)
		{
			return true;
		}
		// The people in it may still have to appear; a missing one must not hold up the story for ever.
		Clock += 0.1f;
		bool bReady = true;
		auto Check = [&](FName Key)
		{
			const FBCMissionSlot* Slot = FindSlot(Key);
			bReady &= !Slot || Slot->State != FBCMissionSlot::EState::Waiting;
			// Not made by this mission: the partner of somebody who plays alone, and whoever waits there with a job.
			bReady &= !Def->bQuiet || Key.IsNone() || Slot || FindActor(Key) != nullptr;
		};
		for (const FBCMarkDef& Mark : Stage.Marks)
		{
			Check(Mark.Key);
		}
		for (const FBCShotDef& Shot : Stage.Shots)
		{
			Check(Shot.At.Kind == FBCPlaceDef::EKind::Actor ? Shot.At.Id : NAME_None);
			Check(Shot.Look.Kind == FBCPlaceDef::EKind::Actor ? Shot.Look.Id : NAME_None);
		}
		// The dark goes when the street has its people and cars, and the first picture is of the street. A second more at most.
		const IBCAIService* Street = Def->bQuiet ? IBCAIService::Get(this) : nullptr;
		// Nor does it begin while one of them still waits behind the picture for the town around. Longer than FBCWholeWorld waits until it loads the town anew.
		const bool bBehind = Members.ContainsByPredicate([](const APlayerState* Member)
		{
			const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(BCMissionWorld::PersonOf(Member));
			return Body && Body->IsHeldForGround();
		});
		if (Clock < 0.7f || (bBehind && Clock < 25.f) || (Street && !Street->IsStreetFull() && Clock < 1.5f) || (!bReady && Clock < 12.f) || (bTalking && Clock < (Stage.Teleport.IsSet() ? 3.f : 8.f)))
		{
			return false;
		}
		Step = 1;
		StopSpeech();
		StartScene(Stage);
		return false;
	}

	KeepNear();
	const float Elapsed = GetServerTime() - Scene.Start;
	float From = 0.f;
	int32 Current = Scene.Shots.Num();
	for (int32 Index = 0; Index < Scene.Shots.Num(); ++Index)
	{
		if (Elapsed < From + Scene.Shots[Index].Duration)
		{
			Current = Index;
			break;
		}
		From += Scene.Shots[Index].Duration;
	}
	if (Current >= Scene.Shots.Num() || IsSkipped(Scene.Serial))
	{
		return true;
	}
	SeatLateViewers(Scene.GetLength() - Elapsed);
	if (Elapsed >= 0.f && Current != SceneShot)
	{
		SceneShot = Current;
		Queue.Reset();
		SpeechEnd = 0.0;
		if (SceneLines.IsValidIndex(Current))
		{
			Queue = SceneLines[Current];
		}
		if (Stage.Shots.IsValidIndex(Current) && !Stage.Shots[Current].ActClip.IsNone())
		{
			AActor* Shown = FindActor(Stage.Shots[Current].ActKey);
			// Out of the picture the two turn to whoever it shows: one plays on from there, looking at them.
			BCTurnTo(FindActor(TEXT("player")), Shown, 3.0);
			BCTurnTo(FindActor(TEXT("partner")), Shown);
			Gesture(Shown, Stage.Shots[Current].ActClip, nullptr);
		}
	}
	return false;
}

void ABCMissionRun::EndScene()
{
	const FBCStageDef* Stage = GetStage();
	if (Def->bQuiet && Stage && Stage->Shots.Num() > 0 && SceneShot < Stage->Shots.Num() - 1)
	{
		// Skipped before the last picture: they turn all the same.
		const AActor* Shown = FindActor(Stage->Shots.Last().ActKey);
		BCTurnTo(FindActor(TEXT("player")), Shown, 3.0);
		BCTurnTo(FindActor(TEXT("partner")), Shown);
	}
	Scene = FBCMissionScene();
	LateViewers.Reset();
	SceneShot = INDEX_NONE;
	SkipSerial = 0;
	SkipVotes.Reset();
	StopSpeech();
	LockViewers(false);
	if (Stage)
	{
		for (const FBCMarkDef& Mark : Stage->Marks)
		{
			const bool bLies = Mark.Clip == TEXT("die_back") || Mark.Clip == TEXT("die_front");
			if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(FindActor(Mark.Key)))
			{
				if (!Mark.Clip.IsNone())
				{
					Character->StopClip(Mark.Clip);
				}
			}
			else if (FBCMissionSlot* Slot = bLies ? nullptr : FindSlot(Mark.Key))
			{
				ApplyBehavior(*Slot);
			}
		}
	}
	RemoveStandIns();
	if (Stage && !Stage->Swap.IsNone())
	{
		SwitchTo(Stage->Swap);
	}
	Dirty();
}

// ---------------------------------------------------------------- stealth, pursuit, company

bool ABCMissionRun::TickSneak(const FBCStageDef& Stage, float DeltaSeconds)
{
	const UBCMissionSettings& Settings = UBCMissionSettings::Get();
	IBCAIService* AI = IBCAIService::Get(this);
	TArray<APawn*> People;
	GetPeople(People, true);
	// Whoever keeps watch at a post is hidden, and warns the others in time.
	const bool bWatched = People.RemoveAll([this](const APawn* Person) { return IsOnWatch(Person); }) > 0;
	TArray<FBCMissionSlot*> Guards;
	if (Stage.Detectors.Num() > 0)
	{
		for (const FName Key : Stage.Detectors)
		{
			FindSlots(Key, Guards);
		}
	}
	else
	{
		for (FBCMissionSlot& Slot : Slots)
		{
			const IBCAIPerson* Mind = Cast<IBCAIPerson>(Slot.Actor.Get());
			if (Mind && (Mind->GetFaction() == EBCAIFaction::Guard || Mind->GetFaction() == EBCAIFaction::Police || Mind->GetFaction() == EBCAIFaction::Criminal))
			{
				Guards.Add(&Slot);
			}
		}
	}

	// Something loud comes and goes. The first loud part is the first thing they notice; after it goes quiet they have a moment to stop.
	const float Round = Stage.NoiseLoud + Stage.NoiseQuiet;
	const float Part = Round > 0.f ? static_cast<float>(FMath::Fmod(GetWorld()->GetTimeSeconds() - StageSince, static_cast<double>(Round))) : 0.f;
	const bool bLoud = Part < Stage.NoiseLoud || GetWorld()->GetTimeSeconds() < DistractedUntil;
	const bool bLookAway = GetWorld()->GetTimeSeconds() < DistractedUntil;
	const bool bHeard = !bLoud && Part > Stage.NoiseLoud + 0.7f;
	float Worst = 0.f;
	for (FBCMissionSlot* Guard : Guards)
	{
		const AActor* Eyes = Guard->Actor.Get();
		if (Guard->bHostile || !Eyes || Guard->State != FBCMissionSlot::EState::Live || BCMissionWorld::IsOut(Eyes))
		{
			continue;
		}
		float Rate = 0.f;
		APawn* Seen = nullptr;
		for (APawn* Person : People)
		{
			const float Range = Settings.DetectDistance * 100.f;
			const double Distance = FVector::Dist(Eyes->GetActorLocation(), Person->GetActorLocation());
			if (Round > 0.f)
			{
				// In the next room: they are heard and not seen.
				const float Steps = bHeard && Distance < 20.0 * Metre && BCMissionWorld::SpeedOf(Person) > 60.f ? 1.1f : 0.f;
				Seen = Steps > Rate ? Person : Seen;
				Rate = FMath::Max(Rate, Steps);
				continue;
			}
			if (bLookAway || Distance > Range || !AI || !AI->CanSee(Eyes, Person, Range))
			{
				continue;
			}
			float This = static_cast<float>(FMath::GetMappedRangeValueClamped(FVector2D(10.0 * Metre, Range), FVector2D(1.0, 0.22), Distance)) / FMath::Max(0.1f, Settings.DetectSeconds);
			if (Distance < 3.0 * Metre)
			{
				This *= 2.5f;
			}
			if (const IBCAITarget* Target = Cast<IBCAITarget>(Person))
			{
				This *= Target->IsCrouching() ? 0.5f : 1.f;
				This *= Target->IsDisguised() ? 0.35f : 1.f;
				This *= Target->IsGunOut() ? 1.6f : 1.f;
				This *= FMath::Clamp(Target->GetCastMod(TEXT("detection")), 0.2f, 3.f);
			}
			if (BCMissionWorld::IsNight(GetWorld()))
			{
				This *= 0.6f;
			}
			if (Stage.bAmongPeople)
			{
				// They may see everybody. Whoever walks, or drives like other people, is nobody; whoever hurries is noticed.
				const bool bDrives = BCMissionWorld::VehicleOf(Person) != nullptr;
				This *= FMath::GetMappedRangeValueClamped(bDrives ? FVector2f(1000.f, 1700.f) : FVector2f(280.f, 420.f), FVector2f(0.f, 1.5f), BCMissionWorld::SpeedOf(Person));
			}
			if (This > Rate)
			{
				Rate = This;
				Seen = Person;
			}
		}
		Guard->Suspicion = FMath::Clamp(Guard->Suspicion + (Rate > 0.f ? Rate * (bWatched ? 0.65f : 1.f) : -0.25f) * DeltaSeconds, 0.f, 1.f);
		Worst = FMath::Max(Worst, Guard->Suspicion);
		if (Guard->Suspicion >= 1.f && Seen)
		{
			bDetected = true;
			bSeenNow = true;
			for (FBCMissionSlot* Other : Guards)
			{
				IBCAIPerson* Mind = Cast<IBCAIPerson>(Other->Actor.Get());
				if (Mind && !BCMissionWorld::IsOut(Other->Actor.Get()))
				{
					Other->bHostile = true;
					Mind->ReleaseCommand();
					Mind->SetEnemy(Seen);
				}
			}
			break;
		}
	}
	SetMeter(Guards.Num() > 0 && !bSeenNow ? Worst : -1.f, Round > 0.f ? (bLoud ? TEXT("Loud: walk") : TEXT("Quiet: stand still")) : TEXT("Seen"));
	const float Radius = Stage.Radius > 0.f ? FMath::Max(2.5f, Stage.Radius) : 5.f;
	return Stage.Type == EBCStageType::Sneak && IsArrived(Goal, Radius, Stage.bInVehicle, Stage.bOnFoot);
}

bool ABCMissionRun::TickChase(const FBCStageDef& Stage, float DeltaSeconds)
{
	const bool bLose = Stage.Type == EBCStageType::Lose;
	FBCMissionSlot* Slot = FindSlot(Stage.Key);
	if (!Slot || Slot->State == FBCMissionSlot::EState::Lost || Slot->State == FBCMissionSlot::EState::Gone)
	{
		return true;
	}
	AActor* Target = Slot->Actor.Get();
	if (!Target)
	{
		// They only exist near somebody. Whoever is so far off that they never appear has been lost already.
		NobodyFor += bLose && BCMissionWorld::DistanceToPlayers(GetWorld(), Slot->Place) > Stage.Distance * Metre ? DeltaSeconds : 0.f;
		return NobodyFor > 20.f;
	}
	Clock += DeltaSeconds;

	// The one who moves: the person, or the car they sit in.
	FBCMissionSlot* Mover = Slot;
	APawn* Ride = BCMissionWorld::VehicleOf(Target);
	if (Ride)
	{
		if (FBCMissionSlot* Car = Slots.FindByPredicate([Ride](const FBCMissionSlot& Item) { return Item.Actor == Ride; }))
		{
			Mover = Car;
		}
	}
	const bool bCar = Cast<IBCVehicleInterface>(Mover->Actor.Get()) != nullptr;
	double Distance = 0.0;
	APawn* Near = NearestPerson(Target->GetActorLocation(), &Distance);
	if (!Near)
	{
		return false;
	}

	if (bLose)
	{
		const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Mover->Actor.Get());
		const APawn* Driver = Car ? Car->GetOccupant(0) : nullptr;
		if ((Car && Mover->bDriverIn && (!Driver || BCMissionWorld::IsOut(Driver))) || (!Car && BCMissionWorld::IsOut(Target)))
		{
			return Clock > 3.f;
		}
		// "Slip away while he talks to the horse": this one knows of nobody, and must not.
		const bool bUnaware = Stage.FailIf.ContainsByPredicate([](const FBCFailDef& Condition) { return Condition.Kind == EBCFailKind::Detected; });
		if (bUnaware)
		{
			TickSneak(Stage, DeltaSeconds);
			FarFor = Distance > Stage.Distance * Metre && Clock > 4.f ? FarFor + DeltaSeconds : 0.f;
			return FarFor > 3.f;
		}
		// Told again now and then: the quarry changes cars and splits up.
		if (Clock2 <= 0.f)
		{
			Clock2 = 5.f;
			if (Car)
			{
				if (UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this))
				{
					AActor* Quarry = BCMissionWorld::VehicleOf(Near);
					Vehicles->Chase(Cast<APawn>(Mover->Actor.Get()), Quarry ? Quarry : Near, 2100.f);
				}
			}
			else if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Target))
			{
				Mind->SetEnemy(Near);
			}
		}
		Clock2 -= DeltaSeconds;
		FarFor = Distance > Stage.Distance * Metre && Clock > 4.f ? FarFor + DeltaSeconds : 0.f;
		SetMeter(static_cast<float>(FMath::Clamp(Distance / (Stage.Distance * Metre), 0.0, 1.0)), TEXT("Lead"));
		return FarFor > 3.f;
	}

	if (Step == 0)
	{
		Step = 1;
		if (Stage.Path.Num() > 0)
		{
			OrderPath(*Mover, Stage.Path, bCar ? 17.f : 5.f, false);
		}
		else if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Target))
		{
			Mind->CommandBehavior(EBCAIBehavior::Flee, Near);
		}
	}
	if (BCMissionWorld::IsOut(Ride && BCMissionWorld::IsWrecked(Ride) ? nullptr : Target) && !Cast<IBCVehicleInterface>(Target))
	{
		return true;
	}

	// Two kinds in the data: a short distance is how close to get, a long one is how far they may get away.
	const bool bLimit = Stage.Distance >= 60.f;
	const double Reach = (bLimit ? 12.0 : FMath::Max(6.0, static_cast<double>(Stage.Distance))) * Metre;
	Clock2 = Distance < Reach ? Clock2 + DeltaSeconds : 0.f;
	if (Clock2 > 1.2f || (Mover->bArrived && Distance < (bLimit ? Stage.Distance * Metre : Reach)))
	{
		OrderHold(*Mover);
		return true;
	}
	const double Limit = (bLimit ? Stage.Distance : 450.f) * Metre;
	FarFor = Distance > Limit && Clock > 8.f && !Mover->bArrived ? FarFor + DeltaSeconds : 0.f;
	SetMeter(static_cast<float>(1.0 - FMath::Clamp(Distance / Limit, 0.0, 1.0)), TEXT("Close"));
	WarnBehind(Stage.Key, FarFor > 0.5f, bLimit ? 11.5f : 13.5f);
	if (FarFor > (bLimit ? 12.f : 14.f))
	{
		Fail(Stage.FailMessage.IsEmpty() ? SpeakerName(Stage.Key) + TEXT(" got away.") : Words(Stage.FailMessage));
	}
	return false;
}

bool ABCMissionRun::TickFollow(const FBCStageDef& Stage, float DeltaSeconds)
{
	FBCMissionSlot* Slot = FindSlot(Stage.Key);
	if (!Slot || Slot->State == FBCMissionSlot::EState::Lost || Slot->State == FBCMissionSlot::EState::Gone)
	{
		return true;
	}
	const AActor* Target = Slot->Actor.Get();
	if (!Target)
	{
		return false;
	}
	FBCMissionSlot* Mover = Slot;
	if (const APawn* Ride = BCMissionWorld::VehicleOf(Target))
	{
		if (FBCMissionSlot* Car = Slots.FindByPredicate([Ride](const FBCMissionSlot& Item) { return Item.Actor == Ride; }))
		{
			Mover = Car;
		}
	}
	const bool bCar = Cast<IBCVehicleInterface>(Mover->Actor.Get()) != nullptr;
	// Somebody who may be followed at arm's length is showing the way, and waits.
	const bool bGuide = Stage.MinDistance < 5.f;
	if (Step == 0)
	{
		Step = 1;
		OrderPath(*Mover, Stage.Path, bCar ? 11.f : 1.4f, bGuide);
	}
	Clock += DeltaSeconds;
	double Distance = 0.0;
	if (!NearestPerson(Target->GetActorLocation(), &Distance))
	{
		return false;
	}
	Distance /= Metre;
	if (Mover->bArrived)
	{
		return Distance < FMath::Max(Stage.MaxDistance, 30.f);
	}
	if (!bGuide)
	{
		Clock2 = FMath::Clamp(Clock2 + (Distance < Stage.MinDistance ? 0.22f : -0.12f) * DeltaSeconds, 0.f, 1.f);
		SetMeter(Clock2, TEXT("Suspicion"));
		if (Clock2 >= 1.f)
		{
			bDetected = true;
			Fail(Stage.FailMessage.IsEmpty() ? SpeakerName(Stage.Key) + TEXT(" noticed you.") : Words(Stage.FailMessage));
			return false;
		}
	}
	FarFor = Distance > Stage.MaxDistance && Clock > 12.f ? FarFor + DeltaSeconds : 0.f;
	WarnBehind(Stage.Key, FarFor > 0.5f, bGuide ? 44.5f : 14.5f);
	if (FarFor > (bGuide ? 45.f : 15.f))
	{
		Fail(Stage.FailMessage.IsEmpty() ? TEXT("You lost ") + SpeakerName(Stage.Key) + TEXT(".") : Words(Stage.FailMessage));
	}
	return false;
}

bool ABCMissionRun::TickEscort(FName Key, const FBCPlaceDef& To, float DeltaSeconds)
{
	const FBCStageDef* Stage = GetStage();
	const float Radius = FMath::Max(8.f, Stage ? Stage->Radius : 0.f);
	FBCMissionSlot* Slot = FindSlot(Key);
	const AActor* Person = FindActor(Key);
	if (Slot && Slot->State == FBCMissionSlot::EState::Lost)
	{
		Fail(SpeakerName(Key) + TEXT(" is dead."));
		return false;
	}
	if (!Person)
	{
		// Nobody plays them and they have no body, or they were sent away: the friends come alone.
		return (!Slot || Slot->State == FBCMissionSlot::EState::Gone) && IsArrived(Goal, Radius, false, false);
	}
	if (Slot && !Slot->bPlayed && Slot->Order != FBCMissionSlot::EOrder::Tail)
	{
		OrderTail(*Slot, NearestPerson(Person->GetActorLocation()));
	}
	if (Slot && !Slot->bPlayed && !Slot->Leader.IsValid())
	{
		Slot->Leader = NearestPerson(Person->GetActorLocation());
	}
	if (FVector::Dist2D(Person->GetActorLocation(), Goal) > Radius * Metre || BCMissionWorld::SpeedOf(Person) > 350.f)
	{
		return false;
	}
	if (Slot && !Slot->bPlayed)
	{
		if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Slot->Actor.Get()))
		{
			Mind->SetVehicle(nullptr, INDEX_NONE);
		}
		OrderHold(*Slot);
	}
	return true;
}

// ---------------------------------------------------------------- races, sieges, robberies

void ABCMissionRun::StartRivals(const FBCStageDef& Stage)
{
	IBCAIService* AI = IBCAIService::Get(this);
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	const APawn* Near = NearestPerson(Gates.Num() > 0 ? Gates[0] : Goal, nullptr, false);
	if (!AI || !Vehicles || !Near || Gates.IsEmpty() || Stage.bOnFoot)
	{
		return;
	}
	// The whole course as one road.
	TArray<FVector> Course;
	FVector From = Near->GetActorLocation();
	for (const FVector& Gate : Gates)
	{
		TArray<FVector> Leg;
		if (BCMissionWorld::FindRoute(GetWorld(), From, Gate, Leg))
		{
			Course.Append(Leg);
		}
		Course.Add(Gate);
		From = Gate;
	}
	const FVector Ahead = (Course[0] - Near->GetActorLocation()).GetSafeNormal2D();
	const FVector Forward = Ahead.IsNearlyZero() ? Near->GetActorForwardVector() : Ahead;
	const FVector Right(-Forward.Y, Forward.X, 0.0);
	for (int32 Index = 0; Index < Stage.Rivals.Num(); ++Index)
	{
		const double Side = Index % 2 == 0 ? 1.0 : -1.0;
		FVector Spot = Near->GetActorLocation() + Right * Side * 380.0 - Forward * 650.0 * (Index / 2);
		float Yaw = static_cast<float>(Forward.Rotation().Yaw);
		BCMissionWorld::Ground(GetWorld(), Spot, EBCPlaceSlot::Road, Yaw, false);
		FBCAISpawn Driver;
		Driver.Look = TEXT("man_town");
		Driver.Faction = EBCAIFaction::Civilian;
		Driver.Seed = Index + 7;
		Driver.bEssential = true;
		APawn* Car = AI->SpawnDrivenVehicle(Stage.Rivals[Index], FTransform(FRotator(0.0, Yaw, 0.0), Spot + FVector(0.0, 0.0, 30.0)), Driver);
		if (Car)
		{
			Vehicles->DriveAlong(Car, Course, 1750.f - 90.f * Index, true, false);
			Rivals.Add(Car);
			RivalGates.Add(0);
		}
	}
}

bool ABCMissionRun::TickRace(const FBCStageDef& Stage, float DeltaSeconds)
{
	if (Gates.IsEmpty())
	{
		return true;
	}
	const double Reach = (Stage.bOnFoot ? 6.0 : 14.0) * Metre;
	int32 Best = 0;
	for (APlayerState* Player : Members)
	{
		const APawn* Person = BCMissionWorld::PersonOf(Player);
		int32& Gate = GateOf.FindOrAdd(TWeakObjectPtr<APlayerState>(Player));
		const bool bCar = BCMissionWorld::VehicleOf(Person) != nullptr;
		if (Person && Gates.IsValidIndex(Gate) && FVector::Dist2D(Person->GetActorLocation(), Gates[Gate]) < Reach && (Stage.bOnFoot ? !bCar : (bCar || !Stage.bInVehicle)))
		{
			++Gate;
		}
		Best = FMath::Max(Best, Gate);
	}
	if (Best != Count)
	{
		SetCount(Best, Gates.Num());
		ClearMarkers();
		if (Gates.IsValidIndex(Best))
		{
			MarkPlace(Gates[Best], Stage.bOnFoot ? 5.f : 12.f, EBCMarkerKind::Gate, FString());
		}
		if (Gates.IsValidIndex(Best + 1))
		{
			MarkPlace(Gates[Best + 1], 0.f, EBCMarkerKind::Gate, FString());
		}
		Dirty();
	}
	if (Best >= Gates.Num())
	{
		return true;
	}
	for (int32 Index = 0; Index < Rivals.Num(); ++Index)
	{
		const APawn* Rival = Rivals[Index].Get();
		if (Rival && Gates.IsValidIndex(RivalGates[Index]) && FVector::Dist2D(Rival->GetActorLocation(), Gates[RivalGates[Index]]) < 16.0 * Metre)
		{
			++RivalGates[Index];
		}
		if (RivalGates[Index] >= Gates.Num())
		{
			if (Stage.bArriveLate)
			{
				BeLate(Stage);
				continue;
			}
			Fail(Stage.FailMessage.IsEmpty() ? FString(TEXT("Somebody else won.")) : Words(Stage.FailMessage));
			return false;
		}
	}
	return false;
}

bool ABCMissionRun::TickDefend(const FBCStageDef& Stage, float DeltaSeconds)
{
	if (const FBCMissionSlot* Slot = FindSlot(Stage.Key))
	{
		if (!IsSlotFine(*Slot))
		{
			Fail(Stage.FailMessage.IsEmpty() ? SpeakerName(Stage.Key) + TEXT(" is dead.") : Words(Stage.FailMessage));
			return false;
		}
		Goal = Slot->Place;
	}
	double Distance = 0.0;
	NearestPerson(Goal, &Distance, false);
	if (Distance > 75.0 * Metre)
	{
		// Nobody is there to defend it: the clock waits, and so do they.
		SetTimer(FMath::Max(0.5f, Stage.Seconds - Clock));
		return false;
	}
	Clock += DeltaSeconds;
	while (Stage.Waves.IsValidIndex(Waves) && Clock >= Stage.Waves[Waves].Delay)
	{
		AddSpawns(Stage.Waves[Waves].Spawns, true);
		for (const FBCSpawnDef& Spawn : Stage.Waves[Waves].Spawns)
		{
			if (Spawn.Type == EBCSpawnType::Person && Spawn.Behavior == TEXT("hostile"))
			{
				MarkKey(Spawn.Key, EBCMarkerKind::Danger, FString());
				TaskKeys.Add(Spawn.Key);
			}
		}
		++Waves;
	}
	if (Clock < Stage.Seconds)
	{
		return false;
	}
	// Those who are left have had enough.
	for (const FName Key : TaskKeys)
	{
		TArray<FBCMissionSlot*> Found;
		FindSlots(Key, Found);
		for (FBCMissionSlot* Slot : Found)
		{
			IBCAIPerson* Mind = Cast<IBCAIPerson>(Slot->Actor.Get());
			if (Mind && !BCMissionWorld::IsOut(Slot->Actor.Get()))
			{
				Mind->CommandBehavior(EBCAIBehavior::Flee, NearestPerson(Slot->Place, nullptr, false));
			}
		}
	}
	return true;
}

bool ABCMissionRun::TickRob(const FBCStageDef& Stage, float DeltaSeconds)
{
	if (UseDone == 1)
	{
		return true;
	}
	const IBCEconomyInterface* Economy = IBCEconomyInterface::Get(this);
	if (!Economy)
	{
		OfferUse(NAME_None, Goal, TEXT("Empty the till"), 6.f, 400.f);
		return false;
	}
	const int64 Wanted = FMath::RoundToInt64(Stage.MinMoney * 100.0);
	for (const FBCRobberyView& Robbery : Economy->GetRobberies())
	{
		if (Robbery.Place != Stage.At.Id)
		{
			continue;
		}
		const bool bEnough = Robbery.Taken > 0 && Robbery.Taken >= Wanted;
		const bool bNothingLeft = Robbery.Taken > 0 && Robbery.DrawersLeft == 0 && Robbery.LoadsLeft == 0;
		SetMeter(Wanted > 0 ? static_cast<float>(FMath::Clamp(static_cast<double>(Robbery.Taken) / Wanted, 0.0, 1.0)) : -1.f, TEXT("Take"));
		// With the money in hand the way out belongs to the next stage.
		return (bEnough || bNothingLeft) && (Robbery.Phase != EBCRobberyPhase::Inside || bNothingLeft || !IsArrived(Goal, 12.f, false, false));
	}
	return false;
}

bool ABCMissionRun::TickPhotograph(const FBCStageDef& Stage, float DeltaSeconds)
{
	if (UseDone == 1)
	{
		return TickAfterUse(Stage);
	}
	if (GameState == 1)
	{
		return false;
	}
	const FBCMissionSlot* Slot = FindSlot(Stage.Key);
	if ((Slot && !IsSlotFine(*Slot)) || IsNobodyThere(Stage.Key, DeltaSeconds))
	{
		return true;
	}
	AActor* Subject = Stage.Key.IsNone() ? nullptr : FindActor(Stage.Key);
	if (Slot && !Subject)
	{
		// Not there yet.
		return false;
	}
	const FVector Where = Subject ? Subject->GetActorLocation() : Goal + FVector(0.0, 0.0, 120.0);
	// Something in a house is looked at from inside that house.
	const UBCBuildingService* Buildings = !Subject && (Stage.At.Slot == EBCPlaceSlot::Inside || Stage.At.Slot == EBCPlaceSlot::Top || Stage.At.Slot == EBCPlaceSlot::Mark) ? UBCBuildingService::Get(this) : nullptr;
	const FBCBuildingInfo* House = Buildings ? Buildings->GetBuildingAt(Goal + FVector(0.0, 0.0, 20.0)) : nullptr;

	if (LookReach <= 0.f)
	{
		// From up to 40 m. Those who have been brought to a window, a roof or a rise look from there: nobody has to walk into what they are spying on.
		double Gap = 0.0;
		const APawn* Watcher = NearestPerson(Where, &Gap);
		if (!Watcher)
		{
			return false;
		}
		const float Metres = static_cast<float>(Gap / Metre);
		LookReach = FMath::Max3(40.f, Stage.Radius, Metres < 180.f && !BCMissionWorld::VehicleOf(Watcher) ? Metres * 1.15f : 0.f);
	}
	// Look at it: the picture takes itself.
	TArray<APawn*> People;
	GetPeople(People, true);
	bool bFramed = false;
	for (APawn* Person : People)
	{
		FVector Eye = Person->GetPawnViewLocation();
		FVector Direction = Person->GetBaseAimRotation().Vector();
		if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
		{
			Character->GetAimRay(Eye, Direction);
		}
		const FVector To = Where - Eye;
		const double Distance = To.Size();
		if (House && Buildings->GetBuildingAt(Person->GetActorLocation()) != House)
		{
			continue;
		}
		if (Distance > LookReach * Metre || Distance < 60.0 || FVector::DotProduct(Direction, To / Distance) < (Distance > 40.0 * Metre ? 0.985 : 0.965))
		{
			continue;
		}
		FCollisionQueryParams Query(SCENE_QUERY_STAT(BCMissionPhoto), false, Person);
		Query.AddIgnoredActor(Subject);
		if (Subject && GetWorld()->LineTraceTestByChannel(Eye, Where, ECC_Visibility, Query))
		{
			continue;
		}
		bFramed = true;
		UsedBy = Person;
		break;
	}
	if (BCTestMap::IsTownGame(GetWorld()) && !bTesting)
	{
		// "E Take picture", as soon as they are in sight and near enough. The button hangs in the air before whoever looks, and goes with them.
		Clock = bFramed ? 0.4f : FMath::Max(0.f, Clock - DeltaSeconds);
		if (const APawn* Ride = bFramed ? BCMissionWorld::VehicleOf(UsedBy.Get()) : nullptr)
		{
			// In a car E gets out, and there is no button for anything else: from a car that stands the picture takes itself.
			if (BCMissionWorld::SpeedOf(Ride) < 100.f)
			{
				MulticastPicture(UsedBy.Get());
				UseDone = 1;
			}
			return false;
		}
		if (const APawn* Photographer = bFramed ? UsedBy.Get() : nullptr)
		{
			const FVector Ahead = Photographer->GetBaseAimRotation().Vector().GetSafeNormal2D();
			const FVector Spot = Photographer->GetActorLocation() + Ahead * 110.0 - FVector(0.0, 0.0, 110.0);
			OfferUse(NAME_None, Spot, TEXT("Take picture"), 0.f, 260.f);
			if (IsValid(UsePoint))
			{
				UsePoint->SetReplicateMovement(true);
				UsePoint->SetActorLocation(Spot);
			}
		}
		else if (Clock <= 0.f && IsValid(UsePoint))
		{
			ClearUses();
		}
		return false;
	}
	Clock = bFramed ? Clock + DeltaSeconds : FMath::Max(0.f, Clock - DeltaSeconds * 2.f);
	// To see it is enough. A third of a second, so that a glance in passing is none.
	if (Clock > 0.35f)
	{
		UseDone = 1;
	}
	return false;
}

bool ABCMissionRun::TickHoldUp(const FBCStageDef& Stage, float DeltaSeconds)
{
	if (UseDone == 1)
	{
		return TickAfterUse(Stage);
	}
	const FBCMissionSlot* Slot = FindSlot(Stage.Key);
	AActor* Target = FindActor(Stage.Key);
	if ((Slot && (!IsSlotFine(*Slot) || Slot->State == FBCMissionSlot::EState::Gone)) || (!Slot && !Target))
	{
		return true;
	}
	if (const IBCEconomyInterface* Economy = BCTestMap::IsTownGame(GetWorld()) ? IBCEconomyInterface::Get(this) : nullptr;
		Economy && Economy->GetRobberies().ContainsByPredicate([this](const FBCRobberyView& View) { return View.Taken > 0 && Def->Setup.Holds.Contains(View.Place); }))
	{
		// The clerk fills the bag already. Nobody is told to aim at the guard any more.
		return true;
	}
	if (!Target)
	{
		return false;
	}
	if (BCMissionWorld::IsOut(Target))
	{
		UseDone = 1;
		return false;
	}
	TArray<APawn*> People;
	GetPeople(People, true);
	const bool bAnyGun = People.ContainsByPredicate([](const APawn* Person)
	{
		TArray<FBCLoadoutEntry> Guns;
		if (const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person))
		{
			Combatant->GetLoadout(Guns);
		}
		return !Guns.IsEmpty();
	});
	if (!bAnyGun)
	{
		// One way for one thing: the gun. Without one, by hand.
		OfferUse(Stage.Key, FVector::ZeroVector, TEXT("Hold"), 0.8f, 250.f);
	}
	APawn* Threat = nullptr;
	for (APawn* Person : People)
	{
		const IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Person);
		FVector Eye = Person->GetPawnViewLocation();
		FVector Direction = Person->GetBaseAimRotation().Vector();
		if (const IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Person))
		{
			Character->GetAimRay(Eye, Direction);
		}
		const FVector To = Target->GetActorLocation() - Eye;
		if (Combatant && Combatant->IsAimingWeapon() && To.Size() < 10.0 * Metre && FVector::DotProduct(Direction, To.GetSafeNormal()) > 0.94)
		{
			Threat = Person;
			break;
		}
	}
	Clock = Threat ? Clock + DeltaSeconds : 0.f;
	if (Clock > 0.7f)
	{
		UseDone = 1;
		if (IBCCombatantInterface* Combatant = IBCCombatantInterface::Get(Target))
		{
			Combatant->Surrender(Threat);
		}
		if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Target))
		{
			Mind->CommandBehavior(EBCAIBehavior::Surrender, Threat);
		}
	}
	return false;
}

// ---------------------------------------------------------------- minigames

void ABCMissionRun::StartGame(const FBCStageDef& Stage)
{
	GameState = 3;
	IBCMinigameService* Games = IBCMinigameService::Get(this);
	APawn* First = Leader ? BCMissionWorld::PersonOf(Leader) : nullptr;
	if (UsedBy.IsValid())
	{
		First = UsedBy.Get();
	}
	if (!First || !BCMissionWorld::IsAble(First))
	{
		First = NearestPerson(Goal.IsZero() ? Anchor : Goal);
	}
	if (!Games || !First)
	{
		return;
	}
	FBCMinigameRequest Request;
	Request.Players.Add(First);
	Request.Label = NoStars(Words(Stage.Objective));
	if (!Games->ReadOptions(Stage.Game.ToString(), Stage.GameOptions, Request))
	{
		return;
	}
	if (const FName Wired = GetWiredCar(Stage); !Wired.IsNone())
	{
		Request.Target = FindActor(Wired);
	}
	if (!Stage.At.Mark.IsNone())
	{
		// At the thing itself, turned towards whoever works on it.
		Request.Transform = FTransform((First->GetActorLocation() - Goal).GetSafeNormal2D().Rotation(), Goal);
		Request.bPlaced = true;
	}
	const int32 Token = ++GameToken;
	const TWeakObjectPtr<ABCMissionRun> Weak = this;
	GameState = 1;
	AActor* Session = Games->StartMinigame(Request, FBCMinigameDone::CreateLambda([Weak, Token](const FBCMinigameResult& GameResult)
	{
		ABCMissionRun* Run = Weak.Get();
		if (Run && Run->GameToken == Token)
		{
			Run->OnMinigameDone(GameResult);
		}
	}));
	if (Session && GameState == 1)
	{
		GameSession = Session;
	}
	else if (!Session && GameState == 1)
	{
		GameState = 3; // no game and no answer
	}
}

void ABCMissionRun::OnMinigameDone(const FBCMinigameResult& GameResult)
{
	GameSession = nullptr;
	if (GameResult.bFinished && GameResult.bSuccess)
	{
		GameState = 10;
		return;
	}
	GameLosses += GameResult.bFinished ? 1 : 0;
	Clock = 0.f;
	// Twice is enough: the story goes on, and remembers.
	if (GameLosses >= 2)
	{
		const FBCStageDef* Stage = GetStage();
		if (Stage)
		{
			Pending.Flags.Add(FName(*FString::Printf(TEXT("%s_lost_%s"), *MissionId.ToString(), *Stage->Game.ToString())), TEXT("true"));
		}
		GameState = 10;
		return;
	}
	GameState = 2;
}

bool ABCMissionRun::TickMinigame(const FBCStageDef& Stage, float DeltaSeconds)
{
	Clock += DeltaSeconds;
	switch (GameState)
	{
	case 0:
		// Lines first, then the cards.
		if (Clock > 0.5f && ((Queue.IsEmpty() && !bTalking) || Clock > 40.f) && IsAnyoneAble())
		{
			const FName Wired = GetWiredCar(Stage);
			const FBCMissionSlot* Car = FindSlot(Wired);
			if (Car && Car->State != FBCMissionSlot::EState::Lost && Car->State != FBCMissionSlot::EState::Gone)
			{
				// Under the dashboard of that car, not in the air.
				double Gap = 0.0;
				APawn* Thief = Car->Actor.IsValid() ? NearestPerson(Car->Actor->GetActorLocation(), &Gap) : nullptr;
				if (!Thief || Gap > 3.5 * Metre)
				{
					if (Markers.IsEmpty())
					{
						MarkKey(Wired, EBCMarkerKind::Vehicle, FString());
					}
					return false;
				}
				UsedBy = Thief;
				Goal = Car->Actor->GetActorLocation();
				ClearMarkers();
			}
			else if (Stage.At.IsSet())
			{
				// The door or the safe is somewhere: whoever comes to it first does the work.
				if (!IsArrived(Goal, FMath::Max(1.9f, Stage.Radius), false, true))
				{
					return false;
				}
				UsedBy = NearestPerson(Goal);
				ClearMarkers();
			}
			else
			{
				const APawn* Person = NearestPerson(Anchor);
				Goal = Person ? Person->GetActorLocation() - FVector(0.0, 0.0, 92.0) : Goal;
			}
			StartGame(Stage);
		}
		return false;

	case 1:
		return false;

	case 2:
	case 3:
		// Lost or walked away: again. Or nobody can run this game here: the same work without the hands.
		if (UseDone == 1)
		{
			UseDone = 0;
			ClearUses();
			if (GameState == 3)
			{
				return true;
			}
			Clock = 0.f;
			StartGame(Stage);
			return false;
		}
		if (Clock > 1.f && !IsValid(UsePoint))
		{
			MarkPlace(Goal, 0.f, EBCMarkerKind::Goal, FString());
			OfferUse(NAME_None, Goal, GameState == 2 ? FString(TEXT("Try again")) : (Stage.Objective.IsEmpty() ? FString(TEXT("Begin")) : NoStars(Words(Stage.Objective))), GameState == 2 ? 0.4f : 5.f, 320.f);
		}
		return false;

	default:
		return true;
	}
}

// ---------------------------------------------------------------- trains

void ABCMissionRun::TrainOrders(const FBCStageDef& Stage)
{
	if (Stage.TrainStop.IsNone())
	{
		return;
	}
	const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	const FBCPlaceDef StopAt{ FBCPlaceDef::EKind::Location, Stage.TrainStop };
	const FVector Where = PlaceOf(StopAt);
	if (!Stage.TrainTo.IsNone() && Vehicles)
	{
		TArray<AActor*> Trains;
		Vehicles->GetTrains(Trains);
		AActor* Best = nullptr;
		for (AActor* Train : Trains)
		{
			if (Train && (!Best || FVector::DistSquared2D(Train->GetActorLocation(), Where) < FVector::DistSquared2D(Best->GetActorLocation(), Where)))
			{
				Best = Train;
			}
		}
		if (IBCTrainInterface* Train = Cast<IBCTrainInterface>(Best))
		{
			Train->Release();
		}
		const FBCPlaceDef RollTo{ FBCPlaceDef::EKind::Location, Stage.TrainTo };
		TrainGoal = PlaceOf(RollTo);
	}
	else
	{
		TrainGoal = Where;
	}
	bTrainWish = true;
}

void ABCMissionRun::TickTrain()
{
	const UBCVehicleServiceBase* Vehicles = bTrainWish ? UBCVehicleServiceBase::Get(this) : nullptr;
	if (!Vehicles)
	{
		return;
	}
	TArray<AActor*> Trains;
	Vehicles->GetTrains(Trains);
	for (AActor* Actor : Trains)
	{
		IBCTrainInterface* Train = Cast<IBCTrainInterface>(Actor);
		const float Left = Train ? Train->GetSecondsTo(TrainGoal) : -1.f;
		if (Left >= 0.f && Left < 9.f)
		{
			// Four minutes at the platform, or until the run is over.
			Train->Hold(240.f);
			bTrainWish = false;
			return;
		}
	}
}
