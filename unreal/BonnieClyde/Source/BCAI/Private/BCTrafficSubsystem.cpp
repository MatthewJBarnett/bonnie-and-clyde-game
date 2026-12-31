#include "BCTrafficSubsystem.h"

#include "BCCsv.h"
#include "BCAISettings.h"
#include "BCAIWorldComponent.h"
#include "BCBarks.h"
#include "BCBrainComponent.h"
#include "BCCrowdSubsystem.h"
#include "BCEventSubsystem.h"
#include "BCCarYears.h"
#include "BCGameFramework.h"
#include "BCNPCCharacter.h"
#include "BCPeopleSubsystem.h"
#include "BCPopulationBubble.h"
#include "BCSight.h"
#include "BCTrafficVisual.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "GameFramework/PlayerState.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCVehiclesInterface.h"

namespace
{
	constexpr float Braking = 420.f;		// comfortable, cm/s2; drum brakes of 1930 did not do much better
	constexpr float HardBraking = 620.f;
	constexpr int32 ParkedKey = 100000;
	constexpr double FarSight = 26000.0;	// new cars, see IsCarSeen

	/** Not on the road before it was built. Every machine has the same date, so a parked car is the same for everybody. */
	bool IsBuilt(const UWorld* World, FName Model)
	{
		const ABCGameState* Calendar = World ? World->GetGameState<ABCGameState>() : nullptr;
		return !Calendar || BCCarYears::IsBuilt(Model, Calendar->GetDateDay());
	}

	uint16 StampOf(double Seconds)
	{
		return static_cast<uint16>(static_cast<uint64>(FMath::Max(Seconds, 0.0) * 50.0) & 0xFFFF);
	}
	float AgeOf(uint16 Stamp, double Seconds)
	{
		// Differences wrap after 22 minutes; anything that looks older than ten is from the future by a hair.
		const uint16 Difference = static_cast<uint16>(StampOf(Seconds) - Stamp);
		return Difference > 30000 ? 0.f : Difference / 50.f;
	}
}

bool UBCTrafficSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCTrafficSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCTrafficSubsystem, STATGROUP_Tickables);
}

bool UBCTrafficSubsystem::IsServer() const
{
	return GetWorld()->GetNetMode() != NM_Client;
}

float UBCTrafficSubsystem::Now() const
{
	return static_cast<float>(GetWorld()->GetTimeSeconds());
}

UBCPopulationAsset* UBCTrafficSubsystem::GetAsset() const
{
	return GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPopulation();
}

const UBCLaneGraphSubsystem* UBCTrafficSubsystem::GetGraph() const
{
	return GetWorld()->GetSubsystem<UBCLaneGraphSubsystem>();
}

void UBCTrafficSubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Traffic);
	Super::Tick(DeltaTime);
	const UBCLaneGraphSubsystem* Graph = GetGraph();
	if (!GetWorld()->HasBegunPlay() || !Graph || !Graph->IsReady() || GetAsset()->Vehicles.Num() == 0)
	{
		return;
	}
	if (IsServer())
	{
		TArray<FBCAIPlayer> Players;
		GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Players);
		ReadWeather(Players);
		if ((ObstacleTimer -= DeltaTime) <= 0.f)
		{
			ObstacleTimer = 0.1f;
			GatherObstacles();
		}
		if ((SpawnTimer -= DeltaTime) <= 0.f)
		{
			SpawnTimer = 0.25f;
			Populate(Players);
		}
		Drive(FMath::Min(DeltaTime, 0.1f));
		if ((RealTimer -= DeltaTime) <= 0.f)
		{
			RealTimer = 0.1f;
			MakeReal(Players);
			ReturnParked(Players);
		}
		DriverElapsed += DeltaTime;
		if ((DriverTimer -= DeltaTime) <= 0.f)
		{
			DriverTimer = 0.05f;
			UpdateDrivers(DriverElapsed);
			DriverElapsed = 0.f;
		}
		if ((SendTimer -= DeltaTime) <= 0.f)
		{
			SendTimer = 0.1f;
			SendCars(Players);
		}
	}
	if (GetWorld()->GetNetMode() != NM_DedicatedServer)
	{
		UpdateVisuals(DeltaTime);
	}
}

void UBCTrafficSubsystem::ReadWeather(const TArray<FBCAIPlayer>& Players)
{
	const IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(this);
	if (!Environment || (WeatherTimer -= GetWorld()->GetDeltaSeconds()) > 0.f)
	{
		return;
	}
	WeatherTimer = 2.f;
	bNight = Environment->IsNight();
	// Traffic exists only around players, so the weather there is the weather it drives in.
	for (FCar& Car : Cars)
	{
		const FBCWeatherSample Weather = Environment->SampleWeather(GetGraph()->GetLanes()[Car.Lane].Path.At(Car.Distance));
		Car.Wet = Weather.Rain;
		Car.Soil = FMath::Max(Weather.Dust, Weather.Mist * 0.6f);
	}
	Rain = 0.f;
	Dust = 0.f;
}

// ---- which roads, how many

void UBCTrafficSubsystem::CloseRoad(const FVector& Position, float Radius, float Seconds)
{
	if (!IsServer())
	{
		return;
	}
	Closures.RemoveAll([&Position](const FClosure& Closure) { return FVector::Dist2D(Closure.Position, Position) < Closure.Radius; });
	if (Seconds > 0.f)
	{
		Closures.Add({Position, FMath::Max(Radius, 400.f), Now() + Seconds});
	}
}

bool UBCTrafficSubsystem::IsClosed(int32 Lane) const
{
	const FBCPath& Path = GetGraph()->GetLanes()[Lane].Path;
	for (const FClosure& Closure : Closures)
	{
		float Squared = 0.f;
		Path.Project(Closure.Position, Squared);
		if (Squared < FMath::Square(Closure.Radius))
		{
			return true;
		}
	}
	return false;
}

float UBCTrafficSubsystem::GetDensity(const FVector& Position) const
{
	const UBCLaneGraphSubsystem* Graph = GetGraph();
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	const float Hour = State ? State->Hour : 12.f;
	const FBCTown& Town = Graph->GetTowns()[Graph->FindTown(Position)];
	const float Place = Town.bCity ? 1.f : Town.Radius > 14000.f ? 0.55f : Town.Radius > 0.f ? 0.42f : 0.34f;
	const float Time = Hour < 5.f ? 0.12f : Hour < 7.f ? 0.5f : Hour < 19.f ? 1.f : Hour < 23.f ? 0.6f : 0.25f;
	float Wet = Rain;
	float Soil = Dust;
	if (const IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(this))
	{
		const FBCWeatherSample Weather = Environment->SampleWeather(Position);
		Wet = Weather.Rain;
		Soil = Weather.Dust;
	}
	// Saturday is the day on which everybody drives to town.
	const float Day = State && State->GetWeekday() == 6 && Hour > 8.f && Hour < 19.f ? 1.25f : 1.f;
	return Place * Time * Day * (1.f - 0.35f * Wet) * (1.f - 0.85f * Soil);
}

/** Nobody drives into a street of 50 m that ends in a field, turns round on the spot and comes back: at the crossing in Grapevine four cars in ten did. */
static bool IsDeadEnd(const UBCLaneGraphSubsystem& Graph, int32 Lane)
{
	const int32 Node = Graph.GetLanes()[Lane].Node;
	return Node != INDEX_NONE && Graph.GetNodes()[Node].Edges.Num() < 2;
}

/** BCSight's rule for something as big as a car. On a straight street a car that comes out of nothing is noticed much further away than a person: up to 260 m, where it is a hundredth of the picture. */
static bool IsCarSeen(const UWorld* World, const FVector& Place, const AActor* Ignore = nullptr, double Range = 12000.0)
{
	BCSight::FAsk Ask;
	Ask.Range = Range;
	Ask.Radius = 200.0;
	Ask.Height = 160.0;
	Ask.Ignore = Ignore;
	return BCSight::IsSeen(World, Place, Ask);
}

bool UBCTrafficSubsystem::AddCar(int32 Lane, float Distance)
{
	const UBCLaneGraphSubsystem* Graph = GetGraph();
	const UBCPopulationAsset* Asset = GetAsset();
	const FBCLane& Road = Graph->GetLanes()[Lane];
	for (const FCar& Other : Cars)
	{
		if (Other.Lane == Lane && FMath::Abs(Other.Distance - Distance) < 1600.f)
		{
			return false;
		}
	}
	FCar Car;
	Car.Seed = static_cast<uint32>(FMath::Rand()) * 7919u + NextId;
	const bool bCity = Graph->GetTowns()[Road.Town].bCity;
	const int32 Axis = bCity ? 0 : Road.Town == Graph->GetTowns().Num() - 1 ? 2 : 1;
	double Total = 0.0;
	for (const FBCTrafficModel& Model : Asset->Vehicles)
	{
		Total += IsBuilt(GetWorld(), Model.Id) ? Model.Share[Axis] : 0.0;
	}
	double Aim = BCAI::Hash01(Car.Seed, 1) * Total;
	for (int32 Index = 0; Index < Asset->Vehicles.Num(); ++Index)
	{
		Aim -= IsBuilt(GetWorld(), Asset->Vehicles[Index].Id) ? Asset->Vehicles[Index].Share[Axis] : 0.0;
		if (Aim < 0.0)
		{
			Car.Model = Index;
			break;
		}
	}
	const FBCTrafficModel& Model = Asset->Vehicles[Car.Model];
	Car.Id = NextId;
	NextId = NextId >= 60000 ? 1 : NextId + 1;
	Car.Paint = static_cast<uint8>(BCAI::Hash(Car.Seed, 2) & 0xFF);
	Car.Lane = Lane;
	Car.Distance = Distance;
	Car.HalfLength = static_cast<float>(Model.HalfSize.X);
	Car.Pace = Model.Pace * BCAI::HashRange(Car.Seed, 3, 0.82f, 1.12f);
	Car.TopSpeed = Model.TopSpeed;
	Car.Speed = FMath::Min(Road.SpeedLimit * Car.Pace, Car.TopSpeed);
	Car.NextLane = ChooseNext(Car);
	Cars.Add(Car);
	return true;
}

void UBCTrafficSubsystem::RemoveCar(int32 Index)
{
	Release(Cars[Index]);
	Cars.RemoveAtSwap(Index);
}

