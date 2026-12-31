// Places look after what happened to them: boards, guards, prices, wreaths, ruins.

#include "BCDataSubsystem.h"
#include "BCLifeData.h"
#include "BCLifeSettings.h"
#include "BCLifeStateComponent.h"
#include "BCLifeSubsystem.h"
#include "BCTestMap.h"
#include "BCWord.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCInteractionInterface.h"

namespace
{
	constexpr float TenDays = 240.f;

	int32 RecentRobberies(const FBCPlaceRecord& Record, float Time)
	{
		int32 Count = 0;
		for (const float When : Record.Robbed)
		{
			Count += Time - When < TenDays ? 1 : 0;
		}
		return Count;
	}
}

float UBCLifeSubsystem::ShutUntilAfter(float Hours) const
{
	const float Time = Now();
	const float Midnight = 24.f * FMath::FloorToFloat(Time / 24.f);
	const float Morning = Midnight + (Time - Midnight < 6.f ? 6.f : 30.f);
	return BCTestMap::IsTownGame(GetWorld()) ? FMath::Min(Time + Hours, Morning) : Time + Hours;
}

void UBCLifeSubsystem::Robbed(FName Place, bool bViolent)
{
	const UBCDataSubsystem* Files = UBCDataSubsystem::Get(this);
	const FBCLocation* Location = Files ? Files->FindLocation(Place) : nullptr;
	if (Place.IsNone() || (Location && Location->Radius > 0.f))
	{
		return;
	}
	const UBCLifeSettings& Settings = UBCLifeSettings::Get();
	const float Time = Now();
	FBCPlaceRecord& Record = Places.FindOrAdd(Place);
	if (Record.Robbed.Num() > 0 && Time - Record.Robbed.Last() < 1.5f)
	{
		// The same robbery: another drawer.
		return;
	}
	Record.Robbed.RemoveAll([Time](float When) { return Time - When >= TenDays; });
	Record.Robbed.Add(Time);
	const int32 Times = Record.Robbed.Num();
	Record.ShutUntil = FMath::Max(Record.ShutUntil, ShutUntilAfter(Settings.ShutAfterRobbery * (bViolent ? 2.f : 1.f)));
	if (BCTestMap::IsTownGame(GetWorld()))
	{
		// There are only a few stores. None is boarded up or ruined for good.
		return;
	}
	if (bViolent || Times > 1)
	{
		Record.BoardedUntil = FMath::Max(Record.BoardedUntil, Time + Settings.BoardedHours);
	}
	// The poorest cannot pay a guard: they buy a second lock and pray.
	Record.GuardedUntil = FMath::Max(Record.GuardedUntil, Time + Settings.GuardedHours * FMath::Min(3, Times));
	if (Times >= Settings.RuinedAfter && !(Location && Location->Type == TEXT("bank")))
	{
		// Out of business. A bank finds more money; a grocer does not.
		Record.ShutUntil = Time + 336.f;
		Record.BoardedUntil = Record.ShutUntil;
		Record.GuardedUntil = Time;
		const int32 Id = AddFact(EBCDeed::Story, TArray<FName>(), false, Place, NAME_None, DoorOf(Place), 0, 1.f, true);
		Facts[Id].Public.Detail = TEXT("place_shut");
		Facts[Id].Public.Importance = 30;
	}
	PublishPlaces();
}

void UBCLifeSubsystem::ChangePlace(FName Place, EBCPlaceChange Change, float Hours)
{
	if (Place.IsNone())
	{
		return;
	}
	const float Until = Now() + FMath::Clamp(Hours, 0.f, 8760.f);
	FBCPlaceRecord& Record = Places.FindOrAdd(Place);
	switch (Change)
	{
	case EBCPlaceChange::Shut:
		Record.ShutUntil = Hours <= 0.f ? 0.f : FMath::Max(Record.ShutUntil, Until);
		break;
	case EBCPlaceChange::Board:
		// Not in the small game: a window that was shot out shuts neither the bank nor the store.
		Record.BoardedUntil = Hours <= 0.f || BCTestMap::IsTownGame(GetWorld()) ? 0.f : FMath::Max(Record.BoardedUntil, Until);
		break;
	case EBCPlaceChange::Guard:
		Record.GuardedUntil = Hours <= 0.f ? 0.f : FMath::Max(Record.GuardedUntil, Until);
		break;
	case EBCPlaceChange::Burn:
		Record.BurntUntil = Hours <= 0.f ? 0.f : FMath::Max(Record.BurntUntil, Until);
		if (Hours <= 0.f)
		{
			break;
		}
		Record.GuardedUntil = 0.f;
		Record.GratefulUntil = 0.f;
		// Paper burns too.
		Word().Burn(Place);
		break;
	case EBCPlaceChange::Restore:
		Record.ShutUntil = 0.f;
		Record.BoardedUntil = 0.f;
		Record.BurntUntil = 0.f;
		Record.BurnSeconds = 0.f;
		Record.FireAt = -1.0;
		Record.Robbed.Reset();
		break;
	}
	// Those who live or work there think again about where to be.
	for (const TSharedPtr<FBCResidentState>& Entry : People)
	{
		if (Entry->At == Place)
		{
			Entry->PlanKey = -1;
		}
	}
	PublishPlaces();
}

