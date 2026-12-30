#include "BCThrownItem.h"

#include "BCCollision.h"
#include "BCCombatComponent.h"
#include "BCCombatFXSubsystem.h"
#include "BCCombatSubsystem.h"
#include "BCCombatVisuals.h"
#include "BCCombatWorldComponent.h"
#include "BCWeaponTypes.h"
#include "Components/SphereComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/ProjectileMovementComponent.h"
#include "Net/UnrealNetwork.h"

ABCThrownItem::ABCThrownItem()
{
	PrimaryActorTick.bCanEverTick = true;
	bReplicates = true;
	SetReplicatingMovement(true);
	SetNetUpdateFrequency(30.f);
	SetMinNetUpdateFrequency(5.f);
	SetNetCullDistanceSquared(FMath::Square(20000.f));

	Body = CreateDefaultSubobject<USphereComponent>(TEXT("Body"));
	Body->InitSphereRadius(5.f);
	Body->SetCollisionProfileName(FName(BCCollision::ProjectileProfile));
	Body->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	// A bullet can set off dynamite.
	Body->SetCollisionResponseToChannel(BCCollision::Weapon, ECR_Block);
	SetRootComponent(Body);

	Model = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Model"));
	Model->SetupAttachment(Body);
	Model->SetCollisionEnabled(ECollisionEnabled::NoCollision);

	Flight = CreateDefaultSubobject<UProjectileMovementComponent>(TEXT("Flight"));
	Flight->SetUpdatedComponent(Body);
	Flight->bShouldBounce = true;
	Flight->Friction = 0.45f;
	Flight->BounceVelocityStopSimulatingThreshold = 45.f;
	Flight->ProjectileGravityScale = 1.f;
	Flight->InitialSpeed = 0.f;
	Flight->bInitialVelocityInLocalSpace = false;
	Flight->MaxSpeed = 3200.f;
}

ABCThrownItem* ABCThrownItem::Throw(UWorld* World, uint8 InWeapon, const FVector& Location, const FRotator& Rotation, const FVector& Velocity, float Fuse, AActor* InThrower, uint16 InThrowId)
{
	if (!World || World->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	const FTransform At(Rotation, Location);
	ABCThrownItem* Made = World->SpawnActorDeferred<ABCThrownItem>(StaticClass(), At, InThrower, Cast<APawn>(InThrower), ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Made)
	{
		return nullptr;
	}
	const UBCCombatSubsystem* Combat = World->GetSubsystem<UBCCombatSubsystem>();
	Made->Weapon = InWeapon;
	Made->ThrowId = InThrowId;
	Made->Thrower = InThrower;
	Made->StartVelocity = Velocity;
	Made->FuseEnd = (Combat ? static_cast<float>(Combat->GetServerTime()) : 0.f) + Fuse;
	Made->bResting = Velocity.IsNearlyZero();
	Made->FinishSpawning(At);
	return Made;
}

ABCThrownItem* ABCThrownItem::MakeGhost(UWorld* World, uint8 InWeapon, const FVector& Location, const FVector& Velocity, AActor* InThrower)
{
	if (!World)
	{
		return nullptr;
	}
	const FTransform At(Velocity.Rotation(), Location);
	ABCThrownItem* Made = World->SpawnActorDeferred<ABCThrownItem>(StaticClass(), At, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Made)
	{
		return nullptr;
	}
	Made->SetReplicates(false);
	Made->bGhost = true;
	Made->Weapon = InWeapon;
	Made->Thrower = InThrower;
	Made->StartVelocity = Velocity;
	Made->FinishSpawning(At);
	// The real one arrives within a round trip; if the server refused the throw, this one just disappears.
	Made->SetLifeSpan(1.f);
	return Made;
}

void ABCThrownItem::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	DOREPLIFETIME(ABCThrownItem, Weapon);
	DOREPLIFETIME(ABCThrownItem, ThrowId);
	DOREPLIFETIME(ABCThrownItem, Thrower);
	DOREPLIFETIME(ABCThrownItem, FuseEnd);
	DOREPLIFETIME(ABCThrownItem, bResting);
}