void UBCTrafficSubsystem::Populate(const TArray<FBCAIPlayer>& Players)
{
	const UBCAISettings& Settings = UBCAISettings::Get();
	const UBCLaneGraphSubsystem* Graph = GetGraph();
	Closures.RemoveAll([this](const FClosure& Closure) { return Now() > Closure.Until; });

	for (int32 Index = Cars.Num() - 1; Index >= 0; --Index)
	{
		const FVector Position = Graph->GetLanes()[Cars[Index].Lane].Path.At(Cars[Index].Distance);
		double Nearest = TNumericLimits<double>::Max();
		for (const FBCAIPlayer& Player : Players)
		{
			Nearest = FMath::Min(Nearest, FVector::Dist2D(Player.Position, Position));
		}
		// Whoever is stuck for a minute gives up when nobody watches.
		if (Nearest > Settings.CarForget || (Cars[Index].StoppedFor > 60.f && Cars[Index].Mode == EMode::Drive && Nearest > 12000.0 && !IsCarSeen(GetWorld(), Position, nullptr, FarSight)))
		{
			RemoveCar(Index);
		}
	}

	// Friends who are together share their cars; for every separate place there is an equal part of the total.
	int32 Areas = 0;
	for (int32 Index = 0; Index < Players.Num(); ++Index)
	{
		bool bApart = true;
		for (int32 Other = 0; Other < Index; ++Other)
		{
			bApart &= FVector::DistSquared2D(Players[Index].Position, Players[Other].Position) > FMath::Square(static_cast<double>(Settings.CarSpawnMax));
		}
		Areas += bApart ? 1 : 0;
	}
	const float Share = FMath::Min(Settings.CarsPerPlayer, Settings.CarsTotal / FMath::Max(1, Areas)) * UBCAISettings::GetShare();

	if (bFirstFill && Cars.IsEmpty())
	{
		// The number of a car chooses its driver: not the same ones in each game.
		NextId = static_cast<uint16>(FMath::RandRange(1, 50000));
	}
	int32 Fresh = 0;
	const int32 MaxFresh = bFirstFill ? 200 : 4;
	for (const FBCAIPlayer& Player : Players)
	{
		if (Cars.Num() >= Settings.CarsTotal || Fresh >= MaxFresh)
		{
			break;
		}
		int32 Near = 0;
		for (const FCar& Car : Cars)
		{
			Near += FVector::DistSquared2D(Graph->GetLanes()[Car.Lane].Path.At(Car.Distance), Player.Position) < FMath::Square(static_cast<double>(Settings.CarSpawnMax)) ? 1 : 0;
		}
		for (const FDriver& Driver : Drivers)
		{
			// Those that are real just now count as well. Each one that came near was replaced by another, and the street filled up.
			Near += Driver.bAmbient && Driver.Vehicle.IsValid() && FVector::DistSquared2D(Driver.Vehicle->GetActorLocation(), Player.Position) < FMath::Square(static_cast<double>(Settings.CarSpawnMax)) ? 1 : 0;
		}
		const int32 Wanted = FMath::RoundToInt32(Share * GetDensity(Player.Position));
		if (Near >= Wanted)
		{
			continue;
		}
		TArray<int32> Lanes;
		Graph->FindLanesInRadius(Player.Position, Settings.CarSpawnMax, Lanes);
		for (int32 Try = 0; Try < 12 && Near < Wanted && Fresh < MaxFresh && Lanes.Num() > 0 && Cars.Num() < Settings.CarsTotal; ++Try)
		{
			const int32 Lane = Lanes[FMath::RandRange(0, Lanes.Num() - 1)];
			const FBCLane& Road = Graph->GetLanes()[Lane];
			if (Road.Width < 230.f || Road.Path.Length < 1500.f || IsClosed(Lane) || IsDeadEnd(*Graph, Lane) || (Road.Kind == EBCRoadKind::Dirt && FMath::FRand() < 0.6f))
			{
				continue;
			}
			const float Distance = FMath::FRandRange(300.f, Road.Path.Length - 300.f);
			const FVector Position = Road.Path.At(Distance);
			bool bGood = true;
			for (const FBCAIPlayer& Other : Players)
			{
				const double Away = FVector::Dist2D(Other.Position, Position);
				// The very first cars may be close; later ones come from beyond where they could be seen to appear.
				const bool bAhead = FVector::DotProduct((Position - Other.Eye).GetSafeNormal2D(), Other.AimDirection.GetSafeNormal2D()) > 0.3;
				bGood &= Away > (bFirstFill ? 2500.0 : bAhead ? Settings.CarSpawnMin * 1.35 : Settings.CarSpawnMin * 0.75);
			}
			// Neither straight ahead nor in the mirror.
			bGood = bGood && (bFirstFill || !IsCarSeen(GetWorld(), Position, nullptr, FarSight));
			if (bGood && AddCar(Lane, Distance))
			{
				++Near;
				++Fresh;
			}
		}
	}
	bFirstFill = bFirstFill && Players.Num() == 0;
}

int32 UBCTrafficSubsystem::ChooseNext(const FCar& Car) const
{
	const TArray<FBCLane>& Lanes = GetGraph()->GetLanes();
	const FBCLane& Road = Lanes[Car.Lane];
	float Total = 0.f;
	TArray<float, TInlineAllocator<4>> Weights;
	for (const int32 Next : Road.Next)
	{
		float Weight = 1.f;
		if (!Road.bTurn && Lanes[Next].bTurn)
		{
			const int32 Exit = Lanes[Next].Next.Num() ? Lanes[Next].Next[0] : INDEX_NONE;
			if (Exit == INDEX_NONE || Lanes[Exit].Width < 230.f || IsDeadEnd(*GetGraph(), Exit))
			{
				Weight = 0.02f;
			}
			else
			{
				// Most go straight on, keep to the better road, and nobody drives into a roadblock on purpose.
				Weight = (Lanes[Next].Turn == 0 ? 2.6f : 1.f) * (Lanes[Exit].Kind == EBCRoadKind::Dirt ? 0.35f : Lanes[Exit].Kind == Road.Kind ? 1.6f : 1.f) * (IsClosed(Exit) ? 0.02f : 1.f);
			}
		}
		Weights.Add(Weight);
		Total += Weight;
	}
	float Aim = FMath::FRand() * Total;
	for (int32 Index = 0; Index < Weights.Num(); ++Index)
	{
		Aim -= Weights[Index];
		if (Aim <= 0.f)
		{
			return Road.Next[Index];
		}
	}
	return INDEX_NONE;
}

// ---- junctions: first come, first served

bool UBCTrafficSubsystem::TurnsConflict(int32 A, int32 B)
{
	const uint64 Key = (static_cast<uint64>(FMath::Min(A, B)) << 32) | static_cast<uint32>(FMath::Max(A, B));
	if (const bool* Known = Conflicts.Find(Key))
	{
		return *Known;
	}
	const TArray<FBCLane>& Lanes = GetGraph()->GetLanes();
	bool bConflict = false;
	for (int32 I = 0; I <= 8 && !bConflict; ++I)
	{
		const FVector One = Lanes[A].Path.At(Lanes[A].Path.Length * I / 8.f);
		for (int32 J = 0; J <= 8 && !bConflict; ++J)
		{
			bConflict = FVector::DistSquared2D(One, Lanes[B].Path.At(Lanes[B].Path.Length * J / 8.f)) < FMath::Square(230.0);
		}
	}
	Conflicts.Add(Key, bConflict);
	return bConflict;
}

bool UBCTrafficSubsystem::MayCross(FCar& Car)
{
	const TArray<FBCLane>& Lanes = GetGraph()->GetLanes();
	const int32 Node = Lanes[Car.Lane].Node;
	if (Car.Reserved == Node || Node == INDEX_NONE || !GetGraph()->GetNodes()[Node].IsJunction() || Now() < Car.ScaredUntil)
	{
		return true;
	}
	TArray<FReservation>& Taken = Junctions.FindOrAdd(Node);
	for (const FReservation& Reservation : Taken)
	{
		if (Reservation.Car != Car.Id && TurnsConflict(Reservation.Turn, Car.NextLane))
		{
			return false;
		}
	}
	Taken.Add({Car.Id, Car.NextLane});
	Car.Reserved = Node;
	return true;
}

void UBCTrafficSubsystem::Release(FCar& Car)
{
	if (Car.Reserved != INDEX_NONE)
	{
		if (TArray<FReservation>* Taken = Junctions.Find(Car.Reserved))
		{
			Taken->RemoveAll([&Car](const FReservation& Reservation) { return Reservation.Car == Car.Id; });
		}
		Car.Reserved = INDEX_NONE;
	}
}

// ---- things in the road

void UBCTrafficSubsystem::GatherObstacles()
{
	Obstacles.Reset();
	if (const UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(this))
	{
		TArray<APawn*> Vehicles;
		Service->GetVehicles(Vehicles);
		TMap<TWeakObjectPtr<const APawn>, FStanding> Still;
		for (const APawn* Vehicle : Vehicles)
		{
			if (!IsValid(Vehicle))
			{
				continue;
			}
			// As long and as wide as it is: a bus, a truck across the road, a car with two wheels on the kerb.
			const IBCAIVehicle* Shape = Cast<IBCAIVehicle>(Vehicle);
			const FBox Print = Shape ? Shape->GetFootprint() : FBox(FVector(-200.0, -82.0, 0.0), FVector(200.0, 82.0, 170.0));
			const FVector Half = Print.GetExtent();
			const FTransform Pose = Vehicle->GetActorTransform();
			FVector Place = Pose.TransformPosition(Print.GetCenter());
			Place.Z = Pose.GetLocation().Z;
			const FVector Velocity = Vehicle->GetVelocity();
			if (Velocity.SizeSquared() < 2500.0)
			{
				const FStanding* Known = Standing.Find(Vehicle);
				FStanding Seen = Known ? *Known : FStanding{Place, false};
				if (!Known || FVector::DistSquared(Known->At, Place) > FMath::Square(100.0))
				{
					float Along = 0.f;
					Seen = {Place, GetGraph()->FindNearestLane(Place, 600.f + static_cast<float>(Half.X), Along) != INDEX_NONE};
				}
				Still.Add(Vehicle, Seen);
				if (!Seen.bNearRoad)
				{
					continue;
				}
			}
			Obstacles.Add({Place, Velocity, static_cast<float>(Half.Y), Vehicle, Pose.GetUnitAxis(EAxis::X) * FMath::Max(Half.X - Half.Y, 0.0)});
		}
		Standing = MoveTemp(Still);
		TArray<AActor*> Trains;
		Service->GetTrains(Trains);
		for (AActor* Train : Trains)
		{
			// A train is as many things in the road as it has cars, and nobody stops on the line in front of one.
			if (const IBCTrainInterface* Line = Cast<IBCTrainInterface>(Train))
			{
				for (int32 Car = 0; Car < Line->GetNumCars(); ++Car)
				{
					const FTransform Place = Line->GetCarTransform(Car);
					Obstacles.Add({Place.GetLocation(), Place.GetUnitAxis(EAxis::X) * Line->GetTrainSpeed(), 620.f, Train});
				}
			}
		}
	}
	for (TActorIterator<ACharacter> It(GetWorld()); It; ++It)
	{
		if (!It->GetAttachParentActor())
		{
			Obstacles.Add({It->GetActorLocation(), It->GetVelocity(), 45.f, *It});
		}
	}
	for (const FClosure& Closure : Closures)
	{
		Obstacles.Add({Closure.Position, FVector::ZeroVector, Closure.Radius * 0.5f, nullptr});
	}
	// Passers-by who are crossing in front of a car are looked up car by car: there are hundreds of them and few on the road.
	for (FCar& Car : Cars)
	{
		FTransform Pose;
		PoseOnLane(Car.Lane, Car.NextLane, Car.Distance, Car.Lateral, Car.HalfLength, Pose);
		const FVector Forward = Pose.GetUnitAxis(EAxis::X);
		const float Reach = 700.f + Car.HalfLength + FMath::Square(Car.Speed) / (2.f * Braking);
		const FVector Side = FVector(-Forward.Y, Forward.X, 0.0).GetSafeNormal();
		const FVector Middle = Pose.GetLocation() - Side * Car.Lateral;
		PlanPass(Car, Middle, Forward, Reach);
		// Whoever goes round something looks along the way it will take.
		Car.ObstacleGap = FindGap(Car.Pass < 0.f ? Middle + Side * Car.Pass : Pose.GetLocation(), Forward, Car.HalfLength, Reach, nullptr);
		Car.ObstacleGap = FMath::Min(Car.ObstacleGap, FindGapToCrowd(Pose.GetLocation(), Forward, Car.HalfLength, Reach));
	}
}

float UBCTrafficSubsystem::FindGapToCrowd(const FVector& Position, const FVector& Forward, float HalfLength, float Reach) const
{
	float Gap = 1.0e6f;
	UBCCrowdSubsystem* Crowd = GetWorld()->GetSubsystem<UBCCrowdSubsystem>();
	const FVector Right(-Forward.Y, Forward.X, 0.0);
	TArray<int32> Near;
	Crowd->FindNear(Position + Forward * (Reach * 0.5), Reach * 0.5f, Near);
	for (const int32 Person : Near)
	{
		FVector Place;
		FVector Velocity;
		if (Crowd->GetMotion(Person, Place, Velocity))
		{
			const FVector To = Place + Velocity * 0.7 - Position;
			const float Along = static_cast<float>(FVector::DotProduct(To, Forward));
			if (Along > HalfLength && FMath::Abs(FVector::DotProduct(To, Right)) < 130.0)
			{
				Gap = FMath::Min(Gap, Along - HalfLength - 60.f);
			}
		}
	}
	return Gap;
}

