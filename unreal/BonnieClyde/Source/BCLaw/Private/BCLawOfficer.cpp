#include "BCLawOfficer.h"

#include "BCEventSubsystem.h"
#include "BCLawOfficerController.h"
#include "BCLawSettings.h"
#include "BCLawSubsystem.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "GameFramework/DamageType.h"
#include "Kismet/GameplayStatics.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "Sound/SoundBase.h"

ABCLawOfficer::ABCLawOfficer(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer)
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetNetUpdateFrequency(20.f);
	SetMinNetUpdateFrequency(4.f);
	SetNetCullDistanceSquared(FMath::Square(25000.f));
	AIControllerClass = ABCLawOfficerController::StaticClass();
	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	bUseControllerRotationYaw = false;

	GetCapsuleComponent()->InitCapsuleSize(34.f, 90.f);
	// Bullets are traced on Visibility: the capsule stands in for the body.
	GetCapsuleComponent()->SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	GetMesh()->SetRelativeLocationAndRotation(FVector(0.0, 0.0, -90.0), FRotator(0.0, -90.0, 0.0));

	UCharacterMovementComponent* Movement = GetCharacterMovement();
	Movement->bUseControllerDesiredRotation = true;
	Movement->bOrientRotationToMovement = false;
	Movement->RotationRate = FRotator(0.0, 420.0, 0.0);
	Movement->MaxAcceleration = 1400.f;
	Movement->BrakingDecelerationWalking = 1400.f;
	Movement->MaxWalkSpeed = 170.f;
	Movement->MaxWalkSpeedCrouched = 160.f;
	Movement->NavAgentProps.bCanCrouch = true;
	Movement->bUseRVOAvoidance = true;
	Movement->AvoidanceConsiderationRadius = 160.f;
}

void ABCLawOfficer::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawOfficer, Agency, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawOfficer, Weapon, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawOfficer, OfficerName, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawOfficer, Pose, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawOfficer, bDead, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawOfficer, bSeated, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCLawOfficer, Shot, Params);
}

void ABCLawOfficer::BeginPlay()
{
	Super::BeginPlay();
	if (!GetMesh()->GetSkeletalMeshAsset())
	{
		// No art yet: something to see and shoot at.
		UStaticMeshComponent* Stand = NewObject<UStaticMeshComponent>(this, TEXT("StandIn"));
		Stand->SetupAttachment(GetCapsuleComponent());
		Stand->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cylinder.Cylinder")));
		Stand->SetRelativeScale3D(FVector(0.45, 0.35, 1.75));
		Stand->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Stand->RegisterComponent();
	}
	if (bDead && !HasAuthority())
	{
		OnRep_Dead();
	}
}

void ABCLawOfficer::Setup(EBCLawAgency InAgency, FName InWeapon, const FString& InName, bool bInEssential)
{
	const FBCAgencySpec& Spec = BCLawTables::GetAgency(InAgency);
	Agency = InAgency;
	Weapon = InWeapon;
	OfficerName = InName;
	bEssential = bInEssential;
	Health = MaxHealth = Spec.Health;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawOfficer, Agency, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawOfficer, Weapon, this);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawOfficer, OfficerName, this);
}

void ABCLawOfficer::SetPose(EBCOfficerPose NewPose)
{
	if (Pose != NewPose)
	{
		Pose = NewPose;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawOfficer, Pose, this);
	}
}

void ABCLawOfficer::Say(const FString& Line)
{
	if (HasAuthority() && !bDead)
	{
		MulticastBark(Line);
	}
}

void ABCLawOfficer::MulticastBark_Implementation(const FString& Line)
{
	if (UBCEventSubsystem* Events = GetWorld()->GetSubsystem<UBCEventSubsystem>())
	{
		FBCEvent Event;
		Event.Id = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Law.Bark"), false);
		Event.Instigator = this;
		Event.Position = GetActorLocation();
		Event.Name = FName(*Line.Left(200));
		if (Event.Id.IsValid())
		{
			Events->Broadcast(Event);
		}
	}
}

FVector ABCLawOfficer::GetMuzzle() const
{
	const FVector Forward = GetActorForwardVector();
	const FVector Right = GetActorRightVector();
	return GetActorLocation() + Forward * 50.0 + Right * 14.0 + FVector(0.0, 0.0, bIsCrouched ? 25.0 : 52.0);
}

