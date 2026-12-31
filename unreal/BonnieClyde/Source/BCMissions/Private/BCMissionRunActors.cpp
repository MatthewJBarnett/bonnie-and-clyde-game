// People, cars and things of a mission: they are only made when somebody comes near, and they can be told to follow, to go somewhere or to stay.

#include "BCMissionRun.h"

#include "BCDataSubsystem.h"
#include "BCCarYears.h"
#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCMissionProp.h"
#include "BCMissionSettings.h"
#include "BCMissionWorld.h"
#include "BCTestMap.h"
#include "BCMissionsComponent.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerState.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCRippleInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Interfaces/BCVehiclesInterface.h"

namespace
{
	constexpr int32 WakesPerTick = 3;
	/** Half a person: actors of people have their origin at the hips. */
	constexpr double Hip = 92.0;

	bool IsLawPreset(FName Preset)
	{
		return Preset == TEXT("deputy") || Preset == TEXT("ranger") || Preset == TEXT("hamer");
	}

	bool IsGangPreset(FName Preset)
	{
		static const TSet<FName> Gang = { TEXT("clyde"), TEXT("bonnie"), TEXT("buck"), TEXT("blanche"), TEXT("wd_jones"), TEXT("raymond"), TEXT("henry_methvin") };
		return Gang.Contains(Preset);
	}

	EBCAIFaction FactionOf(const FBCSpawnDef& Spawn)
	{
		if (Spawn.Faction == TEXT("police")) { return EBCAIFaction::Police; }
		if (Spawn.Faction == TEXT("ranger")) { return EBCAIFaction::Ranger; }
		if (Spawn.Faction == TEXT("guard")) { return EBCAIFaction::Guard; }
		if (Spawn.Faction == TEXT("criminal")) { return EBCAIFaction::Criminal; }
		if (Spawn.Faction == TEXT("gang")) { return EBCAIFaction::Gang; }
		if (Spawn.Faction == TEXT("civilian")) { return EBCAIFaction::Civilian; }
		if (IsGangPreset(Spawn.What)) { return EBCAIFaction::Gang; }
		if (Spawn.What == TEXT("ranger") || Spawn.What == TEXT("hamer")) { return EBCAIFaction::Ranger; }
		if (Spawn.What == TEXT("deputy")) { return EBCAIFaction::Police; }
		if (Spawn.What == TEXT("guard")) { return EBCAIFaction::Guard; }
		if (Spawn.Behavior == TEXT("hostile")) { return EBCAIFaction::Criminal; }
		return EBCAIFaction::Civilian;
	}
}

// ---------------------------------------------------------------- slots

FBCMissionSlot* ABCMissionRun::FindSlot(FName Key)
{
	return Key.IsNone() ? nullptr : Slots.FindByPredicate([Key](const FBCMissionSlot& Slot) { return Slot.Key == Key; });
}

const FBCMissionSlot* ABCMissionRun::FindSlot(FName Key) const
{
	return const_cast<ABCMissionRun*>(this)->FindSlot(Key);
}

void ABCMissionRun::FindSlots(FName Key, TArray<FBCMissionSlot*>& Out)
{
	if (Key.IsNone())
	{
		return;
	}
	if (FBCMissionSlot* Exact = FindSlot(Key))
	{
		Out.Add(Exact);
	}
	// Groups, and the extra people a larger crew has to deal with.
	const FString Prefix = Key.ToString() + TEXT("_");
	for (FBCMissionSlot& Slot : Slots)
	{
		const FString Name = Slot.Key.ToString();
		if (Slot.Key != Key && Name.StartsWith(Prefix))
		{
			const FString Rest = Name.Mid(Prefix.Len());
			if (Rest.IsNumeric() || (Rest.StartsWith(TEXT("x")) && Rest.Mid(1).IsNumeric()))
			{
				Out.Add(&Slot);
			}
		}
	}
}

void ABCMissionRun::AddSpawns(const TArray<FBCSpawnDef>& Spawns, bool bHostileCrowd)
{
	const float ExtraShare = UBCMissionSettings::Get().ExtraEnemies * FMath::Max(0, Members.Num() - 1);
	float Owed = 0.f;
	for (const FBCSpawnDef& Spawn : Spawns)
	{
		const bool bHostile = Spawn.Type == EBCSpawnType::Person && Spawn.Behavior == TEXT("hostile") && !Spawn.bEssential;
		if (Spawn.Count > 0)
		{
			const int32 Total = Spawn.Count + (bHostile ? FMath::RoundToInt32(Spawn.Count * ExtraShare) : 0);
			for (int32 Index = 0; Index < Total; ++Index)
			{
				AddSlot(Spawn, FName(*FString::Printf(TEXT("%s_%d"), *Spawn.Key.ToString(), Index)), Index, Total);
			}
			continue;
		}
		AddSlot(Spawn, Spawn.Key, 0, 1);
		if (bHostile && bHostileCrowd)
		{
			for (Owed += ExtraShare; Owed >= 1.f; Owed -= 1.f)
			{
				AddSlot(Spawn, FName(*FString::Printf(TEXT("%s_x%d"), *Spawn.Key.ToString(), FMath::FloorToInt32(Owed))), FMath::FloorToInt32(Owed), 4);
			}
		}
	}
}

void ABCMissionRun::AddSlot(const FBCSpawnDef& Spawn, FName Key, int32 Index, int32 Total)
{
	// The same person or car in a later scene: the earlier one makes room.
	for (int32 Old = Slots.Num() - 1; Old >= 0; --Old)
	{
		// "Mrs. Loomis" of the morning and "Mrs. Loomis" at noon are one woman, whatever keys the scenes give her.
		const FBCSpawnDef* Other = Slots[Old].Def;
		const bool bSamePerson = Other && Other != &Spawn && Spawn.Type == EBCSpawnType::Person && Other->Type == EBCSpawnType::Person && Spawn.bEssential && Other->bEssential && !Spawn.Name.IsEmpty() && Other->Name == Spawn.Name;
		if (Slots[Old].Key == Key || bSamePerson || (!Spawn.Resident.IsNone() && Slots[Old].Resident == Spawn.Resident))
		{
			Dismiss(Slots[Old], true);
			Slots.RemoveAt(Old);
		}
	}

	FBCMissionSlot Slot;
	Slot.Key = Key;
	Slot.Def = &Spawn;
	Slot.Resident = Spawn.Resident;
	Slot.bHostile = Spawn.Type == EBCSpawnType::Person && Spawn.Behavior == TEXT("hostile");
	Slot.Yaw = Spawn.Yaw;
	Slot.Surface = Spawn.At.Slot;
	if (Def->bEncounter && Spawn.Type == EBCSpawnType::Vehicle && Slot.Surface == EBCPlaceSlot::Open && (Def->Where.Kind == TEXT("road") || Def->Where.Kind == TEXT("town")))
	{
		// Encounters only say "beside": a car stands on the road and along it.
		Slot.Surface = EBCPlaceSlot::Road;
	}
	Slot.Place = PlaceOf(Spawn.At);
	if (Total > 1)
	{
		// Sunflower seeds: even, and the same every time.
		const double Angle = Index * 2.399963;
		const double Reach = Spawn.Spread * 100.0 * FMath::Sqrt((Index + 0.5) / Total);
		Slot.Place += FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Reach;
		if (!Spawn.bHasYaw)
		{
			Slot.Yaw = static_cast<float>(FRotator::NormalizeAxis(FMath::RadiansToDegrees(Angle) + 180.0));
		}
	}
	if (Spawn.Type == EBCSpawnType::Pickup && Total > 1 && Spawn.At.Slot == EBCPlaceSlot::Inside)
	{
		// Plates stand on tables: in front of the chairs, if this house has chairs.
		const UBCBuildingService* Buildings = UBCBuildingService::Get(this);
		const FBCBuildingInfo* House = Buildings ? Buildings->GetBuildingAt(PlaceOf(Spawn.At) + FVector(0.0, 0.0, 20.0)) : nullptr;
		TArray<FBCBuildingMarker> Seats;
		if (House)
		{
			Buildings->GetMarkers(House->Id, TEXT("seat"), Seats);
			const double Floor = House->Transform.GetLocation().Z;
			Seats.RemoveAll([Floor](const FBCBuildingMarker& Seat) { return FMath::Abs(Seat.Transform.GetLocation().Z - Floor) > 120.0; });
		}
		if (Seats.Num() >= 2)
		{
			const FTransform& Seat = Seats[(Index * FMath::Max(1, Seats.Num() / Total)) % Seats.Num()].Transform;
			const FVector Table = Seat.GetLocation() + Seat.GetUnitAxis(EAxis::X) * 48.0;
			Slot.Place = FVector(Table.X, Table.Y, House->Transform.GetLocation().Z + 40.0);
		}
	}
	if (Spawn.Type == EBCSpawnType::Person && !Slot.bHostile)
	{
		if (AActor* Played = FindCast(Spawn.What))
		{
			Slot.bPlayed = true;
			Slot.State = FBCMissionSlot::EState::Live;
			Slot.Actor = Played;
		}
	}
	Slots.Add(MoveTemp(Slot));
}