float UBCTrafficSubsystem::FindGap(const FVector& Position, const FVector& Direction, float HalfLength, float Reach, const AActor* Self, const FObstacle** OutBlocker, const FBCPath* Lane) const
{
	float Gap = 1.0e6f;
	const FVector Forward = Direction.GetSafeNormal2D();
	const FVector Right(-Forward.Y, Forward.X, 0.0);
	for (const FObstacle& Obstacle : Obstacles)
	{
		const AActor* Thing = Self ? Obstacle.Actor.Get() : nullptr;
		if (Thing && (Thing == Self || Thing->GetAttachParentActor() == Self))
		{
			continue;
		}
		const FVector Here = Obstacle.Position - Position;
		if (Here.SizeSquared2D() > FMath::Square(Reach + Obstacle.Radius + 900.0) || FMath::Abs(Here.Z) > 350.0)
		{
			continue;
		}
		const double Long = Obstacle.Radius + FMath::Abs(FVector::DotProduct(Obstacle.Axis, Forward));
		const double Wide = Obstacle.Radius + FMath::Abs(FVector::DotProduct(Obstacle.Axis, Right));
		// Where it will be in a moment counts as well as where it is.
		for (const double Ahead : {0.0, 0.8})
		{
			const FVector To = Here + Obstacle.Velocity * Ahead;
			const double Along = FVector::DotProduct(To, Forward);
			const double Across = FMath::Abs(FVector::DotProduct(To, Right));
			const float Space = static_cast<float>(Along - Long) - HalfLength - 40.f;
			if (Along > 0.0 && Across < 95.0 + Wide && Space < Gap)
			{
				if (Lane && Obstacle.Velocity.SizeSquared2D() < 2500.0)
				{
					// One degree off the lane is 26 cm at 15 m: enough to brake for every car at the kerb.
					float Squared = 0.f;
					const float At = Lane->Project(Obstacle.Position, Squared);
					if (At > 1.f && At < Lane->Length - 1.f && Squared > FMath::Square(95.0 + Wide))
					{
						continue;
					}
				}
				Gap = Space;
				if (OutBlocker)
				{
					*OutBlocker = &Obstacle;
				}
			}
		}
	}
	return Gap;
}

float UBCTrafficSubsystem::FindGapToPictures(const FVector& Position, const FVector& Direction, float HalfLength, float Reach) const
{
	float Gap = 1.0e6f;
	const FVector Forward = Direction.GetSafeNormal2D();
	const FVector Right(-Forward.Y, Forward.X, 0.0);
	const TArray<FBCLane>& Lanes = GetGraph()->GetLanes();
	for (const FCar& Other : Cars)
	{
		FVector Place;
		FVector Way;
		Lanes[Other.Lane].Path.Sample(Other.Distance, Place, Way);
		const FVector To = Place + FVector(-Way.Y, Way.X, 0.0) * Other.Lateral - Position;
		const double Along = FVector::DotProduct(To, Forward);
		if (Along > 0.0 && Along < Reach + 900.0 && FMath::Abs(To.Z) < 350.0 && FMath::Abs(FVector::DotProduct(To, Right)) < 180.0)
		{
			Gap = FMath::Min(Gap, static_cast<float>(Along) - Other.HalfLength - HalfLength - 40.f);
		}
	}
	return Gap;
}

float UBCTrafficSubsystem::PatienceWith(const FObstacle& Thing, const FVector& Forward) const
{
	const IBCVehicleInterface* Vehicle = Cast<IBCVehicleInterface>(Thing.Actor.Get());
	if (!Vehicle || Thing.Velocity.SizeSquared2D() > FMath::Square(60.0))
	{
		return -1.f;
	}
	if (FMath::Abs(FVector::DotProduct(Thing.Axis, Forward)) < Thing.Axis.Size2D() * 0.75)
	{
		// Across the road: that looks like an accident or the police. Nobody hurries past.
		return 25.f;
	}
	const APawn* AtWheel = Vehicle->GetOccupant(0);
	return !AtWheel ? 0.f : AtWheel->IsPlayerControlled() ? 5.f : 12.f;
}

bool UBCTrafficSubsystem::IsWayFree(const FVector& Position, const FVector& Forward, float Near, float Far, const FCar* Me, const AActor* Self) const
{
	const FVector Right = FVector(-Forward.Y, Forward.X, 0.0).GetSafeNormal();
	const auto Blocks = [&](const FVector& Place, double Long, double Wide, bool bMoves)
	{
		const FVector To = Place - Position;
		const double Along = FVector::DotProduct(To, Forward);
		return FMath::Abs(To.Z) < 350.0 && Along + Long > -300.0 && Along - Long < (bMoves ? Far : Near) && FMath::Abs(FVector::DotProduct(To, Right)) < 95.0 + Wide;
	};
	for (const FObstacle& Thing : Obstacles)
	{
		const double Long = Thing.Radius + FMath::Abs(FVector::DotProduct(Thing.Axis, Forward));
		const double Wide = Thing.Radius + FMath::Abs(FVector::DotProduct(Thing.Axis, Right));
		if ((!Self || Thing.Actor.Get() != Self) && Blocks(Thing.Position, Long, Wide, Thing.Velocity.SizeSquared2D() > 2500.0))
		{
			return false;
		}
	}
	const TArray<FBCLane>& Lanes = GetGraph()->GetLanes();
	for (const FCar& Other : Cars)
	{
		FVector Place;
		FVector Direction;
		Lanes[Other.Lane].Path.Sample(Other.Distance, Place, Direction);
		if (&Other != Me && Blocks(Place + FVector(-Direction.Y, Direction.X, 0.0) * Other.Lateral, Other.HalfLength, 90.0, Other.Speed > 50.f))
		{
			return false;
		}
	}
	return true;
}

void UBCTrafficSubsystem::PlanPass(FCar& Car, const FVector& Middle, const FVector& Forward, float Reach) const
{
	const bool bOut = Car.Pass < 0.f;
	const float Before = Car.Pass;
	Car.Pass = 0.f;
	if (Car.Mode != EMode::Drive)
	{
		return;
	}
	// Once out, look from behind the tail, so that nobody turns back in while still beside the thing.
	const float Back = bOut ? Car.HalfLength + 250.f : 0.f;
	const FObstacle* Thing = nullptr;
	const float Space = FindGap(Middle - Forward * Back, Forward, bOut ? 0.f : Car.HalfLength, Reach + Back, nullptr, &Thing);
	if (!Thing)
	{
		return;
	}
	const bool bBeside = bOut && Space < Back + Car.HalfLength + 100.f;
	const float Patience = PatienceWith(*Thing, Forward);
	const FBCLane& Road = GetGraph()->GetLanes()[Car.Lane];
	const FVector Right = FVector(-Forward.Y, Forward.X, 0.0).GetSafeNormal();
	const double Wide = Thing->Radius + FMath::Abs(FVector::DotProduct(Thing->Axis, Right));
	const double Long = Thing->Radius + FMath::Abs(FVector::DotProduct(Thing->Axis, Forward));
	const float Shift = static_cast<float>(FVector::DotProduct(Thing->Position - Middle, Right) - Wide) - 120.f;
	// No further than the other lane.
	const bool bRoom = Shift < 0.f && Shift > -FMath::Min(Road.Width * 1.07f + 60.f, 480.f);
	if (Patience < 0.f || !bRoom || (!bOut && Car.StoppedFor < Patience))
	{
		Car.Pass = bBeside ? Before : 0.f;
		return;
	}
	if (!bBeside)
	{
		const float Need = FMath::Max(Space - Back, 0.f) + static_cast<float>(Long) * 2.f + Car.HalfLength * 2.f + 300.f;
		// Not into a junction, unless an empty car stands there and will not move.
		const bool bJunction = Road.bTurn || Road.Path.Length - Car.Distance < Need;
		if ((bJunction && !(Patience <= 0.f && (bOut || Car.StoppedFor > 6.f))) || !IsWayFree(Middle + Right * Shift, Forward, Need + Car.HalfLength, Need + 5000.f, &Car, nullptr))
		{
			return;
		}
	}
	// A second car behind the first: stay out far enough for both.
	Car.Pass = bBeside ? FMath::Min(Shift, Before) : Shift;
	const float Left = FMath::Max(Car.Lateral - Car.Pass, 1.f);
	const float Room = bOut ? Space - Back - Car.HalfLength : Space;
	Car.PassSpeed = FMath::Clamp(Room * 60.f / Left, 50.f, 700.f);
}

bool UBCTrafficSubsystem::CanPullOver(const FCar& Car) const
{
	const UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	const TArray<FBCParkingSpot>& Parking = GetGraph()->GetParking();
	FVector Here;
	FVector Forward;
	GetGraph()->GetLanes()[Car.Lane].Path.Sample(Car.Distance, Here, Forward);
	for (const int32 Spot : WatchedParking)
	{
		const FVector To = Parking[Spot].Transform.GetLocation() - Here;
		const double Along = FVector::DotProduct(To, Forward);
		const double Aside = FVector::DotProduct(To, FVector(-Forward.Y, Forward.X, 0.0));
		if (Along > -500.0 && Along < 2500.0 && Aside > 0.0 && Aside < 700.0 && (!(Shared && Shared->IsParkingTaken(Spot)) || IsSpotBlocked(Parking[Spot].Transform)))
		{
			// It would stop inside the parked car.
			return false;
		}
	}
	return true;
}

void UBCTrafficSubsystem::Frighten(const FVector& Position, float Radius)
{
	for (FDriver& Driver : Drivers)
	{
		// The real ones as well, or a car grew calm by coming nearer to the shots.
		if (Driver.bAmbient && Driver.Vehicle.IsValid() && FVector::DistSquared2D(Driver.Vehicle->GetActorLocation(), Position) < FMath::Square(static_cast<double>(Radius)))
		{
			Driver.ScaredUntil = Now() + FMath::FRandRange(12.f, 25.f);
		}
	}
	for (FCar& Car : Cars)
	{
		if (FVector::DistSquared2D(GetGraph()->GetLanes()[Car.Lane].Path.At(Car.Distance), Position) < FMath::Square(static_cast<double>(Radius)))
		{
			Car.ScaredUntil = Now() + FMath::FRandRange(12.f, 25.f);
			if (Car.Mode != EMode::Broken)
			{
				Car.Mode = EMode::Drive;
			}
		}
	}
}

// ---- driving

