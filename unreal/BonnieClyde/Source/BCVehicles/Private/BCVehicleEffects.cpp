#include "BCVehicleEffects.h"

#include "BCModelAsset.h"

#include "BCPreparing.h"
#include "BCVehicleEffectsAsset.h"
#include "BCVehicleTypes.h"
#include "Camera/PlayerCameraManager.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"
#include "NiagaraFunctionLibrary.h"
#include "NiagaraSystem.h"
#include "UObject/ConstructorHelpers.h"

namespace
{
	constexpr int32 SmokeCount = 520;
	constexpr int32 FlameCount = 220;
	constexpr int32 BitsCount = 320;
	constexpr int32 MaxTracks = 3600;
	const FVector Gone(0.0001);
}

ABCVehicleEffects::ABCVehicleEffects()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.TickGroup = TG_PostUpdateWork;
	bReplicates = false;
	SetCanBeDamaged(false);
	SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
	SmokeMesh = MakeComponent(TEXT("Smoke"), 8);
	FlameMesh = MakeComponent(TEXT("Flame"), 8);
	BitsMesh = MakeComponent(TEXT("Bits"), 4);
	TrackMesh = MakeComponent(TEXT("Tracks"), 3);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> Plane(TEXT("/Engine/BasicShapes/Plane.Plane"));
	static ConstructorHelpers::FObjectFinder<UStaticMesh> Cube(TEXT("/Engine/BasicShapes/Cube.Cube"));
	if (Plane.Succeeded())
	{
		SmokeMesh->SetStaticMesh(Plane.Object);
		FlameMesh->SetStaticMesh(Plane.Object);
		TrackMesh->SetStaticMesh(Plane.Object);
	}
	if (Cube.Succeeded())
	{
		BitsMesh->SetStaticMesh(Cube.Object);
	}
}

UInstancedStaticMeshComponent* ABCVehicleEffects::MakeComponent(const TCHAR* Name, int32 CustomFloats)
{
	UInstancedStaticMeshComponent* Component = CreateDefaultSubobject<UInstancedStaticMeshComponent>(Name);
	Component->SetupAttachment(GetRootComponent());
	Component->SetMobility(EComponentMobility::Movable);
	Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Component->SetGenerateOverlapEvents(false);
	Component->SetCanEverAffectNavigation(false);
	Component->SetCastShadow(false);
	Component->SetReceivesDecals(false);
	Component->SetNumCustomDataFloats(CustomFloats);
	return Component;
}

void ABCVehicleEffects::BeginPlay()
{
	Super::BeginPlay();
	const FSoftObjectPath HolePath = UBCModelAsset::MakePath(TEXT("vehicles"), TEXT("bullet_holes"));
	if (FPackageName::DoesPackageExist(HolePath.GetLongPackageName()))
	{
		HoleArt = Cast<UBCModelAsset>(HolePath.TryLoad());
	}
	const FString Package = UBCVehicleSettings::Get().AssetFolder / TEXT("DA_VehicleEffects");
	if (FPackageName::DoesPackageExist(Package))
	{
		Asset = LoadObject<UBCVehicleEffectsAsset>(nullptr, *(Package + TEXT(".DA_VehicleEffects")));
	}
	if (!Asset)
	{
		// Bare engine planes would look worse than nothing.
		UE_LOG(LogBCVehicles, Warning, TEXT("No DA_VehicleEffects: run Content/Python/build_all.py. Smoke, fire and tracks are off."));
		SetActorTickEnabled(false);
		return;
	}
	SmokeMesh->SetMaterial(0, Asset->Smoke);
	FlameMesh->SetMaterial(0, Asset->Flame);
	BitsMesh->SetMaterial(0, Asset->Bits);
	TrackMesh->SetMaterial(0, Asset->Track);
	Fill(SmokeMesh, SmokePool, SmokeCount);
	Fill(FlameMesh, FlamePool, FlameCount);
	Fill(BitsMesh, BitsPool, BitsCount);
	FBCPreparing::OnShow().AddUObject(this, &ABCVehicleEffects::ShowOnce);
}

void ABCVehicleEffects::ShowOnce(UWorld& World, const FTransform& Eye, TArray<TWeakObjectPtr<AActor>>& Out)
{
	if (&World != GetWorld())
	{
		return;
	}
	const FVector Front = Eye.TransformPosition(FVector(190.0, 0.0, -20.0));
	Smoke(Front, FVector::ZeroVector, FLinearColor(0.3f, 0.3f, 0.3f), 0.5f, 30.f, 40.f, 6.f, 0.f);
	Flame(Front, FVector::ZeroVector, 25.f, 6.f);
	Bits(Front, FVector::ZeroVector, 4.f, FLinearColor(0.4f, 0.4f, 0.4f), 2.f, 3, 6.f, 0.5f);
}