void ABCThrownItem::BeginPlay()
{
	Super::BeginPlay();
	const FBCWeaponDef& Def = FBCWeapons::Get(Weapon);
	Flight->Bounciness = Def.Bounce;
	Flight->OnProjectileBounce.AddDynamic(this, &ABCThrownItem::OnBounce);
	Flight->OnProjectileStop.AddDynamic(this, &ABCThrownItem::OnStop);
	Spin = FMath::VRand() * FMath::FRandRange(300.f, 700.f);
	ShowModel();
	IgnoreThrower();
	if (HasAuthority() || bGhost)
	{
		Flight->Velocity = StartVelocity;
		Flight->UpdateComponentVelocity();
	}
	if (bResting)
	{
		OnRep_Resting();
	}
	if (!HasAuthority() && Thrower)
	{
		if (UBCCombatComponent* Combat = Thrower->FindComponentByClass<UBCCombatComponent>())
		{
			Ghost = Combat->TakeGhost(ThrowId);
		}
		if (ABCThrownItem* Copy = Ghost.Get())
		{
			// The throw was accepted: the copy flies on, longer than any fuse burns.
			Copy->SetLifeSpan(30.f);
			bShadowed = true;
			Model->SetVisibility(false, true);
		}
	}
}

void ABCThrownItem::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (EndPlayReason == EEndPlayReason::Destroyed && Ghost.IsValid())
	{
		Ghost->Destroy();
	}
	Super::EndPlay(EndPlayReason);
}

void ABCThrownItem::Reveal()
{
	if (ABCThrownItem* Copy = Ghost.Get())
	{
		const FVector Apart = Copy->GetActorLocation() - GetActorLocation();
		// Further away than this it bounced differently, and sliding would look odd.
		ModelLag = Apart.SizeSquared() < FMath::Square(300.0) ? Apart : FVector::ZeroVector;
		Copy->Destroy();
	}
	Ghost = nullptr;
	bShadowed = false;
	Model->SetVisibility(!bBurst, true);
}

void ABCThrownItem::ShowModel()
{
	const UBCCombatFXSubsystem* FX = UBCCombatFXSubsystem::Get(this);
	const UBCCombatVisuals* Visuals = FX ? FX->GetVisuals() : nullptr;
	const TObjectPtr<UStaticMesh>* Found = Visuals ? Visuals->WeaponMeshes.Find(FBCWeapons::Get(Weapon).Id) : nullptr;
	if (Found && *Found)
	{
		Model->SetStaticMesh(*Found);
		Pieces.Show(Model, Visuals, FBCWeapons::Get(Weapon).Id);
		Model->SetVisibility(!bShadowed && !bBurst, true);
	}
}

void ABCThrownItem::OnRep_Weapon()
{
	Flight->Bounciness = FBCWeapons::Get(Weapon).Bounce;
	ShowModel();
}

void ABCThrownItem::IgnoreThrower()
{
	if (!Thrower)
	{
		return;
	}
	Body->IgnoreActorWhenMoving(Thrower, true);
	if (AActor* Car = Thrower->GetAttachParentActor())
	{
		Body->IgnoreActorWhenMoving(Car, true);
	}
}

void ABCThrownItem::PostNetReceiveVelocity(const FVector& NewVelocity)
{
	Super::PostNetReceiveVelocity(NewVelocity);
	if (Flight && !bResting)
	{
		Flight->Velocity = NewVelocity;
	}
}

void ABCThrownItem::OnBounce(const FHitResult& Hit, const FVector& OldVelocity)
{
	if (FBCWeapons::Get(Weapon).bImpact)
	{
		Burst(Hit.ImpactNormal);
		return;
	}
	Spin *= 0.5f;
}

void ABCThrownItem::OnStop(const FHitResult& Hit)
{
	if (FBCWeapons::Get(Weapon).bImpact)
	{
		Burst(Hit.ImpactNormal);
		return;
	}
	if (HasAuthority() && !bGhost)
	{
		bResting = true;
		ForceNetUpdate();
	}
	Spin = FVector::ZeroVector;
	OnRep_Resting();
}