void ABCLawOfficer::Shoot(const FVector& Target, float Cone)
{
	UBCLawSubsystem* Law = GetWorld()->GetSubsystem<UBCLawSubsystem>();
	if (!HasAuthority() || bDead || !Law)
	{
		return;
	}
	const FBCGunSpec& Gun = BCLawTables::GetGun(Weapon);
	const FVector Origin = GetMuzzle();
	const FVector Aim = FMath::VRandCone((Target - Origin).GetSafeNormal(), Cone);
	FCollisionQueryParams Query(SCENE_QUERY_STAT(BCLawShot), true, this);
	if (AActor* OwnCar = Car.Get())
	{
		Query.AddIgnoredActor(OwnCar);
	}
	FVector End = Origin + Aim * Gun.Range * 160.0;
	for (int32 Pellet = 0; Pellet < Gun.Pellets; ++Pellet)
	{
		const FVector Direction = Gun.Pellets > 1 ? FMath::VRandCone(Aim, 0.045f) : Aim;
		const FVector Far = Origin + Direction * Gun.Range * 160.0;
		FHitResult Hit;
		if (GetWorld()->LineTraceSingleByChannel(Hit, Origin, Far, ECC_Visibility, Query))
		{
			End = Hit.ImpactPoint;
			AActor* Struck = Hit.GetActor();
			if (Struck && Law->MayPoliceDamage(Struck))
			{
				const float Falloff = FMath::Clamp(1.15f - static_cast<float>(Hit.Distance) / (Gun.Range * 200.f), 0.4f, 1.f);
				UGameplayStatics::ApplyPointDamage(Struck, Gun.Damage * Falloff, Direction, Hit, GetController(), this, UDamageType::StaticClass());
			}
		}
	}
	Shot.End = End;
	++Shot.Count;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawOfficer, Shot, this);
	OnRep_Shot();
}

void ABCLawOfficer::OnRep_Shot()
{
	if (!HasActorBegunPlay() || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (UBCEventSubsystem* Events = GetWorld()->GetSubsystem<UBCEventSubsystem>())
	{
		FBCEvent Event;
		Event.Id = FGameplayTag::RequestGameplayTag(TEXT("BC.Event.Law.Shot"), false);
		Event.Instigator = this;
		Event.Position = Shot.End;
		Event.Name = Weapon;
		if (Event.Id.IsValid())
		{
			Events->Broadcast(Event);
		}
	}
	if (USoundBase* Sound = GetDefault<UBCLawSettings>()->GunSound.LoadSynchronous())
	{
		UGameplayStatics::PlaySoundAtLocation(this, Sound, GetMuzzle());
	}
}

float ABCLawOfficer::TakeDamage(float Damage, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	const float Taken = Super::TakeDamage(Damage, DamageEvent, EventInstigator, DamageCauser);
	if (!HasAuthority() || bDead || Taken <= 0.f)
	{
		return 0.f;
	}
	AActor* Source = EventInstigator && EventInstigator->GetPawn() ? static_cast<AActor*>(EventInstigator->GetPawn()) : DamageCauser;
	Health -= Taken;
	if (bEssential && Health < MaxHealth * 0.25f)
	{
		Health = MaxHealth * 0.25f;
		bWithdrawn = true;
	}
	Stun = FMath::Max(Stun, FMath::Clamp(Taken / 60.f, 0.15f, 0.6f));
	const bool bDies = Health <= 0.f;
	if (UBCLawSubsystem* Law = GetWorld()->GetSubsystem<UBCLawSubsystem>())
	{
		Law->OnOfficerHurt(*this, Source, bDies);
	}
	if (bDies)
	{
		FHitResult Hit;
		FVector Direction = GetActorForwardVector() * -1.0;
		DamageEvent.GetBestHitInfo(this, DamageCauser, Hit, Direction);
		Die(Direction * 300.0);
	}
	return Taken;
}

void ABCLawOfficer::Die(const FVector& Push)
{
	LeaveCar();
	bDead = true;
	DiedAt = GetWorld()->GetTimeSeconds();
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawOfficer, bDead, this);
	if (AController* Brain = GetController())
	{
		Brain->UnPossess();
		Brain->Destroy();
	}
	OnRep_Dead();
	if (GetMesh()->IsSimulatingPhysics())
	{
		GetMesh()->AddImpulse(Push, NAME_None, true);
	}
	ForceNetUpdate();
}

void ABCLawOfficer::OnRep_Dead()
{
	if (!bDead)
	{
		return;
	}
	GetCapsuleComponent()->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	GetCharacterMovement()->StopMovementImmediately();
	GetCharacterMovement()->DisableMovement();
	if (GetMesh()->GetSkeletalMeshAsset() && GetMesh()->GetPhysicsAsset())
	{
		GetMesh()->SetCollisionProfileName(TEXT("Ragdoll"));
		GetMesh()->SetSimulatePhysics(true);
	}
	else
	{
		SetActorRotation(FRotator(90.0, GetActorRotation().Yaw, 0.0));
	}
}

void ABCLawOfficer::EnterCar(AActor* InCar, int32 Seat)
{
	IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(InCar);
	if (Vehicle && Vehicle->SeatLawPawn(this, Seat))
	{
		Car = InCar;
		SeatIndex = Seat;
		bSeated = true;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawOfficer, bSeated, this);
	}
}

void ABCLawOfficer::LeaveCar()
{
	if (IBCLawVehicleInterface* Vehicle = BCLaw::Find<IBCLawVehicleInterface>(Car.Get()))
	{
		if (SeatIndex == 0)
		{
			Vehicle->SetLawDriveInput(0.f, 0.f, 1.f, true);
		}
		Vehicle->UnseatLawPawn(this);
	}
	Car = nullptr;
	if (bSeated)
	{
		bSeated = false;
		MARK_PROPERTY_DIRTY_FROM_NAME(ABCLawOfficer, bSeated, this);
	}
}