void ABCVehicleEffects::Fill(UInstancedStaticMeshComponent* Component, FPool& Pool, int32 Count)
{
	Pool.Items.SetNum(Count);
	Pool.Poses.Init(FTransform(FQuat::Identity, FVector::ZeroVector, Gone), Count);
	Component->AddInstances(Pool.Poses, false, true);
}

ABCVehicleEffects::FParticle& ABCVehicleEffects::Take(FPool& Pool)
{
	FParticle& Item = Pool.Items[Pool.Next];
	Pool.Next = (Pool.Next + 1) % Pool.Items.Num();
	Item = FParticle();
	Item.Seed = FMath::FRand();
	Pool.Alive = 1;
	return Item;
}

void ABCVehicleEffects::Smoke(const FVector& Location, const FVector& Velocity, const FLinearColor& Color, float Opacity, float Size, float EndSize, float Life, float Rise, float Glow)
{
	if (SmokePool.Items.IsEmpty())
	{
		return;
	}
	FParticle& P = Take(SmokePool);
	P.Location = Location;
	P.Velocity = Velocity;
	P.Color = Color;
	P.Opacity = Opacity;
	P.Size = Size;
	P.EndSize = EndSize;
	P.Life = FMath::Max(0.05f, Life);
	P.Rise = Rise;
	P.Glow = Glow;
}

void ABCVehicleEffects::Flame(const FVector& Root, const FVector& Velocity, float Width, float Life, float Opacity, const FVector& Out)
{
	if (FlamePool.Items.IsEmpty())
	{
		return;
	}
	FParticle& P = Take(FlamePool);
	P.Location = Root;
	P.Velocity = Velocity;
	P.Opacity = Opacity;
	P.Size = Width;
	P.EndSize = Width * FMath::FRandRange(1.7f, 2.5f);
	P.Out = Out;
	P.Life = FMath::Max(0.05f, Life);
}

void ABCVehicleEffects::Ember(const FVector& Location, const FVector& Velocity, float Size, float Life)
{
	if (BitsPool.Items.IsEmpty())
	{
		return;
	}
	FParticle& P = Take(BitsPool);
	P.Location = Location;
	P.Velocity = Velocity;
	P.Color = FLinearColor(1.f, FMath::FRandRange(0.16f, 0.4f), 0.03f);
	P.Opacity = 12.f;
	P.Size = Size;
	P.Life = Life;
	P.Rise = 90.f;
}

void ABCVehicleEffects::Bits(const FVector& Location, const FVector& Velocity, float Spread, const FLinearColor& Color, float Size, int32 Count, float Life, float Glow)
{
	for (int32 i = 0; i < Count && !BitsPool.Items.IsEmpty(); ++i)
	{
		FParticle& P = Take(BitsPool);
		P.Location = Location + FMath::VRand() * Size * 2.0;
		P.Velocity = Velocity + FMath::VRand() * Spread * FMath::FRandRange(0.3f, 1.f);
		P.Color = Color;
		P.Opacity = Glow;
		P.Size = Size * FMath::FRandRange(0.5f, 1.4f);
		P.Life = Life * FMath::FRandRange(0.6f, 1.2f);
		P.Rise = -980.f;
		P.Spin = FQuat(FMath::VRand(), FMath::FRandRange(0.f, UE_TWO_PI));
	}
}

void ABCVehicleEffects::Mark(const FVector& A, const FVector& B, const FVector& Normal, float Width, float Strength, float Mud)
{
	if (!Asset || !Asset->Track)
	{
		return;
	}
	const FVector Along = B - A;
	const double Length = Along.Size();
	if (Length < 4.0 || Length > 260.0)
	{
		return;
	}
	const FQuat Rotation = FRotationMatrix::MakeFromZX(Normal, Along).ToQuat();
	// Overlaps the last piece a little so that no gaps show in bends. The engine plane is a metre wide.
	const FTransform Pose(Rotation, (A + B) * 0.5 + Normal * 1.2, FVector((Length + 5.0) / 100.0, Width / 100.0, 1.0));
	int32 Index = NextTrack;
	if (TrackCount < MaxTracks)
	{
		Index = TrackMesh->AddInstance(Pose, true);
		++TrackCount;
	}
	else
	{
		TrackMesh->UpdateInstanceTransform(Index, Pose, true, false, true);
	}
	const float Data[3] = { FMath::Clamp(Strength, 0.f, 1.f), FMath::Clamp(Mud, 0.f, 1.f), FMath::FRand() };
	TrackMesh->SetCustomData(Index, MakeArrayView(Data, 3), true);
	NextTrack = (NextTrack + 1) % MaxTracks;
}

