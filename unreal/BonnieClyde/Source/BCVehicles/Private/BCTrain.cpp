#include "BCTrain.h"

#include "CollisionQueryParams.h"
#include "CollisionShape.h"
#include "BCFall.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCModelAsset.h"
#include "BCVehicle.h"
#include "BCVehicleEffects.h"
#include "BCVehicleRoads.h"
#include "BCVehicleSubsystem.h"
#include "Components/BoxComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/CollisionProfile.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAIInterface.h"
#include "Interfaces/BCCharacterInterface.h"
#include "Interfaces/BCCombatInterface.h"
#include "Interfaces/BCSignInterface.h"
#include "Misc/PackageName.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

namespace
{
	/** Room for people in each kind of car. Centimetres; heights above the rail. */
	struct FCarShape
	{
		const TCHAR* Model;
		float Length;
		float Width;
		float Floor;
		/** 0: open to the sky. */
		float Roof;
		/** Height of the sides above the floor. */
		float Side;
		/** Half the gap in the sides where the doors are, 0 for none, and where its middle is. */
		float DoorHalf;
		float DoorX;
		/** Closed ends, as a height above the floor. */
		float End;
		/** Distance of the swivels from the middle. */
		float Swivel;
	};

	const FCarShape Shapes[] = {
		// The cab: people stand behind the boiler, open towards the tender.
		{ TEXT("locomotive"), 1330.f, 280.f, 150.f, 0.f, 0.f, 0.f, 0.f, 0.f, 380.f },
		{ TEXT("tender"), 860.f, 280.f, 130.f, 0.f, 0.f, 0.f, 0.f, 0.f, 260.f },
		{ TEXT("boxcar"), 1240.f, 285.f, 115.f, 372.f, 240.f, 95.f, 0.f, 240.f, 440.f },
		{ TEXT("stockcar"), 1240.f, 285.f, 115.f, 372.f, 240.f, 95.f, 0.f, 240.f, 440.f },
		{ TEXT("gondola"), 1240.f, 285.f, 115.f, 0.f, 130.f, 0.f, 0.f, 130.f, 440.f },
		{ TEXT("flatcar"), 1240.f, 280.f, 120.f, 0.f, 0.f, 0.f, 0.f, 0.f, 440.f },
		{ TEXT("tankcar"), 1100.f, 250.f, 110.f, 0.f, 0.f, 0.f, 0.f, 0.f, 380.f },
		{ TEXT("coach"), 1860.f, 300.f, 124.f, 390.f, 225.f, 55.f, 850.f, 0.f, 600.f },
		{ TEXT("mail_car"), 1860.f, 300.f, 124.f, 390.f, 225.f, 80.f, 250.f, 225.f, 600.f },
		{ TEXT("caboose"), 960.f, 275.f, 115.f, 345.f, 215.f, 0.f, 0.f, 0.f, 300.f },
	};

	const FCarShape& ShapeOf(FName Model)
	{
		for (const FCarShape& Shape : Shapes)
		{
			if (Model == Shape.Model)
			{
				return Shape;
			}
		}
		return Shapes[5];
	}

	constexpr float CarGap = 124.f;
	constexpr float DriverRadius = 93.f;
	constexpr float CrankRadius = 33.f;
	constexpr float MainRod = 318.f;
	constexpr float EccentricRadius = 15.f;
	constexpr double EndMargin = 1500.0;
	constexpr float SteamAccel = 32.f;
	constexpr float BrakeAccel = 75.f;
}

void FBCTrainMotion::At(double Time, double& OutPlace, float& OutSpeed) const
{
	const double T = FMath::Max(0.0, Time - Since);
	const double Change = Goal - Speed;
	const double Rate = FMath::Max(0.1, static_cast<double>(Accel));
	const double Needed = FMath::Abs(Change) / Rate;
	const double Signed = Change >= 0.0 ? Rate : -Rate;
	if (T < Needed)
	{
		OutSpeed = static_cast<float>(Speed + Signed * T);
		OutPlace = Place + Speed * T + 0.5 * Signed * T * T;
	}
	else
	{
		OutSpeed = Goal;
		OutPlace = Place + Speed * Needed + 0.5 * Signed * Needed * Needed + Goal * (T - Needed);
	}
}

ABCTrain::ABCTrain()
{
	PrimaryActorTick.bCanEverTick = true;
	// Before the people who stand on it; character movement adds the dependency itself.
	PrimaryActorTick.TickGroup = TG_PrePhysics;
	bReplicates = true;
	SetReplicatingMovement(false);
	// Three trains, a few bytes a minute: cheaper than working out who can see them, and the map shows them.
	bAlwaysRelevant = true;
	SetNetUpdateFrequency(10.f);
	SetMinNetUpdateFrequency(1.f);

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Root->SetMobility(EComponentMobility::Movable);
	for (int32 Car = 0; Car < MaxCars; ++Car)
	{
		USceneComponent* CarRoot = CreateDefaultSubobject<USceneComponent>(*FString::Printf(TEXT("Car%d"), Car));
		CarRoot->SetupAttachment(Root);
		CarRoot->SetMobility(EComponentMobility::Movable);
		CarRoots.Add(CarRoot);
		for (int32 i = 0; i < BoxesPerCar; ++i)
		{
			UBoxComponent* Box = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("Car%d_%d"), Car, i));
			Box->SetupAttachment(CarRoot);
			Box->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Box->SetCollisionObjectType(ECC_WorldDynamic);
			Box->SetCollisionResponseToAllChannels(ECR_Ignore);
			Box->SetCollisionResponseToChannel(ECC_Pawn, ECR_Block);
			Box->SetCollisionResponseToChannel(ECC_Camera, ECR_Block);
			Box->SetGenerateOverlapEvents(false);
			Box->SetCanEverAffectNavigation(false);
			Box->CanCharacterStepUpOn = ECB_Yes;
			Boxes.Add(Box);
		}
		UBoxComponent* Body = CreateDefaultSubobject<UBoxComponent>(*FString::Printf(TEXT("Car%d_Body"), Car));
		Body->SetupAttachment(CarRoot);
		Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Body->SetCollisionObjectType(ECC_WorldDynamic);
		Body->SetCollisionResponseToAllChannels(ECR_Ignore);
		Body->SetCollisionResponseToChannel(ECC_Vehicle, ECR_Block);
		Body->SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Block);
		Body->SetGenerateOverlapEvents(false);
		Body->SetCanEverAffectNavigation(false);
		Bodies.Add(Body);
	}
}

