#include "BCLawCar.h"

#include "Components/BoxComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

ABCLawCar::ABCLawCar()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(25.f);
	SetNetCullDistanceSquared(FMath::Square(40000.f));
	AutoPossessAI = EAutoPossessAI::Disabled;
	AIControllerClass = nullptr;

	Hull = CreateDefaultSubobject<UBoxComponent>(TEXT("Hull"));
	Hull->SetBoxExtent(FVector(225.0, 85.0, 62.0));
	Hull->SetCollisionProfileName(TEXT("Pawn"));
	SetRootComponent(Hull);
	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Hull);
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
}

void ABCLawCar::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawCar, bSiren, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawCar, Health, Params);
}

void ABCLawCar::BeginPlay()
{
	Super::BeginPlay();
	if (!Body->GetStaticMesh())
	{
		Body->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
		Body->SetRelativeScale3D(FVector(4.4, 1.6, 1.2));
	}
}

void ABCLawCar::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	if (HasAuthority())
	{
		Drive(DeltaSeconds);
	}
	else if (bHasNet)
	{
		// Carry on along the last known course and ease towards what the server says.
		NetLocation += Motion * DeltaSeconds;
		const FVector Here = GetActorLocation();
		if (FVector::DistSquared(Here, NetLocation) > FMath::Square(1200.0))
		{
			SetActorLocationAndRotation(NetLocation, NetRotation);
			return;
		}
		SetActorLocationAndRotation(FMath::VInterpTo(Here, NetLocation, DeltaSeconds, 10.f), FMath::RInterpTo(GetActorRotation(), NetRotation, DeltaSeconds, 9.f));
	}
}

void ABCLawCar::PostNetReceiveLocationAndRotation()
{
	NetLocation = GetReplicatedMovement().Location;
	NetRotation = GetReplicatedMovement().Rotation;
	if (!bHasNet)
	{
		bHasNet = true;
		SetActorLocationAndRotation(NetLocation, NetRotation);
	}
}

void ABCLawCar::PostNetReceiveVelocity(const FVector& NewVelocity)
{
	Motion = NewVelocity;
}

void ABCLawCar::Drive(float DeltaSeconds)
{
	if (Health <= 0.f || !Seats[0].IsValid())
	{
		Throttle = 0.f;
		Brake = 0.4f;
	}
	// About 0.45 g at best away from rest, less as air and gearing take over; 34 m/s flat out.
	const float Pull = Throttle * 450.f * FMath::Clamp(1.f - FMath::Abs(Speed) / 3500.f, 0.f, 1.f);
	const float Drag = 25.f + (Brake * 750.f) + (bHandbrake ? 500.f : 0.f);
	Speed += Pull * DeltaSeconds;
	Speed = FMath::FInterpConstantTo(Speed, 0.f, DeltaSeconds, Drag);
	Speed = FMath::Clamp(Speed, -700.f, 3700.f);

	const float Grip = 850.f;
	const float MaxCurve = FMath::Min(0.0016f, Grip / FMath::Max(1.f, Speed * Speed));
	const float Turn = Speed * Steer * MaxCurve * DeltaSeconds;
	const FRotator Yaw(0.0, GetActorRotation().Yaw + FMath::RadiansToDegrees(Turn), 0.0);
	const FVector Forward = Yaw.Vector();
	FVector Next = GetActorLocation() + Forward * Speed * DeltaSeconds;

	FHitResult Front;
	FHitResult Rear;
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLawCarGround), false, this);
	const FVector Up(0.0, 0.0, 180.0);
	const FVector Down(0.0, 0.0, -420.0);
	const FVector Axle = Forward * 150.0;
	const bool bFront = GetWorld()->LineTraceSingleByChannel(Front, Next + Axle + Up, Next + Axle + Down, ECC_WorldStatic, Query);
	const bool bRear = GetWorld()->LineTraceSingleByChannel(Rear, Next - Axle + Up, Next - Axle + Down, ECC_WorldStatic, Query);
	FRotator Facing = Yaw;
	if (bFront && bRear)
	{
		const FVector Slope = Front.ImpactPoint - Rear.ImpactPoint;
		const double Pitch = FMath::RadiansToDegrees(FMath::Atan2(Slope.Z, Slope.Size2D()));
		Facing.Pitch = FMath::FInterpTo(GetActorRotation().Pitch, FMath::Clamp(Pitch, -30.0, 30.0), static_cast<double>(DeltaSeconds), 8.0);
		Next.Z = FMath::FInterpTo(GetActorLocation().Z, (Front.ImpactPoint.Z + Rear.ImpactPoint.Z) * 0.5 + 88.0, static_cast<double>(DeltaSeconds), 14.0);
	}
	else if (!bFront && !bRear)
	{
		Next.Z -= 600.0 * DeltaSeconds;
	}

	const FVector Before = GetActorLocation();
	FHitResult Block;
	SetActorLocationAndRotation(Next, Facing, true, &Block);
	if (Block.bBlockingHit)
	{
		if (FMath::Abs(FVector::DotProduct(Block.ImpactNormal, Forward)) > 0.5)
		{
			Speed *= FMath::Max(0.f, 1.f - 6.f * DeltaSeconds);
		}
		const FVector Rest = FVector::VectorPlaneProject(Next - GetActorLocation(), Block.ImpactNormal);
		AddActorWorldOffset(Rest, true);
	}
	Motion = DeltaSeconds > UE_SMALL_NUMBER ? (GetActorLocation() - Before) / DeltaSeconds : FVector::ZeroVector;
}

