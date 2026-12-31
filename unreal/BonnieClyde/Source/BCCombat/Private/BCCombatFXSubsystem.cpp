#include "BCCombatFXSubsystem.h"

#include "BCCombatTags.h"
#include "BCCombatVisuals.h"
#include "BCEventSubsystem.h"
#include "BCGrowth.h"
#include "BCPreparing.h"
#include "BCReady.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/DecalComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCUIInterface.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/MaterialInterface.h"
#include "NiagaraComponent.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"

namespace
{
	struct FBCPoolSpec
	{
		const TCHAR* Material;
		const TCHAR* Shape;
		int32 Limit;
		bool bLit;
	};

	const TCHAR* const GPlane = TEXT("/Engine/BasicShapes/Plane.Plane");
	const TCHAR* const GCube = TEXT("/Engine/BasicShapes/Cube.Cube");
	const TCHAR* const GCylinder = TEXT("/Engine/BasicShapes/Cylinder.Cylinder");
	const TCHAR* const GSphere = TEXT("/Engine/BasicShapes/Sphere.Sphere");

	// Same order as EBCParticle.
	const FBCPoolSpec GPools[] = {
		{ TEXT("smoke"), GPlane, 500, false }, { TEXT("dust"), GPlane, 400, false }, { TEXT("flame"), GPlane, 700, false },
		{ TEXT("spark"), GPlane, 500, false }, { TEXT("tracer"), GPlane, 64, false }, { TEXT("flash"), GPlane, 48, false },
		{ TEXT("gas"), GPlane, 420, false }, { TEXT("blood"), GPlane, 160, false }, { TEXT("chip"), GCube, 500, true },
		{ TEXT("glass"), GCube, 300, true }, { TEXT("casing"), GCylinder, 120, true }, { TEXT("casing"), GCylinder, 80, true },
		{ TEXT("casing"), GCylinder, 40, true }, { TEXT("arc"), GSphere, 48, false }
	};
	static_assert(UE_ARRAY_COUNT(GPools) == static_cast<int32>(EBCParticle::Count), "One row per particle kind");

	constexpr int32 GFloats = 7;
	constexpr int32 GMaxDecals = 260;

	bool BCIsMesh(EBCParticle Kind)
	{
		return Kind == EBCParticle::Chip || Kind == EBCParticle::Glass || Kind == EBCParticle::CasingPistol || Kind == EBCParticle::CasingRifle || Kind == EBCParticle::CasingShotgun || Kind == EBCParticle::Arc;
	}

	FLinearColor BCDustColor(EBCSurface Surface)
	{
		switch (Surface)
		{
		case EBCSurface::Dirt: return FLinearColor(0.20f, 0.12f, 0.07f);
		case EBCSurface::Sand: return FLinearColor(0.45f, 0.33f, 0.20f);
		case EBCSurface::Grass: return FLinearColor(0.14f, 0.11f, 0.06f);
		case EBCSurface::Asphalt: return FLinearColor(0.12f, 0.12f, 0.12f);
		case EBCSurface::Brick: return FLinearColor(0.36f, 0.13f, 0.08f);
		case EBCSurface::Wood: return FLinearColor(0.32f, 0.22f, 0.12f);
		case EBCSurface::Hay: return FLinearColor(0.48f, 0.36f, 0.14f);
		case EBCSurface::Foliage: return FLinearColor(0.10f, 0.16f, 0.05f);
		case EBCSurface::Metal: return FLinearColor(0.20f, 0.20f, 0.20f);
		case EBCSurface::Water: return FLinearColor(0.75f, 0.80f, 0.82f);
		default: return FLinearColor(0.50f, 0.47f, 0.42f);
		}
	}
}

UBCCombatFXSubsystem* UBCCombatFXSubsystem::Get(const UObject* WorldContext)
{
	const UWorld* World = WorldContext ? WorldContext->GetWorld() : nullptr;
	// A dedicated server started from the editor shares its process with the clients, so the subsystem exists there too.
	return World && World->GetNetMode() != NM_DedicatedServer ? World->GetSubsystem<UBCCombatFXSubsystem>() : nullptr;
}

bool UBCCombatFXSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return !IsRunningDedicatedServer() && Super::ShouldCreateSubsystem(Outer);
}

bool UBCCombatFXSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBCCombatFXSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Random.Initialize(static_cast<int32>(FPlatformTime::Cycles()));
	if (InWorld.GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	Visuals = LoadObject<UBCCombatVisuals>(nullptr, TEXT("/Game/Generated/Combat/DA_CombatVisuals.DA_CombatVisuals"));
	if (!Visuals)
	{
		BCReady::Silent(TEXT("/Game/Generated/Combat/DA_CombatVisuals"), TEXT("Guns are boxes, and there is no smoke, no holes and no blood but plain scraps. build_all.py, step combat."));
	}
	MakePools(InWorld);
	FBCPreparing::OnShow().AddUObject(this, &UBCCombatFXSubsystem::ShowOnce);
	BCReady::Watch(TEXT("blood and flashes"), this, [this](FString& Words)
	{
		int32 Whole = 0;
		int32 Plain = 0;
		for (const FPool& Pool : Pools)
		{
			const UInstancedStaticMeshComponent* Mesh = Pool.Mesh.Get();
			const bool bSeen = Mesh && Mesh->GetStaticMesh() && Mesh->IsVisible();
			Whole += bSeen && !Pool.bPlain ? 1 : 0;
			Plain += bSeen && Pool.bPlain ? 1 : 0;
		}
		const int32 All = static_cast<int32>(EBCParticle::Count);
		Words = FString::Printf(TEXT("%d of %d kinds of smoke, dust, sparks and blood have their material, %d are plain scraps, %d cannot be seen"), Whole, All, Plain, All - Whole - Plain);
		return Visuals && Whole == All ? BCReady::EAnswer::Yes : BCReady::EAnswer::No;
	});
	BCGrowth::Watch(TEXT("marks and blood"), this, GMaxDecals, [this]
	{
		double Count = 0.0;
		for (const TWeakObjectPtr<UDecalComponent>& Mark : Decals)
		{
			Count += Mark.IsValid() ? 1.0 : 0.0;
		}
		return Count;
	});
}