void ABCTrain::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCTrain, Layout, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCTrain, Motion, Params);
}

void ABCTrain::InitTrain(int32 Line, bool bPassengers, int32 Count, int32 Seed)
{
	Layout.Line = static_cast<uint8>(FMath::Clamp(Line, 0, 255));
	Layout.Seed = Seed;
	Layout.Cars = { TEXT("locomotive"), TEXT("tender") };
	static const FName Freight[] = { TEXT("boxcar"), TEXT("gondola"), TEXT("boxcar"), TEXT("tankcar"), TEXT("flatcar"), TEXT("stockcar") };
	const int32 Total = FMath::Clamp(Count, 4, MaxCars);
	if (bPassengers)
	{
		Layout.Cars.Add(TEXT("mail_car"));
		while (Layout.Cars.Num() < Total - 1)
		{
			Layout.Cars.Add(Layout.Cars.Num() == Total - 2 && Total > 6 ? FName(TEXT("boxcar")) : FName(TEXT("coach")));
		}
	}
	else
	{
		FRandomStream Random(Seed);
		while (Layout.Cars.Num() < Total - 1)
		{
			Layout.Cars.Add(Freight[Random.RandRange(0, 5)]);
		}
	}
	Layout.Cars.Add(TEXT("caboose"));
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCTrain, Layout, this);
}

FString ABCTrain::WriteRecord() const
{
	double Place = 0.0;
	float Speed = 0.f;
	Motion.At(GetWorld()->GetTimeSeconds(), Place, Speed);
	return FString::Printf(TEXT("%d,%.0f,%d,%d"), static_cast<int32>(Layout.Line), Place, NextStation, Heading);
}

bool ABCTrain::ReadRecord(const FString& Text)
{
	TArray<FString> Parts;
	Text.ParseIntoArray(Parts, TEXT(","));
	const FBCRailLine* Line = GetLine();
	if (!HasAuthority() || !Line || Parts.Num() != 4 || FCString::Atoi(*Parts[0]) != Layout.Line)
	{
		return false;
	}
	Motion.Place = FMath::Clamp(FCString::Atod(*Parts[1]), TrainLength() + EndMargin, Line->Length() - EndMargin);
	Motion.Since = GetWorld()->GetTimeSeconds();
	Motion.Speed = 0.f;
	Motion.Goal = 0.f;
	Motion.Bits = 0;
	NextStation = FCString::Atoi(*Parts[2]);
	Heading = FCString::Atoi(*Parts[3]) < 0 ? -1 : 1;
	Duty = EDuty::Station;
	DutyUntil = Motion.Since + 40.0;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCTrain, Motion, this);
	return true;
}

const FBCRailLine* ABCTrain::GetLine() const
{
	const UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this);
	return Service && Service->GetRoads().GetRails().IsValidIndex(Layout.Line) ? &Service->GetRoads().GetRails()[Layout.Line] : nullptr;
}

double ABCTrain::CarOffset(int32 Car) const
{
	double Offset = 0.0;
	for (int32 i = 0; i < Car; ++i)
	{
		Offset += ShapeOf(Layout.Cars[i]).Length + CarGap;
	}
	return Offset + ShapeOf(Layout.Cars[Car]).Length * 0.5;
}

double ABCTrain::TrainLength() const
{
	return Layout.Cars.IsEmpty() ? 0.0 : CarOffset(Layout.Cars.Num() - 1) + ShapeOf(Layout.Cars.Last()).Length * 0.5;
}

void ABCTrain::BeginPlay()
{
	Super::BeginPlay();
	if (UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this))
	{
		Service->RegisterTrain(this);
	}
	if (!Layout.Cars.IsEmpty())
	{
		BuildShape();
	}
	const FBCRailLine* Line = GetLine();
	if (!HasAuthority() || !Line)
	{
		return;
	}
	const double Length = TrainLength();
	if (Line->Length() < Length + EndMargin * 2.0)
	{
		UE_LOG(LogBCVehicles, Warning, TEXT("Railway %s is too short for a train"), *Line->Id.ToString());
		Destroy();
		return;
	}
	// Starts at the first station, about to leave.
	const double First = Line->Stations.IsEmpty() ? 0.0 : Line->Stations[0].Along;
	Motion.Place = FMath::Clamp(First + Length * 0.5, Length + EndMargin, Line->Length() - EndMargin);
	Motion.Since = GetWorld()->GetTimeSeconds();
	Duty = EDuty::Station;
	DutyUntil = Motion.Since + 12.0;
	NextStation = Line->Stations.Num() > 1 ? 1 : 0;
	Heading = 1;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCTrain, Motion, this);
}

void ABCTrain::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	for (FCar& Car : Cars)
	{
		if (Car.Handle.IsValid())
		{
			Car.Handle->CancelHandle();
		}
	}
	if (UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this))
	{
		Service->UnregisterTrain(this);
	}
	Super::EndPlay(EndPlayReason);
}

void ABCTrain::OnRep_Layout()
{
	if (HasActorBegunPlay())
	{
		BuildShape();
	}
}

void ABCTrain::OnRep_Motion()
{
	// Nothing to do: Tick works from Motion and the clock. A whistle is heard from here.
	const bool bNow = (Motion.Bits & 1) != 0;
	if (bNow && !bWhistled && HasActorBegunPlay())
	{
		Announce(TEXT("BC.Event.Train.Whistle"), nullptr, NAME_None, 1.f);
	}
	bWhistled = bNow;
}

