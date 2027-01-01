#include "BCVehicleSubsystem.h"

#include "BCCsv.h"
#include "BCDataSubsystem.h"
#include "BCGrowth.h"
#include "BCReady.h"
#include "BCModelAsset.h"
#include "BCTestMap.h"
#include "BCTrain.h"
#include "BCVehicle.h"
#include "BCVehicleAIController.h"
#include "BCVehicleEffects.h"
#include "BCVehicleUserComponent.h"
#include "BCVehicleVisualsComponent.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Engine/OverlapResult.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "HAL/PlatformMemory.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Interfaces/BCMissionsInterface.h"
#include "Interfaces/BCWorldGenInterface.h"
#include "Misc/PackageName.h"

UBCVehicleSubsystem* UBCVehicleSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	return World ? World->GetSubsystem<UBCVehicleSubsystem>() : nullptr;
}

bool UBCVehicleSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCVehicleSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCVehicleSubsystem, STATGROUP_Tickables);
}

void UBCVehicleSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	const UGameInstance* Game = InWorld.GetGameInstance();
	if (!BCTestMap::Is(&InWorld))
	{
		Roads.Load(Game ? Game->GetSubsystem<UBCDataSubsystem>() : nullptr);
	}

	if (UClass* Water = UBCVehicleSettings::Get().WaterProviderClass.TryLoadClass<UWorldSubsystem>())
	{
		UWorldSubsystem* Found = InWorld.GetSubsystemBase(Water);
		WaterProvider = Found && Found->Implements<UBCWaterProviderInterface>() ? Found : nullptr;
	}

	FActorSpawnParameters Params;
	Params.ObjectFlags = RF_Transient;
	if (InWorld.GetNetMode() != NM_DedicatedServer)
	{
		Effects = InWorld.SpawnActor<ABCVehicleEffects>(FVector::ZeroVector, FRotator::ZeroRotator, Params);
	}
	bReady = true;
	BCReady::Watch(TEXT("cars"), this, [this](FString& Words)
	{
		int32 All = 0;
		TArray<FString> Boxes;
		for (const TWeakObjectPtr<ABCVehicle>& Weak : Vehicles)
		{
			const ABCVehicle* Car = Weak.Get();
			All += Car ? 1 : 0;
			if (Car && Car->GetVisuals() && !Car->GetVisuals()->HasModel())
			{
				Boxes.AddUnique(Car->GetSpec().Id.ToString());
			}
		}
		Words = FString::Printf(TEXT("%d that can be driven"), All) + (Boxes.IsEmpty() ? FString() : TEXT(", without a model: ") + FString::Join(Boxes, TEXT(", ")));
		return !Boxes.IsEmpty() ? BCReady::EAnswer::No : All > 0 ? BCReady::EAnswer::Yes : GetWorld()->GetNetMode() == NM_Client ? BCReady::EAnswer::NotNow : BCReady::EAnswer::No;
	});
	BCGrowth::Watch(TEXT("cars"), this, 0, [this] { return static_cast<double>(Vehicles.Num()); });
	BCGrowth::Watch(TEXT("burnt cars"), this, UBCVehicleSettings::Get().MostWrecks, [this]
	{
		double Count = 0.0;
		for (const TWeakObjectPtr<ABCVehicle>& Weak : Vehicles)
		{
			const ABCVehicle* Car = Weak.Get();
			Count += Car && Car->IsWrecked() ? 1.0 : 0.0;
		}
		return Count;
	});
	// With little memory each kind is loaded when the first of it comes. Not the cars of the police: they come when the picture must not stand still. The marshal of a small town has a Model A.
	const bool bAllKinds = FPlatformMemory::GetConstants().TotalPhysicalGB > 18;
	if (InWorld.GetNetMode() != NM_DedicatedServer)
	{
		TArray<FSoftObjectPath> Bodies;
		for (const FBCVehicleSpec& Spec : FBCVehicleSpec::All())
		{
			if (!bAllKinds && Spec.Id != TEXT("ford_model_a") && !Spec.Id.ToString().EndsWith(TEXT("_police")))
			{
				continue;
			}
			// As in UBCVehicleVisualsComponent::Build: the lighter car, or the full one.
			for (const FString& Name : { Spec.Id.ToString() + TEXT("_lite"), Spec.Id.ToString() })
			{
				const FSoftObjectPath Path = UBCModelAsset::MakePath(TEXT("vehicles"), Name);
				if (FPackageName::DoesPackageExist(Path.GetLongPackageName()))
				{
					Bodies.Add(Path);
					break;
				}
			}
		}
		if (Bodies.Num() > 0)
		{
			Stock = UAssetManager::GetStreamableManager().RequestAsyncLoad(Bodies, FStreamableDelegate());
		}
	}
	if (InWorld.GetNetMode() != NM_Client && UBCVehicleSettings::Get().bRunTrains)
	{
		SpawnTrains();
	}
}