void ABCMissionRun::AddCompanion(FName Id)
{
	if (FindSlot(Id))
	{
		return;
	}
	FBCMissionSlot Slot;
	Slot.Key = Id;
	if (AActor* Played = FindCast(Id))
	{
		Slot.bPlayed = true;
		Slot.State = FBCMissionSlot::EState::Live;
		Slot.Actor = Played;
	}
	else
	{
		TArray<APawn*> People;
		GetPeople(People, false);
		Slot.Place = People.Num() > 0 ? People[0]->GetActorLocation() - People[0]->GetActorForwardVector() * 220.0 - FVector(0.0, 0.0, Hip) : Anchor;
		if (Def->Setup.Teleport.IsSet())
		{
			Slot.Place = PlaceOf(Def->Setup.Teleport) + FVector(180.0, 120.0 * Slots.Num(), 0.0);
		}
	}
	Slots.Add(MoveTemp(Slot));
}

bool ABCMissionRun::IsSlotFine(const FBCMissionSlot& Slot) const
{
	return Slot.State != FBCMissionSlot::EState::Lost;
}

bool ABCMissionRun::IsSlotBeaten(const FBCMissionSlot& Slot) const
{
	if (Slot.State == FBCMissionSlot::EState::Lost || Slot.State == FBCMissionSlot::EState::Gone)
	{
		return true;
	}
	if (Slot.State == FBCMissionSlot::EState::Waiting || Slot.bPlayed)
	{
		return Slot.bPlayed;
	}
	const AActor* Actor = Slot.Actor.Get();
	if (!Actor)
	{
		return true;
	}
	if (Cast<IBCVehicleInterface>(Actor))
	{
		return BCMissionWorld::IsWrecked(Actor);
	}
	double Distance = 0.0;
	NearestPerson(Actor->GetActorLocation(), &Distance, false);
	return BCMissionWorld::IsOut(Actor) || Distance > 35000.0;
}

AActor* ABCMissionRun::FindCast(FName CastId) const
{
	if (CastId.IsNone())
	{
		return nullptr;
	}
	for (const APlayerState* Player : Members)
	{
		const ABCPlayerState* Member = Cast<ABCPlayerState>(Player);
		APawn* Person = BCMissionWorld::PersonOf(Player);
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person);
		if (Member && Person && (Body ? Body->GetCastId() : Member->CastId) == CastId)
		{
			return Person;
		}
	}
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (Data && !Data->GetCastIds().Contains(CastId))
	{
		return nullptr;
	}
	TArray<APawn*> Partners;
	BCMissionWorld::GetPartners(GetWorld(), Partners);
	for (APawn* Partner : Partners)
	{
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Partner);
		if (Body && Body->GetCastId() == CastId && !Partner->IsHidden() && !StandIns.Contains(Partner))
		{
			return Partner;
		}
	}
	return nullptr;
}

AActor* ABCMissionRun::FindActor(FName Key) const
{
	if (Key.IsNone())
	{
		return nullptr;
	}
	if (const FBCMissionSlot* Slot = FindSlot(Key))
	{
		return Slot->State == FBCMissionSlot::EState::Live ? Slot->Actor.Get() : nullptr;
	}
	if (Key == TEXT("player"))
	{
		return Leader ? BCMissionWorld::PersonOf(Leader) : nullptr;
	}
	if (Key == TEXT("partner"))
	{
		for (const APlayerState* Player : Members)
		{
			if (Player != Leader)
			{
				return BCMissionWorld::PersonOf(Player);
			}
		}
		TArray<APawn*> Partners;
		BCMissionWorld::GetPartners(GetWorld(), Partners);
		return Partners.Num() > 0 ? Partners[0] : nullptr;
	}
	if (AActor* Person = FindCast(Key))
	{
		return Person;
	}
	if (const FBCSpawnDef* Known = Def ? Def->FindSpawn(Key) : nullptr; Known && Known->Type == EBCSpawnType::Person && !Known->Name.IsEmpty())
	{
		// The same person under the key of a later scene.
		const FBCMissionSlot* Same = Slots.FindByPredicate([Known](const FBCMissionSlot& Slot) { return Slot.Def && Slot.State == FBCMissionSlot::EState::Live && Slot.Def->Type == EBCSpawnType::Person && Slot.Def->Name == Known->Name; });
		if (Same)
		{
			return Same->Actor.Get();
		}
	}
	// "clyde" says something, and the only Clyde here is the one this mission has made, under a key of its own.
	const FBCMissionSlot* Face = Slots.FindByPredicate([Key](const FBCMissionSlot& Slot) { return Slot.Def && Slot.State == FBCMissionSlot::EState::Live && Slot.Def->Type == EBCSpawnType::Person && Slot.Def->bEssential && Slot.Def->What == Key; });
	if (Face && Face->Actor.IsValid())
	{
		return Face->Actor.Get();
	}
	if (FString Job = Key.ToString(); Owning && Job.RemoveFromStart(TEXT("giver_")))
	{
		// Not one of this mission: whoever already waits there with that job.
		return Owning->FindGiver(FName(*Job));
	}
	for (AActor* Double : StandIns)
	{
		const IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Double);
		const IBCAIPerson* Mind = Cast<IBCAIPerson>(Double);
		if ((Body && Body->GetCastId() == Key) || (Mind && Mind->GetPersonId() == Key))
		{
			return Double;
		}
	}
	return nullptr;
}

AActor* ABCMissionRun::StandIn(FName CastId, const FVector& Near)
{
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	if (!Data || !Data->GetCastIds().Contains(CastId))
	{
		return nullptr;
	}
	const FTransform Where(FRotator::ZeroRotator, Near + FVector(0.0, 0.0, Hip + 4.0));
	const AGameModeBase* Mode = GetWorld()->GetAuthGameMode();
	UClass* Body = Mode ? Mode->DefaultPawnClass.Get() : nullptr;
	APawn* Double = nullptr;
	if (Body && Body->ImplementsInterface(UBCCharacterInterface::StaticClass()))
	{
		Double = GetWorld()->SpawnActorDeferred<APawn>(Body, Where, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Double)
		{
			Double->AutoPossessAI = EAutoPossessAI::Disabled;
			Double->FinishSpawning(Where);
			if (IBCCharacterInterface* Character = Cast<IBCCharacterInterface>(Double))
			{
				FBCCharacterRecord Record;
				Record.CastId = CastId;
				Record.Transform = Where;
				Character->ReadRecord(Record);
			}
		}
	}
	else if (IBCAIService* AI = IBCAIService::Get(this))
	{
		FBCAISpawn Spawn;
		Spawn.Transform = FTransform(FRotator::ZeroRotator, Near);
		Spawn.Look = CastId;
		Spawn.Id = CastId;
		Spawn.Faction = EBCAIFaction::Gang;
		Spawn.bEssential = true;
		Double = AI->SpawnNPC(Spawn);
	}
	if (Double)
	{
		StandIns.Add(Double);
	}
	return Double;
}

void ABCMissionRun::RemoveStandIns()
{
	for (AActor* Double : StandIns)
	{
		if (IsValid(Double))
		{
			Double->Destroy();
		}
	}
	StandIns.Reset();
}