void ABCTrain::BuildShape()
{
	if (bShaped)
	{
		return;
	}
	bShaped = true;
	Layout.Cars.SetNum(FMath::Min(Layout.Cars.Num(), static_cast<int32>(MaxCars)));
	Cars.SetNum(Layout.Cars.Num());
	for (int32 Car = 0; Car < Layout.Cars.Num(); ++Car)
	{
		const FCarShape& S = ShapeOf(Layout.Cars[Car]);
		int32 Used = 0;
		auto Put = [&](const FVector& Centre, const FVector& Half)
		{
			UBoxComponent* Box = Boxes[Car * BoxesPerCar + Used++];
			Box->SetBoxExtent(Half);
			Box->SetRelativeLocation(Centre);
			Box->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		};
		const double HalfLength = S.Length * 0.5;
		const double HalfWidth = S.Width * 0.5;
		if (Car == 0)
		{
			// Footplate at the back, running boards beside the boiler, boiler, smokebox deck, cab front and sides, cab roof.
			Put(FVector(-560.0, 0.0, S.Floor - 10.0), FVector(105.0, HalfWidth, 10.0));
			Put(FVector(0.0, -118.0, 205.0), FVector(455.0, 24.0, 6.0));
			Put(FVector(0.0, 118.0, 205.0), FVector(455.0, 24.0, 6.0));
			Put(FVector(60.0, 0.0, 245.0), FVector(510.0, 92.0, 120.0));
			Put(FVector(610.0, 0.0, 128.0), FVector(52.0, HalfWidth, 8.0));
			Put(FVector(-535.0, -HalfWidth, 215.0), FVector(75.0, 5.0, 65.0));
			Put(FVector(-535.0, HalfWidth, 215.0), FVector(75.0, 5.0, 65.0));
			Put(FVector(-560.0, 0.0, 395.0), FVector(110.0, HalfWidth + 8.0, 8.0));
		}
		else if (Car == 1)
		{
			// Coal space with a deck in front and the water tank's flat top behind.
			Put(FVector(0.0, 0.0, S.Floor - 10.0), FVector(HalfLength, HalfWidth, 10.0));
			Put(FVector(-60.0, 0.0, S.Floor + 85.0), FVector(HalfLength - 90.0, HalfWidth - 4.0, 85.0));
		}
		else
		{
			Put(FVector(0.0, 0.0, S.Floor - 8.0), FVector(HalfLength, HalfWidth, 8.0));
			if (FName(S.Model) == TEXT("tankcar"))
			{
				Put(FVector(0.0, 0.0, 232.0), FVector(HalfLength - 60.0, 78.0, 104.0));
			}
			if (S.Roof > 0.f)
			{
				Put(FVector(0.0, 0.0, S.Roof), FVector(HalfLength + 4.0, HalfWidth, 8.0));
			}
			if (S.Side > 0.f)
			{
				const double Z = S.Floor + S.Side * 0.5;
				if (S.DoorX > 0.f && S.DoorX + S.DoorHalf > HalfLength - 60.f)
				{
					// Doors at both ends, over the open platforms: one long wall on each side.
					for (int32 Side = -1; Side <= 1; Side += 2)
					{
						Put(FVector(0.0, Side * HalfWidth, Z), FVector(S.DoorX - S.DoorHalf, 5.0, S.Side * 0.5));
					}
				}
				else if (S.DoorHalf > 0.f)
				{
					const double Front = HalfLength - (S.DoorX + S.DoorHalf);
					const double Back = HalfLength + (S.DoorX - S.DoorHalf);
					for (int32 Side = -1; Side <= 1; Side += 2)
					{
						Put(FVector(HalfLength - Front * 0.5, Side * HalfWidth, Z), FVector(Front * 0.5, 5.0, S.Side * 0.5));
						Put(FVector(-HalfLength + Back * 0.5, Side * HalfWidth, Z), FVector(Back * 0.5, 5.0, S.Side * 0.5));
					}
				}
				else
				{
					// The caboose is open over its end platforms.
					const double Reach = FName(S.Model) == TEXT("caboose") ? HalfLength - 90.0 : HalfLength;
					Put(FVector(0.0, -HalfWidth, Z), FVector(Reach, 5.0, S.Side * 0.5));
					Put(FVector(0.0, HalfWidth, Z), FVector(Reach, 5.0, S.Side * 0.5));
				}
			}
			if (S.End > 0.f)
			{
				Put(FVector(HalfLength, 0.0, S.Floor + S.End * 0.5), FVector(5.0, HalfWidth, S.End * 0.5));
				Put(FVector(-HalfLength, 0.0, S.Floor + S.End * 0.5), FVector(5.0, HalfWidth, S.End * 0.5));
			}
		}
		Bodies[Car]->SetBoxExtent(FVector(HalfLength + (Car == 0 ? 30.0 : 40.0), HalfWidth - 6.0, 120.0));
		Bodies[Car]->SetRelativeLocation(FVector(0.0, 0.0, 165.0));
		Bodies[Car]->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	}
}

// ---------------------------------------------------------------------------------------------------------------- moving

double ABCTrain::Clock(float DeltaSeconds)
{
	const AGameStateBase* State = GetWorld()->GetGameState();
	const double Exact = State ? State->GetServerWorldTimeSeconds() : GetWorld()->GetTimeSeconds();
	if (HasAuthority())
	{
		return GetWorld()->GetTimeSeconds();
	}
	// The estimate of the server's clock jumps a little when it is renewed. The ground under people's feet must not.
	SmoothClock += DeltaSeconds;
	const double Gap = Exact - SmoothClock;
	if (!bClockSet || FMath::Abs(Gap) > 1.0)
	{
		SmoothClock = Exact;
		bClockSet = State != nullptr;
	}
	else
	{
		SmoothClock += FMath::Clamp(Gap, -0.04 * DeltaSeconds, 0.04 * DeltaSeconds);
	}
	return SmoothClock;
}

void ABCTrain::PlaceCars(double Front, float DeltaSeconds)
{
	const FBCRailLine* Line = GetLine();
	if (!Line)
	{
		return;
	}
	for (int32 Car = 0; Car < Layout.Cars.Num(); ++Car)
	{
		const FCarShape& S = ShapeOf(Layout.Cars[Car]);
		const double Middle = Front - CarOffset(Car);
		const FVector Ahead = Line->Location(Middle + S.Swivel);
		const FVector Behind = Line->Location(Middle - S.Swivel);
		const FVector Along = (Ahead - Behind).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		const FRotator Facing = Along.Rotation();
		const FVector Before = CarRoots[Car]->GetComponentLocation();
		const FVector After = (Ahead + Behind) * 0.5;
		CarRoots[Car]->SetWorldLocationAndRotation(After, FRotator(Facing.Pitch, Facing.Yaw, 0.0), false, nullptr, ETeleportType::None);

		// Character movement asks the thing it stands on for its speed when somebody jumps off.
		FVector Velocity = Along * ShownSpeed;
		if (DeltaSeconds > UE_SMALL_NUMBER && FVector::DistSquared(Before, After) < FMath::Square(1500.0))
		{
			Velocity = (After - Before) / DeltaSeconds;
		}
		for (int32 i = 0; i < BoxesPerCar; ++i)
		{
			Boxes[Car * BoxesPerCar + i]->ComponentVelocity = Velocity;
		}
	}
}