void UBCVehicleSubsystem::Deinitialize()
{
	Vehicles.Reset();
	Trains.Reset();
	if (Stock.IsValid())
	{
		Stock->ReleaseHandle();
		Stock.Reset();
	}
	Effects = nullptr;
	WaterProvider = nullptr;
	Super::Deinitialize();
}

FString UBCVehicleSubsystem::WriteSave() const
{
	FString Text;
	for (const TWeakObjectPtr<ABCTrain>& Train : Trains)
	{
		if (Train.IsValid())
		{
			Text += Train->WriteRecord() + TEXT(";");
		}
	}
	return Text;
}

void UBCVehicleSubsystem::ReadSave(const FString& Text, int32 Version)
{
	TArray<FString> Records;
	Text.ParseIntoArray(Records, TEXT(";"));
	for (const FString& Record : Records)
	{
		for (const TWeakObjectPtr<ABCTrain>& Train : Trains)
		{
			if (Train.IsValid() && Train->ReadRecord(Record))
			{
				break;
			}
		}
	}
}

void UBCVehicleSubsystem::SpawnTrains()
{
	const TArray<FBCRailLine>& Rails = Roads.GetRails();
	const int32 Count = UBCVehicleSettings::Get().TrainCars;
	for (int32 i = 0; i < Rails.Num(); ++i)
	{
		ABCTrain* Train = GetWorld()->SpawnActorDeferred<ABCTrain>(ABCTrain::StaticClass(), FTransform::Identity, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Train)
		{
			// The main line carries a mixed passenger train, the spurs freight.
			Train->InitTrain(i, i == 0, Count, 1932 + i * 31);
			Train->FinishSpawning(FTransform::Identity);
		}
	}
}

void UBCVehicleSubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Cars);
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (!bReady || !World)
	{
		return;
	}
	const bool bServer = World->GetNetMode() != NM_Client;

	Players.Reset();
	for (FConstPlayerControllerIterator It = World->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Player = It->Get();
		if (!Player)
		{
			continue;
		}
		if (const APawn* Pawn = Player->GetPawn())
		{
			Players.Add(Pawn->GetActorLocation());
		}
		if (Player->IsLocalController() && Player->PlayerCameraManager)
		{
			ViewLocation = Player->PlayerCameraManager->GetCameraLocation();
		}
	}

	Movers.Reset();
	Vehicles.RemoveAllSwap([](const TWeakObjectPtr<ABCVehicle>& Vehicle) { return !Vehicle.IsValid(); });
	for (const TWeakObjectPtr<ABCVehicle>& Weak : Vehicles)
	{
		const ABCVehicle* Vehicle = Weak.Get();
		if (Vehicle && (bServer || Vehicle->IsLocallyDriven()))
		{
			const FVector Velocity = Vehicle->GetVelocity();
			if (Velocity.SizeSquared() > FMath::Square(90.0))
			{
				Movers.Add({ Vehicle->GetActorLocation(), Velocity, Vehicle });
			}
		}
	}
	if (bServer)
	{
		for (const TWeakObjectPtr<ABCTrain>& Weak : Trains)
		{
			const ABCTrain* Train = Weak.Get();
			if (Train && FMath::Abs(Train->GetTrainSpeed()) > 50.f)
			{
				const FTransform Front = Train->GetCarTransform(0);
				Movers.Add({ Front.GetLocation(), Front.GetUnitAxis(EAxis::X) * Train->GetTrainSpeed(), Train });
			}
		}
	}

	SlowTimer -= DeltaTime;
	if (SlowTimer <= 0.f)
	{
		SlowTimer = 0.4f;
		if (bServer)
		{
			GiveUserComponents();
			if ((TidyTimer += 0.4f) >= 5.f)
			{
				TidyTimer = 0.f;
				TidyUp();
			}
		}
		// Shadows from headlamps are dear: the two nearest lit cars get them.
		ShadowCars[0] = nullptr;
		ShadowCars[1] = nullptr;
		double Best[2] = { FMath::Square(6000.0), FMath::Square(6000.0) };
		for (const TWeakObjectPtr<ABCVehicle>& Weak : Vehicles)
		{
			const ABCVehicle* Vehicle = Weak.Get();
			if (!Vehicle || !Vehicle->GetCondition().Has(BCVehicleFlag::Lights))
			{
				continue;
			}
			const double Distance = FVector::DistSquared(Vehicle->GetActorLocation(), ViewLocation);
			if (Distance < Best[0])
			{
				Best[1] = Best[0];
				ShadowCars[1] = ShadowCars[0];
				Best[0] = Distance;
				ShadowCars[0] = Vehicle;
			}
			else if (Distance < Best[1])
			{
				Best[1] = Distance;
				ShadowCars[1] = Vehicle;
			}
		}
	}
}