void UBCTrafficSubsystem::Drive(float DeltaTime)
{
	const TArray<FBCLane>& Lanes = GetGraph()->GetLanes();
	const UBCAISettings& Settings = UBCAISettings::Get();
	const float Time = Now();
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	const float Hour = State ? State->Hour : 12.f;
	const bool bDark = IBCEnvironmentInterface::Get(this) ? bNight : Hour < 6.3f || Hour > 19.2f;

	TMap<int32, TArray<int32>> OnLane;
	for (int32 Index = 0; Index < Cars.Num(); ++Index)
	{
		OnLane.FindOrAdd(Cars[Index].Lane).Add(Index);
	}
	// Police or anyone else with a siren: pull over and let them by.
	TArray<FVector, TInlineAllocator<4>> Sirens;
	for (const FDriver& Driver : Drivers)
	{
		if (Driver.bSiren && Driver.Vehicle.IsValid())
		{
			Sirens.Add(Driver.Vehicle->GetActorLocation());
		}
	}

	for (int32 Index = 0; Index < Cars.Num(); ++Index)
	{
		FCar& Car = Cars[Index];
		const FBCLane& Road = Lanes[Car.Lane];
		const bool bScared = Time < Car.ScaredUntil;
		const FVector Here = Road.Path.At(Car.Distance);

		bool bSiren = false;
		for (const FVector& Siren : Sirens)
		{
			bSiren |= FVector::DistSquared2D(Siren, Here) < FMath::Square(5500.0);
		}
		if (Car.Mode == EMode::Drive && !Road.bTurn)
		{
			if (bSiren && Road.Path.Length - Car.Distance > 900.f && CanPullOver(Car))
			{
				Car.Mode = EMode::PullOver;
				Car.ModeUntil = Time + 6.f;
			}
			else if (!bScared && FMath::FRand() < Settings.BreakdownPerMinute * DeltaTime / 60.f && Road.Path.Length - Car.Distance > 2500.f)
			{
				Car.Mode = EMode::Broken;
				Car.ModeUntil = Time + FMath::FRandRange(90.f, 240.f);
				if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
				{
					Events->Broadcast(BCAITags::Breakdown, nullptr, nullptr, Here, GetAsset()->Vehicles[Car.Model].Id);
				}
			}
		}
		else if (Car.Mode != EMode::Drive && Time > Car.ModeUntil)
		{
			if (bSiren && Car.Mode == EMode::PullOver)
			{
				Car.ModeUntil = Time + 2.f;
			}
			else
			{
				Car.Mode = EMode::Drive;
			}
		}

		// The speed this driver wants.
		float Want = FMath::Min(Road.SpeedLimit * Car.Pace * (bScared ? 1.7f : 1.f) * (1.f - 0.25f * FMath::Max(Rain, Car.Wet)) * (1.f - 0.55f * FMath::Max(Dust, Car.Soil)), Car.TopSpeed);
		const float ToEnd = Road.Path.Length - Car.Distance;
		if (!Road.bTurn && Car.NextLane != INDEX_NONE)
		{
			// Slow down in time for the turn.
			const float TurnSpeed = Lanes[Car.NextLane].SpeedLimit * (bScared ? 1.35f : 1.f);
			Want = FMath::Min(Want, FMath::Sqrt(FMath::Square(TurnSpeed) + 2.f * Braking * 0.8f * FMath::Max(ToEnd - 100.f, 0.f)));
		}

		// The gap to whatever is in front.
		float Gap = Car.ObstacleGap;
		float Ahead = 0.f;
		const auto Consider = [&](int32 LaneIndex, float Offset)
		{
			if (const TArray<int32>* Others = OnLane.Find(LaneIndex))
			{
				for (const int32 Other : *Others)
				{
					const float Difference = Cars[Other].Distance + Offset - Car.Distance;
					if (Other != Index && Difference > 0.f)
					{
						// Somebody parked at the edge can be passed.
						if (Cars[Other].Lateral > 110.f && Cars[Other].Speed < 50.f)
						{
							Want = FMath::Min(Want, Difference < 1500.f ? 500.f : Want);
							continue;
						}
						const float Space = Difference - Car.HalfLength - Cars[Other].HalfLength;
						if (Space < Gap)
						{
							Gap = Space;
							Ahead = Cars[Other].Speed;
						}
					}
				}
			}
		};
		Consider(Car.Lane, 0.f);
		if (Car.NextLane != INDEX_NONE)
		{
			Consider(Car.NextLane, Road.Path.Length);
			if (Lanes[Car.NextLane].bTurn && Lanes[Car.NextLane].Next.Num())
			{
				Consider(Lanes[Car.NextLane].Next[0], Road.Path.Length + Lanes[Car.NextLane].Path.Length);
			}
		}
		const float StopLine = 6.f + FMath::Square(Car.Speed) / (2.f * Braking);
		if (!Road.bTurn && Car.NextLane != INDEX_NONE && Lanes[Car.NextLane].bTurn && ToEnd - Car.HalfLength < StopLine + 500.f && !MayCross(Car))
		{
			const float ToLine = FMath::Max(ToEnd - Car.HalfLength - 30.f, 0.f);
			if (ToLine < Gap)
			{
				Gap = ToLine;
				Ahead = 0.f;
			}
		}
		if (Car.NextLane == INDEX_NONE && ToEnd < Gap)
		{
			Gap = FMath::Max(ToEnd - Car.HalfLength, 0.f);
			Ahead = 0.f;
		}

		float LateralWant = Car.Mode == EMode::Drive ? Car.Pass : 0.f;
		const bool bPassing = LateralWant < 0.f;
		if (bPassing)
		{
			Want = FMath::Min(Want, Car.Lateral - LateralWant > 25.f ? Car.PassSpeed : 700.f);
		}
		if (Car.Mode != EMode::Drive)
		{
			LateralWant = FMath::Max(Road.Width * 0.5f - 60.f, 60.f);
			Want = FMath::Abs(Car.Lateral - LateralWant) < 25.f ? 0.f : FMath::Min(Want, 420.f);
		}
		if (bPassing && Car.Speed > 10.f)
		{
			Car.Lateral = FMath::FInterpConstantTo(Car.Lateral, LateralWant, DeltaTime, FMath::Clamp(Car.Speed * 0.35f, 75.f, 130.f));
		}
		else if (Car.Speed > 60.f)
		{
			Car.Lateral = FMath::FInterpConstantTo(Car.Lateral, LateralWant, DeltaTime, FMath::Min(110.f, Car.Speed * 0.25f));
		}

		// Keep a distance that grows with speed; brake as hard as it takes, no harder.
		const float Headway = 220.f + Car.Speed * 1.15f;
		float Acceleration;
		if (Gap < 90.f)
		{
			Acceleration = -HardBraking;
		}
		else if (Gap < Headway * 2.5f)
		{
			const float Closing = Car.Speed - Ahead;
			const float Desired = 180.f + Car.Speed * 1.1f + FMath::Max(Car.Speed * Closing / (2.f * FMath::Sqrt(150.f * Braking)), 0.f);
			Acceleration = 150.f * (1.f - FMath::Pow(Car.Speed / FMath::Max(Want, 30.f), 4.f) - FMath::Square(Desired / FMath::Max(Gap, 1.f)));
		}
		else
		{
			Acceleration = Car.Speed < Want ? 150.f * (bScared ? 1.7f : 1.f) * (1.f - FMath::Pow(Car.Speed / FMath::Max(Want, 30.f), 4.f)) : FMath::Max((Want - Car.Speed) * 2.f, -Braking);
		}
		Acceleration = FMath::Clamp(Acceleration, -HardBraking, 280.f);
		Car.Speed = FMath::Clamp(Car.Speed + Acceleration * DeltaTime, 0.f, Car.TopSpeed);
		if (Car.Speed < 8.f && Acceleration <= 0.f)
		{
			Car.Speed = 0.f;
		}
		Car.Distance += Car.Speed * DeltaTime;

		// Impatience.
		Car.StoppedFor = Car.Speed < 30.f && Car.Mode == EMode::Drive ? Car.StoppedFor + DeltaTime : 0.f;
		if (Car.StoppedFor > 5.f && Car.ObstacleGap < 900.f && Time > Car.HornUntil + 6.f + 8.f * BCAI::Hash01(Car.Seed, 9))
		{
			Car.HornUntil = Time + 0.6f;
		}

		while (Car.Distance >= Lanes[Car.Lane].Path.Length)
		{
			if (Car.NextLane == INDEX_NONE)
			{
				Car.Distance = Lanes[Car.Lane].Path.Length;
				Car.Speed = 0.f;
				Car.StoppedFor += 60.f;
				break;
			}
			Car.Distance -= Lanes[Car.Lane].Path.Length;
			const bool bWasTurn = Lanes[Car.Lane].bTurn;
			Car.Lane = Car.NextLane;
			Car.NextLane = ChooseNext(Car);
			if (bWasTurn)
			{
				Release(Car);
			}
		}

		uint8 Flags = bDark || FMath::Max(Dust, Car.Soil) > 0.4f ? BCTrafficFlags::Lights : 0;
		Flags |= Time < Car.HornUntil ? BCTrafficFlags::Horn : 0;
		Flags |= Car.Mode == EMode::Broken ? BCTrafficFlags::Breakdown : 0;
		Flags |= Acceleration < -120.f ? BCTrafficFlags::Braking : 0;
		Flags |= bScared ? BCTrafficFlags::Scared : 0;
		if (Car.NextLane != INDEX_NONE && Lanes[Car.NextLane].bTurn && Lanes[Car.Lane].Path.Length - Car.Distance < 2500.f)
		{
			// An arm out of the window: straight out for left, raised for right.
			Flags |= Lanes[Car.NextLane].Turn < 0 ? BCTrafficFlags::SignalLeft : Lanes[Car.NextLane].Turn > 0 ? BCTrafficFlags::SignalRight : 0;
		}
		Car.Flags = Flags;
	}
}

// ---- becoming real

/** What stands at the kerb: anything but a bus. */
static int32 ParkedModelOf(const UWorld* World, const UBCPopulationAsset& Asset, uint32 Seed)
{
	int32 Model = 0;
	for (uint32 Try = 0; Try < 12; ++Try)
	{
		Model = static_cast<int32>(BCAI::Hash(Seed, 7 + Try * 100) % Asset.Vehicles.Num());
		if (Asset.Vehicles[Model].HalfSize.X < 270.0 && IsBuilt(World, Asset.Vehicles[Model].Id))
		{
			break;
		}
	}
	return Model;
}

/** The traffic knows where the middle of a car is, the real vehicle stands on its origin. */
static FTransform OriginOf(const FBCTrafficModel& Model, const FTransform& Middle)
{
	return FTransform(Middle.GetRotation(), Middle.GetLocation() - Middle.GetUnitAxis(EAxis::X) * Model.Base.X);
}

static FColor PaintOf(const FBCTrafficModel& Model, uint8 Paint)
{
	return Model.Paints.Num() ? Model.Paints[Paint % Model.Paints.Num()] : FColor(0, 0, 0, 0);
}

bool UBCTrafficSubsystem::WantsReal(const FBCAIPlayer& Player, const FVector& Position, const FVector& Direction, float CarSpeed) const
{
	const FVector To = Position - Player.Position;
	const double Distance = To.Size2D();
	if (Distance > 12000.0)
	{
		return false;
	}
	// A picture has no body: nobody may come near enough to touch one, on foot or at the wheel.
	if (Distance < (RealNear < UBCAISettings::GetRealCarsMost() ? UBCAISettings::GetRealCarRadius() : 2500.0))
	{
		return true;
	}
	if (Player.Vehicle)
	{
		// Closest approach within two and a half seconds: on the open road two cars come at each other with 50 m/s.
		const FVector Relative = Player.Velocity - Direction * CarSpeed;
		const double SpeedSquared = FMath::Max(Relative.SizeSquared2D(), 1.0);
		const double When = FMath::Clamp(FVector::DotProduct(FVector(To.X, To.Y, 0.0), Relative) / SpeedSquared, 0.0, 2.5);
		if ((To - Relative * When).Size2D() < 430.0)
		{
			return true;
		}
	}
	if (Player.bAiming && Player.bGunOut && Distance < 9000.0)
	{
		const FVector FromEye = Position + FVector(0.0, 0.0, 80.0) - Player.Eye;
		const double Along = FVector::DotProduct(FromEye, Player.AimDirection);
		return Along > 0.0 && (FromEye - Player.AimDirection * Along).Size() < 280.0;
	}
	return false;
}