void ABCVehicleEffects::Explosion(const FVector& Location, float Scale)
{
	for (int32 i = 0; i < 26; ++i)
	{
		const FVector Out = FMath::VRand();
		// Balls of burning petrol: fire all through, then smoke with a red belly.
		Smoke(Location + Out * 60.0 * Scale, FVector(Out.X, Out.Y, FMath::Abs(Out.Z)) * 620.0 * Scale, FLinearColor(0.02f, 0.018f, 0.016f), 0.95f, 110.f * Scale, FMath::FRandRange(260.f, 460.f) * Scale, FMath::FRandRange(0.8f, 1.7f), 120.f, 2.2f);
	}
	for (int32 i = 0; i < 24; ++i)
	{
		const FVector Out = FMath::VRand();
		Smoke(Location + Out * 90.0 * Scale, FVector(Out.X * 330.0, Out.Y * 330.0, 240.0 + FMath::Abs(Out.Z) * 380.0) * Scale, FLinearColor(0.018f, 0.016f, 0.015f), 0.8f, 190.f * Scale, FMath::FRandRange(520.f, 900.f) * Scale, FMath::FRandRange(3.f, 6.5f), 60.f);
	}
	// A skirt of dust thrown along the ground.
	for (int32 i = 0; i < 14; ++i)
	{
		const float Angle = UE_TWO_PI * i / 14.f;
		Smoke(Location - FVector(0, 0, 45), FVector(FMath::Cos(Angle), FMath::Sin(Angle), 0.08) * 900.0 * Scale, FLinearColor(0.23f, 0.17f, 0.11f), 0.45f, 120.f, 480.f * Scale, 1.9f, 10.f);
	}
	Bits(Location, FVector(0, 0, 520), 900.f * Scale, FLinearColor(1.f, 0.42f, 0.08f), 2.4f, 44, 1.5f, 24.f);
	Bits(Location, FVector(0, 0, 480), 700.f * Scale, FLinearColor(0.02f, 0.02f, 0.02f), 7.f, 26, 3.f, 0.f);
	if (Asset)
	{
		if (const TObjectPtr<UNiagaraSystem>* System = Asset->Systems.Find(TEXT("explosion")))
		{
			UNiagaraFunctionLibrary::SpawnSystemAtLocation(this, System->Get(), Location, FRotator::ZeroRotator, FVector(Scale));
		}
	}
}

void ABCVehicleEffects::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const APlayerController* Player = GetWorld()->GetFirstPlayerController();
	const FVector Eye = Player && Player->PlayerCameraManager ? Player->PlayerCameraManager->GetCameraLocation() : FVector::ZeroVector;
	if (const double Now = GetWorld()->GetTimeSeconds(); Now > NextWind)
	{
		NextWind = Now + 0.5;
		const IBCEnvironmentInterface* Weather = IBCEnvironmentInterface::Get(this);
		Wind = Weather ? Weather->SampleWeather(Eye).Wind : FVector::ZeroVector;
	}
	TickClouds(SmokeMesh, SmokePool, DeltaSeconds, Eye, false);
	TickClouds(FlameMesh, FlamePool, DeltaSeconds, Eye, true);
	TickBits(DeltaSeconds);
}