void UBCCombatFXSubsystem::MakePools(UWorld& World)
{
	FActorSpawnParameters Spawn;
	Spawn.ObjectFlags |= RF_Transient;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	Stage = World.SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Spawn);
	if (!Stage)
	{
		return;
	}
	USceneComponent* Root = NewObject<USceneComponent>(Stage, TEXT("Root"));
	Stage->SetRootComponent(Root);
	Root->RegisterComponent();

	for (int32 Index = 0; Index < static_cast<int32>(EBCParticle::Count); ++Index)
	{
		const FBCPoolSpec& Spec = GPools[Index];
		UStaticMesh* Shape = nullptr;
		const EBCParticle Kind = static_cast<EBCParticle>(Index);
		if (Visuals && Index >= static_cast<int32>(EBCParticle::CasingPistol) && Index <= static_cast<int32>(EBCParticle::CasingShotgun))
		{
			const FName Name = Kind == EBCParticle::CasingPistol ? FName(TEXT("pistol")) : Kind == EBCParticle::CasingRifle ? FName(TEXT("rifle")) : FName(TEXT("shotgun"));
			if (const TObjectPtr<UStaticMesh>* Found = Visuals->CasingMeshes.Find(Name))
			{
				Shape = *Found;
			}
		}
		if (!Shape)
		{
			Shape = LoadObject<UStaticMesh>(nullptr, Spec.Shape);
		}
		UInstancedStaticMeshComponent* Mesh = NewObject<UInstancedStaticMeshComponent>(Stage);
		Mesh->SetStaticMesh(Shape);
		Mesh->SetupAttachment(Root);
		Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh->SetCanEverAffectNavigation(false);
		Mesh->SetGenerateOverlapEvents(false);
		Mesh->SetCastShadow(Spec.bLit);
		Mesh->bAffectDynamicIndirectLighting = false;
		Mesh->bAffectDistanceFieldLighting = false;
		Mesh->SetNumCustomDataFloats(GFloats);
		const TObjectPtr<UMaterialInterface>* Material = Visuals ? Visuals->ParticleMaterials.Find(FName(Spec.Material)) : nullptr;
		if (Material && *Material)
		{
			Mesh->SetMaterial(0, *Material);
		}
		else if (!Spec.bLit)
		{
			BCReady::Silent(FName(*(FString(TEXT("combat material ")) + Spec.Material)), TEXT("Smoke, dust, sparks or blood of this kind are plain scraps or not seen at all. build_all.py, step combat."));
			// While the import is still going on, small plain scraps in the right colour: blood, dust and the way of the bullet have to be seen. Of a cloud, a grey square is worse than nothing.
			const bool bNeeded = Kind == EBCParticle::Blood || Kind == EBCParticle::Dust || Kind == EBCParticle::Tracer || Kind == EBCParticle::Flash || Kind == EBCParticle::Spark;
			UMaterialInterface* Plain = bNeeded ? LoadObject<UMaterialInterface>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial")) : nullptr;
			if (UMaterialInstanceDynamic* Made = Plain ? UMaterialInstanceDynamic::Create(Plain, Mesh) : nullptr)
			{
				Made->SetVectorParameterValue(TEXT("Color"), Kind == EBCParticle::Blood ? FLinearColor(0.2f, 0.004f, 0.003f) : Kind == EBCParticle::Dust ? FLinearColor(0.36f, 0.27f, 0.17f) : FLinearColor(1.f, 0.8f, 0.4f));
				Mesh->SetMaterial(0, Made);
				Pools[Index].bPlain = true;
			}
			else
			{
				Mesh->SetVisibility(false);
			}
		}
		Mesh->RegisterComponent();
		Pools[Index].Mesh = Mesh;
		Pools[Index].Limit = Spec.Limit;
	}
	for (int32 Index = 0; Index < 12; ++Index)
	{
		UPointLightComponent* Light = NewObject<UPointLightComponent>(Stage);
		Light->SetupAttachment(Root);
		Light->SetMobility(EComponentMobility::Movable);
		Light->SetIntensityUnits(ELightUnits::Candelas);
		Light->SetSourceRadius(4.f);
		Light->SetVisibility(false);
		Light->RegisterComponent();
		FLightSlot& Slot = Lights.AddDefaulted_GetRef();
		Slot.Light = Light;
	}
}

void UBCCombatFXSubsystem::ShowOnce(UWorld& World, const FTransform& Eye, TArray<TWeakObjectPtr<AActor>>& Out)
{
	if (&World != GetWorld() || !Visuals)
	{
		return;
	}
	FActorSpawnParameters Spawn;
	Spawn.ObjectFlags |= RF_Transient;
	Spawn.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	AActor* Shelf = World.SpawnActor<AActor>(AActor::StaticClass(), FTransform::Identity, Spawn);
	if (!Shelf)
	{
		return;
	}
	Out.Add(Shelf);
	USceneComponent* Root = NewObject<USceneComponent>(Shelf, TEXT("Root"));
	Shelf->SetRootComponent(Root);
	Root->RegisterComponent();
	// Close by, so that no wall hides them: what is hidden is not drawn, and then nothing is made.
	int32 Count = 0;
	const auto Next = [&Eye, &Count]()
	{
		const int32 At = Count++;
		return Eye.TransformPosition(FVector(150.0, (At % 12 - 5.5) * 16.0, 40.0 - (At / 12) * 16.0));
	};
	const auto Place = [Root](UStaticMeshComponent& Mesh, UStaticMesh* Shape)
	{
		Mesh.SetStaticMesh(Shape);
		Mesh.SetMobility(EComponentMobility::Movable);
		Mesh.SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Mesh.SetCanEverAffectNavigation(false);
		Mesh.SetupAttachment(Root);
	};
	for (const TPair<FName, TObjectPtr<UStaticMesh>>& Pair : Visuals->WeaponMeshes)
	{
		if (Pair.Value)
		{
			UStaticMeshComponent* Gun = NewObject<UStaticMeshComponent>(Shelf);
			Place(*Gun, Pair.Value);
			Gun->SetRelativeTransform(FTransform(FRotator::ZeroRotator, Next(), FVector(0.3)));
			Gun->RegisterComponent();
		}
	}
	for (const FPool& Pool : Pools)
	{
		const UInstancedStaticMeshComponent* Usual = Pool.Mesh.Get();
		if (!Usual || !Usual->GetStaticMesh())
		{
			continue;
		}
		UInstancedStaticMeshComponent* Scrap = NewObject<UInstancedStaticMeshComponent>(Shelf);
		Place(*Scrap, Usual->GetStaticMesh());
		Scrap->SetCastShadow(Usual->CastShadow != 0);
		Scrap->SetNumCustomDataFloats(GFloats);
		Scrap->SetMaterial(0, Usual->GetMaterial(0));
		Scrap->RegisterComponent();
		Scrap->AddInstance(FTransform(Eye.GetRotation(), Next(), FVector(0.1)), true);
		for (int32 Index = 0; Index < GFloats; ++Index)
		{
			Scrap->SetCustomDataValue(0, Index, 0.5f, Index == GFloats - 1);
		}
	}
	for (const TPair<FName, TObjectPtr<UMaterialInterface>>& Pair : Visuals->Decals)
	{
		if (Pair.Value)
		{
			UDecalComponent* Hole = NewObject<UDecalComponent>(Shelf);
			Hole->SetDecalMaterial(Pair.Value);
			Hole->DecalSize = FVector(300.0, 30.0, 30.0);
			Hole->SetupAttachment(Root);
			Hole->SetRelativeTransform(FTransform(Eye.GetRotation(), Next()));
			Hole->RegisterComponent();
		}
	}
	// By day it is the first lamp of all.
	UPointLightComponent* Lamp = NewObject<UPointLightComponent>(Shelf);
	Lamp->SetMobility(EComponentMobility::Movable);
	Lamp->SetIntensityUnits(ELightUnits::Candelas);
	Lamp->SetSourceRadius(4.f);
	Lamp->SetIntensity(300.f);
	Lamp->SetAttenuationRadius(1200.f);
	Lamp->SetupAttachment(Root);
	Lamp->SetRelativeLocation(Next());
	Lamp->RegisterComponent();
}

