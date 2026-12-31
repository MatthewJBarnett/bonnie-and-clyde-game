#include "BCCombatWorldComponent.h"

#include "BCBallistics.h"
#include "BCCollision.h"
#include "BCCombatComponent.h"
#include "BCCombatFXSubsystem.h"
#include "BCCombatSubsystem.h"
#include "BCCombatTags.h"
#include "BCCombatVisuals.h"
#include "BCDestructible.h"
#include "BCEventSubsystem.h"
#include "BCThrownItem.h"
#include "Components/PrimitiveComponent.h"
#include "Engine/DamageEvents.h"
#include "Engine/OverlapResult.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/DamageType.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCAIInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"

namespace
{
	constexpr int32 GMaxFires = 48;
	constexpr int32 GMaxGas = 12;
	constexpr int32 GMaxBlasts = 24;
	constexpr int32 GMaxGenerations = 6;
}

void FBCHazardArray::PostReplicatedAdd(const TArrayView<int32>& AddedIndices, int32 FinalSize)
{
	if (!Owner)
	{
		return;
	}
	for (const int32 Index : AddedIndices)
	{
		if (Items.IsValidIndex(Index))
		{
			Owner->OnHazardArrived(Items[Index]);
		}
	}
}

UBCCombatWorldComponent::UBCCombatWorldComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = true;
	SetIsReplicatedByDefault(true);
}

UBCCombatWorldComponent* UBCCombatWorldComponent::Find(const UWorld* World)
{
	const AGameStateBase* State = World ? World->GetGameState() : nullptr;
	return State ? State->FindComponentByClass<UBCCombatWorldComponent>() : nullptr;
}

void UBCCombatWorldComponent::OnRegister()
{
	Super::OnRegister();
	Hazards.Owner = this;
}

void UBCCombatWorldComponent::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatWorldComponent, Hazards, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatWorldComponent, Wind, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatWorldComponent, Wetness, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(UBCCombatWorldComponent, bFriendlyFire, Params);
}

void UBCCombatWorldComponent::Raise(const UWorld* World, const FGameplayTag& Tag, AActor* Instigator, AActor* Target, const FVector& Location, FName Name, float Amount)
{
	if (UBCEventSubsystem* Events = World ? World->GetSubsystem<UBCEventSubsystem>() : nullptr)
	{
		FBCEvent Event;
		Event.Id = Tag;
		Event.Instigator = Instigator;
		Event.Target = Target;
		Event.Position = Location;
		Event.Name = Name;
		Event.Amount = Amount;
		Events->Broadcast(Event);
	}
}

void UBCCombatWorldComponent::OnHazardArrived(const FBCHazard& Hazard)
{
	UBCCombatFXSubsystem* FX = UBCCombatFXSubsystem::Get(this);
	const UBCCombatSubsystem* Combat = GetWorld() ? GetWorld()->GetSubsystem<UBCCombatSubsystem>() : nullptr;
	if (!FX || !Combat)
	{
		return;
	}
	if (Hazard.Kind != EBCHazardKind::Blast)
	{
		Raise(GetWorld(), BCTags::Event_CombatFX_Hazard, nullptr, nullptr, Hazard.Location, Hazard.Kind == EBCHazardKind::Fire ? FName(TEXT("fire")) : FName(TEXT("gas")), Hazard.Radius * 0.01f);
		return;
	}
	if (Combat->GetServerTime() - Hazard.Start < 1.5)
	{
		FX->Explosion(Hazard.Location, Hazard.Radius);
	}
	FX->Scorch(Hazard.Location, Hazard.Radius * 0.5f);
}