void UBCTrafficSubsystem::MakeReal(const TArray<FBCAIPlayer>& Players)
{
	// A real car has forty parts and more. Ten a second are enough.
	int32 Budget = 1;
	RealNear = 0;
	for (const FDriver& Driver : Drivers)
	{
		RealNear += Driver.bAmbient ? 1 : 0;
	}
	for (const auto& Parked : RealParked)
	{
		RealNear += Parked.Value.IsValid() ? 1 : 0;
	}
	// The one that will be reached first goes first.
	int32 Soonest = INDEX_NONE;
	double Best = TNumericLimits<double>::Max();
	for (int32 Index = Cars.Num() - 1; Index >= 0; --Index)
	{
		FTransform Pose;
		PoseOnLane(Cars[Index].Lane, Cars[Index].NextLane, Cars[Index].Distance, Cars[Index].Lateral, Cars[Index].HalfLength, Pose);
		for (const FBCAIPlayer& Player : Players)
		{
			if (WantsReal(Player, Pose.GetLocation(), Pose.GetUnitAxis(EAxis::X), Cars[Index].Speed))
			{
				const double Away = FVector::Dist2D(Pose.GetLocation(), Player.Position);
				const double Closing = FMath::Max(100.0, (Player.Velocity - Pose.GetUnitAxis(EAxis::X) * Cars[Index].Speed).Size2D());
				if (Away / Closing < Best)
				{
					Best = Away / Closing;
					Soonest = Index;
				}
			}
		}
	}
	if (Soonest != INDEX_NONE && PromoteCar(Soonest))
	{
		--Budget;
	}
	const UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	const TArray<FBCParkingSpot>& Parking = GetGraph()->GetParking();
	// Called ten times a second.
	if ((WatchedTimer -= 0.1f) <= 0.f)
	{
		WatchedTimer = 0.5f;
		WatchedParking.Reset();
		for (int32 Spot = 0; Spot < Parking.Num(); ++Spot)
		{
			const FVector Place = Parking[Spot].Transform.GetLocation();
			if (Players.ContainsByPredicate([&Place](const FBCAIPlayer& Player) { return FVector::DistSquared2D(Place, Player.Position) < FMath::Square(12500.0); }))
			{
				WatchedParking.Add(Spot);
			}
		}
		for (const int32 Spot : WatchedParking)
		{
			if (Shared && !Shared->IsParkingTaken(Spot) && IsSpotBlocked(Parking[Spot].Transform))
			{
				// The car of a player or of a job stands here. Without this a second one appeared inside it, and as real ones they burst apart.
				UBCAIWorldComponent::Get(this)->SetParkingTaken(Spot, true);
				TakenUntil.Add(Spot, Now() + 1200.f);
			}
		}
	}
	for (const FBCAIPlayer& Player : Players)
	{
		if (Budget <= 0 || !Shared)
		{
			return;
		}
		int32 Nearest = INDEX_NONE;
		double Least = FMath::Square(12000.0);
		for (const int32 Spot : WatchedParking)
		{
			const FVector Position = Parking[Spot].Transform.GetLocation();
			const double Square = FVector::DistSquared2D(Position, Player.Position);
			if (Square < Least && !Shared->IsParkingTaken(Spot) && WantsReal(Player, Position, Parking[Spot].Transform.GetUnitAxis(EAxis::X), 0.f))
			{
				Least = Square;
				Nearest = Spot;
			}
		}
		if (Nearest != INDEX_NONE)
		{
			PromoteParked(Nearest);
			--Budget;
		}
	}
}

APawn* UBCTrafficSubsystem::PromoteOnRay(const FVector& Start, const FVector& End)
{
	if (!IsServer())
	{
		return nullptr;
	}
	int32 Best = INDEX_NONE;
	double BestAlong = TNumericLimits<double>::Max();
	for (int32 Index = 0; Index < Cars.Num(); ++Index)
	{
		FTransform Pose;
		PoseOnLane(Cars[Index].Lane, Cars[Index].NextLane, Cars[Index].Distance, Cars[Index].Lateral, Cars[Index].HalfLength, Pose);
		if (FMath::PointDistToSegmentSquared(Pose.GetLocation(), Start, End) > FMath::Square(600.0))
		{
			continue;
		}
		const FVector From = Pose.InverseTransformPositionNoScale(Start);
		const FVector To = Pose.InverseTransformPositionNoScale(End);
		const FBox Body(FVector(-Cars[Index].HalfLength - 20.0, -95.0, 0.0), FVector(Cars[Index].HalfLength + 20.0, 95.0, 190.0));
		const double Along = FVector::Dist(Pose.GetLocation(), Start);
		if (Along < BestAlong && FMath::LineBoxIntersection(Body, From, To, To - From))
		{
			BestAlong = Along;
			Best = Index;
		}
	}
	return Best != INDEX_NONE ? PromoteCar(Best) : nullptr;
}

APawn* UBCTrafficSubsystem::PromoteCar(int32 Index)
{
	const FCar Car = Cars[Index];
	const FBCTrafficModel& Model = GetAsset()->Vehicles[Car.Model];
	FTransform Pose;
	PoseOnLane(Car.Lane, Car.NextLane, Car.Distance, Car.Lateral, Car.HalfLength, Pose);
	FBCAISpawn Person;
	// The one who has been seen behind the glass.
	Person.Look = BCTraffic::DriverLook(Car.Id, Model.Id);
	Person.Seed = static_cast<int32>(BCTraffic::DriverSeed(Car.Id));
	Person.bPersistent = false;
	Person.HomeRadius = 900.f;	// on foot they wander about where they got out
	APawn* Vehicle = SpawnDrivenVehicle(Model.Id, OriginOf(Model, Pose), Person, PaintOf(Model, Car.Paint), BCTraffic::DirtOf(Car.Paint));
	if (!Vehicle)
	{
		return nullptr;	// Stay a picture: no vehicle module, or no room.
	}
	if (UPrimitiveComponent* Root = Cast<UPrimitiveComponent>(Vehicle->GetRootComponent()))
	{
		// The way it stands, not the way of the lane: two degrees of difference would throw it up or down.
		Root->SetPhysicsLinearVelocity(Vehicle->GetActorForwardVector() * Car.Speed);
	}
	if (const TObjectPtr<ABCTrafficVisual>* Old = Visuals.Find(Car.Id); Old && IsValid(*Old))
	{
		// Shots make cars real before the pictures are looked at again. For one frame the two would push each other apart.
		(*Old)->Retire();
	}
	for (FDriver& Driver : Drivers)
	{
		if (Driver.Vehicle.Get() == Vehicle)
		{
			Driver.bAmbient = true;
			Driver.RealUntil = Now() + 4.f;
			Driver.Id = Car.Id;
			Driver.Paint = Car.Paint;
			Driver.Pace = Car.Pace;
			Driver.ScaredUntil = Car.ScaredUntil;
			Driver.Speed = Car.Mode == EMode::Broken ? 0.f : FMath::Min(1300.f * Car.Pace, Car.TopSpeed);
			Driver.Route = {Car.Lane};
			if (Car.NextLane != INDEX_NONE)
			{
				Driver.Route.Add(Car.NextLane);
			}
			Driver.Step = 0;
		}
	}
	RemoveCar(Index);
	return Vehicle;
}

bool UBCTrafficSubsystem::IsSpotBlocked(const FTransform& Spot) const
{
	for (const FObstacle& Thing : Obstacles)
	{
		if (Thing.Velocity.SizeSquared2D() > 2500.0 || !Cast<IBCVehicleInterface>(Thing.Actor.Get()))
		{
			continue;
		}
		// Half of each car along the kerb; across it a car that waits in the lane does not count.
		const FVector To = Spot.InverseTransformPositionNoScale(Thing.Position);
		if (FMath::Abs(To.X) < 430.0 && FMath::Abs(To.Y) < 170.0 && FMath::Abs(To.Z) < 350.0)
		{
			return true;
		}
	}
	return false;
}

void UBCTrafficSubsystem::PromoteParked(int32 Spot)
{
	UBCVehicleServiceBase* Service = UBCVehicleServiceBase::Get(this);
	UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	const FBCParkingSpot& Parking = GetGraph()->GetParking()[Spot];
	const UBCPopulationAsset* Asset = GetAsset();
	if (!Service || !Shared)
	{
		return;
	}
	FBCVehicleSpawn Spawn;
	const FBCTrafficModel& Model = Asset->Vehicles[ParkedModelOf(GetWorld(), *Asset, Parking.Seed)];
	Spawn.Model = Model.Id;
	Spawn.Paint = PaintOf(Model, static_cast<uint8>(BCAI::Hash(Parking.Seed, 8) & 0xFF));
	Spawn.Transform = OriginOf(Model, Parking.Transform);
	FVector Ground = Spawn.Transform.GetLocation();
	GetGraph()->SnapToGround(Ground);
	Spawn.Transform.SetLocation(Ground);
	Spawn.Seed = static_cast<int32>(BCAI::Hash(Parking.Seed, 13) & 0xFFFFFF) + 1;
	Spawn.bLocked = BCAI::Hash01(Parking.Seed, 9) < 0.45f;
	Spawn.bKeys = BCAI::Hash01(Parking.Seed, 10) < 0.12f;	// people were trusting
	Spawn.Fuel = BCAI::HashRange(Parking.Seed, 11, 0.15f, 0.95f);
	Spawn.Dirt = BCTraffic::DirtOf(static_cast<uint8>(BCAI::Hash(Parking.Seed, 8) & 0xFF));	// as dirty as its picture
	Spawn.Owner = TEXT("civilian");
	Spawn.bPersistent = false;
	if (APawn* Vehicle = Service->SpawnVehicle(Spawn))
	{
		RealParked.Add(Spot, Vehicle);
		TakenUntil.Add(Spot, Now() + 1200.f);
		Shared->SetParkingTaken(Spot, true);
	}
}

void UBCTrafficSubsystem::KeepParkingFree(const FVector& Position, float Radius, float Seconds, const TArray<TObjectPtr<APlayerState>>& Watching)
{
	UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	const UBCLaneGraphSubsystem* Graph = GetGraph();
	const UBCPopulationAsset* Asset = GetAsset();
	if (!IsServer() || !Shared || !Graph || !Asset || Asset->Vehicles.IsEmpty() || Seconds <= 0.f)
	{
		return;
	}
	// A friend who is not in the scene must not see a car vanish.
	const auto IsSeen = [this, &Watching](const FVector& Where, const AActor* Car)
	{
		for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
		{
			const APlayerController* Friend = It->Get();
			if (!Friend || !Friend->GetPawnOrSpectator() || Watching.Contains(Friend->PlayerState))
			{
				continue;
			}
			FVector Eye;
			FRotator View;
			Friend->GetPlayerViewPoint(Eye, View);
			const FVector Middle = Where + FVector(0.0, 0.0, 100.0);
			const double Away = FVector::Dist(Eye, Middle);
			if (Away < 1500.0)
			{
				return true;
			}
			if (Away > UBCAISettings::Get().ParkedDrawDistance || FVector::DotProduct((Middle - Eye) / Away, View.Vector()) < 0.4)
			{
				continue;
			}
			FCollisionQueryParams Params(SCENE_QUERY_STAT(BCParkingSeen), false, Friend->GetPawnOrSpectator());
			Params.AddIgnoredActor(Car);
			FHitResult Hit;
			// What stops the look right beside it may be the drawn car itself.
			if (!GetWorld()->LineTraceSingleByChannel(Hit, Eye, Middle, ECC_Visibility, Params) || FVector::DistSquared(Hit.ImpactPoint, Middle) < FMath::Square(350.0))
			{
				return true;
			}
		}
		return false;
	};
	const TArray<FBCParkingSpot>& Parking = Graph->GetParking();
	for (int32 Spot = 0; Spot < Parking.Num(); ++Spot)
	{
		const FVector Where = Parking[Spot].Transform.GetLocation();
		if (FVector::DistSquared2D(Where, Position) > FMath::Square(static_cast<double>(Radius)) || (Shared->IsParkingTaken(Spot) && !RealParked.FindRef(Spot).IsValid())
			|| IsSeen(Where, RealParked.FindRef(Spot).Get()))
		{
			continue;
		}
		if (APawn* Vehicle = RealParked.FindRef(Spot).Get())
		{
			// The same test as in ReturnParked: only a car that nobody has touched.
			const FVector Stood = OriginOf(Asset->Vehicles[ParkedModelOf(GetWorld(), *Asset, Parking[Spot].Seed)], Parking[Spot].Transform).GetLocation();
			const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle);
			FBCVehicleReadout Readout;
			if (!Car || FVector::Dist2D(Vehicle->GetActorLocation(), Stood) > 80.0)
			{
				continue;
			}
			Car->GetReadout(Readout);
			bool bEmpty = true;
			for (int32 Seat = 0; Seat < Car->GetNumSeats(); ++Seat)
			{
				bEmpty &= Car->GetOccupant(Seat) == nullptr;
			}
			if (!bEmpty || Readout.bWrecked || Readout.Health < 0.97f)
			{
				continue;
			}
			Vehicle->Destroy();
			RealParked.Remove(Spot);
		}
		else if (Shared->IsParkingTaken(Spot))
		{
			// Driven away, or kept free already.
			continue;
		}
		Shared->SetParkingTaken(Spot, true);
		TakenUntil.Add(Spot, Now() + Seconds);
	}
}