void UBCCombatFXSubsystem::Deinitialize()
{
	FBCPreparing::OnShow().RemoveAll(this);
	for (FPool& Pool : Pools)
	{
		Pool.Live.Reset();
	}
	Lights.Reset();
	Decals.Reset();
	Stage = nullptr;
	Super::Deinitialize();
}

TStatId UBCCombatFXSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCCombatFXSubsystem, STATGROUP_Tickables);
}

bool UBCCombatFXSubsystem::GetEye(FVector& Eye, FVector& Ahead) const
{
	const UWorld* World = GetWorld();
	const APlayerController* Controller = World ? World->GetFirstPlayerController() : nullptr;
	if (!Controller)
	{
		return false;
	}
	FRotator Rotation;
	Controller->GetPlayerViewPoint(Eye, Rotation);
	Ahead = Rotation.Vector();
	return true;
}

void UBCCombatFXSubsystem::Tell(const FGameplayTag& Tag, const FVector& Location, FName Name, float Amount)
{
	if (UBCEventSubsystem* Events = GetWorld() ? GetWorld()->GetSubsystem<UBCEventSubsystem>() : nullptr)
	{
		FBCEvent Event;
		Event.Id = Tag;
		Event.Position = Location;
		Event.Name = Name;
		Event.Amount = Amount;
		Events->Broadcast(Event);
	}
}

void UBCCombatFXSubsystem::Niagara(FName Kind, const FVector& Location, const FVector& Direction, float Scale)
{
	const TObjectPtr<UNiagaraSystem>* System = Visuals ? Visuals->NiagaraSystems.Find(Kind) : nullptr;
	if (!System || !*System)
	{
		return;
	}
	if (UNiagaraComponent* Component = UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), *System, Location, Direction.Rotation()))
	{
		Component->SetVariableVec3(FName(TEXT("Direction")), Direction);
		Component->SetVariableFloat(FName(TEXT("Scale")), Scale);
	}
}

void UBCCombatFXSubsystem::Add(EBCParticle Kind, const FBCParticle& Particle)
{
	FPool& Pool = Pools[static_cast<int32>(Kind)];
	if (Pool.Live.Num() >= Pool.Limit)
	{
		Pool.Live.RemoveAtSwap(Random.RandHelper(Pool.Live.Num()), 1, EAllowShrinking::No);
	}
	FBCParticle& New = Pool.Live.Add_GetRef(Particle);
	New.Seed = Random.GetFraction();
}

void UBCCombatFXSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);
	FVector Eye = FVector::ZeroVector;
	FVector Ahead = FVector::ForwardVector;
	if (!Stage || !GetEye(Eye, Ahead))
	{
		return;
	}
	for (int32 Index = 0; Index < static_cast<int32>(EBCParticle::Count); ++Index)
	{
		UpdatePool(static_cast<EBCParticle>(Index), DeltaTime, Eye, Ahead);
	}
	for (FLightSlot& Slot : Lights)
	{
		UPointLightComponent* Light = Slot.Light.Get();
		if (!Light || Slot.Left <= 0.f)
		{
			continue;
		}
		if (Slot.bFresh)
		{
			// The first picture has all of it. Counted off at once, a flash was nearly out before anybody saw it.
			Slot.bFresh = false;
			continue;
		}
		Slot.Left -= DeltaTime;
		if (Slot.Left <= 0.f)
		{
			Slot.Key = 0;
			Light->SetVisibility(false);
		}
		else if (Slot.Key == 0)
		{
			Light->SetIntensity(Slot.Peak * FMath::Square(Slot.Left / Slot.Life));
		}
	}
}