void UBCVehicleSubsystem::GiveUserComponents()
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APlayerController* Player = It->Get();
		if (Player && !Player->FindComponentByClass<UBCVehicleUserComponent>())
		{
			UBCVehicleUserComponent* User = NewObject<UBCVehicleUserComponent>(Player, TEXT("VehicleUser"));
			User->SetIsReplicated(true);
			Player->AddInstanceComponent(User);
			User->RegisterComponent();
		}
	}
}

bool UBCVehicleSubsystem::IsLookedAt(const FVector& Location) const
{
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APlayerController* Player = It->Get();
		const APawn* Pawn = Player ? ToRawPtr(Player->GetPawn()) : nullptr;
		if (!Pawn)
		{
			continue;
		}
		const FVector Way = Location - Pawn->GetActorLocation();
		// Further than that a car is some points on the road. Closer, whoever looks that way may see it go.
		if (Way.SizeSquared() < FMath::Square(40000.0) && FVector::DotProduct(Way.GetSafeNormal(), Player->GetControlRotation().Vector()) > 0.35)
		{
			return true;
		}
	}
	return false;
}

void UBCVehicleSubsystem::TidyUp()
{
	const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();
	const double Now = GetWorld()->GetTimeSeconds();
	const IBCMissionsInterface* Missions = IBCMissionsInterface::Get(this);
	const UBCInteractionServiceBase* Things = UBCInteractionServiceBase::Get(this);
	struct FLeft
	{
		ABCVehicle* Car = nullptr;
		double Since = 0.0;
	};
	TArray<FLeft> Wrecks;
	TArray<FLeft> Strangers;
	TArray<ABCVehicle*> AtBridges;
	TMap<FName, TArray<FLeft>> ByDriver;
	for (auto It = LastUsed.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid())
		{
			It.RemoveCurrent();
		}
	}
	for (const TWeakObjectPtr<ABCVehicle>& Weak : Vehicles)
	{
		ABCVehicle* Car = Weak.Get();
		if (!Car || Car->IsActorBeingDestroyed())
		{
			continue;
		}
		double& Used = LastUsed.FindOrAdd(Weak, Now);
		// The computer's controller stays with a car after its driver has gone. It keeps no car for ever.
		if (Car->HasOccupants())
		{
			Used = Now;
			if (Car->GetGapWait() > 20.f)
			{
				AtBridges.Add(Car);
			}
			continue;
		}
		const FLeft Left{ Car, Used };
		if (Car->IsWrecked())
		{
			Wrecks.Add(Left);
		}
		else if (Car->GetOwnerKind() == TEXT("player"))
		{
			continue;
		}
		else if (!Car->GetLastDriver().IsNone())
		{
			ByDriver.FindOrAdd(Car->GetLastDriver()).Add(Left);
		}
		else if (Car->GetOwnerKind() != TEXT("police"))
		{
			// Police cars nobody has stolen are the law's to call back.
			Strangers.Add(Left);
		}
		else if (Now - Used > 1800.0)
		{
			// But it calls back only its own. One whose driver died on an errand stood there for ever.
			Strangers.Add(Left);
		}
	}
	for (ABCVehicle* Car : AtBridges)
	{
		// The bridge does not come because nobody is near it. Then nobody misses the car either.
		const FVector Place = Car->GetActorLocation();
		bool bNeeded = Missions && Missions->IsMissionActor(Car);
		for (int32 Seat = 0; Missions && Seat < Car->GetNumSeats(); ++Seat)
		{
			const APawn* Rider = Car->GetOccupant(Seat);
			bNeeded |= Rider && Missions->IsMissionActor(Rider);
		}
		if (bNeeded || IsPlayerWithin(Place, 25000.f) || IsLookedAt(Place))
		{
			continue;
		}
		UE_LOG(LogBCVehicles, Log, TEXT("Taken away with its driver, before a bridge that is not there: %s at %s"), *Car->GetLook().Model.ToString(), *Place.ToCompactString());
		for (int32 Seat = 0; Seat < Car->GetNumSeats(); ++Seat)
		{
			if (APawn* Rider = Car->GetOccupant(Seat))
			{
				Rider->Destroy();
			}
		}
		LastUsed.Remove(Car);
		Car->Destroy();
		break;
	}
	const auto Newest = [](const FLeft& A, const FLeft& B) { return A.Since > B.Since; };
	for (TPair<FName, TArray<FLeft>>& Pair : ByDriver)
	{
		Pair.Value.Sort(Newest);
		for (int32 Index = FMath::Max(0, Settings.LastCarsKept); Index < Pair.Value.Num(); ++Index)
		{
			Strangers.Add(Pair.Value[Index]);
		}
	}
	// One each time: taking a car apart is some milliseconds.
	const auto TakeOne = [&](TArray<FLeft>& Cars, float Minutes, int32 Most, double Far) -> bool
	{
		Cars.Sort(Newest);
		for (int32 Index = Cars.Num() - 1; Index >= 0; --Index)
		{
			const bool bTooMany = Index >= Most;
			if (!bTooMany && Now - Cars[Index].Since < Minutes * 60.0)
			{
				// The others are newer still.
				return false;
			}
			ABCVehicle* Car = Cars[Index].Car;
			const FVector Place = Car->GetActorLocation();
			if (IsPlayerWithin(Place, static_cast<float>(Far)) || IsLookedAt(Place) || (Missions && Missions->IsMissionActor(Car)))
			{
				continue;
			}
			TArray<AActor*> Sacks;
			if (Things)
			{
				Things->GetCarried(Car, Sacks);
			}
			if (Sacks.Num() > 0)
			{
				continue;
			}
			UE_LOG(LogBCVehicles, Verbose, TEXT("Taken away: %s, empty for %.0f minutes"), *Car->GetLook().Model.ToString(), (Now - Cars[Index].Since) / 60.0);
			LastUsed.Remove(Car);
			Car->Destroy();
			return true;
		}
		return false;
	};
	if (!TakeOne(Wrecks, Settings.WreckMinutes, Settings.MostWrecks, 15000.0))
	{
		TakeOne(Strangers, Settings.LeftMinutes, Settings.MostLeft, 25000.0);
	}
}