FVector ABCMissionRun::PlaceOf(const FBCPlaceDef& Place, EBCPlaceSlot* OutSlot) const
{
	if (OutSlot)
	{
		*OutSlot = Place.Slot;
	}
	if (Place.Kind == FBCPlaceDef::EKind::Actor)
	{
		if (const AActor* Actor = FindActor(Place.Id))
		{
			const double Down = Cast<IBCVehicleInterface>(Actor) || Cast<ABCMissionProp>(Actor) ? 0.0 : Hip;
			return Actor->GetActorLocation() - FVector(0.0, 0.0, Down) + Place.Offset;
		}
		if (const FBCMissionSlot* Slot = FindSlot(Place.Id))
		{
			return Slot->Place + Place.Offset;
		}
		const APawn* Person = NearestPerson(Anchor, nullptr, false);
		return (Person ? Person->GetActorLocation() - FVector(0.0, 0.0, Hip) : Anchor) + Place.Offset;
	}
	return BCMissionWorld::PlaceToWorld(GetWorld(), Place, Anchor);
}

FVector ABCMissionRun::CarGoal(const FBCPlaceDef& Place, float Radius) const
{
	const FVector Where = GroundOf(Place);
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(this);
	// A point behind a barn is meant as it is written. The name of a place means its front.
	const bool bNamed = Place.Kind == FBCPlaceDef::EKind::Location || Place.RefKind == FBCPlaceDef::ERef::Front;
	FBCRoadPoint Road;
	if (!bNamed || !Map || !Map->IsReady() || !Map->FindNearestRoad(Where, 13000.f, Road) || FVector::Dist2D(Road.Position, Where) < (Radius - 2.f) * 100.0)
	{
		return Where;
	}
	// The lots of this town lie deeper than those the circles were drawn for: nobody drives through the fence.
	return Road.Position;
}

void ABCMissionRun::BringCompany(const FBCStageDef& Stage)
{
	switch (Stage.Type)
	{
	case EBCStageType::Enter:
	case EBCStageType::Steal:
	case EBCStageType::Goto:
	case EBCStageType::Race:
	case EBCStageType::Lose:
	case EBCStageType::Escape:
	case EBCStageType::Deliver:
		break;
	default:
		return;
	}
	const UBCDataSubsystem* Data = UBCDataSubsystem::Get(this);
	for (const FBCLineDef& Line : Stage.Say)
	{
		const AActor* Speaker = FindActor(Line.Speaker);
		FBCMissionSlot* Slot = Speaker ? Slots.FindByPredicate([Speaker](const FBCMissionSlot& Item) { return Item.Actor == Speaker; }) : nullptr;
		if (!Slot || !Data || !Slot->Def || Slot->bPlayed || Slot->bHostile || Slot->Order != FBCMissionSlot::EOrder::None || !Data->GetCastIds().Contains(Slot->Def->What) || !BCMissionWorld::IsAble(Speaker))
		{
			continue;
		}
		double Distance = 0.0;
		APawn* Near = NearestPerson(Speaker->GetActorLocation(), &Distance);
		if (Near && Distance < 6000.0)
		{
			OrderTail(*Slot, Near);
		}
	}
}

APawn* ABCMissionRun::FindOwnCar() const
{
	const UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	TArray<APawn*> People;
	GetPeople(People, true);
	TArray<APawn*> Cars;
	if (Vehicles && People.Num() > 0)
	{
		Vehicles->GetVehicles(Cars);
	}
	APawn* Best = nullptr;
	double Near = 30000.0;
	for (APawn* Car : Cars)
	{
		const IBCVehicleInterface* Known = Cast<IBCVehicleInterface>(Car);
		const double Distance = FVector::Dist2D(Car->GetActorLocation(), People[0]->GetActorLocation());
		if (!Known || Distance >= Near || Known->GetOccupant(0) || BCMissionWorld::IsWrecked(Car))
		{
			continue;
		}
		FBCVehicleRecord Record;
		Known->WriteRecord(Record);
		if (Record.Owner == TEXT("player") || Car == LastCar.Get() || (Owning && Car == Owning->HelpCar.Get()))
		{
			Near = Distance;
			Best = Car;
		}
	}
	return Best;
}

void ABCMissionRun::EnsureCar(const FBCStageDef& Stage)
{
	const bool bFar = Stage.At.IsSet() && !Stage.bOnFoot && BCMissionWorld::DistanceToPlayers(GetWorld(), Goal) > 45000.0
		&& (Stage.Type == EBCStageType::Goto || Stage.Type == EBCStageType::Escort || Stage.Type == EBCStageType::Rescue || Stage.Type == EBCStageType::Buy || Stage.Type == EBCStageType::Deliver);
	const bool bAnyCar = Stage.Type == EBCStageType::Enter && Stage.Vehicle == TEXT("any");
	const bool bDrive = bAnyCar || (Stage.bInVehicle && Stage.Type != EBCStageType::Interact && Stage.Type != EBCStageType::Chase && Stage.Type != EBCStageType::Follow);
	const bool bPursuit = Stage.Type == EBCStageType::Chase || Stage.Type == EBCStageType::Follow ? Stage.bInVehicle : false;
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	if (bTesting || !Vehicles || (!bFar && !bDrive && !bPursuit) || Stage.Objective.Contains(TEXT("any car")))
	{
		return;
	}
	for (int32 Index = StageIndex + 1; Def && Index < Def->Stages.Num(); ++Index)
	{
		const FBCStageDef& Next = Def->Stages[Index];
		if (Next.IsControl())
		{
			continue;
		}
		const bool bTakes = Next.Type == EBCStageType::Steal || (Next.Type == EBCStageType::Enter && Next.Vehicle == TEXT("any"));
		if (bTakes && !bDrive && !bPursuit)
		{
			// They are on their way to take one. A Ford at the kerb would spoil it.
			return;
		}
		break;
	}
	TArray<APawn*> People;
	GetPeople(People, true);
	if (People.IsEmpty() || People.ContainsByPredicate([](const APawn* Person) { return BCMissionWorld::VehicleOf(Person) != nullptr; }))
	{
		return;
	}
	const FVector Here = People[0]->GetActorLocation();
	constexpr double Near = 15000.0;
	// A car that was left somewhere to be changed into later stays where it is, and is no way back.
	const auto IsPutBy = [this](FName Key)
	{
		for (int32 Index = StageIndex + 1; Def && !Key.IsNone() && Index < Def->Stages.Num(); ++Index)
		{
			if (Def->Stages[Index].Type == EBCStageType::Enter && Def->Stages[Index].Vehicle == Key)
			{
				return true;
			}
		}
		return false;
	};
	for (const FBCMissionSlot& Slot : Slots)
	{
		if (IsPutBy(Slot.Key))
		{
			continue;
		}
		const bool bFree = Slot.Def && Slot.Def->Type == EBCSpawnType::Vehicle && Slot.Def->Driver.IsNone() && (Slot.State == FBCMissionSlot::EState::Live || Slot.State == FBCMissionSlot::EState::Waiting);
		if (bFree && FVector::Dist2D(Slot.Actor.IsValid() ? Slot.Actor->GetActorLocation() : Slot.Place, Here) < Near)
		{
			return;
		}
	}
	TArray<APawn*> Cars;
	Vehicles->GetVehicles(Cars);
	const auto IsTheirs = [](const IBCVehicleInterface& Known)
	{
		if (!Known.GetLastDriver().IsNone())
		{
			return true;
		}
		// The Fords at the curb of a new game are theirs as well, also before anybody has sat in one.
		FBCVehicleRecord Record;
		Known.WriteRecord(Record);
		return Record.Owner == TEXT("player");
	};
	for (const APawn* Car : Cars)
	{
		if (Slots.ContainsByPredicate([&IsPutBy, Car](const FBCMissionSlot& Slot) { return Slot.Actor.Get() == Car && IsPutBy(Slot.Key); }))
		{
			continue;
		}
		// Their own, left at the kerb.
		const IBCVehicleInterface* Known = Cast<IBCVehicleInterface>(Car);
		if (Known && IsTheirs(*Known) && !Known->GetOccupant(0) && !BCMissionWorld::IsWrecked(Car) && FVector::Dist2D(Car->GetActorLocation(), Here) < Near)
		{
			return;
		}
	}
	const auto IsFree = [](const AActor* Actor)
	{
		const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Actor);
		bool bFree = Car && !BCMissionWorld::IsWrecked(Actor);
		for (int32 Seat = 0; bFree && Seat < Car->GetNumSeats(); ++Seat)
		{
			bFree = Car->GetOccupant(Seat) == nullptr;
		}
		return bFree;
	};
	APawn* Help = Owning ? Owning->HelpCar.Get() : nullptr;
	if (IsFree(Help) && FVector::Dist2D(Help->GetActorLocation(), Here) < Near)
	{
		// The one from last time, which nobody has driven yet.
		return;
	}
	FVector Where = Here;
	float Yaw = 0.f;
	BCMissionWorld::Ground(GetWorld(), Where, EBCPlaceSlot::Road, Yaw, true);
	if (FVector::Dist2D(Where, Here) < 400.0)
	{
		Where += FRotator(0.0, Yaw, 0.0).Vector() * 700.0;
	}
	// Round the corner, not before their eyes. The mark on the map leads there.
	for (int32 Try = 0; Try < 16 && BCMissionWorld::IsSeen(GetWorld(), Where); ++Try)
	{
		FVector Hidden = Here + FRotator(0.0, 45.0 * Try, 0.0).Vector() * (Try < 8 ? 4000.0 : 8000.0);
		float Along = 0.f;
		if (BCMissionWorld::Ground(GetWorld(), Hidden, EBCPlaceSlot::Road, Along, true) && FVector::Dist2D(Hidden, Here) > 1500.0 && !BCMissionWorld::IsSeen(GetWorld(), Hidden))
		{
			Where = Hidden;
			Yaw = Along;
		}
	}
	const FTransform At(FRotator(0.0, Yaw, 0.0), Where + FVector(0.0, 0.0, 25.0));
	for (AActor* Old : { LastCar.Get(), static_cast<AActor*>(Help) })
	{
		if (IsFree(Old) && !BCMissionWorld::IsSeen(GetWorld(), Old->GetActorLocation()))
		{
			Old->SetActorTransform(At, false, nullptr, ETeleportType::ResetPhysics);
			return;
		}
	}
	FBCVehicleSpawn Spawn;
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	Spawn.Model = State ? BCCarYears::Fit(TEXT("ford_v8_sedan"), State->GetDateDay()) : FName(TEXT("ford_model_a"));
	Spawn.Transform = At;
	Spawn.bPersistent = false;
	APawn* Made = Vehicles->SpawnVehicle(Spawn);
	if (Owning)
	{
		Owning->HelpCar = Made;
	}
}

