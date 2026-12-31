#include "BCStaffSubsystem.h"

#include "BCCsv.h"
#include "BCBrainComponent.h"
#include "BCGameFramework.h"
#include "BCNPCCharacter.h"
#include "BCPeopleSubsystem.h"
#include "BCSight.h"
#include "BCTestMap.h"
#include "Engine/World.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Interfaces/BCLifeInterface.h"
#include "Interfaces/BCMissionsInterface.h"

namespace
{
	constexpr float FillRadius = 4500.f;
	constexpr float EmptyRadius = 7000.f;
	constexpr int32 MaxStaff = 38;

	struct FTrade
	{
		const TCHAR* Role;	// of the marker
		const TCHAR* Look;
		const TCHAR* Weapon;
		EBCAIRole Kind;
		int32 Most;			// in one building
	};
	const FTrade Trades[] = {
		{TEXT("teller"), TEXT("banker"), nullptr, EBCAIRole::Clerk, 2},
		{TEXT("clerk"), TEXT("man_town"), nullptr, EBCAIRole::Clerk, 2},
		{TEXT("vendor"), TEXT("man_town"), nullptr, EBCAIRole::Clerk, 1},
		{TEXT("bartender"), TEXT("man_town"), TEXT("sawed_off"), EBCAIRole::Clerk, 1},
		{TEXT("waitress"), TEXT("waitress"), nullptr, EBCAIRole::Clerk, 1},
		{TEXT("barber"), TEXT("man_town"), nullptr, EBCAIRole::Clerk, 1},
		{TEXT("cook"), TEXT("worker"), nullptr, EBCAIRole::Clerk, 1},
		{TEXT("manager"), TEXT("banker"), nullptr, EBCAIRole::Clerk, 1},
		{TEXT("doctor"), TEXT("doctor"), nullptr, EBCAIRole::Clerk, 1},
		{TEXT("nurse"), TEXT("woman_town"), nullptr, EBCAIRole::Clerk, 1},
		{TEXT("mechanic"), TEXT("worker"), nullptr, EBCAIRole::Clerk, 1},
		{TEXT("reporter"), TEXT("man_town"), nullptr, EBCAIRole::Clerk, 1},
		{TEXT("printer"), TEXT("worker"), nullptr, EBCAIRole::Clerk, 1},
		{TEXT("pianist"), TEXT("man_town"), nullptr, EBCAIRole::Clerk, 1},
		{TEXT("preacher"), TEXT("preacher"), nullptr, EBCAIRole::Clerk, 1},
		{TEXT("loader"), TEXT("worker"), nullptr, EBCAIRole::Clerk, 2},
		{TEXT("office"), TEXT("man_town"), nullptr, EBCAIRole::Clerk, 1},
		{TEXT("guard"), TEXT("guard"), TEXT("shotgun"), EBCAIRole::Guard, 2},
		{TEXT("prison_guard"), TEXT("guard"), TEXT("lever_rifle"), EBCAIRole::Guard, 3},
		{TEXT("desk_sergeant"), TEXT("police"), TEXT("revolver"), EBCAIRole::Police, 1},
		{TEXT("police"), TEXT("police"), TEXT("revolver"), EBCAIRole::Police, 2}};

	const TCHAR* const Guests[] = {TEXT("patron"), TEXT("customer"), TEXT("gambler"), TEXT("worshipper"), TEXT("traveller"), TEXT("audience"), TEXT("visitor"), TEXT("public")};
}

bool UBCStaffSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCStaffSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCStaffSubsystem, STATGROUP_Tickables);
}

bool UBCStaffSubsystem::IsWatched(const FVector& Position) const
{
	// Behind a counter one is looked at from the whole room, whichever way the player happens to face.
	BCSight::FAsk Ask;
	Ask.Around = FillRadius * 1.3;
	return BCSight::IsSeen(GetWorld(), Position, Ask);
}