void UBCTrafficSubsystem::ReturnParked(const TArray<FBCAIPlayer>& Players)
{
	UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	if (!Shared)
	{
		return;
	}
	for (auto It = TakenUntil.CreateIterator(); It; ++It)
	{
		const int32 Spot = It.Key();
		const FVector Place = GetGraph()->GetParking()[Spot].Transform.GetLocation();
		APawn* Vehicle = RealParked.FindRef(Spot).Get();
		double Nearest = TNumericLimits<double>::Max();
		for (const FBCAIPlayer& Player : Players)
		{
			Nearest = FMath::Min(Nearest, FVector::Dist2D(Player.Position, Place));
		}
		const FVector Way = GetGraph()->GetParking()[Spot].Transform.GetUnitAxis(EAxis::X);
		// Not while MakeReal would make it again at once.
		const bool bWanted = Vehicle && Players.ContainsByPredicate([&](const FBCAIPlayer& Player) { return WantsReal(Player, Place, Way, 0.f); });
		if (bWanted || Nearest < UBCAISettings::GetRealCarRadius() + 1500.0 || (!Vehicle && Nearest < 12000.0) || (Vehicle && IsCarSeen(GetWorld(), Place, Vehicle)))
		{
			continue;
		}
		const IBCVehicleInterface* Car = Cast<IBCVehicleInterface>(Vehicle);
		const FBCParkingSpot& Parking = GetGraph()->GetParking()[Spot];
		const FVector Stood = OriginOf(GetAsset()->Vehicles[ParkedModelOf(GetWorld(), *GetAsset(), Parking.Seed)], Parking.Transform).GetLocation();
		const bool bUntouched = Vehicle && FVector::Dist2D(Vehicle->GetActorLocation(), Stood) < 80.0 && Car && !Car->GetOccupant(0);
		FBCVehicleReadout Readout;
		if (bUntouched)
		{
			Car->GetReadout(Readout);
		}
		if (bUntouched && Readout.Health > 0.97f && !Readout.bWrecked)
		{
			Vehicle->Destroy();
			Shared->SetParkingTaken(Spot, false);
			RealParked.Remove(Spot);
			It.RemoveCurrent();
		}
		else if (!bUntouched && Now() > It.Value() && Nearest > UBCAISettings::Get().ParkedDrawDistance)
		{
			// Stolen or wrecked long ago: somebody else has parked here since.
			Shared->SetParkingTaken(Spot, false);
			RealParked.Remove(Spot);
			It.RemoveCurrent();
		}
	}
}

// ---- computers at the wheel

void UBCTrafficSubsystem::GetTraffic(const FVector& Position, float Radius, TArray<FBCAITrafficCar>& Out) const
{
	const UBCPopulationAsset* Asset = GetAsset();
	for (const FBCCarView& View : Shown)
	{
		if (!View.bParked && Asset->Vehicles.IsValidIndex(View.Model) && FVector::DistSquared(View.Transform.GetLocation(), Position) < FMath::Square(static_cast<double>(Radius)))
		{
			FBCAITrafficCar& Car = Out.AddDefaulted_GetRef();
			Car.Id = View.Key;
			Car.Model = Asset->Vehicles[View.Model].Id;
			Car.Location = View.Transform.GetLocation();
			Car.Velocity = View.Transform.GetUnitAxis(EAxis::X) * View.Speed;
			Car.bHorn = (View.Flags & BCTrafficFlags::Horn) != 0;
			Car.bBroken = (View.Flags & BCTrafficFlags::Breakdown) != 0;
		}
	}
}

APawn* UBCTrafficSubsystem::SpawnDrivenVehicle(FName Model, const FTransform& Transform, const FBCAISpawn& Driver, FColor Paint, float Dirt)
{
	UBCVehicleServiceBase* Service = IsServer() ? UBCVehicleServiceBase::Get(this) : nullptr;
	UBCPeopleSubsystem* People = GetWorld()->GetSubsystem<UBCPeopleSubsystem>();
	if (!Service || !People->HasRoom())
	{
		return nullptr;
	}
	FBCVehicleSpawn Spawn;
	Spawn.Model = Model;
	Spawn.Transform = Transform;
	Spawn.Seed = FMath::Max(Driver.Seed & 0xFFFFFF, 1);
	Spawn.Paint = Paint;
	Spawn.Dirt = Dirt;
	Spawn.Owner = Driver.Faction == EBCAIFaction::Police || Driver.Faction == EBCAIFaction::Ranger ? FName(TEXT("police")) : FName(TEXT("civilian"));
	Spawn.bPersistent = Driver.bPersistent;
	APawn* Vehicle = Service->SpawnVehicle(Spawn);
	if (!Vehicle)
	{
		return nullptr;
	}
	FBCAISpawn PersonSpawn = Driver;
	PersonSpawn.Transform = FTransform(Transform.GetRotation(), Transform.GetLocation() - Transform.GetUnitAxis(EAxis::Y) * 260.0);
	// Whether the car may appear here is asked for the car.
	People->bWithCar = true;
	ABCNPCCharacter* Person = People->Spawn(PersonSpawn);
	People->bWithCar = false;
	if (!Person)
	{
		Vehicle->Destroy();
		return nullptr;
	}
	Person->SetVehicle(Vehicle, 0);
	if (IBCAIVehicle* Car = Cast<IBCAIVehicle>(Vehicle))
	{
		Car->SetEngineOn(true);
	}
	FDriver& Entry = Drivers.AddDefaulted_GetRef();
	Entry.Vehicle = Vehicle;
	Entry.Person = Person;
	Entry.Destination = Transform.GetLocation() + Transform.GetUnitAxis(EAxis::X) * 40000.0;
	Entry.Speed = 1200.f;
	return Vehicle;
}

bool UBCTrafficSubsystem::DriveTo(APawn* Vehicle, const FVector& Destination, AActor* Chase, float Speed, bool bSiren)
{
	if (!IsServer() || !IsValid(Vehicle) || !Cast<IBCAIVehicle>(Vehicle))
	{
		return false;
	}
	FDriver* Driver = Drivers.FindByPredicate([Vehicle](const FDriver& Other) { return Other.Vehicle.Get() == Vehicle; });
	if (!Driver)
	{
		Driver = &Drivers.AddDefaulted_GetRef();
		Driver->Vehicle = Vehicle;
	}
	Driver->Destination = Destination;
	Driver->Chase = Chase;
	Driver->Speed = FMath::Max(Speed, 200.f);
	Driver->bSiren = bSiren;
	Driver->bAmbient = false;
	Driver->bArrived = false;
	Driver->Route.Reset();
	Driver->NextPlan = 0.f;
	if (IBCAIVehicle* Car = Cast<IBCAIVehicle>(Vehicle))
	{
		Car->SetEngineOn(true);
	}
	return true;
}

void UBCTrafficSubsystem::StopDriving(APawn* Vehicle)
{
	const int32 Index = Drivers.IndexOfByPredicate([Vehicle](const FDriver& Driver) { return Driver.Vehicle.Get() == Vehicle; });
	if (Index != INDEX_NONE)
	{
		if (IBCAIVehicle* Car = Cast<IBCAIVehicle>(Vehicle))
		{
			Car->SetAIControls(0.f, 1.f, 0.f, true);
		}
		if (IBCVehicleInterface* Horn = Drivers[Index].HornUntil > 0.f ? Cast<IBCVehicleInterface>(Vehicle) : nullptr)
		{
			Horn->SetHorn(false);
		}
		Drivers.RemoveAtSwap(Index);
	}
}