void UBCCombatWorldComponent::AddHazard(EBCHazardKind Kind, const FVector& Location, float Radius, float Seconds, AActor* Instigator, int32 Generation)
{
	const UBCCombatSubsystem* Combat = GetWorld()->GetSubsystem<UBCCombatSubsystem>();
	const int32 Limit = Kind == EBCHazardKind::Fire ? GMaxFires : Kind == EBCHazardKind::Gas ? GMaxGas : GMaxBlasts;
	int32 Count = 0;
	int32 Oldest = INDEX_NONE;
	for (int32 Index = 0; Index < Hazards.Items.Num(); ++Index)
	{
		if (Hazards.Items[Index].Kind == Kind)
		{
			++Count;
			if (Oldest == INDEX_NONE || Hazards.Items[Index].Start < Hazards.Items[Oldest].Start)
			{
				Oldest = Index;
			}
		}
	}
	if (Count >= Limit && Oldest != INDEX_NONE)
	{
		Hazards.Items.RemoveAtSwap(Oldest);
		Hazards.MarkArrayDirty();
	}
	FBCHazard& Hazard = Hazards.Items.AddDefaulted_GetRef();
	Hazard.Kind = Kind;
	Hazard.Location = Location;
	Hazard.Radius = Radius;
	Hazard.Start = Combat ? static_cast<float>(Combat->GetServerTime()) : 0.f;
	Hazard.Life = Seconds;
	Hazard.Instigator = Instigator;
	Hazard.Generation = Generation;
	Hazard.NextSpread = Hazard.Start + FMath::FRandRange(2.5f, 5.f);
	Hazards.MarkItemDirty(Hazard);
	MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatWorldComponent, Hazards, this);
	OnHazardArrived(Hazard);
	GetOwner()->ForceNetUpdate();
}

void UBCCombatWorldComponent::Explode(const FVector& Location, float Radius, float Damage, AActor* Instigator, FName Weapon)
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	FPendingBlast Blast;
	Blast.Location = Location;
	Blast.Radius = FMath::Clamp(Radius, 100.f, 4000.f);
	Blast.Damage = Damage;
	Blast.Time = GetWorld()->GetTimeSeconds();
	Blast.Instigator = Instigator;
	Blast.Weapon = Weapon.IsNone() ? FName(TEXT("explosion")) : Weapon;
	// Handled on the next tick, so that one blast setting off another can never recurse.
	Pending.Add(Blast);
}