void UBCVehicleSubsystem::Register(ABCVehicle* Vehicle)
{
	Vehicles.AddUnique(Vehicle);
}

void UBCVehicleSubsystem::Unregister(ABCVehicle* Vehicle)
{
	Vehicles.RemoveSwap(Vehicle);
}

void UBCVehicleSubsystem::RegisterTrain(ABCTrain* Train)
{
	Trains.AddUnique(Train);
}

void UBCVehicleSubsystem::UnregisterTrain(ABCTrain* Train)
{
	Trains.RemoveSwap(Train);
}

/** Whether a moving car, going on like this for a second, touches a standing one. With 30 cm of air: on Main Street the traffic passes the parked cars at 60. */
static bool WillTouch(const ABCVehicle& Moving, const FVector& Velocity, const ABCVehicle& Standing)
{
	const FVector Way = Velocity.GetSafeNormal2D();
	if (Way.IsNearlyZero())
	{
		return true;
	}
	const FBox Body = Moving.GetSpec().Chassis;
	const FVector Half = Body.GetExtent();
	// A car that slides sideways is as wide as it is long.
	const double Straight = FMath::Min(1.0, FMath::Abs(FVector::DotProduct(Way, Moving.GetActorForwardVector().GetSafeNormal2D())));
	const double Across = FMath::Sqrt(1.0 - Straight * Straight);
	const FVector Nose = Way * (Straight * Half.X + Across * Half.Y);
	const FVector Middle = Moving.GetActorTransform().TransformPosition(Body.GetCenter());
	const double Wide = Across * Half.X + Straight * Half.Y + 30.0;
	const FTransform Pose = Standing.GetActorTransform();
	const FVector From = Pose.InverseTransformPositionNoScale(Middle - Nose);
	const FVector To = Pose.InverseTransformPositionNoScale(Middle + Nose + Velocity);
	return FMath::LineBoxIntersection(Standing.GetSpec().Chassis.ExpandBy(FVector(Wide, Wide, 200.0)), From, To, To - From);
}

bool UBCVehicleSubsystem::IsThreatened(const ABCVehicle& Vehicle) const
{
	const FVector Here = Vehicle.GetActorLocation();
	for (const FMover& Mover : Movers)
	{
		if (Mover.Actor.Get() == &Vehicle)
		{
			continue;
		}
		// Anywhere the other will be within the next second, plus the length of two cars.
		const FVector Near = FMath::ClosestPointOnSegment(Here, Mover.Location, Mover.Location + Mover.Velocity);
		if (FVector::DistSquared(Near, Here) < FMath::Square(900.0))
		{
			// Every car that passed woke all the parked ones along its way.
			const ABCVehicle* Car = Cast<ABCVehicle>(Mover.Actor.Get());
			if (!Car || WillTouch(*Car, Mover.Velocity, Vehicle))
			{
				return true;
			}
		}
	}
	return false;
}