void ABCMissionRun::AllowTime(const FBCStageDef& Stage)
{
	if (TimerEnd <= 0.f || Stage.TimeLimit <= 0.f || Stage.Type == EBCStageType::Choice || Stage.Type == EBCStageType::Defend || Stage.Type == EBCStageType::Survive)
	{
		return;
	}
	TArray<FVector> Stops;
	if (Stage.Type == EBCStageType::Race)
	{
		Stops = Gates;
	}
	else if (Stage.Type == EBCStageType::Collect)
	{
		for (const FName Key : Stage.Keys)
		{
			TArray<FBCMissionSlot*> Found;
			FindSlots(Key, Found);
			for (const FBCMissionSlot* Slot : Found)
			{
				Stops.Add(Slot->Place);
			}
		}
	}
	else
	{
		if (const FBCMissionSlot* Slot = FindSlot(!Stage.Key.IsNone() ? Stage.Key : Stage.Vehicle))
		{
			Stops.Add(Slot->Actor.IsValid() ? Slot->Actor->GetActorLocation() : Slot->Place);
		}
		if (Stage.At.IsSet())
		{
			Stops.Add(Goal);
		}
	}
	const APawn* First = Stops.IsEmpty() ? nullptr : NearestPerson(Stops[0], nullptr, false);
	if (!First)
	{
		return;
	}
	FVector From = First->GetActorLocation();
	double Need = 8.0;
	while (!Stops.IsEmpty())
	{
		int32 Next = 0;
		for (int32 Index = 1; Stage.Type == EBCStageType::Collect && Index < Stops.Num(); ++Index)
		{
			Next = FVector::DistSquared2D(From, Stops[Index]) < FVector::DistSquared2D(From, Stops[Next]) ? Index : Next;
		}
		const double Gap = FVector::Dist2D(From, Stops[Next]);
		double Way = Gap * 1.25;
		TArray<FVector> Route;
		if (!Stage.bOnFoot && Gap > 9000.0 && BCMissionWorld::FindRoute(GetWorld(), From, Stops[Next], Route))
		{
			Way = FMath::Max(Gap, FVector::Dist2D(From, Route[0]) + FVector::Dist2D(Route.Last(), Stops[Next]));
			double Length = 0.0;
			for (int32 Index = 1; Index < Route.Num(); ++Index)
			{
				Length += FVector::Dist2D(Route[Index - 1], Route[Index]);
			}
			Way = FMath::Max(Way, Length);
		}
		Need += Way / (Stage.bOnFoot || Gap < 9000.0 ? 420.0 : 1700.0);
		From = Stops[Next];
		Stops.RemoveAt(Next);
	}
	if (Need > Stage.TimeLimit)
	{
		UE_LOG(LogBC, Display, TEXT("%s: %.0f s instead of %.0f, that is how far it is"), *MissionId.ToString(), Need, Stage.TimeLimit);
		SetTimer(static_cast<float>(Need));
	}
}

void ABCMissionRun::ParkSpareCars(const AActor* Car)
{
	const IBCVehicleInterface* First = Cast<IBCVehicleInterface>(Car);
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	if (bSpareCars || !First || !Vehicles)
	{
		return;
	}
	bSpareCars = true;
	TArray<APawn*> People;
	GetPeople(People, false);
	int32 Riders = People.Num();
	for (const FBCMissionSlot& Slot : Slots)
	{
		Riders += Slot.Order == FBCMissionSlot::EOrder::Tail && !Slot.bPlayed ? 1 : 0;
	}
	const FVector Back = -Car->GetActorForwardVector().GetSafeNormal2D();
	int32 Seats = First->GetNumSeats();
	for (int32 Number = 1; Seats < Riders && Number <= 3; ++Number)
	{
		FVector Where = Car->GetActorLocation() + Back * (850.0 * Number);
		float Yaw = static_cast<float>(Car->GetActorRotation().Yaw);
		float Along = Yaw;
		BCMissionWorld::Ground(GetWorld(), Where, EBCPlaceSlot::Road, Along, false);
		FBCVehicleSpawn Spawn;
		Spawn.Model = TEXT("ford_model_a");
		Spawn.Transform = FTransform(FRotator(0.0, Yaw, 0.0), Where + FVector(0.0, 0.0, 20.0));
		Spawn.bPersistent = false;
		const APawn* Extra = Vehicles->SpawnVehicle(Spawn);
		const IBCVehicleInterface* Second = Cast<IBCVehicleInterface>(Extra);
		if (!Second)
		{
			return;
		}
		Seats += Second->GetNumSeats();
	}
}

FVector ABCMissionRun::GroundOf(const FBCPlaceDef& Place) const
{
	EBCPlaceSlot Slot = EBCPlaceSlot::Open;
	FVector Where = PlaceOf(Place, &Slot);
	if (Place.Kind != FBCPlaceDef::EKind::Actor)
	{
		float Yaw = 0.f;
		BCMissionWorld::Ground(GetWorld(), Where, Slot, Yaw, false);
	}
	return Where;
}

bool ABCMissionRun::Owns(const AActor* Actor) const
{
	return Actor && (Slots.ContainsByPredicate([Actor](const FBCMissionSlot& Slot) { return Slot.Actor == Actor && !Slot.bPlayed; }) || StandIns.Contains(Actor));
}

// ---------------------------------------------------------------- making them