void UBCCombatWorldComponent::Detonate(const FPendingBlast& Blast)
{
	UWorld* World = GetWorld();
	UBCCombatSubsystem* Combat = World->GetSubsystem<UBCCombatSubsystem>();
	AActor* Instigator = Blast.Instigator.Get();
	AddHazard(EBCHazardKind::Blast, Blast.Location, Blast.Radius, 600.f, Instigator, 0);
	Raise(World, BCTags::Event_Combat_Explosion, Instigator, nullptr, Blast.Location, Blast.Weapon, Blast.Radius * 0.01f);
	if (IBCAIService* People = IBCAIService::Get(this))
	{
		TArray<APawn*> Made;
		People->PromoteCrowdInRadius(Blast.Location, Blast.Radius, 12, Made);
		for (APawn* Pawn : Made)
		{
			if (Combat)
			{
				Combat->Equip(Cast<ACharacter>(Pawn));
			}
		}
	}

	TSet<AActor*> Seen;
	const auto Hurt = [&](AActor* Target, const FVector& At, float Extra)
	{
		if (!IsValid(Target) || Seen.Contains(Target))
		{
			return;
		}
		Seen.Add(Target);
		const FVector Offset = At - Blast.Location;
		const float Distance = FMath::Max(0.f, static_cast<float>(Offset.Size()) - Extra);
		if (Distance >= Blast.Radius)
		{
			return;
		}
		float Amount = Blast.Damage * FMath::Pow(1.f - Distance / Blast.Radius, 1.25f);
		FCollisionQueryParams Params(FName(TEXT("BCBlast")), false);
		Params.AddIgnoredActor(Target);
		FHitResult Blocked;
		if (World->LineTraceSingleByChannel(Blocked, Blast.Location + FVector(0.f, 0.f, 25.f), At, ECC_Visibility, Params) && !Cast<ABCDestructible>(Blocked.GetActor()))
		{
			Amount *= 0.22f;
		}
		if (Amount < 1.f)
		{
			return;
		}
		FBCDamageInfo Info;
		Info.Amount = Amount;
		Info.Kind = EBCDamageKind::Explosion;
		Info.Weapon = Blast.Weapon;
		Info.Location = At;
		Info.Direction = Offset.GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		Info.Normal = -Info.Direction;
		Info.Distance = Distance;
		Info.Instigator = Instigator;
		DealDamage(Target, Info);
	};

	if (Combat)
	{
		TArray<UBCCombatComponent*> People;
		Combat->GatherPeople(Blast.Location, Blast.Radius + 60.f, People);
		for (const UBCCombatComponent* Person : People)
		{
			Hurt(Person->GetOwner(), Combat->GetChest(Person, -1.0), 30.f);
		}
	}
	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
	Objects.AddObjectTypesToQuery(BCCollision::Projectile);
	Objects.AddObjectTypesToQuery(ECC_Vehicle);
	Objects.AddObjectTypesToQuery(ECC_Destructible);
	Objects.AddObjectTypesToQuery(ECC_Pawn);
	World->OverlapMultiByObjectType(Overlaps, Blast.Location, FQuat::Identity, Objects, FCollisionShape::MakeSphere(Blast.Radius), FCollisionQueryParams(FName(TEXT("BCBlastArea")), false));
	for (const FOverlapResult& Overlap : Overlaps)
	{
		AActor* Target = Overlap.GetActor();
		UPrimitiveComponent* Component = Overlap.GetComponent();
		if (!Target || !Component)
		{
			continue;
		}
		if (ABCThrownItem* Other = Cast<ABCThrownItem>(Target))
		{
			Other->SetOff(Instigator, 0.07f + static_cast<float>((Other->GetActorLocation() - Blast.Location).Size()) * 0.00035f);
			continue;
		}
		if (Component->IsSimulatingPhysics())
		{
			Component->AddRadialImpulse(Blast.Location, Blast.Radius, 900.f, RIF_Linear, true);
		}
		ABCDestructible::BreakInstances(Component, Blast.Location, Blast.Radius * 0.7f, Instigator);
		if (!Target->IsA<ACharacter>())
		{
			FVector Origin;
			FVector Extent;
			Target->GetActorBounds(true, Origin, Extent);
			const FVector Nearest = FBox(Origin - Extent, Origin + Extent).GetClosestPointTo(Blast.Location);
			Hurt(Target, Nearest, 0.f);
		}
	}

	if (Blast.Radius > 400.f)
	{
		StartFire(Blast.Location, Blast.Radius * 0.2f, FMath::FRandRange(5.f, 9.f), Instigator);
	}
}

void UBCCombatWorldComponent::StartFire(const FVector& Location, float Radius, float Seconds, AActor* Instigator)
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	FHitResult Ground;
	FVector At = Location;
	if (GetWorld()->LineTraceSingleByChannel(Ground, Location + FVector(0.f, 0.f, 50.f), Location - FVector(0.f, 0.f, 500.f), ECC_Visibility, FCollisionQueryParams(FName(TEXT("BCFire")), true)))
	{
		if (FBCBallistics::Classify(Ground) == EBCSurface::Water)
		{
			return;
		}
		At = Ground.ImpactPoint;
	}
	AddHazard(EBCHazardKind::Fire, At, FMath::Clamp(Radius, 40.f, 700.f), Seconds * FMath::Lerp(1.f, 0.4f, Wetness), Instigator, 0);
	Raise(GetWorld(), BCTags::Event_Combat_Fire, Instigator, nullptr, At, FName(TEXT("fire")), Radius * 0.01f);
}

void UBCCombatWorldComponent::ReleaseGas(const FVector& Location, float Radius, float Seconds, AActor* Instigator)
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	AddHazard(EBCHazardKind::Gas, Location, FMath::Clamp(Radius, 100.f, 1500.f), Seconds, Instigator, 0);
	Raise(GetWorld(), BCTags::Event_Combat_Gas, Instigator, nullptr, Location, FName(TEXT("tear_gas")), Radius * 0.01f);
}

void UBCCombatWorldComponent::PutOutFires(const FVector& Location, float Radius)
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	const int32 Removed = Hazards.Items.RemoveAll([&](const FBCHazard& Hazard)
	{
		return Hazard.Kind == EBCHazardKind::Fire && FVector::DistSquared(Hazard.Location, Location) < FMath::Square(Radius + Hazard.Radius);
	});
	if (Removed > 0)
	{
		Hazards.MarkArrayDirty();
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatWorldComponent, Hazards, this);
	}
}