float ABCLawCar::TakeDamage(float Damage, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Taken = Super::TakeDamage(Damage, DamageEvent, EventInstigator, DamageCauser);
	if (HasAuthority() && Taken > 0.f && Health > 0.f)
	{
		Health = FMath::Max(0.f, Health - Taken);
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawCar, Health, this);
	}
	return Taken;
}

void ABCLawCar::GetVehicleLook(FBCLawLook& Look) const
{
	Look.CarModel = TEXT("ford_police");
	Look.CarColour = TEXT("black");
	Look.Plate = FName(*FString::Printf(TEXT("LAW-%d"), static_cast<int32>(GetUniqueID() % 1000)));
}

APawn* ABCLawCar::GetVehicleDriver() const
{
	return Seats[0].Get();
}

void ABCLawCar::GetVehicleOccupants(TArray<APawn*>& Out) const
{
	for (const TWeakObjectPtr<APawn>& Seat : Seats)
	{
		if (Seat.IsValid())
		{
			Out.Add(Seat.Get());
		}
	}
}

bool ABCLawCar::SeatLawPawn(APawn* InPawn, int32 Seat)
{
	if (!HasAuthority() || !InPawn || Seat < 0 || Seat > 3 || (Seats[Seat].IsValid() && Seats[Seat].Get() != InPawn))
	{
		return false;
	}
	Seats[Seat] = InPawn;
	if (ACharacter* Character = Cast<ACharacter>(InPawn))
	{
		Character->GetCharacterMovement()->StopMovementImmediately();
		Character->GetCharacterMovement()->DisableMovement();
	}
	InPawn->SetActorEnableCollision(false);
	InPawn->AttachToComponent(Hull, FAttachmentTransformRules::SnapToTargetNotIncludingScale);
	InPawn->SetActorRelativeLocation(FVector(Seat < 2 ? 15.0 : -80.0, Seat % 2 == 0 ? -38.0 : 38.0, 30.0));
	return true;
}

void ABCLawCar::UnseatLawPawn(APawn* InPawn)
{
	for (int32 Index = 0; Index < 4; ++Index)
	{
		if (InPawn && Seats[Index].Get() == InPawn)
		{
			Seats[Index] = nullptr;
			InPawn->DetachFromActor(FDetachmentTransformRules::KeepWorldTransform);
			InPawn->SetActorRotation(FRotator(0.0, GetActorRotation().Yaw, 0.0));
			InPawn->SetActorEnableCollision(true);
			const FVector Side = GetActorRightVector() * (Index % 2 == 0 ? -170.0 : 170.0);
			const FVector Along = GetActorForwardVector() * (Index < 2 ? 20.0 : -80.0);
			InPawn->TeleportTo(GetActorLocation() + Side + Along + FVector(0.0, 0.0, 60.0), InPawn->GetActorRotation());
			if (ACharacter* Character = Cast<ACharacter>(InPawn))
			{
				Character->GetCharacterMovement()->SetMovementMode(MOVE_Falling);
			}
		}
	}
}

void ABCLawCar::SetLawDriveInput(float InThrottle, float InSteer, float InBrake, bool bInHandbrake)
{
	Throttle = FMath::Clamp(InThrottle, -1.f, 1.f);
	Steer = FMath::Clamp(InSteer, -1.f, 1.f);
	Brake = FMath::Clamp(InBrake, 0.f, 1.f);
	bHandbrake = bInHandbrake;
}

void ABCLawCar::SetSiren(bool bOn)
{
	if (HasAuthority() && bSiren != bOn)
	{
		bSiren = bOn;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawCar, bSiren, this);
	}
}