void ABCMissionRun::TickSlots(float DeltaSeconds)
{
	const double Now = GetWorld()->GetTimeSeconds();
	const double WakeDistance = UBCMissionSettings::Get().WakeDistance * 100.0;
	int32 Wakes = WakesPerTick;
	// By index: waking somebody can add nobody, but orders may look slots up again.
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		FBCMissionSlot& Slot = Slots[Index];
		if (Slot.bPlayed)
		{
			const FName Who = Slot.Def ? Slot.Def->What : Slot.Key;
			if (AActor* Person = FindCast(Who))
			{
				Slot.Actor = Person;
			}
			else
			{
				// Whoever played them has left: from here on the computer does.
				Slot.bPlayed = false;
				Slot.Actor.Reset();
				Slot.State = FBCMissionSlot::EState::Waiting;
				Slot.bExact = false;
				if (const APawn* Friend = NearestPerson(Slot.Place, nullptr, false))
				{
					Slot.Place = Friend->GetActorLocation() - Friend->GetActorForwardVector() * 300.0 - FVector(0.0, 0.0, Hip);
				}
			}
			continue;
		}
		if (Slot.State == FBCMissionSlot::EState::Waiting)
		{
			if (Wakes > 0 && Now >= Slot.NextThink && BCMissionWorld::DistanceToPlayers(GetWorld(), Slot.Place) < WakeDistance)
			{
				// Somebody looks where the job's people come, also through a window: they wait until nobody does, ten seconds at most, fifteen with a friend. A new step does not begin the time again.
				const double Longest = Members.Num() > 1 ? 15.0 : 10.0;
				const bool bWaited = Now - StageSince >= Longest || (Slot.SeenSince >= 0.0 && Now - Slot.SeenSince >= Longest);
				if (!bTesting && !bWaited && Slot.Resident.IsNone() && !Slot.bExact && Slot.Def && Slot.Def->Type == EBCSpawnType::Person && BCTestMap::IsTownGame(GetWorld())
					&& !IsNeededNow(Slot) && BCMissionWorld::IsSeen(GetWorld(), Slot.Place))
				{
					Slot.SeenSince = Slot.SeenSince < 0.0 ? Now : Slot.SeenSince;
					Slot.NextThink = Now + 0.5;
					continue;
				}
				--Wakes;
				if (!Wake(Slot))
				{
					Slot.NextThink = Now + 0.5;
				}
			}
			continue;
		}
		if (Slot.State != FBCMissionSlot::EState::Live)
		{
			continue;
		}
		const AActor* Actor = Slot.Actor.Get();
		const bool bPerson = !Slot.Def || Slot.Def->Type == EBCSpawnType::Person;
		const ABCMissionProp* Prop = Cast<ABCMissionProp>(Actor);
		if (!Actor || (bPerson && BCMissionWorld::IsDead(Actor)) || (Slot.Def && Slot.Def->Type == EBCSpawnType::Vehicle && BCMissionWorld::IsWrecked(Actor)) || (Prop && Prop->IsBroken()))
		{
			if (bPerson && !Actor)
			{
				// Not killed: taken off the map by something else. Whoever the story needs comes back where they last were.
				const bool bBack = Slot.Def && Slot.Def->bEssential && !Slot.bHostile;
				UE_LOG(LogBC, Warning, TEXT("%s: %s vanished without having died%s"), *MissionId.ToString(), *Slot.Key.ToString(), bBack ? TEXT(" and comes back") : TEXT(""));
				if (bBack)
				{
					Slot.State = FBCMissionSlot::EState::Waiting;
					Slot.bExact = false;
					Slot.NextThink = Now + 3.0;
					continue;
				}
			}
			Slot.State = FBCMissionSlot::EState::Lost;
			continue;
		}
		Slot.Place = Actor->GetActorLocation() - FVector(0.0, 0.0, bPerson ? Hip : 0.0);
		if (Slot.Order != FBCMissionSlot::EOrder::None && Now >= Slot.NextThink)
		{
			TickOrder(Slot, Now);
		}
	}
}

bool ABCMissionRun::IsNeededNow(const FBCMissionSlot& Slot) const
{
	// The scene, the talk or the task of this step is about them: without them nothing goes on.
	const FBCStageDef* Stage = GetStage();
	if (Stage && (Stage->Type == EBCStageType::Cutscene || Stage->With == Slot.Key || Stage->Key == Slot.Key))
	{
		return true;
	}
	// Somebody is about to go in there. Better they come now than by the door, behind the player.
	return Slot.Def && Slot.Def->At.Slot == EBCPlaceSlot::Inside && BCMissionWorld::DistanceToPlayers(GetWorld(), Slot.Place) < 2000.0;
}

bool ABCMissionRun::Wake(FBCMissionSlot& Slot)
{
	const double Now = GetWorld()->GetTimeSeconds();
	FVector Where = Slot.Place;
	float Yaw = Slot.Yaw;
	const bool bRoadYaw = Slot.Def && !Slot.Def->bHasYaw;
	const bool bSolid = Slot.bExact ? BCMissionWorld::HasFloor(GetWorld(), Where)
		: BCMissionWorld::Ground(GetWorld(), Where, Slot.Surface, Yaw, bRoadYaw);
	if (!bSolid)
	{
		// The map streams in around players; a hole in it must not stop the mission for good.
		if (Slot.NearSince < 0.0)
		{
			Slot.NearSince = Now;
		}
		if (Now - Slot.NearSince < 10.0)
		{
			return false;
		}
		if (const APawn* Person = NearestPerson(Where, nullptr, false))
		{
			if (Slot.Surface == EBCPlaceSlot::Open)
			{
				Where.Z = FMath::Max(Where.Z, Person->GetActorLocation().Z - Hip);
			}
		}
	}

	const EBCSpawnType Type = Slot.Def ? Slot.Def->Type : EBCSpawnType::Person;
	AActor* Made = nullptr;
	// Nobody appears out of the air in a room where players stand: they come in by the door.
	FVector WalkTo = FVector::ZeroVector;
	if (Type == EBCSpawnType::Person && !Slot.bExact && StageSince > 0.0 && Slot.Def && Slot.Def->At.Slot == EBCPlaceSlot::Inside)
	{
		const UBCBuildingService* Buildings = UBCBuildingService::Get(this);
		const FBCBuildingInfo* House = Buildings ? Buildings->GetBuildingAt(Where + FVector(0.0, 0.0, 20.0)) : nullptr;
		const APawn* Watcher = House ? NearestPerson(Where, nullptr, false) : nullptr;
		if (Watcher && Buildings->GetBuildingAt(Watcher->GetActorLocation()) == House)
		{
			FVector Doorstep = House->Entrance.GetLocation();
			if (BCMissionWorld::HasFloor(GetWorld(), Doorstep))
			{
				WalkTo = Where;
				Where = Doorstep;
				Yaw = static_cast<float>(House->Entrance.Rotator().Yaw);
			}
		}
	}
	if (Type == EBCSpawnType::Person)
	{
		Made = WakePerson(Slot, FTransform(FRotator(0.0, Yaw, 0.0), BCMissionWorld::FreeSpot(GetWorld(), Where, nullptr)));
	}
	else if (Type == EBCSpawnType::Vehicle)
	{
		Made = WakeVehicle(Slot, FTransform(FRotator(0.0, Yaw, 0.0), Where));
	}
	else
	{
		Made = WakeThing(Slot, FTransform(FRotator(0.0, Yaw, 0.0), Where));
	}
	if (!Made)
	{
		Slot.NextThink = Now + 3.0;
		return false;
	}
	Slot.Actor = Made;
	Slot.State = FBCMissionSlot::EState::Live;
	Slot.NextThink = Now;
	ApplyBehavior(Slot);
	if (!WalkTo.IsZero())
	{
		Slot.Order = FBCMissionSlot::EOrder::Path;
		Slot.Pace = 1.4f;
		Slot.bWaitForUs = false;
		Slot.bArrived = false;
		Slot.RouteStep = 0;
		Slot.Route = { WalkTo };
	}
	NextMarkerRefresh = 0.0;
	return true;
}