void UBCStaffSubsystem::Plan(const FBCBuildingInfo& Building)
{
	UBCBuildingService* Buildings = UBCBuildingService::Get(this);
	const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	const FName Place = Building.Location.IsNone() ? Building.Id : Building.Location;
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	if (Missions && Missions->HoldsPlace(Place))
	{
		// The mission has brought everybody who should be here.
		return;
	}
	FBCPlaceState State;
	if (Life && Life->GetPlaceState(Place, State) && (State.bShut || State.bBurnt))
	{
		return;
	}
	const bool bKeeper = Life && !Life->GetKeeper(Place).IsNone();
	TArray<FBCBuildingMarker> Markers;
	Buildings->GetMarkers(Building.Id, NAME_None, Markers);
	int32 Workers = 0;
	bool bCounterLeft = bKeeper;
	for (const FTrade& Trade : Trades)
	{
		int32 Count = 0;
		for (const FBCBuildingMarker& Marker : Markers)
		{
			if (Count >= Trade.Most || Workers >= 5)
			{
				break;
			}
			if (Marker.Role != Trade.Role || Marker.Type == TEXT("bed"))
			{
				continue;
			}
			// The keeper of the place, somebody with a name, has the first counter.
			if (bCounterLeft && Trade.Kind == EBCAIRole::Clerk)
			{
				bCounterLeft = false;
				++Count;
				continue;
			}
			Pending.Add({Building.Id, Marker.Id, false});
			++Count;
			++Workers;
		}
	}
	// A guard where the owner has hired one.
	if (State.bGuarded)
	{
		for (const FBCBuildingMarker& Marker : Markers)
		{
			if (Marker.Type == TEXT("stand") || Marker.Type == TEXT("guard"))
			{
				Pending.Add({Building.Id, Marker.Id, false});
				break;
			}
		}
	}
	const ABCGameState* Clock = GetWorld()->GetGameState<ABCGameState>();
	const float Hour = Clock ? Clock->Hour : 12.f;
	const bool bMeal = (Hour > 11.5f && Hour < 14.f) || (Hour > 17.5f && Hour < 21.f);
	// A shop that is open has a customer, on Saturday two. Not where there are many people with a body already.
	const bool bSaturday = Clock && Clock->GetWeekday() == 6;
	int32 Bodies = Pending.Num();
	for (const TPair<FName, FStaffed>& Other : Staffed)
	{
		Bodies += Other.Value.People.Num();
	}
	const int32 Wanted = Bodies > 14 ? 1 : FMath::RandRange(bSaturday ? 2 : 1, bMeal ? 4 : 3);
	int32 Seated = 0;
	for (int32 Index = 0; Index < Markers.Num() && Seated < Wanted; ++Index)
	{
		const FBCBuildingMarker& Marker = Markers[FMath::RandRange(0, Markers.Num() - 1)];
		bool bGuest = false;
		for (const TCHAR* Guest : Guests)
		{
			bGuest |= Marker.Role == Guest;
		}
		if (bGuest && (Marker.Type == TEXT("seat") || Marker.Type == TEXT("stand")) && !Pending.ContainsByPredicate([&Marker](const FPending& Item) { return Item.Marker == Marker.Id; }))
		{
			Pending.Add({Building.Id, Marker.Id, true});
			++Seated;
		}
	}
}

bool UBCStaffSubsystem::Place(const FPending& Item)
{
	UBCBuildingService* Buildings = UBCBuildingService::Get(this);
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	FBCBuildingMarker Marker;
	if (!Buildings->FindMarker(Item.Marker, Marker))
	{
		return false;
	}
	const bool bSeat = Marker.Type == TEXT("seat");
	FVector Floor = Marker.Transform.GetLocation() - FVector(0.0, 0.0, bSeat ? 45.0 : 0.0);
	if (IsWatched(Floor))
	{
		return false;
	}
	// Reserved by the game state for a moment, to learn whether anybody else has it before making a person.
	AActor* Holder = GetWorld()->GetGameState();
	if (!Buildings->ReserveMarker(Marker.Id, Holder))
	{
		return false;
	}
	FBCAISpawn Spawn;
	Spawn.Transform = FTransform(FRotator(0.0, Marker.Transform.Rotator().Yaw, 0.0), Floor);
	Spawn.Seed = FMath::RandRange(1, MAX_int32 - 1);
	Spawn.bPersistent = false;
	Spawn.Look = FMath::FRand() < 0.4f ? TEXT("woman_town") : TEXT("man_town");
	if (!Item.bGuest)
	{
		const FTrade* Trade = nullptr;
		for (const FTrade& Other : Trades)
		{
			if (Marker.Role == Other.Role)
			{
				Trade = &Other;
			}
		}
		Trade = Trade ? Trade : &Trades[UE_ARRAY_COUNT(Trades) - 4];	// a hired guard on an ordinary spot
		Spawn.Look = Trade->Look;
		Spawn.Trade = Marker.Role;
		Spawn.Role = Trade->Kind;
		Spawn.Faction = Trade->Kind == EBCAIRole::Guard ? EBCAIFaction::Guard : Trade->Kind == EBCAIRole::Police ? EBCAIFaction::Police : EBCAIFaction::Civilian;
		// Not every barkeeper has something under the counter.
		Spawn.Weapon = Trade->Weapon && !(Trade->Kind == EBCAIRole::Clerk && BCTestMap::IsLeftOut(GetWorld(), TEXT("rob_surprises"))) && (Trade->Kind != EBCAIRole::Clerk || FMath::FRand() < 0.35f) ? FName(Trade->Weapon) : NAME_None;
		Spawn.HomeRadius = Trade->Kind == EBCAIRole::Guard ? 150.f : 0.f;
	}
	ABCNPCCharacter* Person = People->Spawn(Spawn);
	Buildings->ReleaseMarker(Marker.Id, Holder);
	if (!Person)
	{
		return false;
	}
	Buildings->ReserveMarker(Marker.Id, Person);
	if (bSeat && Person->GetBrain())
	{
		Person->GetBrain()->SitAt(Spawn.Transform, 1.0e6f);
	}
	Staffed.FindOrAdd(Item.Building).People.Add(Person);
	return true;
}