void UBCLifeSubsystem::StepPlaces(float DeltaTime)
{
	const float Time = Now();
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
	const IBCCombatWorldInterface* Fires = IBCCombatWorldInterface::Get(GetWorld());
	UBCBuildingService* Locks = UBCBuildingService::Get(this);
	TArray<TPair<FName, FName>> Gutted;
	for (TPair<FName, FBCPlaceRecord>& Pair : Places)
	{
		FBCPlaceRecord& Record = Pair.Value;
		// ---- fire
		if (Record.FireAt >= 0.0 && Record.BurntUntil < Time && Fires)
		{
			const FBCPlace* Building = Buildings ? Buildings->FindPlace(Pair.Key) : nullptr;
			const FTransform Frame = Building ? Building->Transform : FTransform(DoorOf(Pair.Key));
			const double X = Building ? Building->HalfSize.X : 300.0;
			const double Y = Building ? Building->HalfSize.Y : 300.0;
			int32 Burning = 0;
			for (const FVector2D& Corner : { FVector2D(0.0, 0.0), FVector2D(0.6, 0.6), FVector2D(-0.6, 0.6), FVector2D(0.6, -0.6), FVector2D(-0.6, -0.6), FVector2D(1.0, 0.0) })
			{
				Burning += Fires->IsBurning(Frame.TransformPositionNoScale(FVector(X * Corner.X, Y * Corner.Y, 60.0))) ? 1 : 0;
			}
			if (Burning > 0)
			{
				Record.FireAt = Seconds();
				Record.BurnSeconds += DeltaTime * (0.5f + 0.5f * Burning);
				if (Record.BurnSeconds > UBCLifeSettings::Get().SecondsToGut)
				{
					Gutted.Emplace(Pair.Key, Record.FireBy);
				}
			}
			else if (Seconds() - Record.FireAt > 60.0)
			{
				Record.FireAt = -1.0;
				Record.BurnSeconds = 0.f;
			}
		}
		// ---- shut: only once the last visitor is outside, so that nobody is locked in with the till
		const bool bWantsShut = Record.ShutUntil > Time && Record.BurntUntil < Time;
		if (bWantsShut != Record.bDoorLocked && (!bWantsShut || NearestPlayer(DoorOf(Pair.Key)) > 2500.f))
		{
			Record.bDoorLocked = bWantsShut;
			if (Locks)
			{
				Locks->SetLocked(Pair.Key, bWantsShut);
			}
			else if (UBCInteractionServiceBase* Doors = UBCInteractionServiceBase::Get(this))
			{
				const FBCPlace* Building = Doors->FindPlace(Pair.Key);
				const FBCDoorInfo* Door = Building ? Building->MainDoor() : nullptr;
				if (Door)
				{
					Doors->SetDoorLocked(Door->Id, bWantsShut);
				}
			}
		}
		if (!bWantsShut && Record.ShutUntil > 0.f && Record.ShutUntil <= Time)
		{
			// Open again. A lock that came out of a saved game while a player stood at the door is not in bDoorLocked, and would stay for ever.
			Record.ShutUntil = 0.f;
			if (Locks)
			{
				Locks->SetLocked(Pair.Key, false);
			}
		}
		StepGuard(Pair.Key, Record);
	}
	for (const TPair<FName, FName>& Entry : Gutted)
	{
		TArray<FName> Doers;
		if (!Entry.Value.IsNone())
		{
			Doers.Add(Entry.Value);
		}
		const FBCLifePlayer* Player = FindPlayerByCast(Entry.Value);
		AddFact(EBCDeed::Arson, Doers, !(Player && Player->bMasked), Entry.Key, NAME_None, DoorOf(Entry.Key), 0, 1.4f, true);
		ChangePlace(Entry.Key, EBCPlaceChange::Burn, UBCLifeSettings::Get().BurntHours);
	}
	// Forget places that are as they always were.
	for (auto It = Places.CreateIterator(); It; ++It)
	{
		const FBCPlaceRecord& Record = It.Value();
		if (Record.ShutUntil < Time && Record.BoardedUntil < Time && Record.GuardedUntil < Time && Record.BurntUntil < Time && Record.MourningUntil < Time && Record.GratefulUntil < Time
			&& RecentRobberies(Record, Time) == 0 && Record.KeeperDied <= 0.f && Record.FireAt < 0.0 && !Record.Guard.IsValid() && !Record.bDoorLocked && !PriceFactors.Contains(It.Key()))
		{
			It.RemoveCurrent();
		}
	}
	PublishPlaces();
}