AActor* UBCCombatWorldComponent::BreakWall(const FTransform& Where, const FVector& HalfExtent, const FVector& Push)
{
	if (!GetOwner()->HasAuthority())
	{
		return nullptr;
	}
	const UBCCombatFXSubsystem* FX = UBCCombatFXSubsystem::Get(this);
	const UBCCombatVisuals* Visuals = FX ? FX->GetVisuals() : nullptr;
	const TObjectPtr<UMaterialInterface>* Stone = Visuals ? Visuals->BreakMaterials.Find(FName(TEXT("stone"))) : nullptr;
	ABCDestructible* Wall = ABCDestructible::Make(GetWorld(), EBCBreakKind::Wall, Where, HalfExtent, nullptr, Stone ? Stone->Get() : nullptr);
	if (Wall)
	{
		Wall->Smash(Where.GetLocation(), static_cast<float>(FMath::Min(HalfExtent.Y, HalfExtent.Z) * 0.85), Push, nullptr);
	}
	return Wall;
}

AActor* UBCCombatWorldComponent::PlantDynamite(const FVector& Location, const FRotator& Rotation, float Fuse, AActor* Instigator)
{
	if (!GetOwner()->HasAuthority())
	{
		return nullptr;
	}
	const int32 Weapon = FBCWeapons::Find(FName(TEXT("dynamite")));
	return ABCThrownItem::Throw(GetWorld(), static_cast<uint8>(Weapon), Location, Rotation, FVector::ZeroVector, FMath::Max(0.1f, Fuse), Instigator, 0);
}

float UBCCombatWorldComponent::DealDamage(AActor* Target, const FBCDamageInfo& Info)
{
	if (!GetOwner()->HasAuthority() || !IsValid(Target) || Info.Amount <= 0.f)
	{
		return 0.f;
	}
	if (UBCCombatComponent* Person = Target->FindComponentByClass<UBCCombatComponent>())
	{
		return Person->ReceiveDamage(Info);
	}
	if (IBCDamageableInterface* Direct = Cast<IBCDamageableInterface>(Target))
	{
		return Direct->ReceiveCombatDamage(Info);
	}
	if (IBCDamageableInterface* Part = Cast<IBCDamageableInterface>(Target->FindComponentByInterface(UBCDamageableInterface::StaticClass())))
	{
		return Part->ReceiveCombatDamage(Info);
	}
	AController* Controller = Info.Instigator ? Info.Instigator->GetInstigatorController() : nullptr;
	if (Info.Kind == EBCDamageKind::Explosion)
	{
		FRadialDamageEvent Event;
		Event.DamageTypeClass = UDamageType::StaticClass();
		Event.Origin = Info.Location - Info.Direction * Info.Distance;
		Event.Params = FRadialDamageParams(Info.Amount, Info.Amount, 1.f, 100.f, 1.f);
		FHitResult Hit;
		Hit.ImpactPoint = Info.Location;
		Hit.Location = Info.Location;
		Event.ComponentHits.Add(Hit);
		return Target->TakeDamage(Info.Amount, Event, Controller, Info.Instigator);
	}
	FPointDamageEvent Event;
	Event.DamageTypeClass = UDamageType::StaticClass();
	Event.Damage = Info.Amount;
	Event.ShotDirection = Info.Direction;
	Event.HitInfo.ImpactPoint = Info.Location;
	Event.HitInfo.Location = Info.Location;
	Event.HitInfo.ImpactNormal = Info.Normal;
	Event.HitInfo.BoneName = Info.Bone;
	Event.HitInfo.Component = Cast<UPrimitiveComponent>(Info.Component);
	return Target->TakeDamage(Info.Amount, Event, Controller, Info.Instigator);
}