void ABCThrownItem::OnRep_Resting()
{
	if (bResting)
	{
		Flight->StopMovementImmediately();
		Flight->Deactivate();
		// Nobody trips over it.
		Body->SetCollisionResponseToChannel(ECC_Pawn, ECR_Ignore);
		Spin = FVector::ZeroVector;
	}
}

void ABCThrownItem::SetOff(AActor* By, float Delay)
{
	const UBCCombatSubsystem* Combat = GetWorld()->GetSubsystem<UBCCombatSubsystem>();
	if (!HasAuthority() || bGhost || !Combat)
	{
		return;
	}
	const float End = static_cast<float>(Combat->GetServerTime()) + Delay;
	if (End < FuseEnd)
	{
		FuseEnd = End;
		if (By)
		{
			Thrower = By;
		}
	}
}

void ABCThrownItem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	if (!Spin.IsNearlyZero())
	{
		Model->AddLocalRotation(FRotator(Spin.X, Spin.Y, Spin.Z) * DeltaTime);
	}
	if (bShadowed && (bResting || !Ghost.IsValid()))
	{
		Reveal();
	}
	if (!ModelLag.IsZero())
	{
		ModelLag *= FMath::Exp(-12.0 * DeltaTime);
		if (ModelLag.SizeSquared() < 0.25)
		{
			ModelLag = FVector::ZeroVector;
		}
		Model->SetRelativeLocation(GetActorTransform().InverseTransformVectorNoScale(ModelLag));
	}
	UBCCombatFXSubsystem* FX = bShadowed || bBurst ? nullptr : UBCCombatFXSubsystem::Get(this);
	const FBCWeaponDef& Def = FBCWeapons::Get(Weapon);
	if (FX && Def.Ammo == EBCAmmo::None && Def.IsThrown())
	{
		FuseDebt += DeltaTime * 55.f;
		const FVector Tip = Model->GetComponentTransform().TransformPosition(FVector(0.f, 0.f, 18.f));
		while (FuseDebt >= 1.f)
		{
			FuseDebt -= 1.f;
			if (Def.bImpact)
			{
				FX->Flames(Tip, 9.f, 0.8f);
			}
			else if (Def.Damage > 0.f)
			{
				FX->Fuse(Tip);
			}
		}
	}
	if (HasAuthority() && !bGhost)
	{
		const UBCCombatSubsystem* Combat = GetWorld()->GetSubsystem<UBCCombatSubsystem>();
		if (Combat && Combat->GetServerTime() >= FuseEnd)
		{
			Burst(FVector::UpVector);
		}
	}
}

void ABCThrownItem::Burst(const FVector& Normal)
{
	if (bBurst)
	{
		return;
	}
	if (!HasAuthority() || bGhost)
	{
		// The server decides what happens; here it only stops being seen.
		bBurst = true;
		Model->SetVisibility(false, true);
		Flight->StopMovementImmediately();
		return;
	}
	bBurst = true;
	const FBCWeaponDef& Def = FBCWeapons::Get(Weapon);
	const FVector At = GetActorLocation() + Normal * 8.f;
	if (UBCCombatWorldComponent* World = UBCCombatWorldComponent::Find(GetWorld()))
	{
		if (Def.bImpact)
		{
			World->StartFire(At, Def.Radius, Def.BurnTime, Thrower);
			UBCCombatComponent* Struck = nullptr;
			if (UBCCombatSubsystem* Combat = GetWorld()->GetSubsystem<UBCCombatSubsystem>())
			{
				TArray<UBCCombatComponent*> Near;
				Combat->GatherPeople(At, 110.f, Near);
				Struck = Near.Num() > 0 ? Near[0] : nullptr;
			}
			if (Struck)
			{
				Struck->Ignite(Thrower, 5.f);
			}
		}
		else if (Def.Damage > 0.f)
		{
			World->Explode(At, Def.Radius, Def.Damage, Thrower, Def.Id);
		}
		else
		{
			World->ReleaseGas(At, Def.Radius, Def.BurnTime, Thrower);
		}
	}
	Destroy();
}