void ABCVehicleEffects::TickClouds(UInstancedStaticMeshComponent* Component, FPool& Pool, float DeltaSeconds, const FVector& Eye, bool bFlame)
{
	if (Pool.Alive == 0)
	{
		return;
	}
	Pool.Alive = 0;
	const float Drag = FMath::Exp(-(bFlame ? 0.6f : 1.3f) * DeltaSeconds);
	for (int32 i = 0; i < Pool.Items.Num(); ++i)
	{
		FParticle& P = Pool.Items[i];
		if (P.Life <= 0.f)
		{
			continue;
		}
		P.Age += DeltaSeconds;
		const float T = P.Age / P.Life;
		if (T >= 1.f)
		{
			P.Life = 0.f;
			Pool.Poses[i].SetScale3D(Gone);
			continue;
		}
		++Pool.Alive;
		// Smoke ends up going with the wind; a flame stays on what burns.
		const FVector Air = bFlame ? P.Velocity : FVector(Wind.X, Wind.Y, 0.0) * 0.8;
		P.Velocity = Air + (P.Velocity - Air) * Drag + FVector(0, 0, P.Rise * DeltaSeconds);
		P.Location += P.Velocity * DeltaSeconds;

		const FVector ToEye = (Eye - P.Location).GetSafeNormal(UE_SMALL_NUMBER, FVector::ForwardVector);
		float Fade = 1.f;
		if (bFlame)
		{
			// Up, bent by the wind and by the way of the car. Low at first, then it stretches. The picture has its root at the lower edge.
			const FVector Up = (FVector(0.0, 0.0, 330.0) + P.Out * 130.0 + (Wind * 0.7 - P.Velocity).GetClampedToMaxSize(900.0)).GetSafeNormal();
			const double Tall = P.EndSize * FMath::Lerp(0.55f, 1.f, FMath::SmoothStep(0.f, 0.5f, T));
			// The card turns round its own upright axis only, or from above one would see it lying down.
			const FQuat Turn = FRotationMatrix::MakeFromXZ(Up, ToEye).ToQuat();
			Pool.Poses[i] = FTransform(Turn, P.Location + Up * (Tall * 0.47), FVector(Tall / 100.0, P.Size / 100.0, 1.0));
		}
		else
		{
			// Upright within twenty degrees: light falls on it from above, and the fire shines on its lower side.
			const float Size = FMath::Lerp(P.Size, P.EndSize, FMath::Sqrt(T));
			const FQuat Facing = FRotationMatrix::MakeFromZX(ToEye, FVector(0.0, 0.0, 1.0) + ToEye * 0.01).ToQuat() * FQuat(FVector::UpVector, (P.Seed - 0.5f) * 0.7f + T * (P.Seed - 0.5f) * 0.6f);
			Pool.Poses[i] = FTransform(Facing, P.Location, FVector(Size / 100.0));
			// In quickly, out slowly.
			// The black smoke of a fire stays thick for longer than dust.
			// It begins thin at the tip of the flame, without a gap, and thickens as it widens.
			Fade = P.Glow > 0.f ? FMath::Clamp(T * 30.f, 0.f, 1.f) * FMath::Lerp(0.35f, 1.f, FMath::SmoothStep(0.f, 0.25f, T)) * (1.f - T * T) : FMath::Clamp(T * 9.f, 0.f, 1.f) * FMath::Square(1.f - T);
		}
		const float Data[8] = { P.Color.R, P.Color.G, P.Color.B, P.Opacity * Fade, P.Seed, T, P.Age, P.Glow * FMath::Cube(1.f - T) };
		Component->SetCustomData(i, MakeArrayView(Data, 8), false);
	}
	Component->BatchUpdateInstancesTransforms(0, Pool.Poses, true, true, true);
}

void ABCVehicleEffects::TickBits(float DeltaSeconds)
{
	FPool& Pool = BitsPool;
	if (Pool.Alive == 0)
	{
		return;
	}
	Pool.Alive = 0;
	for (int32 i = 0; i < Pool.Items.Num(); ++i)
	{
		FParticle& P = Pool.Items[i];
		if (P.Life <= 0.f)
		{
			continue;
		}
		P.Age += DeltaSeconds;
		if (P.Age >= P.Life)
		{
			P.Life = 0.f;
			Pool.Poses[i].SetScale3D(Gone);
			continue;
		}
		++Pool.Alive;
		P.Velocity.Z += P.Rise * DeltaSeconds;
		P.Location += P.Velocity * DeltaSeconds;
		const FQuat Tumble = FQuat(P.Spin.GetRotationAxis(), P.Age * 11.f) * P.Spin;
		// The engine cube is a metre wide. Sparks are drawn out along their way.
		const FVector Scale = P.Opacity > 0.f ? FVector(P.Size * 3.0, P.Size * 0.4, P.Size * 0.4) / 100.0 : FVector(P.Size, P.Size * 0.7, P.Size * 0.18) / 100.0;
		Pool.Poses[i] = FTransform(P.Opacity > 0.f ? FRotationMatrix::MakeFromX(P.Velocity).ToQuat() : Tumble, P.Location, Scale);
		const float Data[4] = { P.Color.R, P.Color.G, P.Color.B, P.Opacity * (1.f - P.Age / P.Life) };
		BitsMesh->SetCustomData(i, MakeArrayView(Data, 4), false);
	}
	BitsMesh->BatchUpdateInstancesTransforms(0, Pool.Poses, true, true, true);
}