void UBCCombatWorldComponent::SetWeather(float InWetness, const FVector& InWind)
{
	if (!GetOwner()->HasAuthority())
	{
		return;
	}
	const float NewWetness = FMath::Clamp(InWetness, 0.f, 1.f);
	if (!FMath::IsNearlyEqual(NewWetness, Wetness, 0.02f))
	{
		Wetness = NewWetness;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatWorldComponent, Wetness, this);
	}
	if (FVector::DistSquared(Wind, InWind) > 400.0)
	{
		Wind = InWind;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatWorldComponent, Wind, this);
	}
}

void UBCCombatWorldComponent::SetFriendlyFire(bool bEnabled)
{
	if (GetOwner()->HasAuthority())
	{
		bFriendlyFire = bEnabled;
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatWorldComponent, bFriendlyFire, this);
	}
}

FString UBCCombatWorldComponent::WriteSave() const
{
	return bFriendlyFire ? TEXT("friendlyfire=1") : TEXT("friendlyfire=0");
}

void UBCCombatWorldComponent::ReadSave(const FString& Text, int32 Version)
{
	// Games from before the switch have no section and keep the default.
	SetFriendlyFire(Text != TEXT("friendlyfire=0"));
}

float UBCCombatWorldComponent::GetGasRadius(const FBCHazard& Gas, double Time) const
{
	return Gas.Radius * FMath::Clamp(0.35f + static_cast<float>(Time - Gas.Start) * 0.25f, 0.f, 1.f);
}

bool UBCCombatWorldComponent::IsBurning(const FVector& Location) const
{
	for (const FBCHazard& Hazard : Hazards.Items)
	{
		if (Hazard.Kind == EBCHazardKind::Fire && FMath::Abs(Hazard.Location.Z - Location.Z) < 220.0 && FVector::DistSquaredXY(Hazard.Location, Location) < FMath::Square(Hazard.Radius))
		{
			return true;
		}
	}
	return false;
}

bool UBCCombatWorldComponent::IsGassed(const FVector& Location) const
{
	const UBCCombatSubsystem* Combat = GetWorld() ? GetWorld()->GetSubsystem<UBCCombatSubsystem>() : nullptr;
	const double Time = Combat ? Combat->GetServerTime() : 0.0;
	for (const FBCHazard& Hazard : Hazards.Items)
	{
		if (Hazard.Kind == EBCHazardKind::Gas && FVector::DistSquared(Hazard.Location, Location) < FMath::Square(GetGasRadius(Hazard, Time)))
		{
			return true;
		}
	}
	return false;
}

void UBCCombatWorldComponent::TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	const UBCCombatSubsystem* Combat = GetWorld()->GetSubsystem<UBCCombatSubsystem>();
	const double Time = Combat ? Combat->GetServerTime() : 0.0;
	if (GetOwner()->HasAuthority())
	{
		if (Pending.Num() > 0)
		{
			const TArray<FPendingBlast> Now = MoveTemp(Pending);
			Pending.Reset();
			for (const FPendingBlast& Blast : Now)
			{
				Detonate(Blast);
			}
		}
		if (Time >= NextStep)
		{
			NextStep = Time + 0.5;
			ServerStep(Time);
		}
	}
	Draw(DeltaTime, Time);
}

