#include "BCLawDirector.h"

#include "BCDataSubsystem.h"
#include "BCLawCourts.h"
#include "BCLawCustody.h"
#include "BCLawMan.h"
#include "BCLawProps.h"
#include "BCLawRoadNet.h"
#include "BCLawSettings.h"
#include "BCLawSubsystem.h"
#include "BCLawWitnesses.h"
#include "BCTestMap.h"
#include "BCLog.h"
#include "BCSight.h"
#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "Engine/GameInstance.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "Interfaces/BCWordInterface.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCVehiclesInterface.h"

namespace BCLawDispatch
{
	static double Metres(const FVector& A, const FVector& B)
	{
		return FVector::Dist2D(A, B) / 100.0;
	}

	static FString RandomName()
	{
		static const TCHAR* First[] = { TEXT("Earl"), TEXT("Homer"), TEXT("Virgil"), TEXT("Otis"), TEXT("Clifford"), TEXT("Roscoe"), TEXT("Wendell"), TEXT("Amos"), TEXT("Lloyd"), TEXT("Hollis"), TEXT("Luther"), TEXT("Vernon") };
		static const TCHAR* Last[] = { TEXT("Tarrant"), TEXT("Pickett"), TEXT("Lomax"), TEXT("Sayers"), TEXT("Whitcomb"), TEXT("Dunlap"), TEXT("Crider"), TEXT("Hargis"), TEXT("Mabry"), TEXT("Oakes"), TEXT("Stroud"), TEXT("Yancey") };
		return FString::Printf(TEXT("%s %s"), First[FMath::RandHelper(UE_ARRAY_COUNT(First))], Last[FMath::RandHelper(UE_ARRAY_COUNT(Last))]);
	}
}

// ---- Books

FBCLawUnit* FBCLawDirector::FindUnit(int32 Id) const
{
	for (const TSharedPtr<FBCLawUnit>& Unit : Units)
	{
		if (Unit->Id == Id)
		{
			return Unit.Get();
		}
	}
	return nullptr;
}

FBCLawMan* FBCLawDirector::FindMan(const AActor* Body) const
{
	if (Body)
	{
		for (const TSharedPtr<FBCLawUnit>& Unit : Units)
		{
			for (const TSharedPtr<FBCLawMan>& Man : Unit->Men)
			{
				if (Man->Pawn.Get() == Body)
				{
					return Man.Get();
				}
			}
		}
	}
	return nullptr;
}

bool FBCLawDirector::IsAlive(const FBCLawUnit& Unit)
{
	if (Unit.State == EBCUnitState::EnRoute)
	{
		return true;
	}
	for (const TSharedPtr<FBCLawMan>& Man : Unit.Men)
	{
		if (Man.IsValid() && Man->IsActive())
		{
			return true;
		}
	}
	return false;
}

FVector FBCLawDirector::PlaceOf(const FBCLawUnit& Unit) const
{
	for (const TSharedPtr<FBCLawMan>& Man : Unit.Men)
	{
		if (Man.IsValid() && Man->IsUp())
		{
			return Man->GetActorLocation();
		}
	}
	return Unit.Car.IsValid() ? Unit.Car->GetActorLocation() : Unit.Post;
}

int32 FBCLawDirector::CountMen() const
{
	int32 Count = 0;
	for (const TSharedPtr<FBCLawUnit>& Unit : Units)
	{
		if (Unit->State == EBCUnitState::EnRoute)
		{
			Count += BCLawTables::GetAgency(Unit->Agency).Men;
			continue;
		}
		for (const TSharedPtr<FBCLawMan>& Man : Unit->Men)
		{
			Count += Man.IsValid() && Man->IsUp() ? 1 : 0;
		}
	}
	return Count;
}

int32 FBCLawDirector::CountCars() const
{
	int32 Count = 0;
	for (const TSharedPtr<FBCLawUnit>& Unit : Units)
	{
		Count += Unit->Car.IsValid() || Unit->State == EBCUnitState::EnRoute ? 1 : 0;
	}
	return Count;
}

bool FBCLawDirector::IsComing(FName TargetId) const
{
	return Units.ContainsByPredicate([TargetId](const TSharedPtr<FBCLawUnit>& Unit)
	{
		return Unit.IsValid() && Unit->TargetId == TargetId && (Unit->State == EBCUnitState::EnRoute || (Unit->State != EBCUnitState::Leave && Unit->State != EBCUnitState::Stakeout && IsAlive(*Unit)));
	});
}

bool FBCLawDirector::OfficersNear(const FVector& Where, float Metres) const
{
	for (const TSharedPtr<FBCLawUnit>& Unit : Units)
	{
		for (const TSharedPtr<FBCLawMan>& Man : Unit->Men)
		{
			if (Man.IsValid() && Man->IsActive() && FVector::Dist(Man->GetActorLocation(), Where) < Metres * 100.0)
			{
				return true;
			}
		}
	}
	return false;
}

FBCLawMan* FBCLawDirector::DriverOf(const FBCLawUnit& Unit) const
{
	const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Unit.Car.Get());
	if (!Vehicle)
	{
		return nullptr;
	}
	for (const TSharedPtr<FBCLawMan>& Man : Unit.Men)
	{
		if (Man.IsValid() && Man->IsActive() && Man->GetCar() == Unit.Car.Get() && Man->SeatIndex == 0)
		{
			return Man.Get();
		}
	}
	return nullptr;
}

void FBCLawDirector::Reset()
{
	while (Units.Num() > 0)
	{
		Remove(*Units.Last());
	}
	for (const FBlock& Block : Blocks)
	{
		if (Block.Actor.IsValid())
		{
			Block.Actor->Destroy();
		}
	}
	Blocks.Reset();
}

void FBCLawDirector::Remove(FBCLawUnit& Unit)
{
	for (const TSharedPtr<FBCLawMan>& Man : Unit.Men)
	{
		if (Man.IsValid())
		{
			// Bodies lie where they fell; the AI module clears them away.
			const bool bFallen = !Man->IsUp();
			Man->LeaveCar();
			if (APawn* Body = Man->Pawn.Get())
			{
				if (bFallen)
				{
					BCSight::TakeAway(Body, 120.f);
				}
				else
				{
					if (AController* Mind = Body->GetController())
					{
						Mind->UnPossess();
						Mind->Destroy();
					}
					Body->Destroy();
				}
			}
		}
	}
	if (AActor* Car = Unit.Car.Get())
	{
		// A police car somebody has driven off in belongs to them now.
		const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Car);
		TArray<APawn*> Occupants;
		if (Vehicle)
		{
			Vehicle->GetVehicleOccupants(Occupants);
		}
		if (Occupants.IsEmpty() && Law.IsUnseen(Car->GetActorLocation(), 70.f))
		{
			Car->Destroy();
		}
		else if (Occupants.IsEmpty())
		{
			// Left standing, until some minutes have gone by and nobody looks.
			BCSight::TakeAway(Car, 240.f);
		}
	}
	const int32 Id = Unit.Id;
	Units.RemoveAll([Id](const TSharedPtr<FBCLawUnit>& Entry) { return Entry->Id == Id; });
}

// ---- Making a carload

bool FBCLawDirector::Populate(FBCLawUnit& Unit, const FBCUnitOrder& Order)
{
	UWorld* World = Law.GetWorld();
	IBCAIService* People = IBCAIService::Get(World);
	UBCVehicleServiceBase* Garage = UBCVehicleServiceBase::Get(World);
	const FBCAgencySpec& Spec = BCLawTables::GetAgency(Order.Agency);
	const FRotator Facing(0.0, Order.Yaw, 0.0);
	if (!People)
	{
		return false;
	}
	IBCLawVehicleInterface* Vehicle = nullptr;
	if (Order.bCar && Garage)
	{
		FBCVehicleSpawn Model;
		// The Dallas police have a car that can keep up; the marshals of small towns do not.
		const FName Usual = Order.Agency == EBCLawAgency::Marshal && Law.Witnesses().TownOf(Order.Location, 60.f) == TEXT("dallas") ? FName(TEXT("lincoln_l_police")) : Spec.Car;
		Model.Model = Order.CarModel.IsNone() ? Usual : Order.CarModel;
		Model.Transform = FTransform(Facing, Order.Location);
		Model.Owner = Spec.bPlainCar ? FName(TEXT("civilian")) : FName(TEXT("police"));
		Model.Seed = FMath::RandRange(1, 1 << 24);
		Model.Fuel = 0.9f;
		APawn* Car = Garage->SpawnVehicle(Model);
		Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Car);
		if (Vehicle)
		{
			Unit.Car = Car;
			Vehicle->SetSiren(Order.State == EBCUnitState::Chase && !Spec.bPlainCar);
			if (IBCVehicleInterface* Details = Cast<IBCVehicleInterface>(Car))
			{
				Details->SetEngineOn(!Order.bOnFoot && Order.State != EBCUnitState::Stakeout);
				Details->SetLights(!Order.bDark && Law.IsNight());
			}
		}
	}

	const int32 Count = FMath::Clamp(Order.Men > 0 ? Order.Men : Spec.Men, 1, 6);
	const int32 Seats = Vehicle ? Vehicle->GetSeatCount() : 0;
	const FVector Forward = Facing.Vector();
	const FVector Right(-Forward.Y, Forward.X, 0.0);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		const bool bLeader = Order.bHamer && Index == 0;
		FVector Where = Order.Location + (Unit.Car.IsValid() ? Forward * -340.0 : FVector::ZeroVector) + Right * ((Index - (Count - 1) * 0.5) * 130.0);
		Law.FindGround(Where);
		FBCAISpawn Person;
		Person.Transform = FTransform(Facing, Where);
		Person.Role = EBCAIRole::Police;
		Person.Faction = Order.Agency == EBCLawAgency::Ranger || Order.Agency == EBCLawAgency::Hunter ? EBCAIFaction::Ranger : EBCAIFaction::Police;
		Person.Look = bLeader ? FName(TEXT("hamer")) : Spec.Look;
		Person.Name = Order.Names.IsValidIndex(Index) ? Order.Names[Index] : BCLawDispatch::RandomName();
		Person.Id = bLeader ? FName(TEXT("frank_hamer")) : NAME_None;
		Person.Weapon = Spec.Weapons[Index % Spec.Weapons.Num()];
		// Out in the county some bring the carbine from home.
		if (Order.Agency == EBCLawAgency::Deputy && Person.Weapon == TEXT("shotgun") && FMath::FRand() < 0.35f)
		{
			Person.Weapon = TEXT("lever_rifle");
		}
		Person.Health = Spec.Health;
		Person.Skill = FMath::Clamp(Spec.Skill * Law.Difficulty(), 0.05f, 1.f);
		Person.Bravery = Spec.Bravery;
		Person.bEssential = bLeader;
		Person.bPersistent = true;
		Person.Seed = FMath::RandRange(1, 1 << 24);
		APawn* Body = People->SpawnNPC(Person);
		if (!Body)
		{
			continue;
		}
		const TSharedPtr<FBCLawMan> Man = MakeShared<FBCLawMan>();
		Man->Pawn = Body;
		Man->Name = Person.Name;
		Man->Agency = Order.Agency;
		Man->UnitId = Unit.Id;
		Man->Place = Index;
		Man->bEssential = bLeader;
		Man->bHunterMan = Order.Agency == EBCLawAgency::Hunter;
		Unit.Men.Add(Man);
		if (Vehicle && !Order.bOnFoot && Index < Seats)
		{
			Man->EnterCar(Unit.Car.Get(), Index);
		}
		else
		{
			Man->Order(EBCManTask::Hold, FVector::ZeroVector, nullptr);
		}
	}
	if (Vehicle && Order.bOnFoot)
	{
		Vehicle->SetLawDriveInput(0.f, 0.f, 1.f, true);
	}
	Law.Raise(TEXT("BC.Event.Law.Unit"), nullptr, Unit.Car.Get(), Order.Location, Spec.Id, static_cast<float>(Count));
	return Unit.Men.Num() > 0;
}