void UBCTrafficSubsystem::UpdateDrivers(float DeltaTime)
{
	const UBCLaneGraphSubsystem* Graph = GetGraph();
	const TArray<FBCLane>& Lanes = Graph->GetLanes();
	TArray<FBCAIPlayer> Players;
	GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->GetPlayers(Players);
	for (int32 Index = Drivers.Num() - 1; Index >= 0; --Index)
	{
		FDriver& Driver = Drivers[Index];
		APawn* Vehicle = Driver.Vehicle.Get();
		IBCAIVehicle* Car = Cast<IBCAIVehicle>(Vehicle);
		ABCNPCCharacter* Person = Driver.Person.Get();
		if (Driver.HornUntil > 0.f && Now() > Driver.HornUntil)
		{
			Driver.HornUntil = 0.f;
			if (IBCVehicleInterface* Horn = Cast<IBCVehicleInterface>(Vehicle))
			{
				Horn->SetHorn(false);
			}
		}
		// Shot, dragged out or gone: nobody drives. A player who takes the wheel must not fight the computer for it.
		const IBCVehicleInterface* Seats = Cast<IBCVehicleInterface>(Vehicle);
		const APawn* AtWheel = Seats ? Seats->GetOccupant(0) : nullptr;
		const bool bTakenOver = AtWheel && AtWheel != Person && UBCPeopleSubsystem::IsCrew(AtWheel);
		if (!Car || bTakenOver || (Person && (!Person->IsAliveAndUp() || Person->GetRide() != Vehicle)) || (Driver.bAmbient && !Person))
		{
			if (Car && !bTakenOver)
			{
				// The foot slips off the pedal, and the hand off the horn.
				Car->SetAIControls(0.f, 0.15f, 0.f, false);
				if (IBCVehicleInterface* Horn = Driver.HornUntil > 0.f ? Cast<IBCVehicleInterface>(Vehicle) : nullptr)
				{
					Horn->SetHorn(false);
				}
			}
			if (Driver.bAmbient && Vehicle && Person && bTakenOver)
			{
				if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
				{
					Events->Broadcast(BCAITags::CarTaken, const_cast<APawn*>(AtWheel), Vehicle, Vehicle->GetActorLocation());
				}
			}
			Drivers.RemoveAtSwap(Index);
			continue;
		}

		const FVector Position = Vehicle->GetActorLocation();
		const FVector Forward = Vehicle->GetActorForwardVector().GetSafeNormal2D();
		const FVector Right(-Forward.Y, Forward.X, 0.0);
		const float Speed = static_cast<float>(FVector::DotProduct(Vehicle->GetVelocity(), Forward));

		if (Driver.bAmbient)
		{
			double Nearest = TNumericLimits<double>::Max();
			for (const FBCAIPlayer& Player : Players)
			{
				Nearest = FMath::Min(Nearest, FVector::Dist2D(Player.Position, Position));
			}
			if (Nearest > 9000.0 && Players.ContainsByPredicate([&](const FBCAIPlayer& Player) { return WantsReal(Player, Position, Forward, Speed); }))
			{
				// On its way towards somebody it is made real up to 120 m away. The next moment it was a picture again, and real again.
				Driver.RealUntil = Now() + 4.f;
			}
			const IBCVehicleInterface* Marked = Nearest > 9000.0 ? Cast<IBCVehicleInterface>(Vehicle) : nullptr;
			FBCVehicleReadout State;
			if (Marked)
			{
				Marked->GetReadout(State);
			}
			// The picture is always a clean car. One with holes and dents stays real until it is beyond the last picture.
			if (Now() > Driver.RealUntil && Nearest > (State.Health > 0.97f ? 9000.0 : 35000.0))
			{
				// Back to being a few numbers, on the same spot.
				bool bStays = false;
				float Along = 0.f;
				const FVector Facing = Forward;
				const int32 Lane = Graph->FindNearestLane(Position, 700.f, Along, &Facing);
				const bool bFits = Lane != INDEX_NONE && AddCar(Lane, Along);
				if (!bFits && IsCarSeen(GetWorld(), Position, Vehicle))
				{
					// No room for the picture beside another car: go on as a real one until nobody looks.
					bStays = true;
				}
				else if (bFits)
				{
					FCar& Fresh = Cars.Last();
					Fresh.Speed = FMath::Max(Speed, 0.f);
					if (Driver.Id != 0)
					{
						// The same car with the same person: it had another colour as soon as it was 90 m away.
						Fresh.Id = Driver.Id;
						Fresh.Paint = Driver.Paint;
						Fresh.Pace = Driver.Pace;
						Fresh.ScaredUntil = Driver.ScaredUntil;
					}
					// Where it is, not in the middle of the lane. It finds back by itself.
					FVector Middle;
					FVector Way;
					Lanes[Lane].Path.Sample(Along, Middle, Way);
					Fresh.Lateral = FMath::Clamp(static_cast<float>(FVector::DotProduct(Position - Middle, FVector(-Way.Y, Way.X, 0.0))), -300.f, 200.f);
					const IBCVehicleInterface* Real = Cast<IBCVehicleInterface>(Vehicle);
					FBCVehicleReadout Readout;
					if (Real)
					{
						Real->GetReadout(Readout);
						const int32 Model = GetAsset()->FindVehicle(Readout.Model);
						if (Model != INDEX_NONE)
						{
							const FBCTrafficModel& Shape = GetAsset()->Vehicles[Model];
							Fresh.Model = Model;
							Fresh.HalfLength = static_cast<float>(Shape.HalfSize.X);
							Fresh.TopSpeed = Shape.TopSpeed;
							Fresh.Distance = FMath::Clamp(Along + static_cast<float>(Shape.Base.X), 0.f, Graph->GetLanes()[Lane].Path.Length);
						}
					}
				}
				if (!bStays)
				{
					GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->HandedOver = Person;
					Person->Destroy();
					GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->HandedOver = nullptr;
					Vehicle->Destroy();
					Drivers.RemoveAtSwap(Index);
					continue;
				}
			}
		}

		// Where to.
		AActor* Quarry = Driver.Chase.Get();
		if (Quarry)
		{
			Driver.Destination = Quarry->GetActorLocation() + Quarry->GetVelocity() * 0.7;
		}
		const double ToGoal = FVector::Dist2D(Position, Driver.Destination);
		FVector Aim = Driver.Destination;
		float Want = Driver.Speed;
		const bool bDirect = Quarry && ToGoal < 7000.0;
		if (!bDirect)
		{
			if (Driver.bAmbient)
			{
				// Keep a few lanes ahead, chosen as the ambient cars choose them.
				if (Driver.Route.Num() == 0)
				{
					float Along = 0.f;
					const int32 Lane = Graph->FindNearestLane(Position, 4000.f, Along, &Forward);
					if (Lane != INDEX_NONE)
					{
						Driver.Route.Add(Lane);
						Driver.Step = 0;
					}
				}
				while (Driver.Route.Num() > 0 && Driver.Route.Num() - Driver.Step < 4)
				{
					FCar Chooser;
					Chooser.Lane = Driver.Route.Last();
					const int32 Next = ChooseNext(Chooser);
					if (Next == INDEX_NONE)
					{
						break;
					}
					Driver.Route.Add(Next);
				}
			}
			else if (Now() > Driver.NextPlan)
			{
				Driver.NextPlan = Now() + (Quarry ? 2.f : 12.f);
				float FromAlong = 0.f;
				float ToAlong = 0.f;
				const int32 FromLane = Graph->FindNearestLane(Position, 12000.f, FromAlong, &Forward);
				const int32 ToLane = Graph->FindNearestLane(Driver.Destination, 20000.f, ToAlong);
				Driver.Route.Reset();
				Driver.Step = 0;
				Graph->FindDrive(FromLane, ToLane, Driver.Route);
			}
			if (Driver.Route.IsValidIndex(Driver.Step))
			{
				// Follow the lanes with a look ahead that grows with speed.
				float Squared = 0.f;
				float Along = Lanes[Driver.Route[Driver.Step]].Path.Project(Position, Squared);
				while (Along >= Lanes[Driver.Route[Driver.Step]].Path.Length - 60.f && Driver.Route.IsValidIndex(Driver.Step + 1))
				{
					++Driver.Step;
					Along = Lanes[Driver.Route[Driver.Step]].Path.Project(Position, Squared);
				}
				float Look = 420.f + FMath::Max(Speed, 0.f) * 0.55f;
				int32 Step = Driver.Step;
				float At = Along + Look;
				while (At > Lanes[Driver.Route[Step]].Path.Length && Driver.Route.IsValidIndex(Step + 1))
				{
					At -= Lanes[Driver.Route[Step]].Path.Length;
					++Step;
				}
				const bool bLast = !Driver.Route.IsValidIndex(Step + 1) && At > Lanes[Driver.Route[Step]].Path.Length;
				Aim = bLast && !Driver.bAmbient ? Driver.Destination : Lanes[Driver.Route[Step]].Path.At(At);
				// Brake for the turns within sight.
				float Until = Lanes[Driver.Route[Driver.Step]].Path.Length - Along;
				const float Nerve = Driver.bAmbient ? 1.f : Driver.bSiren || Quarry ? 1.7f : 1.25f;
				for (int32 Later = Driver.Step + 1; Later < Driver.Route.Num() && Until < 9000.f; ++Later)
				{
					const FBCLane& Lane = Lanes[Driver.Route[Later]];
					if (Lane.bTurn)
					{
						Want = FMath::Min(Want, FMath::Sqrt(FMath::Square(Lane.SpeedLimit * Nerve) + 2.f * Braking * FMath::Max(Until - 200.f, 0.f)));
					}
					Until += Lane.Path.Length;
				}
				if (Lanes[Driver.Route[Driver.Step]].bTurn)
				{
					Want = FMath::Min(Want, Lanes[Driver.Route[Driver.Step]].SpeedLimit * Nerve);
				}
				if (Driver.bAmbient)
				{
					// As fast as its picture was: every car went at the limit as soon as it was near.
					Want = FMath::Min(Want, Lanes[Driver.Route[Driver.Step]].SpeedLimit * Driver.Pace);
					Want *= Now() < Driver.ScaredUntil ? 1.5f : 1.f;
				}
			}
		}
		if (!Quarry && !Driver.bAmbient && ToGoal < 700.0)
		{
			Want = 0.f;
			Driver.bArrived = true;
		}
		else if (Driver.bArrived && ToGoal < 1100.0)
		{
			Want = 0.f;
		}

		// Look out. People in a hurry leave less room, and those who chase a car do not brake for that car.
		const float Reach = 600.f + FMath::Square(FMath::Max(Speed, 0.f)) / (2.f * HardBraking) + Speed * 0.6f;
		const FVector Way = Speed > 200.f ? (Forward + Vehicle->GetVelocity().GetSafeNormal2D()).GetSafeNormal2D() : Forward;
		const float Nose = static_cast<float>(Car->GetFootprint().Max.X) + 10.f;
		// Only as long as it is in its lane itself, and not swinging out round something.
		float OffLane = 1.0e6f;
		const FBCPath* InLane = Driver.bAmbient && Driver.Route.IsValidIndex(Driver.Step) ? &Lanes[Driver.Route[Driver.Step]].Path : nullptr;
		if (InLane)
		{
			InLane->Project(Position, OffLane);
		}
		float Gap = Quarry && ToGoal < 2500.0 ? 1.0e6f : FindGap(Position, Way, Nose, Reach, Vehicle, nullptr, OffLane < FMath::Square(80.f) ? InLane : nullptr);
		if (!Quarry && !Driver.bSiren)
		{
			// Beyond 17 m passers-by have no body, and beyond 60 m cars have none. A real car saw neither, and ran people over that its picture had stopped for.
			Gap = FMath::Min3(Gap, FindGapToPictures(Position, Way, Nose, Reach), FindGapToCrowd(Position, Way, Nose, Reach));
		}
		bool bWaits = false;
		if (Gap < Reach)
		{
			Want = FMath::Min(Want, Gap < 150.f ? 0.f : FMath::Sqrt(2.f * HardBraking * 0.7f * (Gap - 100.f)));
			// Swing out round something that stands still, if there is room for a car on the left.
			// A county car that is after nobody takes a car across the road for a roadblock, and waits longer.
			if (!Quarry && Gap < 1400.f && Driver.StuckFor > 2.5f)
			{
				FBCVehicleReadout Readout;
				if (const IBCVehicleInterface* Real = Cast<IBCVehicleInterface>(Vehicle))
				{
					Real->GetReadout(Readout);
				}
				bWaits = Readout.Model == TEXT("ford_police");
			}
			if (Gap < 1400.f && Speed < 500.f && Driver.StuckFor > (bWaits ? 8.f : 2.5f)
				&& (Quarry || Driver.bSiren || IsWayFree(Position - Right * 330.0, Forward, 1200.f, 4500.f, nullptr, Vehicle)))
			{
				Aim += -Right * 330.0;
				Want = FMath::Max(Want, 260.f);
			}
		}

		if (Driver.bAmbient && Driver.StuckFor > 3.f && Gap < 900.f && Now() > Driver.NextHorn)
		{
			// The pictures sound the horn when somebody stands in the way. Near by they fell silent.
			Driver.NextHorn = Now() + FMath::FRandRange(7.f, 14.f);
			Driver.HornUntil = Now() + 0.6f;
			if (IBCVehicleInterface* Horn = Cast<IBCVehicleInterface>(Vehicle))
			{
				Horn->SetHorn(true);
			}
		}

		const FVector ToAim = Aim - Position;
		const double Angle = FMath::Atan2(FVector::DotProduct(ToAim, Right), FVector::DotProduct(ToAim, Forward));
		float Steer = FMath::Clamp(static_cast<float>(Angle) * 1.55f, -1.f, 1.f);
		Want = FMath::Min(Want, FMath::Lerp(4200.f, 420.f, FMath::Clamp(static_cast<float>(FMath::Abs(Angle)) / 0.9f, 0.f, 1.f)));

		Driver.StuckFor = FMath::Abs(Speed) < 45.f && !Driver.bArrived && Driver.Speed > 0.f ? Driver.StuckFor + DeltaTime : FMath::Max(0.f, Driver.StuckFor - DeltaTime * 2.f);
		if (Now() < Driver.ReverseUntil)
		{
			Car->SetAIControls(-0.55f, 0.f, -Steer, false);
			continue;
		}
		if (Driver.StuckFor > (bWaits ? 10.f : 6.f) && Gap < 300.f)
		{
			Driver.ReverseUntil = Now() + 1.6f;
			Driver.StuckFor = 0.f;
			Driver.Route.Reset();
			Driver.NextPlan = 0.f;
		}
		const float Difference = Want - Speed;
		const float Throttle = Difference > 0.f ? FMath::Clamp(Difference / 350.f + 0.12f, 0.f, 1.f) : 0.f;
		const float Brake = Difference < -90.f ? FMath::Clamp(-Difference / 500.f, 0.1f, 1.f) : Want <= 0.f ? 0.6f : 0.f;
		Car->SetAIControls(Want <= 0.f ? 0.f : Throttle, Brake, Steer, Want <= 0.f && Speed < 40.f);
	}
}

// ---- the network

bool UBCTrafficSubsystem::Extrapolate(const TArray<FBCLane>& Lanes, int32& Lane, int32& NextLane, float& Distance)
{
	if (!Lanes.IsValidIndex(Lane))
	{
		return false;
	}
	for (int32 Guard = 0; Guard < 3 && Distance > Lanes[Lane].Path.Length; ++Guard)
	{
		if (!Lanes.IsValidIndex(NextLane))
		{
			Distance = Lanes[Lane].Path.Length;
			break;
		}
		Distance -= Lanes[Lane].Path.Length;
		Lane = NextLane;
		// Only a turn has one certain way out.
		NextLane = Lanes[Lane].bTurn && Lanes[Lane].Next.Num() ? Lanes[Lane].Next[0] : INDEX_NONE;
	}
	return true;
}