void ABCTrain::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (!bShaped || !GetLine())
	{
		return;
	}
	if (HasAuthority())
	{
		TickDuty(DeltaSeconds);
	}
	double Place = 0.0;
	float Speed = 0.f;
	Motion.At(Clock(DeltaSeconds), Place, Speed);
	ShownPlace = Place;
	ShownSpeed = Speed;
	PlaceCars(Place, DeltaSeconds);

	if (HasAuthority())
	{
		HitTimer += DeltaSeconds;
		if (HitTimer > 0.05f)
		{
			HitTimer = 0.f;
			TickHits();
		}
		RiderTimer += DeltaSeconds;
		if (RiderTimer > 0.4f)
		{
			RiderTimer = 0.f;
			TickRiders();
		}
	}

	const UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this);
	const bool bScreen = GetNetMode() != NM_DedicatedServer;
	for (int32 Car = 0; Car < Cars.Num() && Service; ++Car)
	{
		const FVector At = CarRoots[Car]->GetComponentLocation();
		const bool bNear = bScreen ? Service->GetViewDistance(At) < 90000.f : Service->IsPlayerWithin(At, 30000.f);
		if (!bNear)
		{
			continue;
		}
		if (!Cars[Car].bDressed)
		{
			Dress(Car);
		}
		else if (bScreen && Service->GetViewDistance(At) < 25000.f)
		{
			TickParts(Car);
		}
	}
	if (bScreen)
	{
		TickSteam(DeltaSeconds);
	}
}

FVector ABCTrain::GetVelocity() const
{
	return CarRoots[0]->GetForwardVector() * ShownSpeed;
}

FName ABCTrain::GetCarModel(int32 Car) const
{
	return Layout.Cars.IsValidIndex(Car) ? Layout.Cars[Car] : NAME_None;
}

FTransform ABCTrain::GetCarTransform(int32 Car) const
{
	return CarRoots.IsValidIndex(Car) ? CarRoots[Car]->GetComponentTransform() : GetActorTransform();
}

FTransform ABCTrain::GetFloorTransform(int32 Car) const
{
	const float Floor = Layout.Cars.IsValidIndex(Car) ? ShapeOf(Layout.Cars[Car]).Floor : 120.f;
	return FTransform(FVector(Car == 0 ? -580.0 : 0.0, 0.0, Floor)) * GetCarTransform(Car);
}

int32 ABCTrain::FindCarOf(const AActor* Actor) const
{
	const ACharacter* Person = Cast<ACharacter>(Actor);
	const UBoxComponent* Under = Person ? Cast<UBoxComponent>(Person->GetMovementBaseObject()) : nullptr;
	const UBoxComponent* Box = Under && Under->GetOwner() == this ? Under : nullptr;
	const int32 Index = Box ? Boxes.IndexOfByPredicate([Box](const TObjectPtr<UBoxComponent>& Item) { return Item.Get() == Box; }) : INDEX_NONE;
	return Index != INDEX_NONE ? Index / BoxesPerCar : INDEX_NONE;
}

float ABCTrain::GetSecondsTo(const FVector& Location) const
{
	const FBCRailLine* Line = GetLine();
	if (!Line || FMath::Abs(ShownSpeed) < 20.f)
	{
		return -1.f;
	}
	double Gap = 0.0;
	const double Along = Line->Project(Location, Gap);
	const double Leading = ShownSpeed > 0.f ? ShownPlace : ShownPlace - TrainLength();
	return static_cast<float>((Along - Leading) / ShownSpeed);
}

// ---------------------------------------------------------------------------------------------------------------- the crew: server

void ABCTrain::SetMotion(float Goal, float Accel)
{
	const double Now = GetWorld()->GetTimeSeconds();
	double Place = 0.0;
	float Speed = 0.f;
	Motion.At(Now, Place, Speed);
	Motion.Since = Now;
	Motion.Place = Place;
	Motion.Speed = Speed;
	Motion.Goal = Goal;
	Motion.Accel = FMath::Max(1.f, Accel);
	const bool bBrakes = FMath::Abs(Goal) < FMath::Abs(Speed);
	Motion.Bits = static_cast<uint8>((Motion.Bits & 3) | (bBrakes ? 4 : 0));
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCTrain, Motion, this);
	ForceNetUpdate();
}

bool ABCTrain::IsSomebodyAhead(float Speed) const
{
	const int32 Last = GetNumCars() - 1;
	if (Last < 0)
	{
		return false;
	}
	// Backwards the last car goes first.
	const FTransform Front = GetCarTransform(Speed >= 0.f ? 0 : Last);
	const FVector Forward = Front.GetUnitAxis(EAxis::X) * (Speed >= 0.f ? 1.0 : -1.0);
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		const APawn* Pawn = It->IsValid() ? ToRawPtr(It->Get()->GetPawn()) : nullptr;
		if (!Pawn || FindCarOf(Pawn) >= 0)
		{
			continue;
		}
		const FVector Way = Pawn->GetActorLocation() - Front.GetLocation();
		const double Ahead = FVector::DotProduct(Way, Forward);
		if (Ahead > 0.0 && Ahead < 20000.0 && (Way - Forward * Ahead).Size2D() < 1200.0)
		{
			return true;
		}
	}
	return false;
}

void ABCTrain::SetWhistle(bool bOn)
{
	if (!HasAuthority() || bOn == ((Motion.Bits & 1) != 0))
	{
		return;
	}
	Motion.Bits = static_cast<uint8>(bOn ? (Motion.Bits | 1) : (Motion.Bits & ~1));
	if (bOn)
	{
		// Kept when it falls silent: the next warning counts from here.
		WhistleUntil = GetWorld()->GetTimeSeconds() + 2.2;
	}
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCTrain, Motion, this);
	ForceNetUpdate();
	OnRep_Motion();
}

void ABCTrain::Hold(float Seconds)
{
	if (!HasAuthority())
	{
		return;
	}
	Duty = EDuty::Held;
	DutyUntil = Seconds > 0.f ? GetWorld()->GetTimeSeconds() + Seconds : TNumericLimits<double>::Max();
	Motion.Bits |= 2;
	SetMotion(0.f, BrakeAccel);
	Announce(TEXT("BC.Event.Train.Held"), nullptr, NAME_None, Seconds);
}

void ABCTrain::Release()
{
	if (HasAuthority() && Duty == EDuty::Held)
	{
		DutyUntil = 0.0;
	}
}