void UBCCombatFXSubsystem::UpdatePool(EBCParticle Kind, float DeltaTime, const FVector& Eye, const FVector& Ahead)
{
	FPool& Pool = Pools[static_cast<int32>(Kind)];
	UInstancedStaticMeshComponent* Mesh = Pool.Mesh.Get();
	if (!Mesh || (Pool.Live.Num() == 0 && Mesh->GetInstanceCount() == 0))
	{
		return;
	}
	const bool bMesh = BCIsMesh(Kind);
	const UWorld* World = GetWorld();
	FCollisionQueryParams Params(FName(TEXT("BCDebris")), false);

	for (int32 Index = Pool.Live.Num() - 1; Index >= 0; --Index)
	{
		FBCParticle& P = Pool.Live[Index];
		if (P.bFresh && Kind == EBCParticle::Flash)
		{
			P.bFresh = false;
			continue;
		}
		P.Age += DeltaTime;
		if (P.Age >= P.Life)
		{
			Pool.Live.RemoveAtSwap(Index, 1, EAllowShrinking::No);
			continue;
		}
		if (P.bResting)
		{
			continue;
		}
		P.Velocity.Z -= P.Gravity * DeltaTime;
		if (P.Drag > 0.f)
		{
			// Light things end up moving with the wind.
			const FVector Target = P.Gravity > 200.f ? FVector::ZeroVector : Wind;
			P.Velocity = Target + (P.Velocity - Target) * FMath::Exp(-P.Drag * DeltaTime);
		}
		const FVector Next = P.Location + P.Velocity * DeltaTime;
		if (P.Bounces >= 0 && World)
		{
			FHitResult Hit;
			if (World->LineTraceSingleByChannel(Hit, P.Location, Next, ECC_Visibility, Params))
			{
				P.Location = Hit.ImpactPoint + Hit.ImpactNormal * 0.6f;
				if (P.Bounces == 0 || P.Velocity.SizeSquared() < 2500.f)
				{
					P.bResting = true;
					P.Velocity = FVector::ZeroVector;
				}
				else
				{
					--P.Bounces;
					P.Velocity = FMath::GetReflectionVector(P.Velocity, Hit.ImpactNormal) * 0.32f;
					P.Spin *= 0.5f;
				}
				continue;
			}
		}
		P.Location = Next;
		if (bMesh)
		{
			const float Angle = static_cast<float>(P.Spin.Size()) * DeltaTime;
			if (Angle > UE_KINDA_SMALL_NUMBER)
			{
				P.Rotation = FQuat(P.Spin.GetSafeNormal(), Angle) * P.Rotation;
			}
		}
	}

	// Translucent sprites are drawn in instance order, so the far ones come first.
	if (Kind == EBCParticle::Smoke || Kind == EBCParticle::Dust || Kind == EBCParticle::Gas)
	{
		Pool.Live.Sort([&Eye](const FBCParticle& A, const FBCParticle& B) { return FVector::DistSquared(A.Location, Eye) > FVector::DistSquared(B.Location, Eye); });
	}

	const int32 Wanted = Pool.Live.Num();
	TArray<FTransform> Transforms;
	Transforms.Reserve(Wanted);
	for (const FBCParticle& P : Pool.Live)
	{
		const float T = P.Age / P.Life;
		// Clouds swell fast at first and slow down.
		const float Size = FMath::Lerp(P.SizeStart, P.SizeEnd, 1.f - FMath::Square(1.f - T)) * (Pool.bPlain && P.Length <= 0.f ? 0.22f : 1.f);
		if (bMesh)
		{
			FVector Scale(Size * 0.01f);
			if (Kind == EBCParticle::Chip)
			{
				Scale *= FVector(1.f, 0.35f + P.Seed * 0.4f, 0.25f);
			}
			else if (Kind == EBCParticle::Glass)
			{
				Scale *= FVector(1.f, 0.4f + P.Seed * 0.6f, 0.05f);
			}
			else if (Kind == EBCParticle::CasingPistol || Kind == EBCParticle::CasingRifle || Kind == EBCParticle::CasingShotgun)
			{
				const bool bOwnMesh = Mesh->GetStaticMesh() && Mesh->GetStaticMesh()->GetPathName().StartsWith(TEXT("/Game"));
				const FVector Case = Kind == EBCParticle::CasingPistol ? FVector(0.012f, 0.012f, 0.023f) : Kind == EBCParticle::CasingRifle ? FVector(0.012f, 0.012f, 0.063f) : FVector(0.022f, 0.022f, 0.065f);
				Scale = bOwnMesh ? FVector::OneVector : Case;
			}
			Transforms.Emplace(P.Rotation, P.Location, Scale);
			continue;
		}
		const FVector ToEye = (Eye - P.Location).GetSafeNormal(UE_SMALL_NUMBER, -Ahead);
		if (P.Length > 0.f)
		{
			const FVector Along = P.Velocity.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
			const FQuat Turn = FRotationMatrix::MakeFromXZ(Along, ToEye).ToQuat();
			// A tracer is a few pixels wide at any distance.
			const float Width = FMath::Max(Size, static_cast<float>((Eye - P.Location).Size()) * 0.0011f);
			Transforms.Emplace(Turn, P.Location, FVector(P.Length * 0.01f, Width * 0.01f, 1.f));
		}
		else
		{
			if (Kind == EBCParticle::Flame)
			{
				// Its root stays where it burns, its tip bends with the wind. It turns round its own upright axis only.
				const FVector Up = (FVector(0.f, 0.f, 330.f) + Wind).GetSafeNormal();
				Transforms.Emplace(FRotationMatrix::MakeFromXZ(Up, ToEye).ToQuat(), P.Location + Up * Size * 0.94f, FVector(Size * 0.02f, Size * 0.01f, 1.f));
				continue;
			}
			const FVector Up = FVector::UpVector.RotateAngleAxis(P.Seed * 360.f + P.Age * (P.Seed - 0.5f) * 40.f, ToEye);
			const FQuat Turn = FRotationMatrix::MakeFromZX(ToEye, Up).ToQuat();
			Transforms.Emplace(Turn, P.Location, FVector(Size * 0.01f, Size * 0.01f, 1.f));
		}
	}

	const int32 Have = Mesh->GetInstanceCount();
	if (Have < Wanted)
	{
		TArray<FTransform> More;
		for (int32 Index = Have; Index < Wanted; ++Index)
		{
			More.Add(Transforms[Index]);
		}
		Mesh->AddInstances(More, false, true);
	}
	else if (Have > Wanted)
	{
		for (int32 Index = Have - 1; Index >= Wanted; --Index)
		{
			Mesh->RemoveInstance(Index);
		}
	}
	if (Wanted > 0)
	{
		Mesh->BatchUpdateInstancesTransforms(0, Transforms, true, false, true);
		for (int32 Index = 0; Index < Wanted; ++Index)
		{
			const FBCParticle& P = Pool.Live[Index];
			const float T = P.Age / P.Life;
			Mesh->SetCustomDataValue(Index, 0, T, false);
			Mesh->SetCustomDataValue(Index, 1, P.Seed, false);
			Mesh->SetCustomDataValue(Index, 2, P.Alpha, false);
			Mesh->SetCustomDataValue(Index, 3, P.Age, false);
			Mesh->SetCustomDataValue(Index, 4, P.Color.R, false);
			Mesh->SetCustomDataValue(Index, 5, P.Color.G, false);
			// The last number of the last one sends everything to the renderer. Rebuilding the whole component each frame is not needed.
			Mesh->SetCustomDataValue(Index, 6, P.Color.B, Index == Wanted - 1);
		}
	}
}

void UBCCombatFXSubsystem::Flash(const FVector& Location, float Candela, float Radius, float Seconds, const FLinearColor& Color, int32 Key)
{
	FLightSlot* Best = nullptr;
	for (FLightSlot& Slot : Lights)
	{
		if (Key != 0 && Slot.Key == Key)
		{
			Best = &Slot;
			break;
		}
		if (!Best || Slot.Left < Best->Left)
		{
			Best = &Slot;
		}
	}
	UPointLightComponent* Light = Best ? Best->Light.Get() : nullptr;
	if (!Light)
	{
		return;
	}
	Best->Key = Key;
	Best->Left = Seconds;
	Best->Life = Seconds;
	Best->Peak = Candela;
	Best->bFresh = true;
	Light->SetWorldLocation(Location);
	Light->SetLightColor(Color);
	Light->SetAttenuationRadius(Radius);
	Light->SetIntensity(Candela);
	Light->SetVisibility(true);
}

void UBCCombatFXSubsystem::FireLight(int32 Key, const FVector& Location, float Radius, float Strength)
{
	const float Time = static_cast<float>(GetWorld()->GetTimeSeconds());
	const float Flicker = 0.8f + 0.12f * FMath::Sin(Time * 11.f + Key) + 0.08f * FMath::Sin(Time * 27.3f + Key * 1.7f);
	const FVector Sway(FMath::Sin(Time * 7.f + Key) * 8.f, FMath::Cos(Time * 9.f + Key) * 8.f, 90.f);
	// A wood fire a metre across gives roughly 300 candela.
	Flash(Location + Sway, 300.f * FMath::Square(Radius * 0.01f) * Strength * Flicker, 900.f + Radius * 4.f, 0.2f, FLinearColor(1.f, 0.42f, 0.13f), Key == 0 ? 1 : Key);
}