FBCLawUnit* FBCLawDirector::Spawn(const FBCUnitOrder& Order)
{
	const TSharedPtr<FBCLawUnit> Unit = MakeShared<FBCLawUnit>();
	Unit->Id = NextId++;
	Unit->Agency = Order.Agency;
	Unit->State = Order.State;
	Unit->TargetId = Order.TargetId;
	Unit->Region = BCLawTables::GetRegion(Order.Location);
	Unit->Post = Order.Location;
	Unit->PostYaw = Order.Yaw;
	Unit->Born = Law.Now();
	Units.Add(Unit);
	if (!Populate(*Unit, Order))
	{
		Remove(*Unit);
		return nullptr;
	}
	return Unit.Get();
}

bool FBCLawDirector::FindSpawnRoad(const FVector& Around, float Metres, const FVector* Prefer, FBCRoadHit& Out, float Unseen) const
{
	for (int32 Try = 0; Try < 10; ++Try)
	{
		FBCRoadHit Hit;
		const float Distance = Metres * FMath::FRandRange(0.85f, 1.35f) * BCMetre;
		if (!Law.Roads().RandomNear(Around, Distance, Try < 6 ? Prefer : nullptr, Hit) || !Law.FindGround(Hit.Point) || !Law.IsUnseen(Hit.Point, Unseen))
		{
			continue;
		}
		// The map knows roads that a small stage does not have. Nobody starts in the air.
		FHitResult Floor;
		if (!Law.GetWorld()->LineTraceSingleByObjectType(Floor, Hit.Point + FVector(0.0, 0.0, 300.0), Hit.Point - FVector(0.0, 0.0, 300.0), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(BCLawSpawnFloor), true)))
		{
			continue;
		}
		Hit.Point.Z = Floor.ImpactPoint.Z;
		bool bClear = true;
		for (const TSharedPtr<FBCLawUnit>& Unit : Units)
		{
			bClear &= !Unit->Car.IsValid() || BCLawDispatch::Metres(Unit->Car->GetActorLocation(), Hit.Point) > 9.0;
		}
		FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLawSpawnClear), false);
		if (bClear && !Law.GetWorld()->OverlapAnyTestByObjectType(Hit.Point + FVector(0.0, 0.0, 130.0), FQuat::Identity, FCollisionObjectQueryParams(FCollisionObjectQueryParams::AllDynamicObjects), FCollisionShape::MakeSphere(260.f), Query))
		{
			Out = Hit;
			return true;
		}
	}
	return false;
}

FBCLawUnit* FBCLawDirector::SpawnNear(EBCLawAgency Agency, const FVector& Around, float Metres, const FVector* Prefer, const FBCUnitOrder* Extra)
{
	FBCRoadHit Road;
	if (!FindSpawnRoad(Around, Metres, Prefer, Road))
	{
		return nullptr;
	}
	FVector Along = Road.Direction;
	if (FVector::DotProduct(Along, Around - Road.Point) < 0.0)
	{
		Along = -Along;
	}
	const FVector Right(-Along.Y, Along.X, 0.0);
	FBCUnitOrder Order = Extra ? *Extra : FBCUnitOrder();
	Order.Agency = Agency;
	Order.Location = Road.Point + Right * Road.Width * 0.22;
	Order.Yaw = static_cast<float>(Along.Rotation().Yaw);
	return Spawn(Order);
}

void FBCLawDirector::Investigate(const FVector& Where, float DelaySeconds)
{
	for (const TSharedPtr<FBCLawUnit>& Unit : Units)
	{
		if ((Unit->State == EBCUnitState::Investigate || (Unit->State == EBCUnitState::EnRoute && Unit->TargetId.IsNone())) && BCLawDispatch::Metres(Unit->Post, Where) < 150.0)
		{
			Unit->Post = Where;
			Unit->Until = 0.0;
			return;
		}
	}
	const UBCLawSettings* Settings = GetDefault<UBCLawSettings>();
	if (CountCars() >= Settings->MaxCarsTotal || CountMen() >= Settings->MaxOfficers)
	{
		return;
	}
	const TSharedPtr<FBCLawUnit> Unit = MakeShared<FBCLawUnit>();
	Unit->Id = NextId++;
	Unit->Agency = !Law.Witnesses().TownOf(Where, 60.f).IsNone() ? EBCLawAgency::Marshal : EBCLawAgency::Deputy;
	Unit->State = EBCUnitState::EnRoute;
	Unit->Region = BCLawTables::GetRegion(Where);
	Unit->Post = Where;
	Unit->Born = Law.Now();
	Unit->ArriveAt = Law.Now() + DelaySeconds + 4.0;
	Units.Add(Unit);
}

void FBCLawDirector::Arrive(FBCLawUnit& Unit)
{
	// Still on the way: it has no place in the world until it can appear out of everyone's sight.
	if (Law.Now() < Unit.ArriveAt)
	{
		return;
	}
	// A car that found no road out of sight has not come, and is not missing from its wave either.
	const auto Count = [this, &Unit](bool bCame)
	{
		const FBCOutlaw* Target = Unit.TargetId.IsNone() ? nullptr : Law.FindOutlaw(Unit.TargetId);
		const APawn* Body = Target ? Target->Pawn.Get() : nullptr;
		for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
		{
			const APawn* Other = Pair.Value->Pawn.Get();
			if (Body && Other && Pair.Value->WaveSize > 0 && BCLawDispatch::Metres(Body->GetActorLocation(), Other->GetActorLocation()) < 220.0)
			{
				Pair.Value->bWaveCame |= bCame;
				Pair.Value->WaveLeft = FMath::Min(Pair.Value->WaveSize, Pair.Value->WaveLeft + (bCame ? 0 : 1));
			}
		}
	};
	FVector Around = Unit.Post;
	FVector Heading = FVector::ZeroVector;
	float Metres = 150.f;
	FBCUnitOrder Order;
	Order.Agency = Unit.Agency;
	Order.State = EBCUnitState::Investigate;
	if (!Unit.TargetId.IsNone())
	{
		const FBCOutlaw* Target = Law.FindOutlaw(Unit.TargetId);
		if (!Target || Target->Shown < 1.f || Target->Custody != EBCCustody::Free || (Unit.IsLocal() && Target->Region != Unit.Region))
		{
			Unit.State = EBCUnitState::Leave;
			return;
		}
		// They go where they were sent. Only close by do they find the noise themselves: there is no set in their car that talks back.
		const APawn* Quarry = Target->bSeen ? Target->Pawn.Get() : nullptr;
		Around = Quarry && BCLawDispatch::Metres(Quarry->GetActorLocation(), Unit.Post) < 450.0 ? Quarry->GetActorLocation() : Unit.Post;
		const double Speed = Target->LastVelocity.Size2D();
		Metres = Speed > 1200.0 ? 210.f : 165.f;
		if (Speed > 800.0 && FMath::RandBool())
		{
			Heading = Target->LastVelocity;
		}
		Order.State = EBCUnitState::Chase;
		Order.TargetId = Unit.TargetId;
	}
	FBCRoadHit Road;
	// The longer it takes to find a hidden place, the nearer it may be.
	const double Late = Law.Now() - Unit.Born;
	if (!FindSpawnRoad(Around, Late > 20.0 ? Metres * 0.7f : Metres, Heading.IsNearlyZero() ? nullptr : &Heading, Road, Late > 20.0 ? 60.f : 95.f))
	{
		Unit.ArriveAt = Law.Now() + 0.7;
		if (Law.Now() - Unit.Born > 45.0)
		{
			Unit.State = EBCUnitState::Leave;
			Count(false);
		}
		return;
	}
	FVector Along = Road.Direction;
	if (FVector::DotProduct(Along, Around - Road.Point) < 0.0)
	{
		Along = -Along;
	}
	Order.Location = Road.Point + FVector(-Along.Y, Along.X, 0.0) * Road.Width * 0.22;
	Order.Yaw = static_cast<float>(Along.Rotation().Yaw);
	Unit.State = Order.State;
	Unit.InState = 0.f;
	Unit.Until = 0.0;
	const bool bCame = Populate(Unit, Order);
	if (!bCame)
	{
		Unit.State = EBCUnitState::Leave;
	}
	Count(bCame);
}