void ABCTrain::SetRegulator(APawn* By, float Regulator)
{
	if (!HasAuthority() || FindCarOf(By) != 0)
	{
		return;
	}
	const UBCVehicleSettings& Settings = UBCVehicleSettings::Get();
	Duty = EDuty::Manual;
	DutyUntil = GetWorld()->GetTimeSeconds() + 20.0;
	Motion.Bits |= 2;
	const float Goal = Regulator > 0.05f ? Heading * Settings.TrainSpeed * 1.25f * Regulator : 0.f;
	SetMotion(Goal, Regulator > 0.05f ? SteamAccel : 22.f + BrakeAccel * FMath::Max(0.f, -Regulator));
}

void ABCTrain::TickDuty(float DeltaSeconds)
{
	const FBCRailLine* Line = GetLine();
	const double Now = GetWorld()->GetTimeSeconds();
	const double Length = TrainLength();
	const double Low = Length + EndMargin;
	const double High = Line->Length() - EndMargin;
	double Place = 0.0;
	float Speed = 0.f;
	Motion.At(Now, Place, Speed);

	if ((Motion.Bits & 1) != 0 && Now > WhistleUntil)
	{
		SetWhistle(false);
	}

	// Never off the end of the line, whoever drives.
	const double Room = Speed > 0.f ? High - Place : Place - Low;
	if (FMath::Abs(Speed) > 1.f && Motion.Goal != 0.f && Room < FMath::Square(static_cast<double>(Speed)) / (2.0 * BrakeAccel) + 100.0)
	{
		SetMotion(0.f, BrakeAccel);
		Duty = EDuty::Station;
		DutyUntil = Now + UBCVehicleSettings::Get().StationSeconds;
		Heading = Speed > 0.f ? -1 : 1;
		NextStation += Heading;
		return;
	}

	auto StopAt = [&](int32 Station)
	{
		// The middle of the train stops at the middle of the platform.
		return FMath::Clamp(Line->Stations[Station].Along + Length * 0.5, Low, High);
	};

	switch (Duty)
	{
	case EDuty::Held:
	case EDuty::Manual:
		if (Now > DutyUntil)
		{
			Duty = EDuty::Running;
			Motion.Bits = static_cast<uint8>(Motion.Bits & ~2);
			SetMotion(Heading * UBCVehicleSettings::Get().TrainSpeed, SteamAccel);
			SetWhistle(true);
		}
		break;

	case EDuty::Station:
		if (Now > DutyUntil)
		{
			if (Line->Stations.IsValidIndex(NextStation))
			{
				Heading = StopAt(NextStation) >= Place ? 1 : -1;
			}
			Duty = EDuty::Running;
			Announce(TEXT("BC.Event.Train.Departed"), nullptr, NAME_None, static_cast<float>(NextStation));
			SetMotion(Heading * UBCVehicleSettings::Get().TrainSpeed, SteamAccel);
			SetWhistle(true);
		}
		break;

	case EDuty::Running:
		if (Line->Stations.IsValidIndex(NextStation))
		{
			const double Left = (StopAt(NextStation) - Place) * Heading;
			const double Needed = FMath::Square(static_cast<double>(Speed)) / (2.0 * BrakeAccel * 0.8);
			if (Left < Needed + 30.0 && FMath::Abs(Speed) > 5.f)
			{
				if (Left > 10.0)
				{
					// Exactly the brake that ends at the platform.
					Duty = EDuty::Braking;
					SetMotion(0.f, FMath::Clamp(static_cast<float>(FMath::Square(static_cast<double>(Speed)) / (2.0 * Left)), 5.f, 160.f));
				}
				else
				{
					// Too late: missed it, on to the next.
					NextStation += Heading;
				}
			}
		}
		else if (Line->Stations.Num() > 1)
		{
			// A terminus: turn round.
			Heading = NextStation < 0 ? 1 : -1;
			NextStation = NextStation < 0 ? 1 : Line->Stations.Num() - 2;
			SetMotion(Heading * UBCVehicleSettings::Get().TrainSpeed, SteamAccel);
		}
		// Only when somebody is on the track ahead. It used to blow every 27 seconds all the way, and the first person who played heard nothing else.
		if (FMath::Abs(Speed) > 400.f && (Motion.Bits & 1) == 0 && Now > WhistleUntil + 20.0 && IsSomebodyAhead(Speed))
		{
			SetWhistle(true);
		}
		break;

	case EDuty::Braking:
		if (FMath::Abs(Speed) < 1.f)
		{
			Duty = EDuty::Station;
			DutyUntil = Now + UBCVehicleSettings::Get().StationSeconds;
			Announce(TEXT("BC.Event.Train.Arrived"), nullptr, Line->Stations.IsValidIndex(NextStation) ? Line->Stations[NextStation].Place : NAME_None, 0.f);
			NextStation += Heading;
			if (!Line->Stations.IsValidIndex(NextStation) && Line->Stations.Num() > 1)
			{
				Heading = -Heading;
				NextStation += Heading * 2;
			}
		}
		break;
	}
}