void UBCCombatFXSubsystem::Muzzle(const FVector& Location, const FVector& Direction, const FBCWeaponDef& Weapon, const FVector& Carried)
{
	const UWorld* World = GetWorld();
	const UBCUIServiceBase* UI = World ? UBCUIServiceBase::Get(World->GetFirstPlayerController()) : nullptr;
	// For people whom flicker can hurt.
	const float Bright = FMath::Clamp((UI ? UI->GetSetting(TEXT("access.flash"), 100.f) : 100.f) * 0.01f, 0.f, 1.f);
	const bool bShot = Weapon.Ammo == EBCAmmo::Shell12;
	const bool bRifle = Weapon.IsRifleRound();
	const float Power = bRifle ? 1.5f : bShot ? 1.4f : 0.8f;

	FBCParticle Star;
	Star.Location = Location + Direction * 9.f * Power;
	Star.Velocity = Carried;
	// One picture at 60 a second.
	Star.Life = 0.016f;
	Star.SizeStart = 22.f * Power * Random.FRandRange(0.8f, 1.25f);
	Star.SizeEnd = Star.SizeStart * 1.5f;
	Star.Color = FLinearColor(1.f * Bright, 0.72f * Bright, 0.38f * Bright);
	Add(EBCParticle::Flash, Star);
	FBCParticle Tongue = Star;
	Tongue.Location = Location + Direction * 20.f * Power;
	Tongue.Velocity = Direction * 60.f + Carried;
	Tongue.Length = 48.f * Power * Random.FRandRange(0.7f, 1.2f);
	Tongue.SizeStart = 11.f * Power;
	Tongue.SizeEnd = 6.f;
	Add(EBCParticle::Flash, Tongue);

	const int32 Puffs = Weapon.bAutomatic ? 2 : 4;
	for (int32 Index = 0; Index < Puffs; ++Index)
	{
		FBCParticle Smoke;
		Smoke.Location = Location + Direction * (6.f + 12.f * Index);
		Smoke.Velocity = Direction * Random.FRandRange(60.f, 320.f) * Power + Random.GetUnitVector() * 22.f + Carried;
		Smoke.Life = Random.FRandRange(0.9f, 2.1f);
		Smoke.SizeStart = 5.f;
		Smoke.SizeEnd = Random.FRandRange(32.f, 62.f) * Power;
		Smoke.Drag = 3.4f;
		Smoke.Gravity = -14.f;
		Smoke.Alpha = 0.2f;
		Smoke.Color = FLinearColor(0.62f, 0.60f, 0.57f);
		Add(EBCParticle::Smoke, Smoke);
	}
	for (int32 Index = 0; Index < (bShot ? 9 : 3); ++Index)
	{
		FBCParticle Spark;
		Spark.Location = Location;
		Spark.Velocity = (Direction + Random.GetUnitVector() * 0.16f) * Random.FRandRange(500.f, 1700.f) + Carried;
		Spark.Life = Random.FRandRange(0.04f, 0.14f);
		Spark.Length = 7.f;
		Spark.SizeStart = 0.35f;
		Spark.SizeEnd = 0.1f;
		Spark.Drag = 4.f;
		Spark.Gravity = 400.f;
		Spark.Color = FLinearColor(1.f, 0.6f, 0.25f);
		Add(EBCParticle::Spark, Spark);
	}
	Flash(Location + Direction * 25.f, 2600.f * Power * Bright, 1700.f * Power, 0.03f, FLinearColor(1.f, 0.68f, 0.38f), 0);
	Niagara(FName(TEXT("muzzle")), Location, Direction, Power);
	Tell(BCTags::Event_CombatFX_Shot, Location, Weapon.Id, Weapon.Noise);
}

void UBCCombatFXSubsystem::Casing(const FVector& Location, const FVector& Velocity, int32 Kind)
{
	if (Kind <= 0 || Kind > 3)
	{
		return;
	}
	FBCParticle Case;
	Case.Location = Location;
	Case.Velocity = Velocity + Random.GetUnitVector() * 35.f;
	Case.Rotation = FQuat(Random.GetUnitVector(), Random.FRandRange(0.f, 6.f));
	Case.Spin = Random.GetUnitVector() * Random.FRandRange(12.f, 34.f);
	Case.Life = 25.f;
	Case.Gravity = 980.f;
	Case.Bounces = 3;
	Case.Color = Kind == 3 ? FLinearColor(0.45f, 0.05f, 0.04f) : FLinearColor(0.78f, 0.55f, 0.23f);
	Add(static_cast<EBCParticle>(static_cast<int32>(EBCParticle::CasingPistol) + Kind - 1), Case);
}

void UBCCombatFXSubsystem::Decal(FName Kind, const FVector& Location, const FVector& Normal, float Size, USceneComponent* AttachTo, float Life)
{
	const TObjectPtr<UMaterialInterface>* Material = Visuals ? Visuals->Decals.Find(Kind) : nullptr;
	if (!Material || !*Material)
	{
		return;
	}
	FRotator Turn = (-Normal).Rotation();
	Turn.Roll = Random.FRandRange(0.f, 360.f);
	const FVector Extent(FMath::Max(4.f, Size * 0.6f), Size, Size);
	UDecalComponent* Made = AttachTo
		? UGameplayStatics::SpawnDecalAttached(*Material, Extent, AttachTo, NAME_None, Location, Turn, EAttachLocation::KeepWorldPosition, Life)
		: UGameplayStatics::SpawnDecalAtLocation(GetWorld(), *Material, Extent, Location, Turn, Life);
	if (!Made)
	{
		return;
	}
	Made->SetFadeScreenSize(0.002f);
	if (Decals.Num() < GMaxDecals)
	{
		Decals.Add(Made);
		return;
	}
	if (UDecalComponent* Old = Decals[NextDecal].Get())
	{
		Old->DestroyComponent();
	}
	Decals[NextDecal] = Made;
	NextDecal = (NextDecal + 1) % GMaxDecals;
}