// ---- Who is needed

void FBCLawDirector::Staff()
{
	struct FCluster
	{
		FBCOutlaw* Lead = nullptr;
		TArray<FBCOutlaw*> People;
		float Heat = 0.f;
		int32 Have = 0;
	};
	const UBCLawSettings* Settings = GetDefault<UBCLawSettings>();
	const double Time = Law.Now();
	TArray<FCluster> Clusters;
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		FBCOutlaw& Outlaw = *Pair.Value;
		const APawn* Pawn = Outlaw.Pawn.Get();
		if (!Pawn || Outlaw.IsAway() || Outlaw.Shown < 1.f || Outlaw.Custody != EBCCustody::Free || Time < Outlaw.DispatchAt || !UBCLawSubsystem::BodyOf(Outlaw).bAlive)
		{
			continue;
		}
		FCluster* Joined = Clusters.FindByPredicate([Pawn](const FCluster& Cluster) { return BCLawDispatch::Metres(Cluster.Lead->Pawn->GetActorLocation(), Pawn->GetActorLocation()) < 220.0; });
		if (!Joined)
		{
			Joined = &Clusters.AddDefaulted_GetRef();
			Joined->Lead = &Outlaw;
		}
		Joined->People.Add(&Outlaw);
		if (Outlaw.Shown > Joined->Heat)
		{
			Joined->Heat = Outlaw.Shown;
			Joined->Lead = &Outlaw;
		}
	}
	const int32 CarLimit = FMath::Min(Settings->MaxCars + 2 * FMath::Max(0, Clusters.Num() - 1), Settings->MaxCarsTotal);
	for (FCluster& Cluster : Clusters)
	{
		TMap<EBCLawAgency, int32> Present;
		for (const TSharedPtr<FBCLawUnit>& Unit : Units)
		{
			if (!IsAlive(*Unit) || Unit->State == EBCUnitState::Leave || Unit->State == EBCUnitState::Stakeout || Unit->State == EBCUnitState::Script || Unit->State == EBCUnitState::Investigate)
			{
				continue;
			}
			const bool bSentHere = Cluster.People.ContainsByPredicate([&Unit](const FBCOutlaw* Outlaw) { return Outlaw->Id == Unit->TargetId; });
			if (bSentHere || (Unit->State != EBCUnitState::EnRoute && BCLawDispatch::Metres(PlaceOf(*Unit), Cluster.Lead->Pawn->GetActorLocation()) < 350.0))
			{
				++Cluster.Have;
				++Present.FindOrAdd(Unit->Agency);
			}
		}
		FBCOutlaw& Lead = *Cluster.Lead;
		if (Time < Lead.NextUnitAt)
		{
			continue;
		}
		const IBCWordInterface* Word = IBCWordInterface::Get(Law.GetWorld());
		if (Word && !Cluster.People.ContainsByPredicate([Word](const FBCOutlaw* Outlaw) { return Word->OfficeStars(Word->OfficeAt(Outlaw->LastSeen), Outlaw->Id) > 0.f; }))
		{
			// The office here has not been told. Those who are after them already have to manage alone.
			Lead.NextUnitAt = Time + 2.0;
			continue;
		}
		const int32 Stars = FMath::Clamp(FMath::FloorToInt32(Cluster.Heat), 1, 5);
		TArray<EBCLawAgency> Wanted = BCLawTables::GetResponse(Stars);
		// More friends, more men: one car for every two wanted people after the first two.
		for (int32 Extra = 0; Extra < (Cluster.People.Num() - 1) / 2; ++Extra)
		{
			Wanted.Add(Stars >= 3 ? EBCLawAgency::State : EBCLawAgency::Deputy);
		}
		// Friends who split up split the police as well: the same men for both cars, not as many again for each.
		int32 Parts = 1;
		for (const FCluster& Other : Clusters)
		{
			Parts += &Other != &Cluster && Lead.CrewId != 0 && Other.Lead->CrewId == Lead.CrewId && BCLawDispatch::Metres(Other.Lead->Pawn->GetActorLocation(), Lead.Pawn->GetActorLocation()) < 2500.0 ? 1 : 0;
		}
		if (Parts > 1)
		{
			Wanted.SetNum(FMath::Max(1, FMath::DivideAndRoundUp(Wanted.Num(), Parts)));
			for (FBCOutlaw* Outlaw : Cluster.People)
			{
				Outlaw->WaveSize = FMath::Min(Outlaw->WaveSize, Wanted.Num());
				Outlaw->WaveLeft = FMath::Min(Outlaw->WaveLeft, Wanted.Num());
			}
		}
		const FName Town = Law.Witnesses().TownOf(Lead.LastSeen, 0.f);
		const bool bCut = !Town.IsNone() && !Law.Witnesses().IsTrunkUp(Town);
		if (bCut)
		{
			// Nobody can ring the next town for help.
			Wanted.SetNum(FMath::Max(1, FMath::DivideAndRoundUp(Wanted.Num(), 2)));
		}
		// One wave at a time. Whoever has beaten it, or got away from it, has a moment to breathe before the next: time to load, to help a friend up, to be gone.
		// The file of one of them speaks for all who are here.
		for (const FBCOutlaw* Outlaw : Cluster.People)
		{
			if (Outlaw->WaveSize > Lead.WaveSize)
			{
				Lead.WaveSize = Outlaw->WaveSize;
				Lead.WaveLeft = Outlaw->WaveLeft;
			}
			Lead.bWaveCame |= Outlaw->bWaveCame;
		}
		const auto Share = [&Cluster, &Lead]()
		{
			for (FBCOutlaw* Outlaw : Cluster.People)
			{
				Outlaw->WaveSize = Lead.WaveSize;
				Outlaw->WaveLeft = Lead.WaveLeft;
				Outlaw->NextUnitAt = FMath::Max(Outlaw->NextUnitAt, Lead.NextUnitAt);
			}
		};
		if (Wanted.Num() > Lead.WaveSize)
		{
			// The first, or a worse crime: the men who are missing come at once.
			Lead.WaveLeft += Wanted.Num() - Lead.WaveSize;
			Lead.WaveSize = Wanted.Num();
			Share();
		}
		if (Lead.WaveLeft <= 0)
		{
			if (Cluster.Have > 0)
			{
				Lead.NextUnitAt = Time + 2.0;
				continue;
			}
			Lead.WaveLeft = Lead.WaveSize;
			Lead.NextUnitAt = Time + (Lead.bWaveCame ? (31.5 - 1.5 * Stars) * (bCut ? 1.6 : 1.0) : 2.0);
			Share();
			// The line under the stars says that more are coming: no words of its own.
			for (FBCOutlaw* Outlaw : Cluster.People)
			{
				Outlaw->bWaveCame = false;
			}
			continue;
		}
		if (Cluster.Have >= Wanted.Num() || CountCars() >= CarLimit || CountMen() >= Settings->MaxOfficers - 1)
		{
			Lead.NextUnitAt = Time + 2.0;
			continue;
		}
		EBCLawAgency Choice = Wanted[FMath::RandHelper(Wanted.Num())];
		TMap<EBCLawAgency, int32> Needed;
		for (const EBCLawAgency Agency : Wanted)
		{
			const int32 Need = ++Needed.FindOrAdd(Agency);
			if (Present.FindRef(Agency) < Need)
			{
				Choice = Agency;
				break;
			}
		}
		if (Choice == EBCLawAgency::Posse && Law.Courts().LocalOpinion(Lead.Id, Lead.Pawn->GetActorLocation()) > 0.4f)
		{
			// Nobody here will ride against them.
			Choice = EBCLawAgency::State;
		}

		// How far the nearest police station is decides how soon they come.
		double Station = 900.0;
		const UGameInstance* GameInstance = Law.GetWorld()->GetGameInstance();
		if (const UBCDataSubsystem* Data = GameInstance ? GameInstance->GetSubsystem<UBCDataSubsystem>() : nullptr)
		{
			for (const TPair<FName, FBCLocation>& Pair : Data->GetLocations())
			{
				if (Pair.Value.Type == TEXT("police"))
				{
					Station = FMath::Min(Station, BCLawDispatch::Metres(Pair.Value.Position, Lead.LastSeen));
				}
			}
		}
		const TSharedPtr<FBCLawUnit> Unit = MakeShared<FBCLawUnit>();
		Unit->Id = NextId++;
		Unit->Agency = Choice;
		Unit->State = EBCUnitState::EnRoute;
		Unit->TargetId = Cluster.People[FMath::RandHelper(Cluster.People.Num())]->Id;
		Unit->Region = Lead.Region.IsNone() ? BCLawTables::GetRegion(Lead.Pawn->GetActorLocation()) : Lead.Region;
		Unit->Post = Lead.LastSeen;
		Unit->Born = Time;
		Unit->ArriveAt = Time + FMath::Clamp(Station / 60.0, 0.5, 12.0) * (bCut ? 2.4 : 1.0);
		Units.Add(Unit);
		Lead.NextUnitAt = Time + (9.5 - Stars * 1.1) * (bCut ? 2.4 : 1.0);
		--Lead.WaveLeft;
		Share();
	}
}