void ABCMissionRun::FillPerson(const FBCMissionSlot& Slot, FBCAISpawn& Out) const
{
	Out.Id = Slot.Resident.IsNone() ? Slot.Key : Slot.Resident;
	Out.Seed = static_cast<int32>(HashCombine(GetTypeHash(MissionId.ToString()), GetTypeHash(Slot.Key.ToString())) & 0x7fffffff) | 1;
	Out.bPersistent = true;
	if (!Slot.Def)
	{
		// A companion from the gang.
		Out.Look = Slot.Key;
		Out.Id = Slot.Key;
		Out.Name = SpeakerName(Slot.Key);
		Out.Role = EBCAIRole::Companion;
		Out.Faction = EBCAIFaction::Gang;
		Out.Weapon = TEXT("revolver");
		Out.Health = 150.f;
		Out.Leader = NearestPerson(Slot.Place, nullptr, false);
		Out.bEssential = true;
		return;
	}

	const FBCSpawnDef& Spawn = *Slot.Def;
	Out.Look = Spawn.bFemale && Spawn.What == TEXT("man_town") ? FName(TEXT("woman_town")) : Spawn.What;
	Out.Name = Spawn.Name;
	Out.Faction = FactionOf(Spawn);
	Out.Weapon = Spawn.Weapon == TEXT("fists") ? NAME_None : Spawn.Weapon;
	Out.bEssential = Spawn.bEssential;
	const bool bLaw = Out.Faction == EBCAIFaction::Police || Out.Faction == EBCAIFaction::Ranger;
	Out.Health = Spawn.Health > 0.f ? Spawn.Health : (bLaw || IsLawPreset(Spawn.What) ? 110.f : 100.f);
	if (Out.Faction == EBCAIFaction::Gang)
	{
		Out.Id = IsGangPreset(Spawn.What) ? Spawn.What : Slot.Key;
		// Somebody who only stands or sits there must not trot after the player.
		const bool bActive = Spawn.Behavior == TEXT("follow") || Slot.bHostile;
		Out.Role = bActive ? EBCAIRole::Companion : EBCAIRole::Civilian;
		Out.Leader = bActive ? NearestPerson(Slot.Place, nullptr, false) : nullptr;
	}
	else if (bLaw)
	{
		Out.Role = EBCAIRole::Police;
	}
	else if (Out.Faction == EBCAIFaction::Guard)
	{
		Out.Role = EBCAIRole::Guard;
	}
	else if (Out.Faction == EBCAIFaction::Criminal || Slot.bHostile)
	{
		Out.Role = EBCAIRole::Gunman;
		if (Out.Faction == EBCAIFaction::Criminal && BCTestMap::IsTownGame(GetWorld()))
		{
			// Rented for a day and no marksmen: the first people a new player has a gunfight with. A deputy has 0.38.
			Out.Skill = 0.2f;
		}
	}
	else
	{
		Out.Role = Spawn.Role == TEXT("manager") || Spawn.Behavior == TEXT("work") ? EBCAIRole::Clerk : EBCAIRole::Civilian;
	}
	Out.HomeRadius = Spawn.Behavior == TEXT("wander") ? 1200.f : 0.f;
	if (Slot.bHostile)
	{
		Out.Enemy = NearestPerson(Slot.Place);
		Out.Bravery = 0.85f;
	}
}

AActor* ABCMissionRun::WakePerson(FBCMissionSlot& Slot, const FTransform& Where)
{
	APawn* Person = nullptr;
	if (!Slot.Resident.IsNone())
	{
		if (IBCLifeInterface* Life = IBCLifeInterface::Get(this))
		{
			if (Life->IsResident(Slot.Resident))
			{
				Person = Life->BorrowResident(Slot.Resident, FName(*FString::Printf(TEXT("mission_%d"), Serial)), Where);
				if (Person && FVector::Dist2D(Person->GetActorLocation(), Where.GetLocation()) > 400.0)
				{
					IBCAIPerson* Mind = Cast<IBCAIPerson>(Person);
					if (Mind && BCMissionWorld::IsSeen(GetWorld(), Person->GetActorLocation()) && FVector::Dist2D(Person->GetActorLocation(), Where.GetLocation()) < 6000.0)
					{
						// People do not jump about in plain sight: they walk over.
						Mind->CommandMove(Where.GetLocation(), false, TFunction<void(bool)>());
					}
					else
					{
						Person->TeleportTo(Where.GetLocation() + FVector(0.0, 0.0, Hip), Where.Rotator());
					}
				}
			}
		}
	}
	if (!Person)
	{
		// Unknown to the residents module, dead, or lent to somebody else: a look-alike keeps the story going.
		Slot.Resident = NAME_None;
		IBCAIService* AI = IBCAIService::Get(this);
		if (!AI)
		{
			return nullptr;
		}
		FBCAISpawn Spawn;
		FillPerson(Slot, Spawn);
		Spawn.Transform = Where;
		const FName Known = Slot.Def ? Slot.Def->Resident : NAME_None;
		const IBCLifeInterface* Town = IBCLifeInterface::Get(this);
		const IBCRippleInterface* Ripples = IBCRippleInterface::Get(this);
		FBCStandIn Next;
		if (Town && Ripples && !Known.IsNone() && Town->IsResidentDead(Known) && Ripples->GetStandIn(Known, Next) && Next.bHere)
		{
			Spawn.Look = Next.bFemale ? FName(TEXT("woman_town")) : FName(TEXT("man_town"));
			Spawn.Name = Next.Name;
			Spawn.Seed = Next.Seed;
		}
		Person = Owning ? Owning->TakeGiver(MissionId, Spawn) : nullptr;
		Person = Person ? Person : AI->SpawnNPC(Spawn);
	}
	if (Person && Slot.Def && !Slot.Def->Outfit.IsNone())
	{
		if (IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person))
		{
			Body->SetOutfit(Slot.Def->Outfit);
		}
	}
	return Person;
}

AActor* ABCMissionRun::WakeVehicle(FBCMissionSlot& Slot, const FTransform& Where)
{
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	if (!Vehicles)
	{
		return nullptr;
	}
	if (Slot.bHasRecord)
	{
		FBCVehicleRecord Record = Slot.Record;
		Record.Transform = FTransform(Record.Transform.GetRotation(), Where.GetLocation() + FVector(0.0, 0.0, 25.0));
		return Vehicles->RestoreVehicle(Record);
	}
	const FBCSpawnDef& Data = *Slot.Def;
	FBCVehicleSpawn Spawn;
	Spawn.Model = Data.What;
	Spawn.Transform = FTransform(Where.GetRotation(), Where.GetLocation() + FVector(0.0, 0.0, 25.0));
	Spawn.Paint = Data.bHasColor ? Data.Color : FColor(0, 0, 0, 0);
	Spawn.Seed = static_cast<int32>(GetTypeHash(Slot.Key.ToString()) & 0x7fffffff);
	Spawn.bLocked = Data.bLocked;
	Spawn.bKeys = !Data.bLocked;
	Spawn.Fuel = 0.85f;
	Spawn.bPersistent = true;
	const bool bPolice = Data.What.ToString().Contains(TEXT("police"));
	const bool bStolen = Def->Stages.ContainsByPredicate([&Slot](const FBCStageDef& Stage) { return Stage.Type == EBCStageType::Steal && Stage.Vehicle == Slot.Key; });
	Spawn.Owner = bPolice ? FName(TEXT("police")) : (bStolen ? FName(TEXT("civilian")) : NAME_None);
	return Vehicles->SpawnVehicle(Spawn);
}

AActor* ABCMissionRun::WakeThing(FBCMissionSlot& Slot, const FTransform& Where)
{
	const FBCSpawnDef& Data = *Slot.Def;
	ABCMissionProp* Prop = GetWorld()->SpawnActorDeferred<ABCMissionProp>(ABCMissionProp::StaticClass(), Where, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Prop)
	{
		const bool bPickup = Data.Type == EBCSpawnType::Pickup;
		Prop->Setup(this, bPickup ? EBCMissionPropKind::Pickup : EBCMissionPropKind::Thing, Data.What, Data.Name.IsEmpty() ? BCMissionWorld::NiceName(Data.What) : Data.Name, 0.f, 230.f);
		Prop->FinishSpawning(Where);
	}
	return Prop;
}