void UBCStaffSubsystem::ThinCounters()
{
	const UBCBuildingService* Buildings = UBCBuildingService::Get(this);
	const IBCLifeInterface* Life = IBCLifeInterface::Get(this);
	struct FBehind
	{
		ABCNPCCharacter* Person = nullptr;
		const FBCBuildingInfo* House = nullptr;
	};
	TArray<FBehind> Helpers;
	TSet<FName> Served;
	for (const TWeakObjectPtr<ABCNPCCharacter>& Weak : GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPeople())
	{
		ABCNPCCharacter* Person = Weak.Get();
		if (!Person || !Person->IsAliveAndUp())
		{
			continue;
		}
		const FBCBuildingInfo* House = Buildings->GetBuildingAt(Person->GetActorLocation());
		if (!House || House->Use == TEXT("bank"))
		{
			continue;
		}
		const FName Owner = Life ? Life->GetKeeper(House->Location.IsNone() ? House->Id : House->Location) : NAME_None;
		// Only when they really serve: an owner who has just come from home is nobody whom one could rob.
		if (!Owner.IsNone() && Person->GetPersonId() == Owner && Person->GetAIRole() == EBCAIRole::Clerk)
		{
			Served.Add(House->Id);
			continue;
		}
		const FName Trade = Person->GetSpawn().Trade;
		// Cooks and waitresses are more than one, and nobody is moved out of a robbery or a story.
		if (Person->GetAIRole() == EBCAIRole::Clerk && (Trade.IsNone() || Trade == TEXT("clerk") || Trade == TEXT("vendor")) && !Person->GetSpawn().bPersistent && !Person->GetHeldBy() && Person->GetBrain() && Person->GetBrain()->IsCalm())
		{
			FBehind& One = Helpers.AddDefaulted_GetRef();
			One.Person = Person;
			One.House = House;
		}
	}
	for (const FBehind& One : Helpers)
	{
		bool bFirst = false;
		if (!Leaving.Contains(One.Person))
		{
			bool bHad = false;
			Served.Add(One.House->Id, &bHad);
			bFirst = !bHad;
		}
		if (bFirst)
		{
			continue;
		}
		if (!IsWatched(One.Person->GetActorLocation() - FVector(0.0, 0.0, 92.0)))
		{
			One.Person->Destroy();
		}
		else if (!Leaving.Contains(One.Person))
		{
			// In plain sight nobody vanishes: out by the door.
			Leaving.Add(One.Person);
			const FVector Door = One.House->Entrance.GetLocation();
			One.Person->CommandMove(Door + (Door - One.House->Transform.GetLocation()).GetSafeNormal2D() * 900.0, false, TFunction<void(bool)>());
		}
	}
	Leaving.RemoveAll([](const TWeakObjectPtr<ABCNPCCharacter>& One) { return !One.IsValid(); });
}

void UBCStaffSubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Staff);
	Super::Tick(DeltaTime);
	UBCBuildingService* Buildings = UBCBuildingService::Get(this);
	if (GetWorld()->GetNetMode() == NM_Client || !GetWorld()->HasBegunPlay() || !Buildings)
	{
		return;
	}
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	// One person a frame at most.
	if (Pending.Num() > 0 && People->HasRoom(UBCPeopleSubsystem::Reserve))
	{
		FPending Item = Pending.Pop();
		const FStaffed* Where = Staffed.Find(Item.Building);
		const float Time = static_cast<float>(GetWorld()->GetTimeSeconds());
		if (Where && !Where->bTrouble)
		{
			const bool bTry = Time >= Item.After;
			if (!bTry || (!Place(Item) && ++Item.Tries < 20))
			{
				// Somebody can see the spot, or it is taken: again in a few seconds.
				Item.After = bTry ? Time + 3.f : Item.After;
				Pending.Insert(Item, 0);
			}
		}
	}
	Timer -= DeltaTime;
	if (Timer > 0.f)
	{
		return;
	}
	Timer = 0.7f;
	if (BCTestMap::IsTownGame(GetWorld()))
	{
		ThinCounters();
	}
	const float Now = static_cast<float>(GetWorld()->GetTimeSeconds());
	TArray<FBCAIPlayer> Players;
	People->GetPlayers(Players);

	int32 Total = Pending.Num();
	for (auto It = Staffed.CreateIterator(); It; ++It)
	{
		const FBCBuildingInfo* Building = Buildings->FindBuilding(It.Key());
		double Nearest = TNumericLimits<double>::Max();
		for (const FBCAIPlayer& Player : Players)
		{
			Nearest = Building ? FMath::Min(Nearest, FVector::Dist2D(Player.Position, Building->Transform.GetLocation())) : Nearest;
		}
		for (const TWeakObjectPtr<ABCNPCCharacter>& Person : It.Value().People)
		{
			if (!Person.IsValid() || !Person->IsAliveAndUp() || Person->GetBehavior() == EBCAIBehavior::Flee || Person->GetBehavior() == EBCAIBehavior::Surrender)
			{
				It.Value().bTrouble = true;
			}
			else
			{
				++Total;
			}
		}
		if (It.Value().bTrouble && Building && BCTestMap::IsTownGame(GetWorld()))
		{
			// There are only a few stores. After a minute the clerk is back, or somebody else, as soon as nobody looks (Place).
			It.Value().TroubleAt = It.Value().TroubleAt < 0.f ? Now : It.Value().TroubleAt;
			if (Now - It.Value().TroubleAt > 60.f)
			{
				const bool bServed = It.Value().People.ContainsByPredicate([Building](const TWeakObjectPtr<ABCNPCCharacter>& One)
				{
					return One.IsValid() && One->IsAliveAndUp() && One->GetAIRole() == EBCAIRole::Clerk && FVector::Dist2D(One->GetActorLocation(), Building->Transform.GetLocation()) < Building->Size.Size2D() * 0.5;
				});
				if (!bServed)
				{
					ClosedUntil.Remove(It.Key());
					It.RemoveCurrent();
					continue;
				}
				It.Value().TroubleAt = Now;
			}
		}
		const float Reach = EmptyRadius + (Building ? static_cast<float>(Building->Size.Size2D()) * 0.5f : 0.f);
		if (Nearest > Reach)
		{
			for (const TWeakObjectPtr<ABCNPCCharacter>& Person : It.Value().People)
			{
				// The dead stay for their own time; the calm go home.
				if (Person.IsValid() && Person->GetCondition() == EBCCondition::Able && !Person->GetHeldBy() && !BCSight::IsSeen(GetWorld(), Person->GetActorLocation() - FVector(0.0, 0.0, 92.0)) && FVector::Dist2D(Person->GetActorLocation(), Building ? Building->Transform.GetLocation() : Person->GetActorLocation()) < 4000.0)
				{
					Person->Destroy();
				}
			}
			ClosedUntil.Add(It.Key(), Now + (It.Value().bTrouble ? 600.f : 20.f));
			It.RemoveCurrent();
		}
	}
	if (Total >= MaxStaff)
	{
		return;
	}
	for (const FBCAIPlayer& Player : Players)
	{
		// Where they will be in two seconds, so that a car arrives at a bank with people in it.
		TArray<const FBCBuildingInfo*> Near;
		Buildings->GetBuildingsNear(Player.Position + Player.Velocity * 2.0, FillRadius, Near);
		Near.Sort([&Player](const FBCBuildingInfo& A, const FBCBuildingInfo& B)
		{
			return FVector::DistSquared2D(A.Transform.GetLocation(), Player.Position) < FVector::DistSquared2D(B.Transform.GetLocation(), Player.Position);
		});
		int32 Planned = 0;
		for (const FBCBuildingInfo* Building : Near)
		{
			const float* Closed = ClosedUntil.Find(Building->Id);
			if (Planned >= 3 || Staffed.Num() > 14)
			{
				break;
			}
			if (Building->bEnterable && !Staffed.Contains(Building->Id) && (!Closed || Now > *Closed) && Buildings->IsOpen(Building->Id))
			{
				Staffed.Add(Building->Id);
				Plan(*Building);
				++Planned;
			}
		}
	}
}