void FBCLawDirector::SeeToIt(float DeltaTime)
{
	const double Time = Law.Now();
	UWorld* World = Law.GetWorld();
	TArray<FName> Ids;
	Law.GetOutlaws().GetKeys(Ids);
	for (const FName Id : Ids)
	{
		FBCOutlaw* Outlaw = Law.FindOutlaw(Id);
		APawn* Pawn = Outlaw ? Outlaw->Pawn.Get() : nullptr;
		if (!Pawn || !Outlaw->bPlayer || Outlaw->IsAway() || Outlaw->Shown < 1.f || Outlaw->Custody != EBCCustody::Free || !UBCLawSubsystem::BodyOf(*Outlaw).bAlive)
		{
			if (Outlaw)
			{
				Outlaw->WaitsFor = Outlaw->StandOff = 0.f;
			}
			continue;
		}
		const IBCCombatantInterface* Body = IBCCombatantInterface::Get(Pawn);
		if (!Outlaw->bGaveUp && Body && Body->GetCondition() == EBCCondition::Surrendered)
		{
			// The hands went up before anybody was wanted.
			Law.Custody().Surrender(*Outlaw);
		}
		// Whoever gives up is told on. Of the others the law knows only where they were seen last.
		const FVector Where = Outlaw->bGaveUp ? Pawn->GetActorLocation() : Outlaw->LastSeen;
		bool bThere = false;
		for (const TSharedPtr<FBCLawUnit>& Unit : Units)
		{
			for (const TSharedPtr<FBCLawMan>& Man : Unit->Men)
			{
				bThere |= Man.IsValid() && Man->IsActive() && !Man->GetCar() && BCLawDispatch::Metres(Man->GetActorLocation(), Where) < 45.0;
			}
		}
		if (!Outlaw->bGaveUp || Outlaw->ArrestProgress > 0.f)
		{
			Outlaw->StandOff = 0.f;
		}
		else if (bThere)
		{
			// Behind a wall or a river he is near and no use.
			Outlaw->StandOff += DeltaTime;
			bThere = Outlaw->StandOff < 40.f;
		}
		const IBCWordInterface* Word = IBCWordInterface::Get(World);
		const bool bTold = Outlaw->bGaveUp || !Word || Word->OfficeStars(Word->OfficeAt(Where), Id) > 0.f;
		Outlaw->WaitsFor = bThere || !bTold || (!Outlaw->bGaveUp && Time - Outlaw->PursuitStart > 150.0) ? 0.f : Outlaw->WaitsFor + DeltaTime;
		// In the small game nobody stands there longer than a quarter of a minute (FBCLawCustody).
		if (Outlaw->WaitsFor < (Outlaw->bGaveUp ? (BCTestMap::IsTownGame(World) ? 2.f : 25.f) : 70.f) || CountMen() > GetDefault<UBCLawSettings>()->MaxOfficers + 2)
		{
			continue;
		}

		FVector Best = FVector::ZeroVector;
		bool bFound = false;
		const double First = FMath::FRandRange(0.0, UE_DOUBLE_TWO_PI);
		for (int32 Try = 0; Try < 48 && !bFound; ++Try)
		{
			const double Angle = First + Try * UE_DOUBLE_TWO_PI / 8.0;
			const double Away = 6500.0 - 1000.0 * (Try / 8 % 4);
			FVector Point = Where + FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.0) * Away;
			FHitResult Floor;
			const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLawOnFoot), true);
			if (!Law.FindGround(Point) || FMath::Abs(Point.Z - Where.Z) > 1200.0
				|| !World->LineTraceSingleByObjectType(Floor, Point + FVector(0.0, 0.0, 250.0), Point - FVector(0.0, 0.0, 250.0), FCollisionObjectQueryParams(ECC_WorldStatic), Query) || Floor.bStartPenetrating || Floor.ImpactNormal.Z < 0.75
				|| World->OverlapBlockingTestByChannel(Floor.ImpactPoint + FVector(0.0, 0.0, 115.0), FQuat::Identity, ECC_Pawn, FCollisionShape::MakeCapsule(90.f, 95.f), Query))
			{
				continue;
			}
			// No hidden place, nobody comes: again in a few seconds, when the player has moved or looked away.
			bFound = Law.IsUnseen(Floor.ImpactPoint, 30.f);
			Best = Floor.ImpactPoint;
		}
		if (!bFound)
		{
			Outlaw->WaitsFor -= 5.f;
			continue;
		}
		Outlaw->WaitsFor = Outlaw->StandOff = 0.f;
		FBCUnitOrder Order;
		Order.Agency = !Law.Witnesses().TownOf(Where, 60.f).IsNone() ? EBCLawAgency::Marshal : EBCLawAgency::Deputy;
		Order.State = EBCUnitState::Chase;
		Order.TargetId = Id;
		Order.Location = Best;
		Order.Yaw = static_cast<float>((Where - Best).Rotation().Yaw);
		Order.Men = 2;
		Order.bCar = false;
		Order.bOnFoot = true;
		if (FBCLawUnit* Unit = Spawn(Order))
		{
			Unit->Region = Outlaw->Region.IsNone() ? Unit->Region : Outlaw->Region;
			Law.MoveSearch(*Outlaw, Where, 25.f);
		}
		UE_LOG(LogBC, Log, TEXT("Law: nobody had come for %s, two men come on foot from %.0f m."), *Id.ToString(), BCLawDispatch::Metres(Best, Where));
	}
}

// ---- Roadblocks

bool FBCLawDirector::PlaceRoadblock(const FBCRoadHit& Where, EBCLawAgency Agency, bool bNails, FName TargetId)
{
	UWorld* World = Law.GetWorld();
	const float Width = FMath::Clamp(Where.Width, 600.f, 1200.f);
	const int32 Open = FMath::RandBool() ? 1 : -1;
	// X towards the oncoming car, Y across the road.
	const FVector Towards = -Where.Direction;
	const FVector Across(-Towards.Y, Towards.X, 0.0);
	const FTransform Transform(Towards.Rotation(), Where.Point);
	ABCLawRoadblock* Block = World->SpawnActorDeferred<ABCLawRoadblock>(ABCLawRoadblock::StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Block)
	{
		return false;
	}
	Block->Setup(Width, Open, bNails);
	Block->FinishSpawning(Transform);

	const auto At = [this, &Where, &Towards, &Across](double Forward, double Side)
	{
		FVector Point = Where.Point + Towards * Forward + Across * Side;
		FVector Ground = Point;
		if (Law.FindGround(Ground) && FMath::Abs(Ground.Z - Point.Z) < 400.0)
		{
			Point = Ground;
		}
		return Point;
	};
	const double RoadYaw = Towards.Rotation().Yaw;
	FBCUnitOrder First;
	First.Agency = Agency;
	First.State = EBCUnitState::Hold;
	First.TargetId = TargetId;
	First.bOnFoot = true;
	First.Location = At(0.0, -Open * 140.0);
	First.Yaw = static_cast<float>(RoadYaw + 90.0 + Open * 14.0);
	FBCLawUnit* Placed = Spawn(First);
	if (Placed)
	{
		Placed->Post = At(-340.0, -Open * 180.0);
		Placed->PostYaw = static_cast<float>(RoadYaw);
		Placed->Roadblock = Block;
	}
	if (CountCars() < GetDefault<UBCLawSettings>()->MaxCarsTotal)
	{
		FBCUnitOrder Second = First;
		Second.Agency = Agency == EBCLawAgency::Ranger ? EBCLawAgency::State : Agency;
		Second.Men = 2;
		Second.Location = At(-550.0, Open * (Width * 0.5 + 260.0));
		Second.Yaw = static_cast<float>(RoadYaw + 90.0 - Open * 28.0);
		if (FBCLawUnit* Other = Spawn(Second))
		{
			Other->Post = At(-840.0, Open * (Width * 0.5 + 220.0));
			Other->PostYaw = static_cast<float>(RoadYaw);
			Other->Roadblock = Block;
		}
	}
	FBlock& Entry = Blocks.AddDefaulted_GetRef();
	Entry.Actor = Block;
	Entry.Born = Law.Now();
	++Law.Stats.Roadblocks;
	if (IBCAIService* People = IBCAIService::Get(World))
	{
		// Ordinary traffic turns round instead of piling up.
		People->CloseRoad(Where.Point, 1800.f, 180.f);
	}
	Law.Raise(TEXT("BC.Event.Law.Roadblock"), nullptr, Block, Where.Point, TargetId);
	return true;
}

void FBCLawDirector::PlanRoadblocks()
{
	const double Time = Law.Now();
	for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
	{
		FBCOutlaw& Outlaw = *Pair.Value;
		const AActor* Car = Outlaw.Shown >= 3.f && Outlaw.Custody == EBCCustody::Free ? UBCLawSubsystem::CarOf(Outlaw) : nullptr;
		if (!Car || Time < Outlaw.NextBlockAt || Time - Outlaw.SeenTime > 9.0)
		{
			continue;
		}
		Outlaw.NextBlockAt = Time + 3.0;
		const FVector Velocity = Car->GetVelocity();
		const double Speed = Velocity.Size2D() / 100.0;
		if (Speed < 9.0 || CountMen() > GetDefault<UBCLawSettings>()->MaxOfficers - 4)
		{
			continue;
		}
		int32 Near = 0;
		for (const FBlock& Block : Blocks)
		{
			Near += Block.Actor.IsValid() && BCLawDispatch::Metres(Block.Actor->GetActorLocation(), Car->GetActorLocation()) < 700.0 ? 1 : 0;
		}
		FBCRoadHit Spot;
		if (Near >= (Outlaw.Shown >= 4.f ? 2 : 1) || !Law.Roads().Ahead(Car->GetActorLocation(), Velocity, static_cast<float>(FMath::Clamp(Speed * 13.0, 210.0, 340.0)) * BCMetre, Spot))
		{
			continue;
		}
		const IBCWordInterface* Word = IBCWordInterface::Get(Law.GetWorld());
		if (Word && Word->OfficeStars(Word->OfficeAt(Spot.Point), Outlaw.Id) <= 0.f)
		{
			// A roadblock needs somebody who has been rung up.
			continue;
		}
		if (BCLawTables::GetRegion(Spot.Point) != Outlaw.Region || !Law.FindGround(Spot.Point) || !Law.IsUnseen(Spot.Point, 150.f))
		{
			continue;
		}
		const EBCLawAgency Agency = Outlaw.Shown >= 5.f ? EBCLawAgency::Guard : Outlaw.Shown >= 4.f ? EBCLawAgency::Ranger : EBCLawAgency::State;
		if (PlaceRoadblock(Spot, Agency, Outlaw.Shown >= 4.f, Outlaw.Id))
		{
			const double Rest = FMath::FRandRange(38.0, 60.0) - Outlaw.Shown * 4.0;
			// Everyone in the same car or beside it shares the one block.
			for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Other : Law.GetOutlaws())
			{
				if (Other.Value->Pawn.IsValid() && BCLawDispatch::Metres(Other.Value->Pawn->GetActorLocation(), Car->GetActorLocation()) < 220.0)
				{
					Other.Value->NextBlockAt = Time + Rest;
				}
			}
		}
	}
}