void ABCTrain::TickHits()
{
	const float Speed = FMath::Abs(ShownSpeed);
	if (Speed < 150.f)
	{
		return;
	}
	const double Now = GetWorld()->GetTimeSeconds();
	for (auto It = RecentlyHit.CreateIterator(); It; ++It)
	{
		if (!It.Key().IsValid() || Now - It.Value() > 1.5)
		{
			It.RemoveCurrent();
		}
	}

	// The end that goes first.
	const int32 Leading = ShownSpeed > 0.f ? 0 : Layout.Cars.Num() - 1;
	const FTransform Pose = GetCarTransform(Leading);
	const FCarShape& Shape = ShapeOf(Layout.Cars[Leading]);
	const FVector Forward = Pose.GetUnitAxis(EAxis::X) * (ShownSpeed > 0.f ? 1.0 : -1.0);
	const FVector Centre = Pose.GetLocation() + Forward * (Shape.Length * 0.5 + 60.0 + Speed * 0.04) + FVector(0, 0, 130);
	TArray<FOverlapResult> Found;
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_Vehicle);
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCTrainHit), false, this);
	GetWorld()->OverlapMultiByObjectType(Found, Centre, Pose.GetRotation(), Objects, FCollisionShape::MakeBox(FVector(70.0 + Speed * 0.05, Shape.Width * 0.5, 120.0)), Params);
	for (const FOverlapResult& Result : Found)
	{
		AActor* Other = Result.GetActor();
		if (!Other || RecentlyHit.Contains(Other) || FindCarOf(Other) != INDEX_NONE)
		{
			continue;
		}
		const FVector Relative = Forward * Speed - Other->GetVelocity();
		const float Closing = static_cast<float>(FVector::DotProduct(Relative, Forward));
		if (Closing < 150.f)
		{
			continue;
		}
		if (ABCVehicle* Vehicle = Cast<ABCVehicle>(Other))
		{
			RecentlyHit.Add(Other, Now);
			const FVector Aside = FVector::CrossProduct(FVector::UpVector, Forward) * (FVector::DotProduct(Vehicle->GetActorLocation() - Centre, FVector::CrossProduct(FVector::UpVector, Forward)) >= 0.0 ? 1.0 : -1.0);
			Vehicle->StruckByTrain(Forward * Closing * 1.15 + Aside * Closing * 0.3, this);
			Announce(TEXT("BC.Event.Train.Hit"), Vehicle, NAME_None, Closing / 100.f);
			continue;
		}
		APawn* Person = Cast<APawn>(Other);
		if (!Person || Person->GetAttachParentActor())
		{
			continue;
		}
		RecentlyHit.Add(Other, Now);
		if (IBCCharacterInterface* Body = Cast<IBCCharacterInterface>(Person))
		{
			Body->KnockDownAt((Forward + FVector(0, 0, 0.3)) * Closing * 0.8, 3.f, FVector::ZeroVector, EBCFallHow::Car);
		}
		else if (IBCAIPerson* Townsman = Cast<IBCAIPerson>(Person))
		{
			Townsman->KnockDownAt((Forward + FVector(0, 0, 0.3)) * Closing * 0.8, 3.f, FVector::ZeroVector, EBCFallHow::Car);
		}
		if (IBCCombatWorldInterface* Combat = IBCCombatWorldInterface::Get(GetWorld()))
		{
			FBCDamageInfo Info;
			Info.Amount = FMath::Clamp((Closing / 100.f - 1.f) * 22.f, 5.f, 400.f);
			Info.Kind = EBCDamageKind::Vehicle;
			Info.Weapon = TEXT("train");
			Info.Location = Person->GetActorLocation();
			Info.Direction = Forward;
			Info.Normal = -Forward;
			Info.Instigator = this;
			Combat->DealDamage(Person, Info);
		}
		Announce(TEXT("BC.Event.Train.Hit"), Person, NAME_None, Closing / 100.f);
	}
}

void ABCTrain::TickRiders()
{
	TMap<TWeakObjectPtr<AActor>, int32> Now;
	for (FConstPlayerControllerIterator It = GetWorld()->GetPlayerControllerIterator(); It; ++It)
	{
		APawn* Person = It->Get() ? It->Get()->GetPawn() : nullptr;
		const int32 Car = FindCarOf(Person);
		if (Car == INDEX_NONE)
		{
			continue;
		}
		if (!Riders.Contains(Person))
		{
			Announce(TEXT("BC.Event.Train.Boarded"), Person, GetCarModel(Car), static_cast<float>(Car));
		}
		Now.Add(Person, Car);
	}
	Riders = MoveTemp(Now);
}

void ABCTrain::Announce(const TCHAR* Tag, AActor* Who, FName Name, float Amount) const
{
	UBCEventSubsystem* Events = GetWorld()->GetSubsystem<UBCEventSubsystem>();
	if (!Events)
	{
		return;
	}
	const bool bStruck = FCString::Strcmp(Tag, TEXT("BC.Event.Train.Hit")) == 0;
	AActor* Self = const_cast<ABCTrain*>(this);
	FBCEvent Event;
	Event.Id = FGameplayTag::RequestGameplayTag(FName(Tag), false);
	Event.Instigator = bStruck ? Self : Who;
	Event.Target = bStruck ? Who : Self;
	Event.Position = GetCarTransform(0).GetLocation();
	Event.Name = Name;
	Event.Amount = Amount;
	if (Event.Id.IsValid())
	{
		Events->Broadcast(Event);
	}
}

// ---------------------------------------------------------------------------------------------------------------- what it looks like

void ABCTrain::Dress(int32 Car)
{
	FCar& Item = Cars[Car];
	if (Item.bLoading)
	{
		return;
	}
	Item.bLoading = true;
	const FSoftObjectPath Path = UBCModelAsset::MakePath(TEXT("rail"), Layout.Cars[Car].ToString());
	if (!FPackageName::DoesPackageExist(Path.GetLongPackageName()))
	{
		AddParts(Car, nullptr);
		return;
	}
	TWeakObjectPtr<ABCTrain> Weak(this);
	Item.Handle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Path, FStreamableDelegate::CreateLambda([Weak, Path, Car]()
	{
		if (ABCTrain* This = Weak.Get())
		{
			This->AddParts(Car, Cast<UBCModelAsset>(Path.ResolveObject()));
		}
	}));
}