void UBCCombatFXSubsystem::Impact(const FVector& Location, const FVector& Normal, EBCSurface Surface, float Strength, USceneComponent* AttachTo, const FVector& Incoming)
{
	const FName Name = FBCBallistics::SurfaceName(Surface);
	const FLinearColor Color = BCDustColor(Surface);
	const bool bHard = Surface == EBCSurface::Metal || Surface == EBCSurface::Stone || Surface == EBCSurface::Brick || Surface == EBCSurface::Asphalt;
	const bool bLoose = Surface == EBCSurface::Dirt || Surface == EBCSurface::Sand || Surface == EBCSurface::Grass;

	const int32 Clouds = Surface == EBCSurface::Metal || Surface == EBCSurface::Glass ? 1 : bLoose ? 5 : 3;
	for (int32 Index = 0; Index < Clouds; ++Index)
	{
		FBCParticle Dust;
		Dust.Location = Location + Normal * 2.f;
		Dust.Velocity = (Normal + Random.GetUnitVector() * 0.45f) * Random.FRandRange(60.f, bLoose ? 420.f : 240.f) * Strength;
		Dust.Life = Random.FRandRange(0.5f, bLoose ? 1.7f : 1.2f);
		Dust.SizeStart = 3.f;
		Dust.SizeEnd = Random.FRandRange(22.f, bLoose ? 70.f : 44.f) * Strength;
		Dust.Drag = 4.5f;
		Dust.Gravity = 20.f;
		Dust.Alpha = 0.45f;
		Dust.Color = Color;
		Add(EBCParticle::Dust, Dust);
	}
	if (Surface != EBCSurface::Water && Surface != EBCSurface::Foliage)
	{
		const int32 Chips = Surface == EBCSurface::Wood ? 9 : Surface == EBCSurface::Metal ? 0 : 6;
		for (int32 Index = 0; Index < FMath::CeilToInt(Chips * Strength); ++Index)
		{
			FBCParticle Chip;
			Chip.Location = Location + Normal * 1.5f;
			Chip.Velocity = (Normal + Random.GetUnitVector() * 0.8f) * Random.FRandRange(90.f, 420.f);
			Chip.Rotation = FQuat(Random.GetUnitVector(), Random.FRandRange(0.f, 6.f));
			Chip.Spin = Random.GetUnitVector() * Random.FRandRange(5.f, 28.f);
			Chip.Life = Random.FRandRange(3.f, 9.f);
			Chip.SizeStart = Random.FRandRange(0.5f, Surface == EBCSurface::Wood ? 3.6f : 1.8f);
			Chip.SizeEnd = Chip.SizeStart;
			Chip.Gravity = 980.f;
			Chip.Bounces = 1;
			Chip.Color = Color;
			Add(Surface == EBCSurface::Glass ? EBCParticle::Glass : EBCParticle::Chip, Chip);
		}
	}
	if (bHard)
	{
		const FVector Bounce = FMath::GetReflectionVector(Incoming, Normal);
		for (int32 Index = 0; Index < (Surface == EBCSurface::Metal ? 12 : 4); ++Index)
		{
			FBCParticle Spark;
			Spark.Location = Location;
			Spark.Velocity = (Bounce + Normal * 0.4f + Random.GetUnitVector() * 0.55f) * Random.FRandRange(200.f, 1100.f);
			Spark.Life = Random.FRandRange(0.06f, 0.38f);
			Spark.Length = Random.FRandRange(3.f, 10.f);
			Spark.SizeStart = 0.35f;
			Spark.SizeEnd = 0.08f;
			Spark.Gravity = 980.f;
			Spark.Drag = 1.6f;
			Spark.Color = FLinearColor(1.f, 0.66f, 0.3f);
			Add(EBCParticle::Spark, Spark);
		}
		if (Surface == EBCSurface::Metal)
		{
			Flash(Location + Normal * 8.f, 120.f, 300.f, 0.03f, FLinearColor(1.f, 0.7f, 0.4f), 0);
		}
	}
	if (Surface != EBCSurface::Water && Surface != EBCSurface::Foliage && Surface != EBCSurface::Hay)
	{
		Decal(Name, Location, Normal, (Surface == EBCSurface::Glass ? 9.f : bLoose ? 6.f : 3.2f) * FMath::Sqrt(Strength), AttachTo, 150.f);
	}
	Niagara(FName(*(TEXT("impact_") + Name.ToString())), Location, Normal, Strength);
	Tell(BCTags::Event_CombatFX_Impact, Location, Name, Strength);
}

void UBCCombatFXSubsystem::Blood(const FVector& Location, const FVector& Direction, float Strength)
{
	// Has to be seen across a street: further off it is drawn larger.
	FVector Eye = Location;
	FVector Ahead;
	GetEye(Eye, Ahead);
	const float Far = FMath::Clamp(static_cast<float>(FVector::Dist(Eye, Location)) / 1500.f, 1.f, 2.6f);
	for (int32 Index = 0; Index < 7; ++Index)
	{
		FBCParticle Mist;
		Mist.Location = Location;
		Mist.Velocity = (Direction + Random.GetUnitVector() * 0.5f) * Random.FRandRange(40.f, 260.f);
		Mist.Life = Random.FRandRange(0.25f, 0.6f);
		Mist.SizeStart = 2.f * Far;
		Mist.SizeEnd = Random.FRandRange(10.f, 24.f) * Strength * Far;
		Mist.Drag = 5.f;
		Mist.Gravity = 230.f;
		Mist.Alpha = 0.5f;
		Mist.Color = FLinearColor(0.16f, 0.006f, 0.004f);
		Add(EBCParticle::Blood, Mist);
	}
	// What went through ends up on the wall or floor behind.
	const UWorld* World = GetWorld();
	FHitResult Hit;
	const FVector Reach = Location + (Direction + FVector(0.f, 0.f, -0.35f)) * 240.f;
	if (World && World->LineTraceSingleByChannel(Hit, Location + Direction * 25.f, Reach, ECC_Visibility, FCollisionQueryParams(FName(TEXT("BCBlood")), false)))
	{
		Decal(FName(TEXT("blood")), Hit.ImpactPoint, Hit.ImpactNormal, Random.FRandRange(6.f, 17.f) * Strength, Hit.GetComponent(), 120.f);
	}
}

void UBCCombatFXSubsystem::Bullet(const FVector& MuzzleLocation, const FBCBulletPath& Path, const FBCWeaponDef& Weapon, bool bTracer, bool bOwnShot)
{
	const FVector Line = Path.End - MuzzleLocation;
	const float Length = static_cast<float>(Line.Size());
	const FVector Direction = Line.GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
	if (bTracer && Length > 400.f)
	{
		FBCParticle Streak;
		const float Speed = Weapon.MuzzleSpeed * 100.f;
		Streak.Length = FMath::Min(Length * 0.5f, Weapon.IsRifleRound() ? 520.f : 240.f);
		Streak.Location = MuzzleLocation + Direction * (Streak.Length * 0.6f + 60.f);
		Streak.Velocity = Direction * Speed;
		Streak.Life = FMath::Max(bOwnShot ? 0.03f : 0.012f, (Length - Streak.Length) / Speed);
		Streak.SizeStart = 0.9f;
		Streak.SizeEnd = 0.6f;
		// The own shot shows where it went.
		Streak.Alpha = Weapon.Pellets > 1 ? 0.15f : bOwnShot ? 0.8f : 0.4f;
		Streak.Color = FLinearColor(1.f, 0.74f, 0.42f);
		Add(EBCParticle::Tracer, Streak);
	}
	const float Strength = Weapon.Pellets > 1 ? 0.55f : Weapon.IsRifleRound() ? 1.4f : 1.f;
	for (const FBCBulletHit& Hit : Path.Hits)
	{
		if (Hit.Surface == EBCSurface::Flesh)
		{
			Blood(Hit.Location, Direction, Strength);
		}
		else
		{
			Impact(Hit.Location, Hit.Normal, Hit.Surface, Hit.bExit ? Strength * 1.2f : Strength, Hit.Component.Get(), Direction);
			if (Hit.bRicochet)
			{
				FBCParticle Skip;
				Skip.Location = Hit.Location;
				Skip.Velocity = FMath::GetReflectionVector(Direction, Hit.Normal) * 12000.f;
				Skip.Length = 180.f;
				Skip.Life = 0.16f;
				Skip.SizeStart = 0.8f;
				Skip.SizeEnd = 0.2f;
				Skip.Alpha = 0.6f;
				Skip.Color = FLinearColor(1.f, 0.7f, 0.35f);
				Add(EBCParticle::Tracer, Skip);
			}
		}
	}
	FVector Eye;
	FVector Ahead;
	if (!bOwnShot && GetEye(Eye, Ahead))
	{
		const FVector Closest = FMath::ClosestPointOnSegment(Eye, MuzzleLocation, Path.End);
		const float Gap = static_cast<float>((Closest - Eye).Size());
		if (Gap < 260.f && (Closest - MuzzleLocation).SizeSquared() > FMath::Square(300.f))
		{
			Tell(BCTags::Event_CombatFX_Whiz, Closest, Weapon.Id, 1.f - Gap / 260.f);
		}
	}
}