void UBCCombatWorldComponent::ServerStep(double Time)
{
	const int32 Removed = Hazards.Items.RemoveAll([Time](const FBCHazard& Hazard) { return Time - Hazard.Start > Hazard.Life; });
	if (Removed > 0)
	{
		Hazards.MarkArrayDirty();
		MARK_PROPERTY_DIRTY_FROM_NAME(UBCCombatWorldComponent, Hazards, this);
	}
	UBCCombatSubsystem* Combat = GetWorld()->GetSubsystem<UBCCombatSubsystem>();
	if (!Combat)
	{
		return;
	}
	// The number is fixed first: fires born in this step wait for the next one.
	const int32 Count = Hazards.Items.Num();
	for (int32 Index = 0; Index < Count && Index < Hazards.Items.Num(); ++Index)
	{
		const FBCHazard Hazard = Hazards.Items[Index];
		if (Hazard.Kind == EBCHazardKind::Blast)
		{
			continue;
		}
		const bool bGas = Hazard.Kind == EBCHazardKind::Gas;
		const float Radius = bGas ? GetGasRadius(Hazard, Time) : Hazard.Radius;
		TArray<UBCCombatComponent*> People;
		Combat->GatherPeople(Hazard.Location, Radius + 120.f, People);
		for (UBCCombatComponent* Person : People)
		{
			const FVector Feet = Person->GetFeet();
			if (bGas)
			{
				if (FVector::DistSquared(Combat->GetChest(Person, -1.0), Hazard.Location) < FMath::Square(Radius + 40.f))
				{
					Person->Gas(Hazard.Instigator.Get());
				}
			}
			else if (FMath::Abs(Feet.Z - Hazard.Location.Z) < 170.0 && FVector::DistSquaredXY(Feet, Hazard.Location) < FMath::Square(Radius + 25.f))
			{
				Person->Ignite(Hazard.Instigator.Get(), 2.f);
			}
		}
		if (bGas)
		{
			continue;
		}
		TArray<FOverlapResult> Overlaps;
		FCollisionObjectQueryParams Objects;
		Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
		Objects.AddObjectTypesToQuery(ECC_PhysicsBody);
		Objects.AddObjectTypesToQuery(BCCollision::Projectile);
		Objects.AddObjectTypesToQuery(ECC_Vehicle);
		GetWorld()->OverlapMultiByObjectType(Overlaps, Hazard.Location, FQuat::Identity, Objects, FCollisionShape::MakeSphere(Radius), FCollisionQueryParams(FName(TEXT("BCFireArea")), false));
		TSet<AActor*> Seen;
		for (const FOverlapResult& Overlap : Overlaps)
		{
			AActor* Target = Overlap.GetActor();
			if (!Target || Seen.Contains(Target) || Target->IsA<ACharacter>())
			{
				continue;
			}
			Seen.Add(Target);
			if (ABCThrownItem* Item = Cast<ABCThrownItem>(Target))
			{
				Item->SetOff(Hazard.Instigator.Get(), 0.4f);
				continue;
			}
			FBCDamageInfo Info;
			Info.Amount = 5.f;
			Info.Kind = EBCDamageKind::Fire;
			Info.Weapon = FName(TEXT("fire"));
			Info.Location = Hazard.Location;
			Info.Direction = FVector::UpVector;
			Info.Instigator = Hazard.Instigator.Get();
			DealDamage(Target, Info);
		}
		if (Time >= Hazard.NextSpread)
		{
			Spread(Index, Time);
		}
	}
}

void UBCCombatWorldComponent::Spread(int32 Index, double Time)
{
	FBCHazard& Fire = Hazards.Items[Index];
	Fire.NextSpread = static_cast<float>(Time) + FMath::FRandRange(3.f, 6.5f);
	if (Fire.Generation >= GMaxGenerations || Wetness > 0.65f)
	{
		return;
	}
	const FVector From = Fire.Location;
	const float Radius = Fire.Radius;
	const int32 Generation = Fire.Generation;
	const float Remaining = Fire.Life - static_cast<float>(Time - Fire.Start);
	AActor* Instigator = Fire.Instigator.Get();
	const float WindSpeed = static_cast<float>(FVector(Wind).Size2D());

	for (int32 Try = 0; Try < 3; ++Try)
	{
		const FVector2D Out = FVector2D(FMath::VRand()).GetSafeNormal();
		const float Along = WindSpeed > 1.f ? static_cast<float>((Out.X * Wind.X + Out.Y * Wind.Y) / WindSpeed) : 0.f;
		// Downwind it reaches further and catches more often.
		const float Chance = (0.32f + 0.4f * Along * FMath::Clamp(WindSpeed / 900.f, 0.f, 1.f)) * (1.f - Wetness);
		if (FMath::FRand() > Chance)
		{
			continue;
		}
		const FVector Aim = From + FVector(Out.X, Out.Y, 0.0) * (Radius * FMath::FRandRange(1.1f, 1.7f) + 30.f);
		FHitResult Hit;
		FCollisionQueryParams Params(FName(TEXT("BCSpread")), true);
		Params.bReturnPhysicalMaterial = true;
		Params.bReturnFaceIndex = true;
		const FVector Low = From + FVector(0.f, 0.f, 60.f);
		// A wooden wall in the way burns; otherwise look at the ground beyond.
		bool bFound = GetWorld()->LineTraceSingleByChannel(Hit, Low, FVector(Aim.X, Aim.Y, Low.Z), BCCollision::Weapon, Params);
		if (!bFound)
		{
			bFound = GetWorld()->LineTraceSingleByChannel(Hit, Aim + FVector(0.f, 0.f, 160.f), Aim - FVector(0.f, 0.f, 160.f), ECC_Visibility, Params);
		}
		if (!bFound)
		{
			continue;
		}
		const EBCSurface Surface = FBCBallistics::Classify(Hit);
		if (!FBCBallistics::IsFlammable(Surface) || IsBurning(Hit.ImpactPoint))
		{
			continue;
		}
		const float Fuel = Surface == EBCSurface::Hay ? 26.f : Surface == EBCSurface::Wood ? 34.f : 12.f;
		AddHazard(EBCHazardKind::Fire, Hit.ImpactPoint, FMath::Clamp(Radius * FMath::FRandRange(0.8f, 1.15f), 60.f, 320.f), FMath::Max(Remaining, Fuel * FMath::FRandRange(0.7f, 1.2f)), Instigator, Generation + 1);
		return;
	}
}