bool UBCVehicleSubsystem::IsPlayerWithin(const FVector& Location, float Distance) const
{
	return Players.ContainsByPredicate([&](const FVector& Player) { return FVector::DistSquared2D(Player, Location) < FMath::Square(static_cast<double>(Distance)); });
}

const ABCVehicle* UBCVehicleSubsystem::FindOther(const ABCVehicle* Self, const FVector& Location, float Radius) const
{
	const ABCVehicle* Best = nullptr;
	double BestDistance = FMath::Square(static_cast<double>(Radius));
	for (const TWeakObjectPtr<ABCVehicle>& Weak : Vehicles)
	{
		const ABCVehicle* Vehicle = Weak.Get();
		if (Vehicle && Vehicle != Self)
		{
			const double Distance = FVector::DistSquared(Vehicle->GetActorLocation(), Location);
			if (Distance < BestDistance)
			{
				BestDistance = Distance;
				Best = Vehicle;
			}
		}
	}
	return Best;
}

bool UBCVehicleSubsystem::GetWaterAt(const FVector& Location, float& OutSurfaceZ) const
{
	const IBCWaterProviderInterface* Water = Cast<IBCWaterProviderInterface>(WaterProvider.Get());
	FVector Current = FVector::ZeroVector;
	return Water && Water->GetWaterAt(Location, OutSurfaceZ, Current);
}

float UBCVehicleSubsystem::GetViewDistance(const FVector& Location) const
{
	return static_cast<float>(FVector::Dist(Location, ViewLocation));
}

bool UBCVehicleSubsystem::MayCastLampShadows(const ABCVehicle* Vehicle) const
{
	return ShadowCars[0].Get() == Vehicle || ShadowCars[1].Get() == Vehicle;
}

ABCVehicle* UBCVehicleSubsystem::FindVehicleOf(const APawn* Pawn)
{
	const UBCVehicleSubsystem* Service = Get(Pawn);
	if (Service && Pawn)
	{
		for (const TWeakObjectPtr<ABCVehicle>& Weak : Service->Vehicles)
		{
			ABCVehicle* Vehicle = Weak.Get();
			if (Vehicle && Vehicle->FindSeatOf(Pawn) != INDEX_NONE)
			{
				return Vehicle;
			}
		}
	}
	return nullptr;
}

// ---------------------------------------------------------------------------------------------------------------- service

APawn* UBCVehicleSubsystem::SpawnVehicle(const FBCVehicleSpawn& Spawn)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	FTransform Pose = Spawn.Transform;
	Pose.SetScale3D(FVector::OneVector);
	// Only for the case that there is no ground yet. Otherwise it stands on its wheels at once, see ABCVehicle::StandOnWheels.
	Pose.AddToTranslation(FVector(0, 0, 12));
	ABCVehicle* Vehicle = World->SpawnActorDeferred<ABCVehicle>(ABCVehicle::StaticClass(), Pose, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Vehicle)
	{
		Vehicle->InitVehicle(Spawn);
		Vehicle->FinishSpawning(Pose);
	}
	return Vehicle;
}