void UBCCombatFXSubsystem::Explosion(const FVector& Location, float Radius)
{
	const float Size = Radius / 850.f;
	Flash(Location + FVector(0.f, 0.f, 80.f), 90000.f * Size * Size, Radius * 7.f, 0.28f, FLinearColor(1.f, 0.62f, 0.3f), 0);
	for (int32 Index = 0; Index < 18; ++Index)
	{
		FBCParticle Ball;
		Ball.Location = Location + Random.GetUnitVector() * 40.f * Size;
		Ball.Velocity = (Random.GetUnitVector() + FVector(0.f, 0.f, 0.6f)) * Random.FRandRange(200.f, 1100.f) * Size;
		Ball.Life = Random.FRandRange(0.18f, 0.5f);
		Ball.SizeStart = 60.f * Size;
		Ball.SizeEnd = Random.FRandRange(110.f, 200.f) * Size;
		Ball.Drag = 5.f;
		Ball.Color = FLinearColor(1.f, 0.5f, 0.18f);
		Add(EBCParticle::Flame, Ball);
	}
	for (int32 Index = 0; Index < 46; ++Index)
	{
		FBCParticle Smoke;
		const FVector Out = (Random.GetUnitVector() * FVector(1.f, 1.f, 0.6f) + FVector(0.f, 0.f, 0.5f));
		Smoke.Location = Location + Out * 60.f * Size;
		Smoke.Velocity = Out * Random.FRandRange(150.f, 1300.f) * Size;
		Smoke.Life = Random.FRandRange(3.f, 9.f);
		Smoke.SizeStart = 80.f * Size;
		Smoke.SizeEnd = Random.FRandRange(300.f, 720.f) * Size;
		Smoke.Drag = 2.4f;
		Smoke.Gravity = -35.f;
		Smoke.Alpha = 0.55f;
		const float Shade = Random.FRandRange(0.06f, 0.24f);
		Smoke.Color = FLinearColor(Shade, Shade * 0.93f, Shade * 0.85f);
		Add(EBCParticle::Smoke, Smoke);
	}
	for (int32 Index = 0; Index < 60; ++Index)
	{
		FBCParticle Clod;
		Clod.Location = Location + FVector(0.f, 0.f, 15.f);
		Clod.Velocity = (Random.GetUnitVector() + FVector(0.f, 0.f, 1.2f)) * Random.FRandRange(300.f, 1700.f) * Size;
		Clod.Rotation = FQuat(Random.GetUnitVector(), Random.FRandRange(0.f, 6.f));
		Clod.Spin = Random.GetUnitVector() * 14.f;
		Clod.Life = Random.FRandRange(5.f, 12.f);
		Clod.SizeStart = Random.FRandRange(2.f, 13.f) * Size;
		Clod.SizeEnd = Clod.SizeStart;
		Clod.Gravity = 980.f;
		Clod.Bounces = 1;
		Clod.Color = BCDustColor(EBCSurface::Dirt);
		Add(EBCParticle::Chip, Clod);
	}
	for (int32 Index = 0; Index < 70; ++Index)
	{
		FBCParticle Spark;
		Spark.Location = Location;
		Spark.Velocity = (Random.GetUnitVector() + FVector(0.f, 0.f, 0.4f)) * Random.FRandRange(500.f, 3600.f) * Size;
		Spark.Life = Random.FRandRange(0.3f, 1.4f);
		Spark.Length = 22.f;
		Spark.SizeStart = 1.1f;
		Spark.SizeEnd = 0.2f;
		Spark.Gravity = 700.f;
		Spark.Drag = 1.8f;
		Spark.Color = FLinearColor(1.f, 0.55f, 0.2f);
		Add(EBCParticle::Spark, Spark);
	}
	Shake(Location, Radius * 6.f, 1.f);
	Niagara(FName(TEXT("explosion")), Location, FVector::UpVector, Size);
	Tell(BCTags::Event_CombatFX_Explosion, Location, FName(TEXT("explosion")), Radius * 0.01f);
}

void UBCCombatFXSubsystem::Scorch(const FVector& Location, float Radius)
{
	FHitResult Hit;
	const UWorld* World = GetWorld();
	if (World && World->LineTraceSingleByChannel(Hit, Location + FVector(0.f, 0.f, 60.f), Location - FVector(0.f, 0.f, 220.f), ECC_Visibility, FCollisionQueryParams(FName(TEXT("BCScorch")), false)))
	{
		Decal(FName(TEXT("scorch")), Hit.ImpactPoint, Hit.ImpactNormal, Radius, Hit.GetComponent(), 0.f);
	}
}

void UBCCombatFXSubsystem::Break(const FVector& Location, const FVector& Extent, FName Matter, const FVector& Push)
{
	static const FName Glass(TEXT("glass"));
	static const FName Wood(TEXT("wood"));
	const bool bGlass = Matter == Glass;
	const float Area = static_cast<float>(FMath::Clamp(Extent.Size() / 60.0, 0.4, 3.0));
	for (int32 Index = 0; Index < FMath::RoundToInt((bGlass ? 40 : 24) * Area); ++Index)
	{
		FBCParticle Bit;
		Bit.Location = Location + Random.GetUnitVector() * Extent * Random.GetFraction();
		Bit.Velocity = Push * Random.FRandRange(0.2f, 1.1f) + Random.GetUnitVector() * Random.FRandRange(30.f, 220.f);
		Bit.Rotation = FQuat(Random.GetUnitVector(), Random.FRandRange(0.f, 6.f));
		Bit.Spin = Random.GetUnitVector() * Random.FRandRange(4.f, 20.f);
		Bit.Life = Random.FRandRange(6.f, 16.f);
		Bit.SizeStart = Random.FRandRange(0.6f, bGlass ? 4.f : 6.f);
		Bit.SizeEnd = Bit.SizeStart;
		Bit.Gravity = 980.f;
		Bit.Bounces = 2;
		Bit.Color = Matter == Wood ? BCDustColor(EBCSurface::Wood) : BCDustColor(EBCSurface::Stone);
		Add(bGlass ? EBCParticle::Glass : EBCParticle::Chip, Bit);
	}
	if (!bGlass)
	{
		for (int32 Index = 0; Index < FMath::RoundToInt(9 * Area); ++Index)
		{
			FBCParticle Dust;
			Dust.Location = Location + Random.GetUnitVector() * Extent * 0.7f;
			Dust.Velocity = Push * 0.3f + Random.GetUnitVector() * 60.f;
			Dust.Life = Random.FRandRange(1.2f, 4.f);
			Dust.SizeStart = 20.f;
			Dust.SizeEnd = Random.FRandRange(80.f, 190.f);
			Dust.Drag = 2.5f;
			Dust.Gravity = 8.f;
			Dust.Alpha = 0.4f;
			Dust.Color = Matter == Wood ? BCDustColor(EBCSurface::Wood) : BCDustColor(EBCSurface::Stone);
			Add(EBCParticle::Dust, Dust);
		}
	}
	Tell(BCTags::Event_CombatFX_Break, Location, Matter, Area);
}