void UBCTrafficSubsystem::SendCars(const TArray<FBCAIPlayer>& Players)
{
	const TArray<FBCLane>& Lanes = GetGraph()->GetLanes();
	const double Reach = FMath::Square(30000.0);
	const double Time = GetWorld()->GetTimeSeconds();
	for (TActorIterator<ABCPopulationBubble> It(GetWorld()); It; ++It)
	{
		ABCPopulationBubble* Bubble = *It;
		const APlayerController* Controller = Cast<APlayerController>(Bubble->GetOwner());
		const FBCAIPlayer* Player = Players.FindByPredicate([Controller](const FBCAIPlayer& Other) { return Other.Controller == Controller; });
		// The host draws straight from the server's list.
		if (!Controller || !Player || Controller->IsLocalController())
		{
			continue;
		}
		FBCNetCarArray& Sent = Bubble->EditCars();
		bool bChanged = false;
		TMap<uint16, int32> Known;
		for (int32 Index = Sent.Items.Num() - 1; Index >= 0; --Index)
		{
			const uint16 Id = Sent.Items[Index].Id;
			const FCar* Car = Cars.FindByPredicate([Id](const FCar& Other) { return Other.Id == Id; });
			if (!Car || FVector::DistSquared2D(Lanes[Car->Lane].Path.At(Car->Distance), Player->Position) > Reach * 1.2)
			{
				Sent.Items.RemoveAtSwap(Index);
				Sent.MarkArrayDirty();
				bChanged = true;
			}
		}
		for (int32 Index = 0; Index < Sent.Items.Num(); ++Index)
		{
			Known.Add(Sent.Items[Index].Id, Index);
		}
		for (const FCar& Car : Cars)
		{
			const FVector Position = Lanes[Car.Lane].Path.At(Car.Distance);
			const double Squared = FVector::DistSquared2D(Position, Player->Position);
			if (Squared > Reach)
			{
				continue;
			}
			const int32* Found = Known.Find(Car.Id);
			FBCNetCar* Item = Found ? &Sent.Items[*Found] : nullptr;
			bool bSend = Item == nullptr;
			if (Item)
			{
				// What does this player believe now? Say nothing while that is close enough.
				int32 Lane = Item->Lane;
				int32 NextLane = Item->NextLane == 65535 ? INDEX_NONE : Item->NextLane;
				const float Age = AgeOf(Item->Stamp, Time);
				float Distance = Item->Distance * 10.f + Item->Speed * 20.f * Age;
				Extrapolate(Lanes, Lane, NextLane, Distance);
				const float Slack = Squared < FMath::Square(6000.0) ? 45.f : Squared < FMath::Square(15000.0) ? 110.f : 260.f;
				const bool bFar = FVector::DistSquared2D(Lanes[Lane].Path.At(Distance), Position) > FMath::Square(static_cast<double>(Slack));
				const bool bTurnsOff = Car.NextLane != INDEX_NONE && Lanes[Car.Lane].Path.Length - Car.Distance < 1500.f && NextLane != Car.NextLane;
				bSend = bFar || bTurnsOff || Item->Flags != Car.Flags || FMath::Abs(Item->Lateral * 4.f - Car.Lateral) > 24.f || (Car.Speed <= 0.f) != (Item->Speed == 0) || Age > 600.f;
			}
			if (!bSend)
			{
				continue;
			}
			if (!Item)
			{
				Item = &Sent.Items.AddDefaulted_GetRef();
				Item->Id = Car.Id;
				Item->Model = static_cast<uint8>(Car.Model);
				Item->Paint = Car.Paint;
			}
			Item->Lane = static_cast<uint16>(Car.Lane);
			Item->NextLane = Car.NextLane == INDEX_NONE ? 65535 : static_cast<uint16>(Car.NextLane);
			Item->Distance = static_cast<uint16>(FMath::Clamp(FMath::RoundToInt32(Car.Distance / 10.f), 0, 65535));
			Item->Speed = static_cast<uint8>(FMath::Clamp(FMath::RoundToInt32(Car.Speed / 20.f), 0, 255));
			Item->Lateral = static_cast<int8>(FMath::Clamp(FMath::RoundToInt32(Car.Lateral / 4.f), -127, 127));
			Item->Flags = Car.Flags;
			Item->Stamp = StampOf(Time);
			Sent.MarkItemDirty(*Item);
			bChanged = true;
		}
		if (bChanged)
		{
			Bubble->CarsChanged();
		}
	}
}

// ---- pictures

void UBCTrafficSubsystem::PoseOnLane(int32 Lane, int32 NextLane, float Distance, float Lateral, float HalfLength, FTransform& Out) const
{
	const TArray<FBCLane>& Lanes = GetGraph()->GetLanes();
	const FBCPath& Path = Lanes[Lane].Path;
	// The axles follow the lane, so the body cuts corners the way a car does.
	const float Axle = HalfLength * 0.6f;
	const float Before = Distance - Axle;
	const float After = Distance + Axle;
	const FVector Rear = Before >= 0.f ? Path.At(Before) : Path.Points[0] + (Path.Points[0] - Path.Points[1]).GetSafeNormal() * -Before;
	FVector Front = Path.At(After);
	if (After > Path.Length)
	{
		Front = Lanes.IsValidIndex(NextLane) ? Lanes[NextLane].Path.At(After - Path.Length) : Path.Points.Last() + (Path.Points.Last() - Path.Points.Last(1)).GetSafeNormal() * (After - Path.Length);
	}
	const FVector Forward = (Front - Rear).GetSafeNormal();
	const FVector Right(-Forward.Y, Forward.X, 0.0);
	Out = FTransform(Forward.IsNearlyZero() ? FRotator::ZeroRotator : Forward.Rotation(), (Front + Rear) * 0.5 + Right.GetSafeNormal() * Lateral);
}

void UBCTrafficSubsystem::GatherViews(TArray<FBCCarView>& Out)
{
	const TArray<FBCLane>& Lanes = GetGraph()->GetLanes();
	const UBCPopulationAsset* Asset = GetAsset();
	const auto Add = [&](int32 Key, int32 Model, uint8 Paint, uint8 Flags, float Speed, int32 Lane, int32 NextLane, float Distance, float Lateral)
	{
		if (!Asset->Vehicles.IsValidIndex(Model))
		{
			return;
		}
		FBCCarView& View = Out.AddDefaulted_GetRef();
		View.Key = Key;
		View.Model = Model;
		View.Paint = Paint;
		View.Flags = Flags;
		View.Speed = Speed;
		PoseOnLane(Lane, NextLane, Distance, Lateral, static_cast<float>(Asset->Vehicles[Model].HalfSize.X), View.Transform);
	};
	if (IsServer())
	{
		for (const FCar& Car : Cars)
		{
			Add(Car.Id, Car.Model, Car.Paint, Car.Flags, Car.Speed, Car.Lane, Car.NextLane, Car.Distance, Car.Lateral);
		}
		return;
	}
	if (!LocalBubble.IsValid())
	{
		LocalBubble = ABCPopulationBubble::GetLocal(this);
	}
	const AGameStateBase* State = GetWorld()->GetGameState();
	if (!LocalBubble.IsValid() || !State)
	{
		return;
	}
	const double Time = GetWorld()->GetSubsystem<UBCCrowdSubsystem>()->GetTime();
	for (const FBCNetCar& Item : LocalBubble->GetCars())
	{
		int32 Lane = Item.Lane;
		int32 NextLane = Item.NextLane == 65535 ? INDEX_NONE : Item.NextLane;
		// The whole message may have waited a while; never drive on blindly for more than a few seconds.
		float Distance = Item.Distance * 10.f + Item.Speed * 20.f * AgeOf(Item.Stamp, Time);
		if (Extrapolate(Lanes, Lane, NextLane, Distance))
		{
			Add(Item.Id, Item.Model, Item.Paint, Item.Flags, Item.Speed * 20.f, Lane, NextLane, Distance, Item.Lateral * 4.f);
		}
	}
}

void UBCTrafficSubsystem::UpdateVisuals(float DeltaTime)
{
	const APlayerController* Local = GetWorld()->GetFirstPlayerController();
	const UBCAIWorldComponent* Shared = UBCAIWorldComponent::Get(this);
	if (!Local || !Local->PlayerCameraManager || !Shared)
	{
		return;
	}
	const FVector Eye = Local->PlayerCameraManager->GetCameraLocation();
	const UBCAISettings& Settings = UBCAISettings::Get();
	const UBCPopulationAsset* Asset = GetAsset();
	const TArray<FBCParkingSpot>& Parking = GetGraph()->GetParking();

	TArray<FBCCarView> Views;
	GatherViews(Views);
	Views.RemoveAll([&Eye](const FBCCarView& View) { return FVector::DistSquared(View.Transform.GetLocation(), Eye) > FMath::Square(32000.0); });

	if ((ParkingTimer -= DeltaTime) <= 0.f)
	{
		ParkingTimer = 0.5f;
		NearParking.Reset();
		for (int32 Spot = 0; Spot < Parking.Num(); ++Spot)
		{
			if (FVector::DistSquared2D(Parking[Spot].Transform.GetLocation(), Eye) < FMath::Square(static_cast<double>(Settings.ParkedDrawDistance)))
			{
				NearParking.Add(Spot);
			}
		}
		NearParking.Sort([&](int32 A, int32 B) { return FVector::DistSquared2D(Parking[A].Transform.GetLocation(), Eye) < FVector::DistSquared2D(Parking[B].Transform.GetLocation(), Eye); });
		if (NearParking.Num() > 90)
		{
			NearParking.SetNum(90);
		}
	}
	for (const int32 Spot : NearParking)
	{
		if (Shared->IsParkingTaken(Spot))
		{
			continue;
		}
		FBCCarView& View = Views.AddDefaulted_GetRef();
		View.Key = ParkedKey + Spot;
		View.Model = ParkedModelOf(GetWorld(), *Asset, Parking[Spot].Seed);
		View.Paint = static_cast<uint8>(BCAI::Hash(Parking[Spot].Seed, 8) & 0xFF);
		View.bParked = true;
		View.Transform = Parking[Spot].Transform;
	}

	Shown = Views;
	TSet<int32> Present;
	int32 Fresh = 0;
	const bool bDressed = GetWorld()->GetSubsystem<UBCPeopleSubsystem>()->IsDressed();
	const double Start = FPlatformTime::Seconds();
	bDrawn = bDressed;
	for (const FBCCarView& View : Views)
	{
		Present.Add(View.Key);
		TObjectPtr<ABCTrafficVisual>* Found = Visuals.Find(View.Key);
		ABCTrafficVisual* Visual = Found ? Found->Get() : nullptr;
		const bool bFirst = !IsValid(Visual);
		if (bFirst)
		{
			// A handful a frame, and none after two milliseconds: the first look at a street fills in within a second.
			if (!bDressed || ++Fresh > 5 || (Fresh > 1 && FPlatformTime::Seconds() - Start > 0.002))
			{
				bDrawn = false;
				continue;
			}
			if (Pool.Num() > 0)
			{
				const int32 Same = Pool.IndexOfByPredicate([&View](const TObjectPtr<ABCTrafficVisual>& Old) { return IsValid(Old) && Old->Fits(View); });
				const int32 Taken = Same != INDEX_NONE ? Same : Pool.Num() - 1;
				Visual = Pool[Taken];
				Pool.RemoveAtSwap(Taken);
			}
			if (!IsValid(Visual))
			{
				FActorSpawnParameters Parameters;
				Parameters.ObjectFlags |= RF_Transient;
				Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
				Visual = GetWorld()->SpawnActor<ABCTrafficVisual>(ABCTrafficVisual::StaticClass(), View.Transform, Parameters);
			}
			if (!Visual)
			{
				continue;
			}
			Visual->Reuse();
			Visuals.Add(View.Key, Visual);
		}
		const double DistanceToEye = FVector::Dist(View.Transform.GetLocation(), Eye);
		Visual->Dress(View, *Asset);
		Visual->SetDetail(*Asset, DistanceToEye);
		Visual->Move(View, DeltaTime, DistanceToEye, bFirst);
	}
	for (auto It = Visuals.CreateIterator(); It; ++It)
	{
		ABCTrafficVisual* Visual = It.Value();
		if (!IsValid(Visual))
		{
			It.RemoveCurrent();
			continue;
		}
		if (Present.Contains(It.Key()))
		{
			continue;
		}
		Visual->Retire();
		Visual->AgeRetired(DeltaTime);
		// On the computer that decides the real car is already there: together with it the picture was a second car, standing in the road for 0.4 s.
		if (Visual->IsRetired() || IsServer())
		{
			Visual->SetActorHiddenInGame(true);
			Pool.Add(Visual);
			It.RemoveCurrent();
		}
	}
}