void UBCCombatWorldComponent::Draw(float DeltaTime, double Time)
{
	if (GetNetMode() == NM_DedicatedServer)
	{
		// Nobody looks at this screen: the first controller belongs to a player far away.
		return;
	}
	UBCCombatFXSubsystem* FX = UBCCombatFXSubsystem::Get(this);
	const APlayerController* Viewer = GetWorld()->GetFirstPlayerController();
	if (!FX || !Viewer)
	{
		return;
	}
	FX->SetWind(Wind);
	FVector Eye;
	FRotator Rotation;
	Viewer->GetPlayerViewPoint(Eye, Rotation);
	for (const FBCHazard& Hazard : Hazards.Items)
	{
		if (Hazard.Kind == EBCHazardKind::Blast)
		{
			continue;
		}
		const float Age = static_cast<float>(Time - Hazard.Start);
		const float Strength = FMath::Clamp(FMath::Min(Age * 2.f + 0.2f, (Hazard.Life - Age) * 0.4f), 0.f, 1.f);
		if (Strength <= 0.f || FVector::DistSquared(Eye, Hazard.Location) > FMath::Square(20000.0))
		{
			continue;
		}
		float& Debt = DrawDebt.FindOrAdd(Hazard.ReplicationID);
		if (Hazard.Kind == EBCHazardKind::Fire)
		{
			const float Size = FMath::Clamp(Hazard.Radius * 0.55f, 40.f, 150.f);
			Debt = FMath::Min(Debt + DeltaTime * FMath::Clamp(Hazard.Radius * 0.22f, 14.f, 60.f) * (0.35f + 0.65f * Strength), 12.f);
			while (Debt >= 1.f)
			{
				Debt -= 1.f;
				const float Angle = FMath::FRandRange(0.f, UE_TWO_PI);
				const float Out = FMath::Sqrt(FMath::FRand()) * Hazard.Radius;
				FX->Flames(FVector(Hazard.Location) + FVector(FMath::Cos(Angle) * Out, FMath::Sin(Angle) * Out, 5.f), Size * FMath::FRandRange(0.6f, 1.2f) * (0.5f + 0.5f * Strength), Strength);
			}
			FX->FireLight(static_cast<int32>(GetTypeHash(FIntVector(FVector(Hazard.Location)))), Hazard.Location, Hazard.Radius, Strength);
		}
		else
		{
			Debt = FMath::Min(Debt + DeltaTime * 14.f * Strength, 6.f);
			while (Debt >= 1.f)
			{
				Debt -= 1.f;
				FX->GasPuff(Hazard.Location, GetGasRadius(Hazard, Time));
			}
		}
	}
	if (DrawDebt.Num() > 256)
	{
		DrawDebt.Reset();
	}
}