bool UBCVehicleSubsystem::IsFreePlace(const FTransform& Place, FName Model, FVector& OutFloor, TArray<ABCVehicle*>* OutStreetCars) const
{
	const UWorld* World = GetWorld();
	const FVector At = Place.GetLocation();
	FHitResult Floor;
	// By the kind of object: the hull of a car blocks the channel as well, and its roof would pass for a floor.
	if (!World->LineTraceSingleByObjectType(Floor, At + FVector(0.0, 0.0, 200.0), At - FVector(0.0, 0.0, 400.0), FCollisionObjectQueryParams(ECC_WorldStatic)) || Floor.bStartPenetrating || Floor.ImpactNormal.Z < 0.85)
	{
		UE_CLOG(OutStreetCars != nullptr, LogBCVehicles, Log, TEXT("%s cannot stand where it stood: no level ground (%s)"), *Model.ToString(), *GetNameSafe(Floor.GetActor()));
		return false;
	}
	OutFloor = Floor.ImpactPoint;
	// The boards of a porch are half a metre and more above the ground. Bridges are floors too, so on a road any height will do.
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(World);
	FBCRoadPoint Road;
	const bool bRoad = Map && Map->IsReady() && Map->FindNearestRoad(OutFloor, 1500.f, Road) && Road.Distance < Road.HalfWidth;
	if (Map && Map->IsReady() && !bRoad && OutFloor.Z - Map->GetGroundHeight(OutFloor.X, OutFloor.Y) > 45.0)
	{
		UE_CLOG(OutStreetCars != nullptr, LogBCVehicles, Log, TEXT("%s cannot stand where it stood: %.0f cm above the ground, as on a porch"), *Model.ToString(), OutFloor.Z - Map->GetGroundHeight(OutFloor.X, OutFloor.Y));
		return false;
	}
	const FBCVehicleSpec& Spec = FBCVehicleSpec::Find(Model);
	// A new place needs air around it. Its own does not: whoever parks with the bumper against a wall or a pole finds the car there again.
	const double Air = OutStreetCars ? -15.0 : 15.0;
	const FVector Half = Spec.Chassis.GetExtent() + FVector(Air, Air, 0.0);
	// Above the kerb and the slope of the street, below the roof.
	const FVector Middle = OutFloor + Place.GetRotation().RotateVector(FVector(Spec.Chassis.GetCenter().X, Spec.Chassis.GetCenter().Y, 0.0)) + FVector(0.0, 0.0, 105.0);
	TArray<FOverlapResult> Found;
	World->OverlapMultiByChannel(Found, Middle, Place.GetRotation(), ECC_Vehicle, FCollisionShape::MakeBox(FVector(Half.X, Half.Y, 60.0)));
	for (const FOverlapResult& One : Found)
	{
		if (!One.bBlockingHit)
		{
			continue;
		}
		AActor* There = One.GetActor();
		ABCVehicle* Car = Cast<ABCVehicle>(There);
		if (!Car && Cast<APawn>(There))
		{
			// People make room for a car (MakeWay). The driver of this one often stands right beside it.
			continue;
		}
		if (Car && OutStreetCars && Car->GetOwnerKind() == TEXT("civilian") && !Car->HasOccupants() && Car->GetLastDriver().IsNone() && !Car->IsVehicleStolen() && Car->GetVelocity().SizeSquared() < 2500.0)
		{
			// One of the street that nobody has touched. It has come to this place after the player left theirs here.
			OutStreetCars->AddUnique(Car);
			continue;
		}
		if (OutStreetCars)
		{
			const FString Which = Car ? FString::Printf(TEXT(", %s of %s, %s, last driven by %s, %.0f cm/s"), *Car->GetLook().Model.ToString(), *Car->GetOwnerKind().ToString(),
				Car->HasOccupants() ? TEXT("with people in it") : TEXT("empty"), *Car->GetLastDriver().ToString(), Car->GetVelocity().Size()) : FString();
			UE_LOG(LogBCVehicles, Log, TEXT("%s cannot stand where it stood: %s (%s%s) is in the way"), *Model.ToString(), *GetNameSafe(There), *GetNameSafe(One.GetComponent()), *Which);
		}
		return false;
	}
	return true;
}

FTransform UBCVehicleSubsystem::FindFreePlace(const FTransform& Wanted, FName Model) const
{
	FVector Floor;
	TArray<ABCVehicle*> StreetCars;
	if (IsFreePlace(Wanted, Model, Floor, &StreetCars))
	{
		for (ABCVehicle* Car : StreetCars)
		{
			UE_LOG(LogBCVehicles, Log, TEXT("Taken away for %s, which stood here: %s of the street"), *Model.ToString(), *Car->GetLook().Model.ToString());
			Car->Destroy();
		}
		return Wanted;
	}
	// Somebody else stands there by now, or it was a porch: two cars in one place throw each other onto the next roof. So to the kerb, as near as there is room, the way the traffic goes on that side.
	const UBCWorldMapBase* Map = UBCWorldMapBase::Get(GetWorld());
	const FVector At = Wanted.GetLocation();
	FBCRoadPoint Near;
	if (Map && Map->IsReady() && Map->FindNearestRoad(At, 6000.f, Near))
	{
		const FVector Ahead = Near.Direction.GetSafeNormal2D();
		const double Mine = FVector::DotProduct(At - Near.Position, FVector(-Ahead.Y, Ahead.X, 0.0)) >= 0.0 ? 1.0 : -1.0;
		for (int32 Step = 0; Step < 26; ++Step)
		{
			const double Along = ((Step / 2 + 1) / 2) * 620.0 * (Step / 2 % 2 == 0 ? 1.0 : -1.0);
			FBCRoadPoint Here;
			if (!Map->FindNearestRoad(Near.Position + Ahead * Along, 1500.f, Here) || Here.Name != Near.Name)
			{
				// The mouth of another street.
				continue;
			}
			FVector Way = Here.Direction.GetSafeNormal2D();
			Way = FVector::DotProduct(Way, Ahead) < 0.0 ? -Way : Way;
			const double Side = Step % 2 == 0 ? Mine : -Mine;
			const FTransform Kerb((Way * Side).ToOrientationQuat(), Here.Position + FVector(-Way.Y, Way.X, 0.0) * Side * FMath::Max(0.0, Here.HalfWidth - 110.0));
			if (IsFreePlace(Kerb, Model, Floor))
			{
				UE_LOG(LogBCVehicles, Log, TEXT("No room for %s where it stood: %.0f m on, at the kerb."), *Model.ToString(), FVector::Dist2D(At, Floor) / 100.0);
				return FTransform(Kerb.GetRotation(), Floor);
			}
		}
	}
	UE_LOG(LogBCVehicles, Warning, TEXT("No room for %s within 40 m of where it stood. It is put there all the same."), *Model.ToString());
	return Wanted;
}