void UBCCombatFXSubsystem::Flames(const FVector& Location, float Size, float Strength)
{
	// Tongues that stand where it burns; the picture itself rises. Small ones on clothes and on a rag live short, because what they stand on moves.
	FBCParticle Flame;
	Flame.Location = Location + FVector(Random.FRandRange(-0.25f, 0.25f), Random.FRandRange(-0.25f, 0.25f), 0.f) * Size;
	Flame.Life = Size < 40.f ? Random.FRandRange(0.3f, 0.55f) : Random.FRandRange(0.8f, 1.6f);
	Flame.SizeStart = Size * 0.8f;
	Flame.SizeEnd = Size * Random.FRandRange(0.9f, 1.3f);
	Flame.Alpha = Strength;
	Flame.Color = FLinearColor(1.f, 0.46f, 0.14f);
	Add(EBCParticle::Flame, Flame);
	if (Random.GetFraction() < 0.22f)
	{
		FBCParticle Smoke;
		Smoke.Location = Location + FVector(0.f, 0.f, Size * 1.2f);
		Smoke.Velocity = FVector(0.f, 0.f, Random.FRandRange(120.f, 220.f)) + Wind * 0.5f;
		Smoke.Life = Random.FRandRange(2.5f, 5.f);
		Smoke.SizeStart = Size * 0.7f;
		Smoke.SizeEnd = Size * 3.4f;
		Smoke.Drag = 0.5f;
		Smoke.Gravity = -50.f;
		Smoke.Alpha = 0.3f * Strength;
		Smoke.Color = FLinearColor(0.07f, 0.065f, 0.06f);
		Add(EBCParticle::Smoke, Smoke);
	}
	if (Random.GetFraction() < 0.12f)
	{
		FBCParticle Ember;
		Ember.Location = Location;
		Ember.Velocity = FVector(Random.FRandRange(-60.f, 60.f), Random.FRandRange(-60.f, 60.f), Random.FRandRange(150.f, 380.f));
		Ember.Life = Random.FRandRange(0.8f, 2.2f);
		Ember.Length = 2.f;
		Ember.SizeStart = 0.8f;
		Ember.SizeEnd = 0.3f;
		Ember.Drag = 0.8f;
		Ember.Gravity = -30.f;
		Ember.Color = FLinearColor(1.f, 0.45f, 0.12f);
		Add(EBCParticle::Spark, Ember);
	}
}

void UBCCombatFXSubsystem::GasPuff(const FVector& Location, float Radius)
{
	FBCParticle Puff;
	Puff.Location = Location + Random.GetUnitVector() * FVector(1.f, 1.f, 0.3f) * Radius * 0.35f + FVector(0.f, 0.f, 30.f);
	Puff.Velocity = Random.GetUnitVector() * FVector(1.f, 1.f, 0.15f) * Radius * 0.35f;
	Puff.Life = Random.FRandRange(4.f, 8.f);
	Puff.SizeStart = 40.f;
	Puff.SizeEnd = Random.FRandRange(260.f, 420.f);
	Puff.Drag = 0.7f;
	Puff.Gravity = 2.f;
	Puff.Alpha = 0.34f;
	Puff.Color = FLinearColor(0.66f, 0.65f, 0.56f);
	Add(EBCParticle::Gas, Puff);
}

void UBCCombatFXSubsystem::Fuse(const FVector& Location)
{
	FBCParticle Spark;
	Spark.Location = Location;
	Spark.Velocity = Random.GetUnitVector() * Random.FRandRange(50.f, 230.f);
	Spark.Life = Random.FRandRange(0.08f, 0.3f);
	Spark.Length = 2.5f;
	Spark.SizeStart = 0.45f;
	Spark.SizeEnd = 0.1f;
	Spark.Gravity = 500.f;
	Spark.Color = FLinearColor(1.f, 0.78f, 0.45f);
	Add(EBCParticle::Spark, Spark);
	if (Random.GetFraction() < 0.3f)
	{
		FBCParticle Smoke;
		Smoke.Location = Location;
		Smoke.Velocity = FVector(0.f, 0.f, 45.f);
		Smoke.Life = 1.1f;
		Smoke.SizeStart = 2.f;
		Smoke.SizeEnd = 20.f;
		Smoke.Drag = 1.f;
		Smoke.Alpha = 0.2f;
		Smoke.Color = FLinearColor(0.7f, 0.7f, 0.68f);
		Add(EBCParticle::Smoke, Smoke);
	}
}

void UBCCombatFXSubsystem::SetArc(const TArray<FVector>& Points)
{
	FPool& Pool = Pools[static_cast<int32>(EBCParticle::Arc)];
	Pool.Live.Reset();
	for (int32 Index = 0; Index < Points.Num() && Index < Pool.Limit; ++Index)
	{
		FBCParticle& Dot = Pool.Live.AddDefaulted_GetRef();
		Dot.Location = Points[Index];
		Dot.Life = 0.12f;
		Dot.SizeStart = Index == Points.Num() - 1 ? 14.f : 3.5f;
		Dot.SizeEnd = Dot.SizeStart;
		Dot.Color = FLinearColor(1.f, 0.85f, 0.6f);
	}
}

void UBCCombatFXSubsystem::Shake(const FVector& Location, float Radius, float Strength)
{
	FVector Eye;
	FVector Ahead;
	APlayerController* Controller = GetWorld() ? GetWorld()->GetFirstPlayerController() : nullptr;
	if (!Controller || !Controller->IsLocalController() || !GetEye(Eye, Ahead))
	{
		return;
	}
	const float Near = 1.f - static_cast<float>((Eye - Location).Size()) / FMath::Max(1.f, Radius);
	if (Near > 0.f)
	{
		// A jolt of the view needs no camera shake asset.
		Controller->SetControlRotation(Controller->GetControlRotation() + FRotator(Random.FRandRange(-1.2f, 1.6f), Random.FRandRange(-1.2f, 1.2f), 0.f) * Near * Strength);
	}
}