void FBCLawDirector::LiftRoadblock(ABCLawRoadblock* Block)
{
	for (const TSharedPtr<FBCLawUnit>& Unit : Units)
	{
		if (Unit->Roadblock.Get() == Block)
		{
			Unit->Roadblock = nullptr;
			if (Unit->State == EBCUnitState::Hold)
			{
				Unit->State = EBCUnitState::Chase;
				Unit->InState = 0.f;
			}
		}
	}
	if (Block)
	{
		if (IBCAIService* People = IBCAIService::Get(Law.GetWorld()))
		{
			People->CloseRoad(Block->GetActorLocation(), 1800.f, 0.f);
		}
		Block->Destroy();
	}
}

// ---- Going home

void FBCLawDirector::StandDown(FName TargetId)
{
	for (const TSharedPtr<FBCLawUnit>& Unit : Units)
	{
		if (Unit->TargetId != TargetId || Unit->State == EBCUnitState::Stakeout || Unit->State == EBCUnitState::Script)
		{
			continue;
		}
		// Somebody else here may still be wanted.
		if (const FBCOutlaw* Other = Law.TargetFor(PlaceOf(*Unit), Unit->Region, !Unit->IsLocal(), true))
		{
			Unit->TargetId = Other->Id;
			continue;
		}
		Unit->State = EBCUnitState::Leave;
		Unit->InState = 0.f;
		Unit->bHasBeat = false;
	}
}

void FBCLawDirector::StateLine(const FBCOutlaw& Outlaw, FName From)
{
	for (const TSharedPtr<FBCLawUnit>& Unit : Units)
	{
		if (!Unit->IsLocal() || Unit->TargetId != Outlaw.Id || Unit->Region != From || Unit->State == EBCUnitState::Script)
		{
			continue;
		}
		for (const TSharedPtr<FBCLawMan>& Man : Unit->Men)
		{
			if (Man.IsValid() && Man->IsActive())
			{
				Man->Say(FMath::RandBool() ? TEXT("That's the state line! We have to stop here!") : TEXT("They've left the state! We can't follow them!"));
				break;
			}
		}
	}
	StandDown(Outlaw.Id);
}

void FBCLawDirector::Tidy(float DeltaTime)
{
	for (int32 Index = Blocks.Num() - 1; Index >= 0; --Index)
	{
		FBlock& Block = Blocks[Index];
		ABCLawRoadblock* Actor = Block.Actor.Get();
		if (!Actor)
		{
			Blocks.RemoveAt(Index);
			continue;
		}
		double Nearest = 1.0e9;
		bool bComing = false;
		for (const TPair<FName, TSharedPtr<FBCOutlaw>>& Pair : Law.GetOutlaws())
		{
			const APawn* Pawn = Pair.Value->Pawn.Get();
			if (!Pawn || Pair.Value->Shown < 1.f)
			{
				continue;
			}
			const FVector To = Actor->GetActorLocation() - Pawn->GetActorLocation();
			const double Distance = To.Size2D() / 100.0;
			Nearest = FMath::Min(Nearest, Distance);
			const AActor* Car = UBCLawSubsystem::CarOf(*Pair.Value);
			const FVector Velocity = Car ? Car->GetVelocity() : Pawn->GetVelocity();
			bComing |= Distance < 260.0 || (Distance < 600.0 && FVector::DotProduct(Velocity, To) > 0.0);
		}
		Block.bPassed |= Nearest < 55.0;
		const bool bUnseen = Law.IsUnseen(Actor->GetActorLocation(), 60.f);
		const double Age = Law.Now() - Block.Born;
		if ((Block.bPassed && Nearest > 75.0 && (bUnseen || Nearest > 170.0)) || (!bComing && bUnseen && Age > 6.0))
		{
			LiftRoadblock(Actor);
			Blocks.RemoveAt(Index);
		}
	}

	for (int32 Index = Units.Num() - 1; Index >= 0; --Index)
	{
		if (!Units.IsValidIndex(Index))
		{
			continue;
		}
		const TSharedPtr<FBCLawUnit> Unit = Units[Index];
		if (Unit->State == EBCUnitState::EnRoute)
		{
			continue;
		}
		if (Unit->Roadblock.IsValid())
		{
			continue;
		}
		const FVector Where = PlaceOf(*Unit);
		const float Player = Law.NearestPlayer(Where);
		bool bUnseen = Law.IsUnseen(Where, 70.f) && (!Unit->Car.IsValid() || Law.IsUnseen(Unit->Car->GetActorLocation(), 70.f));
		// All go together, so nobody may see any of them, not only the first.
		for (const TSharedPtr<FBCLawMan>& Man : Unit->Men)
		{
			bUnseen = bUnseen && (!Man.IsValid() || !Man->IsUp() || Law.IsUnseen(Man->GetActorLocation(), 70.f));
		}
		const bool bAlive = IsAlive(*Unit);
		const bool bPosted = Unit->State == EBCUnitState::Stakeout || Unit->State == EBCUnitState::Script;
		Unit->FarFor = Player > 330.f && !bPosted ? Unit->FarFor + DeltaTime : 0.f;
		const bool bAbandoned = Unit->State == EBCUnitState::Leave && Unit->Men.IsEmpty() && !Unit->Car.IsValid();
		if (bAbandoned || Player > 900.f || (Unit->State == EBCUnitState::Leave && ((bUnseen && Player > 75.f) || Player > 260.f)) || (!bAlive && bUnseen && Player > 90.f) || (Unit->FarFor > 12.f && bUnseen))
		{
			Remove(*Unit);
		}
	}
}

void FBCLawDirector::DealSlots()
{
	TMap<FName, TArray<FBCLawUnit*>> Hunts;
	for (const TSharedPtr<FBCLawUnit>& Unit : Units)
	{
		if (Unit->State == EBCUnitState::Chase && Unit->Car.IsValid() && DriverOf(*Unit))
		{
			if (const FBCOutlaw* Target = Law.TargetFor(Unit->Car->GetActorLocation(), Unit->Region, !Unit->IsLocal(), true))
			{
				Unit->TargetId = Target->Id;
				// People in one car are one quarry.
				const AActor* Car = UBCLawSubsystem::CarOf(*Target);
				Hunts.FindOrAdd(Car ? FName(*Car->GetName()) : Target->Id).Add(Unit.Get());
			}
		}
	}
	for (TPair<FName, TArray<FBCLawUnit*>>& Hunt : Hunts)
	{
		const FBCOutlaw* Target = Law.FindOutlaw(Hunt.Value[0]->TargetId);
		if (!Target || !Target->Pawn.IsValid())
		{
			continue;
		}
		const FVector Quarry = Target->Pawn->GetActorLocation();
		Hunt.Value.Sort([&Quarry](const FBCLawUnit& Left, const FBCLawUnit& Right) { return FVector::DistSquared2D(Left.Car->GetActorLocation(), Quarry) < FVector::DistSquared2D(Right.Car->GetActorLocation(), Quarry); });
		for (int32 Index = 0; Index < Hunt.Value.Num(); ++Index)
		{
			Hunt.Value[Index]->Slot = Index;
		}
	}
}

// ---- Orders for one carload

void FBCLawDirector::GetOutOfCar(FBCLawUnit& Unit, bool bDriverStays)
{
	for (const TSharedPtr<FBCLawMan>& Man : Unit.Men)
	{
		if (Man.IsValid() && Man->GetCar() && !(bDriverStays && Man->SeatIndex == 0))
		{
			Man->LeaveCar();
			Man->bBoarding = false;
		}
	}
	if (!bDriverStays)
	{
		if (IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Unit.Car.Get()))
		{
			Vehicle->SetLawDriveInput(0.f, 0.f, 1.f, true);
			Vehicle->SetSiren(false);
		}
	}
	Unit.Mind.Mode = EBCDriveMode::None;
	Unit.MountFor = 0.f;
}