APawn* UBCVehicleSubsystem::RestoreVehicle(const FBCVehicleRecord& Record)
{
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_Client || Record.Model.IsNone())
	{
		return nullptr;
	}
	FTransform Pose = FindFreePlace(Record.Transform, Record.Model);
	Pose.SetScale3D(FVector::OneVector);
	Pose.AddToTranslation(FVector(0, 0, 8));
	ABCVehicle* Vehicle = World->SpawnActorDeferred<ABCVehicle>(ABCVehicle::StaticClass(), Pose, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Vehicle)
	{
		Vehicle->InitFromRecord(Record);
		Vehicle->FinishSpawning(Pose);
	}
	return Vehicle;
}

APawn* UBCVehicleSubsystem::FindVehicle(const FVector& Location, float Radius) const
{
	ABCVehicle* Best = nullptr;
	double BestDistance = Radius;
	for (const TWeakObjectPtr<ABCVehicle>& Weak : Vehicles)
	{
		ABCVehicle* Vehicle = Weak.Get();
		if (!Vehicle || Vehicle->IsWrecked() || Vehicle->GetSeats().IsEmpty())
		{
			continue;
		}
		const FVector Local = Vehicle->GetActorTransform().InverseTransformPosition(Location);
		const double Distance = FVector::Dist2D(Local, Vehicle->GetSpec().Chassis.GetClosestPointTo(Local));
		if (Distance < BestDistance && FMath::Abs(Local.Z) < 350.0)
		{
			BestDistance = Distance;
			Best = Vehicle;
		}
	}
	return Best;
}

void UBCVehicleSubsystem::GetVehicles(TArray<APawn*>& Out) const
{
	for (const TWeakObjectPtr<ABCVehicle>& Weak : Vehicles)
	{
		if (ABCVehicle* Vehicle = Weak.Get())
		{
			Out.Add(Vehicle);
		}
	}
}

void UBCVehicleSubsystem::GetTrains(TArray<AActor*>& Out) const
{
	for (const TWeakObjectPtr<ABCTrain>& Weak : Trains)
	{
		if (ABCTrain* Train = Weak.Get())
		{
			Out.Add(Train);
		}
	}
}

void UBCVehicleSubsystem::GetModels(TArray<FName>& Out) const
{
	for (const FBCVehicleSpec& Spec : FBCVehicleSpec::All())
	{
		Out.Add(Spec.Id);
	}
}

int32 UBCVehicleSubsystem::GetValue(FName Model) const
{
	return FBCVehicleSpec::Exists(Model) ? FBCVehicleSpec::Find(Model).Value : 0;
}

bool UBCVehicleSubsystem::FindRoute(const FVector& From, const FVector& To, TArray<FVector>& Out) const
{
	return Roads.FindRoute(From, To, Out);
}

void UBCVehicleSubsystem::RequestEnter(APawn* Vehicle, int32 Seat)
{
	UBCVehicleUserComponent* User = UBCVehicleUserComponent::GetLocal(GetWorld());
	if (User && Vehicle)
	{
		const APlayerController* Player = Cast<APlayerController>(User->GetOwner());
		const IBCCharacterInterface* Walker = Player ? Cast<IBCCharacterInterface>(Player->GetPawn()) : nullptr;
		if ((Walker && Walker->GetCarAhead()) || GetWorld()->GetTimeSeconds() - BrokeOffAt < 0.3)
		{
			// The second press breaks it off (UBCVehicleUserComponent); it must not begin it again in the same moment.
			return;
		}
		IBCCharacterInterface* Person = Player && !Player->HasAuthority() ? Cast<IBCCharacterInterface>(Player->GetPawn()) : nullptr;
		if (Person)
		{
			// The arm reaches for the handle while the server is asked; its own clip replaces this one.
			Person->PlayClip(TEXT("pickup"), true, false, 1.f);
		}
		User->ServerEnter(Cast<ABCVehicle>(Vehicle), static_cast<uint8>(FMath::Clamp(Seat, 0, 255)));
	}
}