void ABCMissionRun::ApplyBehavior(FBCMissionSlot& Slot)
{
	IBCAIPerson* Mind = Cast<IBCAIPerson>(Slot.Actor.Get());
	if (!Mind || Slot.bPlayed)
	{
		return;
	}
	const FName Behavior = Slot.Def ? Slot.Def->Behavior : FName(TEXT("follow"));
	APawn* Person = NearestPerson(Slot.Place);
	if (Behavior == TEXT("hostile"))
	{
		Mind->ReleaseCommand();
		if (Person)
		{
			Mind->SetEnemy(Person);
		}
	}
	else if (Behavior == TEXT("follow"))
	{
		OrderTail(Slot, Person);
	}
	else if (Behavior == TEXT("sit"))
	{
		Mind->CommandBehavior(EBCAIBehavior::Sit, nullptr);
	}
	else if (Behavior == TEXT("work"))
	{
		Mind->CommandBehavior(EBCAIBehavior::Work, nullptr);
	}
	else if (Behavior == TEXT("cower"))
	{
		Mind->CommandBehavior(EBCAIBehavior::Cower, nullptr);
	}
	else if (Behavior == TEXT("surrender"))
	{
		Mind->CommandBehavior(EBCAIBehavior::Surrender, nullptr);
	}
	else if (Behavior == TEXT("flee"))
	{
		Mind->CommandBehavior(EBCAIBehavior::Flee, Person);
	}
	else if (Behavior == TEXT("scripted"))
	{
		Mind->CommandBehavior(EBCAIBehavior::Idle, nullptr);
	}
	else if (Slot.Order == FBCMissionSlot::EOrder::None && !BCMissionWorld::VehicleOf(Slot.Actor.Get()))
	{
		// idle, guard, wander: the person's own mind does these well, and still reacts to a shot.
		Mind->ReleaseCommand();
	}
}

void ABCMissionRun::SeatRiders()
{
	for (int32 Index = 0; Index < Slots.Num(); ++Index)
	{
		FBCMissionSlot& Slot = Slots[Index];
		if (Slot.State != FBCMissionSlot::EState::Live || Slot.bPlayed)
		{
			continue;
		}
		if (Slot.Def && Slot.Def->Type == EBCSpawnType::Vehicle && !Slot.Def->Driver.IsNone() && !Slot.bDriverIn)
		{
			const FBCMissionSlot* Driver = FindSlot(Slot.Def->Driver);
			APawn* Car = Cast<APawn>(Slot.Actor.Get());
			IBCAIPerson* Mind = Driver && Driver->State == FBCMissionSlot::EState::Live && !Driver->bPlayed ? Cast<IBCAIPerson>(Driver->Actor.Get()) : nullptr;
			if (Mind && Car)
			{
				Mind->SetVehicle(Car, 0);
				Slot.bDriverIn = true;
				UBCVehicleServiceBase* Vehicles = Driver->bHostile ? UBCVehicleServiceBase::Get(this) : nullptr;
				if (APawn* Near = Vehicles ? NearestPerson(Slot.Place) : nullptr)
				{
					// He has come for somebody, and does not wait at the wheel for them.
					APawn* Quarry = BCMissionWorld::VehicleOf(Near);
					Vehicles->Chase(Car, Quarry ? Quarry : Near, 1900.f);
				}
			}
		}
		if (!Slot.RideKey.IsNone())
		{
			const FBCMissionSlot* Car = FindSlot(Slot.RideKey);
			IBCAIPerson* Mind = Cast<IBCAIPerson>(Slot.Actor.Get());
			APawn* Vehicle = Car && Car->State == FBCMissionSlot::EState::Live ? Cast<APawn>(Car->Actor.Get()) : nullptr;
			if (Mind && Vehicle)
			{
				Mind->SetVehicle(Vehicle, FMath::Max(0, Slot.RideSeat));
				Slot.RideKey = NAME_None;
			}
			else if (!Car)
			{
				Slot.RideKey = NAME_None;
			}
		}
	}

	for (int32 Index = SeatWishes.Num() - 1; Index >= 0; --Index)
	{
		const FSeatWish& Wish = SeatWishes[Index];
		APawn* Person = Wish.Person.Get();
		if (IBCVehicleInterface* Own = Cast<IBCVehicleInterface>(Wish.Car.Get()))
		{
			if (Person)
			{
				Own->TryEnter(Person, Wish.Seat);
			}
			SeatWishes.RemoveAt(Index);
			continue;
		}
		const FBCMissionSlot* Car = FindSlot(Wish.CarKey);
		if (!Car || !Person || Car->State == FBCMissionSlot::EState::Lost)
		{
			SeatWishes.RemoveAt(Index);
			continue;
		}
		if (Car->State == FBCMissionSlot::EState::Live)
		{
			if (IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Car->Actor.Get()))
			{
				Vehicle->TryEnter(Person, Wish.Seat);
			}
			SeatWishes.RemoveAt(Index);
		}
	}
}

// ---------------------------------------------------------------- orders

void ABCMissionRun::OrderTail(FBCMissionSlot& Slot, AActor* Whom)
{
	Slot.Order = FBCMissionSlot::EOrder::Tail;
	Slot.Leader = Whom;
	Slot.bArrived = false;
	Slot.NextThink = 0.0;
}

void ABCMissionRun::OrderHold(FBCMissionSlot& Slot)
{
	Slot.Order = FBCMissionSlot::EOrder::None;
	Slot.Route.Reset();
	Slot.BestGap = -1.0;
	APawn* Car = Cast<APawn>(Slot.Actor.Get());
	if (Car && Cast<IBCVehicleInterface>(Car))
	{
		if (UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this))
		{
			Vehicles->StopDriving(Car);
		}
		return;
	}
	if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Slot.Actor.Get()))
	{
		Mind->CommandBehavior(EBCAIBehavior::Idle, nullptr);
	}
}

void ABCMissionRun::OrderPath(FBCMissionSlot& Slot, const TArray<FBCPlaceDef>& Path, float Pace, bool bWaitForUs)
{
	Slot.Order = FBCMissionSlot::EOrder::Path;
	Slot.Pace = Pace;
	Slot.bWaitForUs = bWaitForUs;
	Slot.bArrived = false;
	Slot.RouteStep = 0;
	Slot.Route.Reset();
	Slot.BestGap = -1.0;
	Slot.NextThink = 0.0;
	const bool bCar = Slot.Def && Slot.Def->Type == EBCSpawnType::Vehicle;
	FVector From = Slot.Place;
	for (const FBCPlaceDef& Place : Path)
	{
		const FVector To = GroundOf(Place);
		TArray<FVector> Leg;
		if (bCar && BCMissionWorld::FindRoute(GetWorld(), From, To, Leg))
		{
			Slot.Route.Append(Leg);
		}
		else
		{
			Slot.Route.Add(To);
		}
		From = To;
	}
}