void ABCTrain::AddParts(int32 Car, const UBCModelAsset* Art)
{
	FCar& Item = Cars[Car];
	if (Item.bDressed)
	{
		return;
	}
	Item.bDressed = true;
	USceneComponent* Root = CarRoots[Car];
	auto Collide = [](UStaticMeshComponent& Mesh)
	{
		Mesh.SetCollisionEnabled(ECollisionEnabled::QueryOnly);
		Mesh.SetCollisionObjectType(ECC_Vehicle);
		Mesh.SetCollisionResponseToAllChannels(ECR_Block);
		Mesh.SetCollisionResponseToChannel(ECC_WorldStatic, ECR_Ignore);
		Mesh.SetCollisionResponseToChannel(ECC_WorldDynamic, ECR_Ignore);
		Mesh.SetCollisionResponseToChannel(ECC_PhysicsBody, ECR_Ignore);
		Mesh.SetCollisionResponseToChannel(ECC_Vehicle, ECR_Ignore);
		Mesh.SetCollisionResponseToChannel(ECC_Destructible, ECR_Ignore);
		// People walk on the boxes, which every machine can name; the shapes in the art only stop bullets and eyes.
		Mesh.SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Mesh.SetCollisionResponseToChannel(ECC_Camera, ECR_Ignore);
		Mesh.SetGenerateOverlapEvents(false);
		Mesh.SetCanEverAffectNavigation(false);
	};

	if (Art)
	{
		const TMap<FName, UStaticMeshComponent*> Made = Art->CreateComponents(this, Root, UCollisionProfile::NoCollision_ProfileName);
		for (const TPair<FName, UStaticMeshComponent*>& Pair : Made)
		{
			UStaticMeshComponent* Mesh = Pair.Value;
			if (!Mesh)
			{
				continue;
			}
			if (Mesh->GetStaticMesh())
			{
				Collide(*Mesh);
			}
			const FString Name = Pair.Key.ToString();
			FMoving Part;
			Part.Mesh = Mesh;
			Part.Rest = Mesh->GetRelativeTransform();
			Part.Name = Pair.Key;
			if (Name.StartsWith(TEXT("driver_")))
			{
				Part.Radius = DriverRadius;
			}
			else if (Name.StartsWith(TEXT("wheel")))
			{
				// The axle stands one radius above the rail.
				Part.Radius = FMath::Clamp(static_cast<float>(Mesh->GetComponentTransform().GetRelativeTransform(Root->GetComponentTransform()).GetLocation().Z), 20.f, 110.f);
			}
			const bool bMotion = Name.Contains(TEXT("_rod_")) || Name.StartsWith(TEXT("crosshead_")) || Name.StartsWith(TEXT("link_")) || Name.StartsWith(TEXT("comb_lever_"));
			if (Name == TEXT("door_l") || Name == TEXT("door_r"))
			{
				// The walls of the car have a gap here for people, so the sliding doors stand open.
				Mesh->SetRelativeLocation(Part.Rest.GetLocation() - FVector(195.0, 0.0, 0.0));
			}
			if (Part.Radius > 0.f || bMotion || Name.StartsWith(TEXT("truck_")))
			{
				Item.Moving.Add(Part);
			}
		}
		// The name of the engine under the number on its cab, and on some boxcars an advertisement low on the wall, clear of the numbers. Measured in the models.
		const bool bBoxcar = Layout.Cars[Car] == TEXT("boxcar") && (Layout.Seed + Car) % 3 != 0;
		UBCSignServiceBase* Signs = GetNetMode() != NM_DedicatedServer && (Car == 0 || bBoxcar) ? UBCSignServiceBase::Get(this) : nullptr;
		for (int32 Side = -1; Signs && Side <= 1; Side += 2)
		{
			const FVector Middle = Car == 0 ? FVector(-505.0, 150.4 * Side, 196.0) : FVector(345.0 * Side, 131.2 * Side, 178.0);
			Signs->AddLettering(*Root, FTransform(FRotator(0.0, 90.0 * Side, 0.0), Middle), Car == 0 ? FVector2D(140.0, 27.0) : FVector2D(400.0, 78.0), Car == 0 ? EBCLettering::Train : EBCLettering::Boxcar, Layout.Seed + (Car == 0 ? 0 : Car * 7));
		}
		return;
	}

	// No art yet: the walking boxes, drawn.
	UStaticMesh* Cube = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
	for (int32 i = 0; i < BoxesPerCar && Cube; ++i)
	{
		const UBoxComponent* Box = Boxes[Car * BoxesPerCar + i];
		if (Box->GetCollisionEnabled() == ECollisionEnabled::NoCollision)
		{
			continue;
		}
		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this, NAME_None, RF_Transient);
		Mesh->SetStaticMesh(Cube);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetupAttachment(Root);
		Mesh->SetRelativeLocation(Box->GetRelativeLocation());
		Mesh->SetRelativeScale3D(Box->GetUnscaledBoxExtent() / 50.0);
		Mesh->RegisterComponent();
		Collide(*Mesh);
	}
}

void ABCTrain::TickParts(int32 Car)
{
	const FBCRailLine* Line = GetLine();
	const FTransform CarPose = CarRoots[Car]->GetComponentTransform();
	const double Middle = ShownPlace - CarOffset(Car);
	// The wheels turn with the distance itself, so all machines show the rods in the same place.
	const double Roll = FMath::Fmod(ShownPlace, static_cast<double>(UE_TWO_PI * DriverRadius)) / DriverRadius;
	for (const FMoving& Part : Cars[Car].Moving)
	{
		UStaticMeshComponent* Mesh = Part.Mesh.Get();
		if (!Mesh)
		{
			continue;
		}
		if (Part.Radius > 0.f)
		{
			const double Angle = FMath::Fmod(ShownPlace, static_cast<double>(UE_TWO_PI * Part.Radius)) / Part.Radius;
			Mesh->SetRelativeRotation(FQuat(FVector::RightVector, Angle) * Part.Rest.GetRotation());
			continue;
		}
		const FString Name = Part.Name.ToString();
		if (Name.StartsWith(TEXT("truck_")))
		{
			// Swivels to the rail under its own middle.
			const double At = Middle + Part.Rest.GetLocation().X;
			const FVector Along = (Line->Location(At + 90.0) - Line->Location(At - 90.0)).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
			const FVector Local = CarPose.InverseTransformVectorNoScale(Along);
			Mesh->SetRelativeRotation(FQuat(FVector::UpVector, FMath::Atan2(Local.Y, Local.X)) * Part.Rest.GetRotation());
			continue;
		}

		// Quartered cranks: the left side runs a quarter turn ahead. X forward and Z up from the axle.
		const double Phase = Name.EndsWith(TEXT("_l")) ? UE_HALF_PI : 0.0;
		const double Now = Phase - Roll;
		const FVector Pin(FMath::Cos(Now) * CrankRadius, 0.0, FMath::Sin(Now) * CrankRadius);
		const FVector PinRest(FMath::Cos(Phase) * CrankRadius, 0.0, FMath::Sin(Phase) * CrankRadius);
		const FVector Eccentric(FMath::Cos(Now + UE_HALF_PI) * EccentricRadius, 0.0, FMath::Sin(Now + UE_HALF_PI) * EccentricRadius);
		const FVector EccentricRest(FMath::Cos(Phase + UE_HALF_PI) * EccentricRadius, 0.0, FMath::Sin(Phase + UE_HALF_PI) * EccentricRadius);
		const double Reach = Pin.X + FMath::Sqrt(FMath::Square(MainRod) - FMath::Square(Pin.Z));
		const double ReachRest = PinRest.X + FMath::Sqrt(FMath::Square(MainRod) - FMath::Square(PinRest.Z));
		const FVector Rest = Part.Rest.GetLocation();
		const FQuat Still = Part.Rest.GetRotation();
		auto Tilt = [&](double Up) { return FQuat(FVector::RightVector, -Up) * Still; };
		if (Name.StartsWith(TEXT("side_rod_")))
		{
			Mesh->SetRelativeLocation(Rest + Pin - PinRest);
		}
		else if (Name.StartsWith(TEXT("main_rod_")))
		{
			// The far end stays at the height of the axle, in the crosshead.
			const double Up = FMath::Asin(-Pin.Z / MainRod) - FMath::Asin(-PinRest.Z / MainRod);
			Mesh->SetRelativeLocationAndRotation(Rest + Pin - PinRest, Tilt(Up));
		}
		else if (Name.StartsWith(TEXT("crosshead_")))
		{
			Mesh->SetRelativeLocation(Rest + FVector(Reach - ReachRest, 0.0, 0.0));
		}
		else if (Name.StartsWith(TEXT("ecc_rod_")))
		{
			Mesh->SetRelativeLocation(Rest + Eccentric - EccentricRest);
		}
		else if (Name.StartsWith(TEXT("link_")))
		{
			// Rocked by the eccentric rod at a foot 42 cm below the pivot.
			Mesh->SetRelativeRotation(Tilt((Eccentric.X - EccentricRest.X) / 42.0));
		}
		else if (Name.StartsWith(TEXT("comb_lever_")))
		{
			// Its foot goes with the crosshead, 105 cm below the pivot.
			Mesh->SetRelativeRotation(Tilt((Reach - ReachRest) / 105.0));
		}
		else if (Name.StartsWith(TEXT("radius_rod_")))
		{
			Mesh->SetRelativeLocation(Rest + FVector((Eccentric.X - EccentricRest.X) * -0.3, 0.0, 0.0));
		}
	}
}