void UBCLifeSubsystem::StepGuard(FName Id, FBCPlaceRecord& Record)
{
	const UBCLifeSettings& Settings = UBCLifeSettings::Get();
	APawn* Guard = Record.Guard.Get();
	const bool bWanted = Record.GuardedUntil > Now() && Record.BurntUntil < Now() && !Record.bDoorLocked && StateComponent->IsPlaceOpen(Id);
	if (Guard)
	{
		const IBCAIPerson* Person = Cast<IBCAIPerson>(Guard);
		if (!Person || !Person->IsAliveAndUp())
		{
			// Word gets round about what happened to the last one.
			Record.NextGuard = Seconds() + 900.0;
			if (!Person || Person->GetBehavior() == EBCAIBehavior::Dead)
			{
				Record.Guard.Reset();
			}
			return;
		}
		const FVector Where = Guard->GetActorLocation();
		if (NearestPlayer(Where) > Settings.ReleaseRadius || (!bWanted && !IsWatched(Where, 2500.f)))
		{
			Guard->Destroy();
			Record.Guard.Reset();
		}
		return;
	}
	IBCAIService* Minds = AI();
	if (!bWanted || !Minds || Seconds() < Record.NextGuard)
	{
		return;
	}
	// In front of the door: whoever guards the inside belongs to the people who work there.
	FTransform Spot;
	bool bInside = false;
	if (NearestPlayer(DoorOf(Id)) > Settings.EmbodyRadius * 0.7f || !FindSpot(Id, TEXT("porch"), BCLife::HashName(Id), Spot, bInside))
	{
		return;
	}
	FVector Place = Spot.GetLocation();
	Record.NextGuard = Seconds() + 3.0;
	if ((!bInside && !Ground(Place)) || IsWatched(Place, 1000.f))
	{
		return;
	}
	FBCAISpawn Spawn;
	Spawn.Transform = FTransform(Spot.GetRotation(), Place);
	Spawn.Role = EBCAIRole::Guard;
	Spawn.Faction = EBCAIFaction::Guard;
	Spawn.Look = TEXT("guard");
	Spawn.Id = FName(*(TEXT("guard_") + Id.ToString()));
	Spawn.Weapon = TEXT("shotgun");
	Spawn.Skill = 0.45f;
	Spawn.HomeRadius = 250.f;
	Spawn.Seed = static_cast<int32>(BCLife::HashName(Spawn.Id) & 0x7FFFFFFF) | 1;
	Record.Guard = Minds->SpawnNPC(Spawn);
}

void UBCLifeSubsystem::SetPriceFactor(FName PlaceId, float Factor, FName Source)
{
	if (PlaceId.IsNone())
	{
		return;
	}
	if (FMath::IsNearlyEqual(Factor, 1.f, 0.01f))
	{
		if (TMap<FName, float>* Known = PriceFactors.Find(PlaceId))
		{
			Known->Remove(Source);
			if (Known->IsEmpty())
			{
				PriceFactors.Remove(PlaceId);
			}
		}
	}
	else
	{
		PriceFactors.FindOrAdd(PlaceId).Add(Source, FMath::Clamp(Factor, 0.25f, 3.f));
	}
	Places.FindOrAdd(PlaceId);
	PublishPlaces();
}

void UBCLifeSubsystem::PublishPlaces()
{
	if (!StateComponent.IsValid())
	{
		return;
	}
	const float Time = Now();
	TArray<FBCPlaceState> Out;
	for (const TPair<FName, FBCPlaceRecord>& Pair : Places)
	{
		const FBCPlaceRecord& Record = Pair.Value;
		FBCPlaceState Entry;
		Entry.Id = Pair.Key;
		Entry.bBurnt = Record.BurntUntil > Time;
		Entry.bShut = Entry.bBurnt || Record.bDoorLocked;
		Entry.bBoarded = !Entry.bBurnt && Record.BoardedUntil > Time;
		Entry.bGuarded = !Entry.bShut && Record.GuardedUntil > Time;
		Entry.bMourning = Record.MourningUntil > Time;
		Entry.bGrateful = !Entry.bMourning && Record.GratefulUntil > Time;
		Entry.bNewKeeper = Record.KeeperDied > 0.f && Record.ShutUntil < Time;
		const int32 Times = RecentRobberies(Record, Time);
		Entry.RobbedTimes = static_cast<uint8>(FMath::Min(255, Times));
		float Told = 1.f;
		if (const TMap<FName, float>* Known = PriceFactors.Find(Pair.Key))
		{
			for (const TPair<FName, float>& One : *Known)
			{
				Told *= One.Value;
			}
		}
		Entry.PricePercent = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(FMath::Clamp(100 + 9 * Times - (Entry.bGrateful ? 15 : 0), 80, 145) * Told), 25, 250));
		if (!Entry.IsOrdinary())
		{
			Out.Add(Entry);
		}
	}
	Out.Sort([](const FBCPlaceState& A, const FBCPlaceState& B) { return A.Id.LexicalLess(B.Id); });
	StateComponent->SetPlaces(Out);
}