void FBCLawDirector::Run(FBCLawUnit& Unit, float DeltaTime)
{
	Unit.InState += DeltaTime;
	if (Unit.State == EBCUnitState::EnRoute)
	{
		Arrive(Unit);
		return;
	}
	AActor* Car = Unit.Car.Get();
	const IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Car);
	const bool bCarWorks = Vehicle && Vehicle->IsVehicleDriveable();
	const double CarSpeed = Car ? Car->GetVelocity().Size2D() / 100.0 : 0.0;
	bool bAnyInside = false;
	bool bAnyOutside = false;
	for (const TSharedPtr<FBCLawMan>& Man : Unit.Men)
	{
		if (Man.IsValid() && Man->IsActive())
		{
			(Man->GetCar() ? bAnyInside : bAnyOutside) = true;
		}
	}
	if (!bAnyInside && !bAnyOutside)
	{
		return;
	}
	const bool bDriver = bCarWorks && DriverOf(Unit) != nullptr;
	if (bAnyInside && (!bDriver || !bCarWorks) && CarSpeed < 6.0)
	{
		GetOutOfCar(Unit, false);
		return;
	}
	if (Unit.State == EBCUnitState::Script)
	{
		return;
	}
	if (Unit.State == EBCUnitState::Leave)
	{
		GoHome(Unit, DeltaTime);
		return;
	}

	const FVector Here = bAnyInside && Car ? Car->GetActorLocation() : PlaceOf(Unit);
	FBCOutlaw* Target = Law.IsSuppressed() ? nullptr : Law.TargetFor(Here, Unit.Region, !Unit.IsLocal(), true);
	const double Distance = Target ? BCLawDispatch::Metres(Target->Pawn->GetActorLocation(), Here) : 1.0e9;

	if (Unit.State == EBCUnitState::Hold)
	{
		if (Target && Target->bSeen && Distance < 70.0)
		{
			Unit.bSawTarget = true;
		}
		if (Unit.bSawTarget && Distance > 85.0)
		{
			Unit.State = EBCUnitState::Chase;
			Unit.InState = 0.f;
		}
		return;
	}
	if (Unit.State == EBCUnitState::Stakeout)
	{
		if (Target && Target->bSeen && Distance < 160.0)
		{
			Unit.State = EBCUnitState::Chase;
			Unit.InState = 0.f;
		}
		else if (Unit.Until > 0.0 && Law.Now() > Unit.Until && Law.IsUnseen(Here, 40.f))
		{
			Unit.State = EBCUnitState::Leave;
			Unit.InState = 0.f;
		}
		else if (bDriver)
		{
			DriveHalt(Unit);
		}
		return;
	}
	if (Unit.State == EBCUnitState::Investigate)
	{
		if (Target && Distance < 160.0)
		{
			Unit.State = EBCUnitState::Chase;
			Unit.TargetId = Target->Id;
			Unit.InState = 0.f;
			return;
		}
		if (bDriver)
		{
			if (DriveRoad(Unit, Unit.Post, 17.f, DeltaTime, 16.f))
			{
				DriveHalt(Unit);
				if (CarSpeed < 1.5)
				{
					GetOutOfCar(Unit, false);
					Unit.Until = Law.Now() + 45.0;
				}
			}
			else if (Unit.InState > 90.f)
			{
				Unit.State = EBCUnitState::Leave;
				Unit.InState = 0.f;
			}
		}
		else if (Unit.Until > 0.0 && Law.Now() > Unit.Until)
		{
			Unit.State = EBCUnitState::Leave;
			Unit.InState = 0.f;
		}
		return;
	}
	if (!Target)
	{
		if (Law.Custody().HeldNear(Here, 90.f))
		{
			// An arrest is being made: wait for it.
			if (bDriver)
			{
				DriveHalt(Unit);
				if (CarSpeed < 1.6)
				{
					GetOutOfCar(Unit, Unit.Agency == EBCLawAgency::Guard);
				}
			}
		}
		else if (!Law.IsSuppressed())
		{
			Unit.State = EBCUnitState::Leave;
			Unit.InState = 0.f;
		}
		else if (bDriver)
		{
			DriveHalt(Unit);
		}
		return;
	}

	// Chase
	const AActor* TargetCar = UBCLawSubsystem::CarOf(*Target);
	const double TargetSpeed = (TargetCar ? TargetCar->GetVelocity() : Target->Pawn->GetVelocity()).Size2D() / 100.0;
	const FBCAgencySpec& Spec = BCLawTables::GetAgency(Unit.Agency);
	if (bDriver)
	{
		if (Target->bSeen)
		{
			Unit.bHasBeat = false;
			Pursue(Unit, *Target, DeltaTime);
			Unit.Mind.StillFor = TargetSpeed < 3.0 && Distance < (Spec.bArmour ? 26.0 : 24.0) ? Unit.Mind.StillFor + DeltaTime : 0.f;
			if (Unit.Mind.Mode == EBCDriveMode::Halt && CarSpeed < 1.6 && (Unit.Mind.StillFor > 0.35f || !TargetCar))
			{
				GetOutOfCar(Unit, Spec.bArmour);
			}
			else if ((Unit.Mind.Jams > 4.f && Distance < 70.0) || (Unit.Mind.Jams >= 2.f && Distance < 45.0))
			{
				Unit.Mind.Jams = 0.f;
				GetOutOfCar(Unit, false);
			}
		}
		else
		{
			Patrol(Unit, *Target, DeltaTime);
		}
	}
	// On foot: back in when they drive away.
	if (bAnyOutside && bCarWorks)
	{
		const APawn* Wheel = Vehicle->GetVehicleDriver();
		const bool bStolen = Wheel && !FindMan(Wheel);
		const bool bAway = !bStolen && ((TargetCar && TargetSpeed > 5.0 && Distance > 20.0) || (Target->bSeen && Distance > 75.0) || (!Target->bSeen && Law.Now() - Target->SeenTime > 7.0 && FMath::Fmod(Unit.InState, 40.f) > 26.f));
		Unit.MountFor = bAway ? Unit.MountFor + DeltaTime : FMath::Max(0.f, Unit.MountFor - DeltaTime * 2.f);
		const bool bBoard = Unit.MountFor > 0.7f;
		for (const TSharedPtr<FBCLawMan>& Man : Unit.Men)
		{
			if (Man->IsActive() && !Man->GetCar())
			{
				Man->bBoarding = bBoard;
				if (bBoard && bDriver && Unit.MountFor < 7.f && BCLawDispatch::Metres(Man->GetActorLocation(), Car->GetActorLocation()) < 14.0)
				{
					DriveHalt(Unit);
				}
			}
		}
	}
}

void FBCLawDirector::Patrol(FBCLawUnit& Unit, FBCOutlaw& Target, float DeltaTime)
{
	AActor* Car = Unit.Car.Get();
	const FVector Here = Car->GetActorLocation();
	Unit.BeatFor -= DeltaTime;
	if (!Unit.bHasBeat || BCLawDispatch::Metres(Here, Unit.Beat) < 14.0 || Unit.BeatFor <= 0.f)
	{
		const bool bFirst = !Unit.bHasBeat && BCLawDispatch::Metres(Here, Target.LastSeen) > 25.0;
		Unit.bHasBeat = true;
		Unit.BeatFor = 22.f;
		FBCRoadHit Hit;
		if (!bFirst && Law.Roads().RandomNear(Target.ZoneCentre, FMath::FRandRange(20.f, FMath::Max(30.f, Target.ZoneRadius * 0.8f)) * BCMetre, nullptr, Hit))
		{
			Unit.Beat = Hit.Point;
		}
		else
		{
			Unit.Beat = bFirst ? Target.LastSeen : Target.ZoneCentre;
		}
		if (!bFirst && FMath::FRand() < 0.3f && BCLawDispatch::Metres(Here, Target.ZoneCentre) < Target.ZoneRadius)
		{
			// Some get out and walk the ditches.
			GetOutOfCar(Unit, true);
			DriveHalt(Unit);
			return;
		}
	}
	DriveRoad(Unit, Unit.Beat, Unit.InState < 40.f ? 24.f : 11.f, DeltaTime, 8.f);
}

void FBCLawDirector::GoHome(FBCLawUnit& Unit, float DeltaTime)
{
	AActor* Car = Unit.Car.Get();
	IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Car);
	if (!Vehicle)
	{
		return;
	}
	Vehicle->SetSiren(false);
	if (Unit.InState <= DeltaTime)
	{
		// Not on to the place where they were still looking a moment ago: that is where the player hides.
		Unit.bHasBeat = false;
	}
	const APawn* Wheel = Vehicle->GetVehicleDriver();
	const bool bUsable = Vehicle->IsVehicleDriveable() && (!Wheel || FindMan(Wheel));
	bool bWaiting = false;
	for (const TSharedPtr<FBCLawMan>& Man : Unit.Men)
	{
		if (Man->IsActive() && !Man->GetCar())
		{
			const bool bNear = BCLawDispatch::Metres(Man->GetActorLocation(), Car->GetActorLocation()) < 90.0;
			Man->bBoarding = bUsable && bNear && Unit.InState < 45.f;
			bWaiting |= Man->bBoarding;
		}
	}
	if (!DriverOf(Unit))
	{
		return;
	}
	if (bWaiting && Unit.InState < 16.f)
	{
		DriveHalt(Unit);
		return;
	}
	if (!Unit.bHasBeat)
	{
		FBCRoadHit Hit;
		Unit.bHasBeat = true;
		Unit.Beat = Law.Roads().RandomNear(Car->GetActorLocation(), 42000.f, nullptr, Hit) ? Hit.Point : Car->GetActorLocation() + Car->GetActorForwardVector() * 30000.0;
		// The map knows roads that the town by itself does not have. Nobody drives off the edge of the ground.
		for (int32 Try = 0; Try < 16 && BCTestMap::IsTownGame(Law.GetWorld()); ++Try)
		{
			FHitResult Floor;
			if (Law.GetWorld()->LineTraceSingleByObjectType(Floor, Unit.Beat + FVector(0.0, 0.0, 3000.0), Unit.Beat - FVector(0.0, 0.0, 3000.0), FCollisionObjectQueryParams(ECC_WorldStatic), FCollisionQueryParams(SCENE_QUERY_STAT(BCLawHomeFloor), true)))
			{
				break;
			}
			Unit.Beat = Law.Roads().RandomNear(Car->GetActorLocation(), 40000.f - 2000.f * Try, nullptr, Hit) ? Hit.Point : Car->GetActorLocation();
		}
	}
	if (DriveRoad(Unit, Unit.Beat, 15.f, DeltaTime, 15.f))
	{
		Unit.bHasBeat = false;
	}
}

// ---- At the wheel