void UBCVehicleSubsystem::RequestBreakOff()
{
	UBCVehicleUserComponent* User = UBCVehicleUserComponent::GetLocal(GetWorld());
	// Asked in every frame while the key is down; a few times a second is enough.
	const double Now = GetWorld()->GetTimeSeconds();
	if (User && Now - BrokeOffAt > 0.3)
	{
		BrokeOffAt = Now;
		User->ServerBreakOff();
	}
}

void UBCVehicleSubsystem::RequestExit()
{
	if (UBCVehicleUserComponent* User = UBCVehicleUserComponent::GetLocal(GetWorld()))
	{
		User->ServerExit();
	}
}

void UBCVehicleSubsystem::RequestSeat(int32 Seat)
{
	if (UBCVehicleUserComponent* User = UBCVehicleUserComponent::GetLocal(GetWorld()))
	{
		User->ServerSeat(static_cast<uint8>(FMath::Clamp(Seat, 0, 255)));
	}
}

void UBCVehicleSubsystem::SetLocalDriveInput(float Throttle, float Brake, float Steer, bool bHandbrake)
{
	if (UBCVehicleUserComponent* User = UBCVehicleUserComponent::GetLocal(GetWorld()))
	{
		FBCDriveInput Input;
		Input.Throttle = FMath::Clamp(Throttle, -1.f, 1.f);
		Input.Brake = FMath::Clamp(Brake, 0.f, 1.f);
		Input.Steer = FMath::Clamp(Steer, -1.f, 1.f);
		Input.bHandbrake = bHandbrake;
		User->Override(Input);
	}
}

void UBCVehicleSubsystem::RequestTrain(AActor* Train, float Regulator, bool bWhistle)
{
	if (UBCVehicleUserComponent* User = UBCVehicleUserComponent::GetLocal(GetWorld()))
	{
		User->ServerTrain(Cast<ABCTrain>(Train), static_cast<int8>(FMath::RoundToInt32(FMath::Clamp(Regulator, -1.f, 1.f) * 100.f)), bWhistle);
	}
}

ABCVehicleAIController* UBCVehicleSubsystem::GetDriverFor(APawn* Vehicle) const
{
	ABCVehicle* Car = Cast<ABCVehicle>(Vehicle);
	const APawn* Driver = Car && Car->HasAuthority() ? Car->GetOccupant(0) : nullptr;
	if (!Driver || Driver->IsPlayerControlled())
	{
		return nullptr;
	}
	if (ABCVehicleAIController* Existing = Cast<ABCVehicleAIController>(Car->GetController()))
	{
		return Existing;
	}
	if (Car->GetController())
	{
		// Somebody else's computer driver holds it.
		return nullptr;
	}
	FActorSpawnParameters Params;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	ABCVehicleAIController* Controller = GetWorld()->SpawnActor<ABCVehicleAIController>(Car->GetActorLocation(), Car->GetActorRotation(), Params);
	if (Controller)
	{
		Controller->Possess(Car);
	}
	return Controller;
}

bool UBCVehicleSubsystem::DriveAlong(APawn* Vehicle, const TArray<FVector>& Path, float Speed, bool bAggressive, bool bLoop)
{
	ABCVehicleAIController* Driver = Path.IsEmpty() ? nullptr : GetDriverFor(Vehicle);
	if (!Driver)
	{
		return false;
	}
	if (Path.Num() == 1)
	{
		Driver->DriveTo(Path[0], Speed, bAggressive);
	}
	else
	{
		Driver->DriveAlong(Path, Speed, bAggressive, bLoop);
	}
	return true;
}

bool UBCVehicleSubsystem::Chase(APawn* Vehicle, AActor* Target, float Speed)
{
	ABCVehicleAIController* Driver = Target ? GetDriverFor(Vehicle) : nullptr;
	if (Driver)
	{
		Driver->Chase(Target, Speed);
	}
	return Driver != nullptr;
}

void UBCVehicleSubsystem::StopDriving(APawn* Vehicle)
{
	if (ABCVehicleAIController* Driver = Vehicle ? Cast<ABCVehicleAIController>(Vehicle->GetController()) : nullptr)
	{
		Driver->StopDriving(false);
	}
}