void ABCMissionRun::TickOrder(FBCMissionSlot& Slot, double Now)
{
	AActor* Actor = Slot.Actor.Get();
	APawn* Pawn = Cast<APawn>(Actor);
	UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this);
	Slot.NextThink = Now + 0.6;

	// ---- cars on a path
	if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Actor))
	{
		if (Slot.Order != FBCMissionSlot::EOrder::Path || Slot.Route.IsEmpty() || !Vehicles)
		{
			return;
		}
		if (!Car->GetOccupant(0))
		{
			return;
		}
		if (FVector::Dist2D(Actor->GetActorLocation(), Slot.Route.Last()) < 1300.0)
		{
			if (!Slot.bArrived)
			{
				Slot.bArrived = true;
				Vehicles->StopDriving(Pawn);
			}
			return;
		}
		// Step counts the times it was told: again when it has come to a stop on the way.
		const bool bStuck = BCMissionWorld::SpeedOf(Actor) < 80.f;
		if (Slot.RouteStep == 0 || (bStuck && Now - Slot.NearSince > 9.0))
		{
			++Slot.RouteStep;
			Slot.NearSince = Now;
			int32 Closest = 0;
			for (int32 Index = 1; Index < Slot.Route.Num(); ++Index)
			{
				if (FVector::DistSquared2D(Slot.Route[Index], Actor->GetActorLocation()) < FVector::DistSquared2D(Slot.Route[Closest], Actor->GetActorLocation()))
				{
					Closest = Index;
				}
			}
			TArray<FVector> Rest(Slot.Route.GetData() + Closest, Slot.Route.Num() - Closest);
			Vehicles->DriveAlong(Pawn, Rest, Slot.Pace * 100.f, Slot.Pace > 15.f, false);
		}
		return;
	}

	IBCAIPerson* Mind = Cast<IBCAIPerson>(Actor);
	if (!Mind || !BCMissionWorld::IsAble(Actor))
	{
		return;
	}
	APawn* MyCar = BCMissionWorld::VehicleOf(Actor);

	// ---- people on a path
	if (Slot.Order == FBCMissionSlot::EOrder::Path)
	{
		if (Slot.bArrived || Slot.Route.IsEmpty())
		{
			return;
		}
		if (MyCar)
		{
			Mind->SetVehicle(nullptr, INDEX_NONE);
			return;
		}
		const double Gap = FVector::Dist2D(Actor->GetActorLocation(), Slot.Route[Slot.RouteStep]);
		if (Slot.BestGap < 0.0 || Gap < Slot.BestGap - 25.0 || Gap > Slot.BestGap + 600.0)
		{
			Slot.BestGap = Gap;
			Slot.BestSince = Now;
		}
		else if (Now - Slot.BestSince > 8.0 && Gap >= 190.0 && !Slot.bWaitForUs)
		{
			// A door, a counter or a missing path. Nobody looking: they are there. Otherwise they stay, and the task does not wait for them.
			UE_LOG(LogBC, Warning, TEXT("%s: %s does not get any nearer to where they should walk (%.0f cm left)"), *MissionId.ToString(), *Slot.Key.ToString(), Gap);
			const FVector There = Slot.Route.Last();
			if (!BCMissionWorld::IsSeen(GetWorld(), Actor->GetActorLocation()) && !BCMissionWorld::IsSeen(GetWorld(), There))
			{
				Actor->SetActorLocation(BCMissionWorld::FreeSpot(GetWorld(), There, Actor) + FVector(0.0, 0.0, 92.0), false, nullptr, ETeleportType::TeleportPhysics);
			}
			Slot.RouteStep = Slot.Route.Num() - 1;
			Slot.bArrived = true;
			Mind->CommandBehavior(EBCAIBehavior::Idle, nullptr);
			return;
		}
		if (Gap < 190.0)
		{
			Slot.BestGap = -1.0;
			if (++Slot.RouteStep >= Slot.Route.Num())
			{
				Slot.RouteStep = Slot.Route.Num() - 1;
				Slot.bArrived = true;
				Mind->CommandBehavior(EBCAIBehavior::Idle, nullptr);
				return;
			}
		}
		if (Slot.bWaitForUs)
		{
			double Distance = 0.0;
			APawn* Near = NearestPerson(Actor->GetActorLocation(), &Distance);
			const double Limit = FMath::Max(700.0, Def->Stages.IsValidIndex(StageIndex) ? Def->Stages[StageIndex].MaxDistance * 60.0 : 700.0);
			if (Distance > Limit)
			{
				Mind->CommandBehavior(EBCAIBehavior::Idle, Near);
				return;
			}
		}
		Mind->CommandMove(Slot.Route[Slot.RouteStep], Slot.Pace > 2.f, TFunction<void(bool)>());
		return;
	}

	// ---- staying with somebody
	if (Slot.Order != FBCMissionSlot::EOrder::Tail)
	{
		return;
	}
	AActor* Friend = Slot.Leader.Get();
	if (!Friend || !BCMissionWorld::IsAble(Friend))
	{
		Friend = NearestPerson(Actor->GetActorLocation());
		Slot.Leader = Friend;
	}
	if (!Friend)
	{
		return;
	}
	APawn* FriendCar = BCMissionWorld::VehicleOf(Friend);
	if (FriendCar)
	{
		if (MyCar == FriendCar)
		{
			return;
		}
		if (MyCar)
		{
			Mind->SetVehicle(nullptr, INDEX_NONE);
			return;
		}
		const double Distance = FVector::Dist2D(FriendCar->GetActorLocation(), Actor->GetActorLocation());
		const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(FriendCar);
		int32 Seat = INDEX_NONE;
		for (int32 Index = 1; Car && Index < Car->GetNumSeats(); ++Index)
		{
			if (Car->GetSeatPhase(Index) == EBCSeatPhase::Free && !Car->GetOccupant(Index))
			{
				Seat = Index;
				break;
			}
		}
		if (Seat != INDEX_NONE && Distance < 420.0 && BCMissionWorld::SpeedOf(FriendCar) < 250.f)
		{
			Mind->SetVehicle(FriendCar, Seat);
		}
		else if (Distance > 350.0)
		{
			Mind->CommandMove(Car && Seat != INDEX_NONE ? Car->GetDoorTransform(Seat).GetLocation() : FriendCar->GetActorLocation(), true, TFunction<void(bool)>());
		}
		return;
	}
	if (MyCar)
	{
		if (BCMissionWorld::SpeedOf(MyCar) < 150.f)
		{
			Mind->SetVehicle(nullptr, INDEX_NONE);
		}
		return;
	}
	const FVector Gap = Friend->GetActorLocation() - Actor->GetActorLocation();
	const double Distance = Gap.Size();
	if (Distance > 6000.0 && !BCMissionWorld::IsSeen(GetWorld(), Actor->GetActorLocation()))
	{
		// Left behind for good reasons or bad: catches up where nobody looks.
		const FVector Behind = Friend->GetActorLocation() - Friend->GetActorForwardVector() * 900.0 - FVector(0.0, 0.0, Hip);
		if (!BCMissionWorld::IsSeen(GetWorld(), Behind))
		{
			Actor->TeleportTo(BCMissionWorld::FreeSpot(GetWorld(), Behind, Actor) + FVector(0.0, 0.0, Hip), Gap.Rotation());
			return;
		}
	}
	if (Distance > 330.0)
	{
		Mind->CommandMove(Friend->GetActorLocation() - Gap.GetSafeNormal2D() * 190.0 - FVector(0.0, 0.0, Hip), Distance > 750.0, TFunction<void(bool)>());
	}
}

// ---------------------------------------------------------------- letting go

void ABCMissionRun::Dismiss(FBCMissionSlot& Slot, bool bNow)
{
	AActor* Actor = Slot.Actor.Get();
	Slot.Actor.Reset();
	Slot.Order = FBCMissionSlot::EOrder::None;
	if (Slot.bPlayed)
	{
		return;
	}
	if (!Slot.Resident.IsNone())
	{
		if (IBCLifeInterface* Life = IBCLifeInterface::Get(this))
		{
			if (Actor)
			{
				if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Actor))
				{
					Mind->SetVehicle(nullptr, INDEX_NONE);
					Mind->ReleaseCommand();
				}
				Life->ReturnResident(Slot.Resident, FName(*FString::Printf(TEXT("mission_%d"), Serial)));
			}
			return;
		}
	}
	if (!Actor)
	{
		return;
	}
	if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Actor))
	{
		Mind->ReleaseCommand();
		if (bNow)
		{
			Mind->SetVehicle(nullptr, INDEX_NONE);
		}
	}
	if (IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Actor))
	{
		if (UBCVehicleServiceBase* Vehicles = UBCVehicleServiceBase::Get(this))
		{
			Vehicles->StopDriving(Cast<APawn>(Actor));
		}
		for (int32 Seat = 0; bNow && Seat < Car->GetNumSeats(); ++Seat)
		{
			APawn* Rider = Car->GetOccupant(Seat);
			if (!Rider)
			{
				continue;
			}
			if (IBCAIPerson* Mind = Cast<IBCAIPerson>(Rider))
			{
				Mind->SetVehicle(nullptr, INDEX_NONE);
			}
			else
			{
				Car->TryExit(Rider, true);
			}
		}
	}
	if (bNow)
	{
		Actor->Destroy();
	}
	else if (Owning)
	{
		Owning->AddLeftover(Actor);
	}
}

void ABCMissionRun::ReleaseEverything(bool bNow)
{
	ClearUses();
	OpenFriends(INDEX_NONE);
	RemoveStandIns();
	SeatWishes.Reset();
	// People first, so that nobody is dragged along by a car that disappears.
	for (FBCMissionSlot& Slot : Slots)
	{
		if (!Slot.Def || Slot.Def->Type == EBCSpawnType::Person)
		{
			Dismiss(Slot, bNow);
		}
	}
	for (FBCMissionSlot& Slot : Slots)
	{
		Dismiss(Slot, bNow);
	}
	Slots.Reset();
}