void FBCLawDirector::DriveHalt(FBCLawUnit& Unit)
{
	AActor* Car = Unit.Car.Get();
	if (IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Car))
	{
		Unit.Mind.Mode = EBCDriveMode::Halt;
		const double Speed = Car->GetVelocity().Size2D() / 100.0;
		// Slewed across the road, doors away from the guns.
		Vehicle->SetLawDriveInput(0.f, Speed > 4.0 ? (Unit.Id % 2 ? 0.8f : -0.8f) : 0.f, 1.f, Speed < 4.0);
	}
}

void FBCLawDirector::Feel(FBCLawUnit& Unit, const AActor* TargetCar)
{
	FBCDriveMind& Mind = Unit.Mind;
	if (++Mind.FeelTurn % 3 != 0)
	{
		return;
	}
	const AActor* Car = Unit.Car.Get();
	const FVector Origin = Car->GetActorLocation() + FVector(0.0, 0.0, 25.0);
	const FVector Forward = Car->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right(-Forward.Y, Forward.X, 0.0);
	const float Speed = static_cast<float>(Car->GetVelocity().Size2D() / 100.0);
	const float Reach = 7.f + Speed * 0.95f;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLawFeel), false, Car);
	if (TargetCar)
	{
		Query.AddIgnoredActor(TargetCar);
	}
	for (const TSharedPtr<FBCLawMan>& Man : Unit.Men)
	{
		if (Man->Pawn.IsValid())
		{
			Query.AddIgnoredActor(Man->Pawn.Get());
		}
	}
	const auto Ray = [this, &Origin, &Forward, &Right, &Query](float Angle, float Metres)
	{
		const FVector Direction = Forward * FMath::Cos(Angle) + Right * FMath::Sin(Angle);
		FHitResult Hit;
		if (Law.GetWorld()->LineTraceSingleByChannel(Hit, Origin, Origin + Direction * Metres * 100.0, ECC_Visibility, Query) && Hit.ImpactNormal.Z < 0.6)
		{
			return static_cast<float>(Hit.Distance) / 100.f;
		}
		return Metres;
	};
	const float Middle = Ray(0.f, Reach);
	Mind.Cap = 99.f;
	Mind.Push = 0.f;
	const float ToLeft = Ray(-0.3f, Reach * 0.8f);
	const float ToRight = Ray(0.3f, Reach * 0.8f);
	if (Middle < Reach * 0.98f || ToLeft < Reach * 0.5f || ToRight < Reach * 0.5f)
	{
		const float WideLeft = Ray(-0.75f, 9.f);
		const float WideRight = Ray(0.75f, 9.f);
		Mind.Push = FMath::Clamp((ToRight + WideRight * 0.8f - ToLeft - WideLeft * 0.8f) / Reach * 1.6f, -1.f, 1.f);
		if (FMath::Abs(Mind.Push) < 0.25f && Middle < Reach * 0.9f)
		{
			if (Mind.Bias == 0.f)
			{
				Mind.Bias = FMath::RandBool() ? 1.f : -1.f;
			}
			Mind.Push = Mind.Bias * 0.6f;
		}
		Mind.Cap = FMath::Max(4.f, FMath::Sqrt(2.f * 6.5f * FMath::Max(0.f, Middle - 3.4f)));
	}
	else
	{
		Mind.Bias = 0.f;
	}
	// No ground ahead, or a drop into a river.
	const FVector Next = Origin + Forward * Reach * 80.0;
	FHitResult Floor;
	if (!Law.GetWorld()->LineTraceSingleByChannel(Floor, Next + FVector(0.0, 0.0, 400.0), Next - FVector(0.0, 0.0, 500.0), ECC_WorldStatic, Query))
	{
		Mind.Cap = FMath::Min(Mind.Cap, 6.f);
	}
}

void FBCLawDirector::SteerTo(FBCLawUnit& Unit, const FVector& Goal, float Wanted, float DeltaTime)
{
	AActor* Car = Unit.Car.Get();
	IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Car);
	if (!Vehicle)
	{
		return;
	}
	FBCDriveMind& Mind = Unit.Mind;
	const FVector Forward = Car->GetActorForwardVector().GetSafeNormal2D();
	const FVector Right(-Forward.Y, Forward.X, 0.0);
	const float Speed = static_cast<float>(FVector::DotProduct(Car->GetVelocity(), Forward) / 100.0);
	const float Fast = FMath::Abs(Speed);
	if (Mind.ReverseFor > 0.f)
	{
		Mind.ReverseFor -= DeltaTime;
		Vehicle->SetLawDriveInput(-0.85f, Mind.ReverseSteer, 0.f, false);
		return;
	}
	const FVector To = Goal - Car->GetActorLocation();
	float Error = static_cast<float>(FMath::Atan2(FVector::DotProduct(To, Right), FVector::DotProduct(To, Forward)));
	if (Mind.Push != 0.f)
	{
		Error = FMath::Clamp(Error + Mind.Push * (0.45f + 0.5f * (1.f - FMath::Min(1.f, Fast / 25.f))), -2.6f, 2.6f);
	}
	// Pure pursuit, limited to what the tyres can hold.
	const float Look = FMath::Clamp(5.f + Fast * 0.6f, 5.f, 22.f);
	const float WheelBase = 2.75f;
	const float Limit = FMath::Min(0.62f, FMath::Atan(WheelBase * 0.75f * 8.6f / FMath::Max(1.f, Fast * Fast)) + 0.13f);
	const float Angle = FMath::Atan(2.f * WheelBase * FMath::Sin(FMath::Clamp(Error, -1.5f, 1.5f)) / Look);
	const float Steer = FMath::Clamp(Angle / Limit * 1.15f, -1.f, 1.f);
	const float Turn = FMath::Abs(Error);
	Wanted = FMath::Min(Wanted, Mind.Cap);
	if (Turn > 0.5f)
	{
		Wanted = FMath::Min(Wanted, 24.f - 14.f * FMath::Min(1.f, Turn - 0.5f));
	}
	if (Turn > 1.7f)
	{
		Wanted = FMath::Min(Wanted, 8.f);
	}
	const bool bHandbrake = Turn > 1.15f && Fast > 8.f && Fast < 21.f;
	const float Behind = Wanted - Speed;
	float Throttle = Behind > 0.f ? FMath::Clamp(0.25f + Behind * 0.28f, 0.f, 1.f) : 0.f;
	float Brake = Behind < -1.5f ? FMath::Clamp(-Behind * 0.14f, 0.f, 1.f) : 0.f;
	if (bHandbrake)
	{
		Throttle = FMath::Min(Throttle, 0.5f);
	}
	// Keep out of each other's boot.
	float Aside = 0.f;
	for (const TSharedPtr<FBCLawUnit>& Other : Units)
	{
		const AActor* OtherCar = Other->Id != Unit.Id ? Other->Car.Get() : nullptr;
		if (!OtherCar)
		{
			continue;
		}
		const FVector Between = OtherCar->GetActorLocation() - Car->GetActorLocation();
		const double Ahead = FVector::DotProduct(Between, Forward) / 100.0;
		const double Side = FVector::DotProduct(Between, Right) / 100.0;
		if (Ahead > 0.0 && Ahead < 5.0 + Fast * 0.45 && FMath::Abs(Side) < 2.1)
		{
			const float Closing = Speed - static_cast<float>(FVector::DotProduct(OtherCar->GetVelocity(), Forward) / 100.0);
			if (Closing > 1.f)
			{
				Throttle = 0.f;
				Brake = FMath::Max(Brake, FMath::Clamp(Closing * 0.12f, 0.f, 1.f));
			}
			Aside += Side >= 0.0 ? -0.35f : 0.35f;
		}
	}
	if (Wanted > 3.f && Fast < 1.1f)
	{
		Mind.StuckFor += DeltaTime;
		if (Mind.StuckFor > 1.3f)
		{
			Mind.StuckFor = 0.f;
			Mind.ReverseFor = FMath::FRandRange(0.9f, 1.6f);
			Mind.ReverseSteer = Turn > 0.15f ? (Error > 0.f ? -1.f : 1.f) : FMath::RandBool() ? 1.f : -1.f;
			Mind.Jams += 1.f;
		}
	}
	else
	{
		Mind.StuckFor = 0.f;
	}
	if (Fast > 7.f)
	{
		Mind.Jams = FMath::Max(0.f, Mind.Jams - DeltaTime * 0.2f);
	}
	Vehicle->SetLawDriveInput(Throttle, FMath::Clamp(Steer + Aside, -1.f, 1.f), Brake, bHandbrake);
}