void ABCTrain::TickSteam(float DeltaSeconds)
{
	UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this);
	ABCVehicleEffects* Effects = Service ? Service->GetEffects() : nullptr;
	const FTransform Loco = GetCarTransform(0);
	const float Distance = Service ? Service->GetViewDistance(Loco.GetLocation()) : 1.0e6f;

	const ABCGameState* Game = GetWorld()->GetGameState<ABCGameState>();
	const bool bNight = Game && (Game->Hour < 6.4f || Game->Hour > 18.6f);
	const bool bLamp = bNight && Distance < 60000.f;
	if (bLamp && !HeadLamp)
	{
		HeadLamp = NewObject<USpotLightComponent>(this, NAME_None, RF_Transient);
		HeadLamp->SetMobility(EComponentMobility::Movable);
		HeadLamp->SetupAttachment(CarRoots[0]);
		HeadLamp->SetRelativeLocation(FVector(655.0, 0.0, 330.0));
		HeadLamp->SetRelativeRotation(FRotator(-1.5, 0.0, 0.0));
		HeadLamp->SetIntensityUnits(ELightUnits::Candelas);
		// A 250 watt lamp in a deep silvered reflector.
		HeadLamp->SetIntensity(120000.f);
		HeadLamp->SetAttenuationRadius(26000.f);
		HeadLamp->SetInnerConeAngle(3.f);
		HeadLamp->SetOuterConeAngle(12.f);
		HeadLamp->SetUseTemperature(true);
		HeadLamp->SetTemperature(2900.f);
		HeadLamp->SetSourceRadius(18.f);
		HeadLamp->VolumetricScatteringIntensity = 3.f;
		HeadLamp->RegisterComponent();
	}
	if (HeadLamp)
	{
		HeadLamp->SetVisibility(bLamp);
		HeadLamp->SetCastShadows(Distance < 12000.f);
	}

	if (!Effects || Distance > 45000.f)
	{
		return;
	}
	const float Speed = FMath::Abs(ShownSpeed);
	const float Work = Motion.Goal != 0.f && FMath::Abs(Motion.Goal) > Speed + 1.f ? 1.f : Speed > 50.f && Motion.Goal != 0.f ? 0.45f : 0.12f;
	const FVector Stack = Loco.TransformPosition(FVector(505.0, 0.0, 445.0));
	const FVector Velocity = GetVelocity();

	// Four beats to a turn of the drivers; at speed they run together.
	const float Before = ChuffAngle;
	ChuffAngle += Speed / DriverRadius * DeltaSeconds;
	const int32 Beats = FMath::FloorToInt32(ChuffAngle / UE_HALF_PI) - FMath::FloorToInt32(Before / UE_HALF_PI);
	ChuffAngle = FMath::Fmod(ChuffAngle, 100.f * UE_TWO_PI);
	const FLinearColor Coal = FMath::Lerp(FLinearColor(0.38f, 0.38f, 0.39f), FLinearColor(0.045f, 0.043f, 0.042f), Work);
	for (int32 i = FMath::Clamp(Beats, 0, 3); i > 0; --i)
	{
		Effects->Smoke(Stack + FMath::VRand() * 12.0, Velocity * 0.35 + FVector(0, 0, 420.0 + 620.0 * Work), Coal, 0.35f + 0.4f * Work, 60.f, 620.f, FMath::FRandRange(4.f, 7.f), 45.f);
	}
	SteamDebt += DeltaSeconds * (Speed < 60.f ? 5.f : 2.f);
	while (SteamDebt > 1.f)
	{
		SteamDebt -= 1.f;
		// Leaking cylinder cocks and a lazy fire while it stands.
		const double Side = FMath::RandBool() ? 118.0 : -118.0;
		if (Distance < 15000.f)
		{
			Effects->Smoke(Loco.TransformPosition(FVector(490.0, Side, 48.0)), Loco.TransformVectorNoScale(FVector(0.0, Side * 1.4, 20.0)) + Velocity * 0.5, FLinearColor(0.82f, 0.83f, 0.85f), 0.32f, 20.f, 190.f, 1.5f, 35.f);
		}
		Effects->Smoke(Stack, Velocity * 0.4 + FVector(0, 0, 210), Coal, 0.22f, 45.f, 380.f, 4.f, 40.f);
	}
	if ((Motion.Bits & 1) != 0)
	{
		Effects->Smoke(Loco.TransformPosition(FVector(-115.0, 0.0, 420.0)), Velocity * 0.7 + FVector(0, 0, 520), FLinearColor(0.9f, 0.9f, 0.92f), 0.5f, 16.f, 170.f, 0.8f, 30.f);
	}
	if ((Motion.Bits & 4) != 0 && Speed > 200.f && Distance < 12000.f)
	{
		const FTransform Any = GetCarTransform(FMath::RandRange(0, Layout.Cars.Num() - 1));
		Effects->Bits(Any.TransformPosition(FVector(FMath::FRandRange(-400.f, 400.f), FMath::RandBool() ? 72.0 : -72.0, 5.0)), Velocity * 0.6 + FVector(0, 0, 90), 120.f, FLinearColor(1.f, 0.5f, 0.12f), 0.9f, 2, 0.4f, 16.f);
	}
}