bool FBCLawDirector::DriveRoad(FBCLawUnit& Unit, const FVector& Goal, float Speed, float DeltaTime, float ArriveMetres)
{
	AActor* Car = Unit.Car.Get();
	if (!Car)
	{
		return false;
	}
	FBCDriveMind& Mind = Unit.Mind;
	const FVector Here = Car->GetActorLocation();
	if (BCLawDispatch::Metres(Here, Goal) < ArriveMetres)
	{
		return true;
	}
	const double Time = Law.Now();
	if (Mind.Mode != EBCDriveMode::Road || (Time - Mind.PathTime > 1.0 && BCLawDispatch::Metres(Goal, Mind.PathGoal) > 25.0) || Time - Mind.PathTime > 20.0)
	{
		Mind.Mode = EBCDriveMode::Road;
		Mind.PathGoal = Goal;
		Mind.PathTime = Time;
		Mind.PathIndex = 0;
		if (!Law.Roads().FindPath(Here, Goal, Mind.Path))
		{
			Mind.Path = { Goal };
		}
	}
	const float Fast = static_cast<float>(Car->GetVelocity().Size2D() / 100.0);
	const double Look = FMath::Clamp(6.0 + Fast * 0.7, 7.0, 24.0);
	while (Mind.PathIndex < Mind.Path.Num() - 1 && BCLawDispatch::Metres(Here, Mind.Path[Mind.PathIndex]) < Look)
	{
		++Mind.PathIndex;
	}
	// Skip points already behind us on the first straight.
	while (Mind.PathIndex < Mind.Path.Num() - 1)
	{
		const FVector Leg = Mind.Path[Mind.PathIndex + 1] - Mind.Path[Mind.PathIndex];
		if (FVector::DotProduct(Leg, Here - Mind.Path[Mind.PathIndex]) <= 0.0)
		{
			break;
		}
		++Mind.PathIndex;
	}
	FVector Aim = Mind.Path.IsValidIndex(Mind.PathIndex) ? Mind.Path[Mind.PathIndex] : Goal;
	float Wanted = Speed;
	if (Mind.PathIndex > 0 && Mind.Path.IsValidIndex(Mind.PathIndex))
	{
		const FVector From = Mind.Path[Mind.PathIndex - 1];
		const FVector Leg = Aim - From;
		const double Length = Leg.Size2D();
		if (Length > 100.0)
		{
			// Aim at a point ahead on the leg, on the right-hand side of the road.
			const FVector Direction = Leg.GetSafeNormal2D();
			const double Done = FMath::Clamp(FVector::DotProduct(Here - From, Direction) + Look * 100.0, 0.0, Length);
			Aim = From + Direction * Done + FVector(-Direction.Y, Direction.X, 0.0) * 150.0;
		}
		if (Mind.Path.IsValidIndex(Mind.PathIndex + 1))
		{
			const FVector After = (Mind.Path[Mind.PathIndex + 1] - Mind.Path[Mind.PathIndex]).GetSafeNormal2D();
			const double Bend = 1.0 - FVector::DotProduct(After, Leg.GetSafeNormal2D());
			const double Room = BCLawDispatch::Metres(Here, Mind.Path[Mind.PathIndex]);
			const double Corner = FMath::Max(6.0, 26.0 - Bend * 24.0);
			Wanted = FMath::Min(Wanted, static_cast<float>(FMath::Sqrt(Corner * Corner + 2.0 * 5.0 * Room)));
		}
	}
	Feel(Unit, nullptr);
	SteerTo(Unit, Aim, Wanted, DeltaTime);
	return false;
}

void FBCLawDirector::Pursue(FBCLawUnit& Unit, FBCOutlaw& Target, float DeltaTime)
{
	AActor* Car = Unit.Car.Get();
	const AActor* TargetCar = UBCLawSubsystem::CarOf(Target);
	const APawn* Pawn = Target.Pawn.Get();
	if (!Car || !Pawn)
	{
		return;
	}
	FBCDriveMind& Mind = Unit.Mind;
	const FBCAgencySpec& Spec = BCLawTables::GetAgency(Unit.Agency);
	const FVector Quarry = TargetCar ? TargetCar->GetActorLocation() : Pawn->GetActorLocation();
	const FVector Velocity = TargetCar ? TargetCar->GetVelocity() : Pawn->GetVelocity();
	const float TargetSpeed = static_cast<float>(Velocity.Size2D() / 100.0);
	const double Distance = BCLawDispatch::Metres(Car->GetActorLocation(), Quarry);
	const float Speed = static_cast<float>(FVector::DotProduct(Car->GetVelocity(), Car->GetActorForwardVector()) / 100.0);
	const float Approach = FMath::Min(34.f * Spec.Drive, FMath::Max(18.f, TargetSpeed + 9.f));

	// Far away they follow the road; close by they drive with their eyes.
	const bool bWasDirect = Mind.Mode == EBCDriveMode::Direct || Mind.Mode == EBCDriveMode::Halt;
	if (bWasDirect ? Distance > 125.0 || Mind.Jams > 2.f : Distance > 78.0 || Mind.Jams >= 1.f)
	{
		if (bWasDirect)
		{
			Mind.Jams = FMath::Min(Mind.Jams, 1.f);
		}
		DriveRoad(Unit, Quarry, Approach, DeltaTime, 10.f);
		return;
	}
	// Also once they have driven straight at them: with a house in between, the first bump sends them round by the road.
	if ((!bWasDirect || Mind.Jams >= 1.f) && Distance > 26.0 && !Law.CanSee(Car, Target))
	{
		DriveRoad(Unit, Quarry, Approach, DeltaTime, 10.f);
		return;
	}
	Mind.Mode = EBCDriveMode::Direct;
	Feel(Unit, TargetCar);
	const float Top = 36.f * Spec.Drive * (Target.Shown < 2.f ? 0.85f : 1.f);

	if (!TargetCar || TargetSpeed < 3.2f)
	{
		const float Stop = Spec.bArmour ? 20.f : TargetCar ? 11.f : 15.f;
		if (Distance < Stop + FMath::Abs(Speed) * 0.55f)
		{
			DriveHalt(Unit);
			return;
		}
		const FVector Away = (Car->GetActorLocation() - Quarry).GetSafeNormal2D().RotateAngleAxis((Unit.Slot - 1) * 20.0, FVector::UpVector);
		SteerTo(Unit, Quarry + Away * Stop * 80.0, FMath::Min(Top, 6.f + static_cast<float>(Distance) * 0.55f), DeltaTime);
		return;
	}

	const FVector Forward = Velocity.GetSafeNormal2D();
	const FVector Right(-Forward.Y, Forward.X, 0.0);
	const FVector Offset = Car->GetActorLocation() - Quarry;
	const float Along = static_cast<float>(FVector::DotProduct(Offset, Forward) / 100.0);
	const float Lateral = static_cast<float>(FVector::DotProduct(Offset, Right) / 100.0);
	const float Side = Lateral >= 0.f ? 1.f : -1.f;
	const bool bBold = Target.bLethal || Target.Shown >= 2.5f;
	Mind.Cooldown -= DeltaTime;
	FVector Goal = Quarry;
	float Wanted = TargetSpeed;
	const auto At = [&Quarry, &Forward, &Right](double Ahead, double Across) { return Quarry + Forward * Ahead * 100.0 + Right * Across * 100.0; };

	if (Distance > 34.0)
	{
		const double Lead = FMath::Clamp(Distance / FMath::Max(12.0, static_cast<double>(FMath::Abs(Speed))), 0.0, 1.7);
		Goal = Quarry + Velocity * Lead;
		Wanted = FMath::Min(Top, TargetSpeed + 4.f + static_cast<float>(Distance) * 0.12f);
	}
	else if (Unit.Slot == 1 && Target.Shown >= 2.f)
	{
		// Alongside, and in front of the wheel when they mean it.
		const float Reach = Target.Shown >= 3.f && Along > -3.f ? 5.5f : 0.5f;
		Goal = At(7.0 + Reach, Side * 3.4);
		Wanted = TargetSpeed + (Reach - Along) * 0.55f + 1.5f;
	}
	else if (Unit.Slot == 2 && Target.Shown >= 3.f && Mind.Cooldown <= 0.f)
	{
		// Get ahead, then shut the door.
		if (Along > 7.f && FMath::Abs(Lateral) < 3.2f)
		{
			Goal = Car->GetActorLocation() + Forward * 1200.0;
			Wanted = TargetSpeed * 0.45f;
			Mind.BlockFor += DeltaTime;
			if (Mind.BlockFor > 2.5f)
			{
				Mind.BlockFor = 0.f;
				Mind.Cooldown = 7.f;
			}
		}
		else
		{
			Goal = At(18.0, Side * 4.0);
			Wanted = TargetSpeed + 8.f;
		}
	}
	else if (Unit.Slot == 0 && bBold && Mind.Cooldown <= 0.f)
	{
		if (Spec.bArmour || Unit.Agency == EBCLawAgency::Posse)
		{
			Goal = Quarry + Velocity * 0.25;
			Wanted = TargetSpeed + 9.f;
			if (Distance < 4.6)
			{
				Mind.Cooldown = FMath::FRandRange(3.f, 5.f);
			}
		}
		else if (Along > -5.2f && Along < 0.5f && FMath::Abs(Lateral) < 4.f)
		{
			// At the rear quarter: lean in.
			Goal = At(2.8, 0.0);
			Wanted = TargetSpeed + 3.5f;
			Mind.RamFor += DeltaTime;
			if (Mind.RamFor > 1.5f)
			{
				Mind.RamFor = 0.f;
				Mind.Cooldown = Target.Shown >= 4.f ? FMath::FRandRange(3.f, 5.f) : FMath::FRandRange(5.f, 8.f);
			}
		}
		else
		{
			Goal = At(3.0, Side * 2.4);
			Wanted = TargetSpeed + 6.f;
		}
	}
	else
	{
		const float Back = 9.f + Unit.Slot * 4.5f;
		Goal = At(-Back * 0.35, Unit.Slot % 2 ? 1.6 : -1.6);
		Wanted = TargetSpeed + (-Along - Back) * 0.55f;
	}
	SteerTo(Unit, Goal, FMath::Clamp(Wanted, 0.f, Top), DeltaTime);
}

void FBCLawDirector::Tick(float DeltaTime)
{
	if ((ThinkIn -= DeltaTime) <= 0.f)
	{
		ThinkIn = 0.5f;
		if (!Law.IsSuppressed())
		{
			Staff();
			SeeToIt(0.5f);
			PlanRoadblocks();
		}
		DealSlots();
		Tidy(0.5f);
	}
	// A copy: carloads may be added or removed on the way.
	const TArray<TSharedPtr<FBCLawUnit>> Current = Units;
	const bool bMen = (MenIn -= DeltaTime) <= 0.f;
	if (bMen)
	{
		MenIn = 0.2f;
	}
	for (const TSharedPtr<FBCLawUnit>& Unit : Current)
	{
		Run(*Unit, DeltaTime);
		if (bMen)
		{
			// Copied too: an arrest or a report may send a carload home.
			const TArray<TSharedPtr<FBCLawMan>> Men = Unit->Men;
			for (const TSharedPtr<FBCLawMan>& Man : Men)
			{
				Man->Think(Law, *Unit, 0.2f);
			}
		}
	}
}
