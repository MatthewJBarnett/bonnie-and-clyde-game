#include "BCDestructible.h"

#include "BCCollision.h"
#include "BCCombatFXSubsystem.h"
#include "BCCombatSubsystem.h"
#include "BCCombatTags.h"
#include "BCCombatVisuals.h"
#include "BCCombatWorldComponent.h"
#include "BCFracture.h"
#include "Components/DynamicMeshComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "DynamicMesh/DynamicMesh3.h"
#include "DynamicMesh/DynamicMeshAttributeSet.h"
#include "DynamicMesh/MeshNormals.h"
#include "Engine/OverlapResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "Interfaces/BCBuildingInterface.h"
#include "Materials/MaterialInterface.h"
#include "Net/Core/PushModel/PushModel.h"
#include "Net/UnrealNetwork.h"
#include "PhysicsEngine/AggregateGeom.h"
#include "PhysicsEngine/ConvexElem.h"
#include "TimerManager.h"

namespace
{
	constexpr int32 GMaxBlows = 14;
	constexpr int32 GMaxReplaced = 400;
	const TCHAR* const GBreakPrefix = TEXT("BCBreak.");

	bool BCBreakTag(const UPrimitiveComponent* Component, EBCBreakKind& Kind)
	{
		if (!Component)
		{
			return false;
		}
		for (const FName& Tag : Component->ComponentTags)
		{
			const FString Text = Tag.ToString();
			if (!Text.StartsWith(GBreakPrefix))
			{
				continue;
			}
			const FString Name = Text.RightChop(FCString::Strlen(GBreakPrefix));
			Kind = Name.Equals(TEXT("Door"), ESearchCase::IgnoreCase) ? EBCBreakKind::Door
				: Name.Equals(TEXT("Crate"), ESearchCase::IgnoreCase) ? EBCBreakKind::Crate
				: Name.Equals(TEXT("Wall"), ESearchCase::IgnoreCase) ? EBCBreakKind::Wall : EBCBreakKind::Window;
			return true;
		}
		return false;
	}

	float BCStartHealth(EBCBreakKind Kind)
	{
		switch (Kind)
		{
		case EBCBreakKind::Window: return 45.f;
		case EBCBreakKind::Crate: return 70.f;
		case EBCBreakKind::Door: return 260.f;
		default: return 700.f;
		}
	}

	/** Adds the faces of a piece to a mesh, shifted by Offset, with flat normals and texture coordinates in metres. */
	void BCAppend(UE::Geometry::FDynamicMesh3& Mesh, const FBCShard& Shard, const FVector& Offset)
	{
		UE::Geometry::FDynamicMeshUVOverlay* UVs = Mesh.Attributes()->PrimaryUV();
		for (const TArray<FVector>& Face : Shard.Faces)
		{
			const FVector Normal = FVector::CrossProduct(Face[1] - Face[0], Face[2] - Face[0]).GetSafeNormal();
			const FVector Flat = Normal.GetAbs();
			TArray<int32> Vertices;
			TArray<int32> Elements;
			for (const FVector& P : Face)
			{
				Vertices.Add(Mesh.AppendVertex(P + Offset));
				const FVector2f UV = Flat.X >= Flat.Y && Flat.X >= Flat.Z ? FVector2f(static_cast<float>(P.Y), static_cast<float>(-P.Z))
					: Flat.Y >= Flat.Z ? FVector2f(static_cast<float>(P.X), static_cast<float>(-P.Z)) : FVector2f(static_cast<float>(P.X), static_cast<float>(P.Y));
				Elements.Add(UVs->AppendElement(UV * 0.01f));
			}
			for (int32 Index = 1; Index + 1 < Face.Num(); ++Index)
			{
				// Unreal's triangles are wound clockwise as seen from outside.
				const int32 Triangle = Mesh.AppendTriangle(Vertices[0], Vertices[Index + 1], Vertices[Index]);
				if (Triangle >= 0)
				{
					UVs->SetTriangle(Triangle, UE::Geometry::FIndex3i(Elements[0], Elements[Index + 1], Elements[Index]));
				}
			}
		}
	}

	FKConvexElem BCConvex(const FBCShard& Shard, const FVector& Offset)
	{
		FKConvexElem Convex;
		for (const TArray<FVector>& Face : Shard.Faces)
		{
			for (const FVector& P : Face)
			{
				Convex.VertexData.AddUnique(P + Offset);
			}
		}
		Convex.UpdateElemBox();
		return Convex;
	}

	/**
	 * A point as it looks after travelling over the network (whole millimetres), inside the box. The pieces are cut from this number,
	 * so every machine has to start from the same one, down to the last bit.
	 */
	FVector BCSnap(const FVector& Local, const FVector& HalfExtent)
	{
		const auto Snap = [](double Value, double Half)
		{
			const double Limit = FMath::FloorToDouble(Half * 10.0);
			return FMath::Clamp(FMath::RoundToDouble(Value * 10.0), -Limit, Limit) / 10.0;
		};
		return FVector(Snap(Local.X, HalfExtent.X), Snap(Local.Y, HalfExtent.Y), Snap(Local.Z, HalfExtent.Z));
	}

	void BCFinish(UE::Geometry::FDynamicMesh3& Mesh)
	{
		UE::Geometry::FMeshNormals::InitializeOverlayToPerTriangleNormals(Mesh.Attributes()->PrimaryNormals());
	}
}

ABCDestructible::ABCDestructible()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = true;
	SetNetUpdateFrequency(10.f);
	SetMinNetUpdateFrequency(1.f);
	SetNetCullDistanceSquared(FMath::Square(40000.f));
	NetDormancy = DORM_DormantAll;

	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);
	Whole = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Whole"));
	Whole->SetupAttachment(Root);
	Whole->SetCollisionProfileName(FName(TEXT("BlockAllDynamic")));
	Remains = CreateDefaultSubobject<UDynamicMeshComponent>(TEXT("Remains"));
	Remains->SetupAttachment(Root);
	Remains->SetCollisionProfileName(FName(TEXT("BlockAllDynamic")));
	Remains->CollisionType = ECollisionTraceFlag::CTF_UseSimpleAsComplex;
	Remains->SetVisibility(false);
}

void ABCDestructible::GetLifetimeReplicatedProps(TArray<FLifetimeProperty>& OutLifetimeProps) const
{
	Super::GetLifetimeReplicatedProps(OutLifetimeProps);
	FDoRepLifetimeParams Params;
	Params.bIsPushBased = true;
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCDestructible, Kind, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCDestructible, HalfExtent, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCDestructible, Mesh, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCDestructible, Surface, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCDestructible, bReplaces, Params);
	DOREPLIFETIME_WITH_PARAMS_FAST(ABCDestructible, Breaks, Params);
}

ABCDestructible* ABCDestructible::Make(UWorld* World, EBCBreakKind NewKind, const FTransform& Transform, const FVector& NewHalfExtent, UStaticMesh* NewMesh, UMaterialInterface* Material)
{
	if (!World || World->GetNetMode() == NM_Client)
	{
		return nullptr;
	}
	ABCDestructible* Made = World->SpawnActorDeferred<ABCDestructible>(StaticClass(), Transform, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (Made)
	{
		Made->Kind = NewKind;
		Made->HalfExtent = NewHalfExtent;
		Made->Mesh = NewMesh;
		Made->Surface = Material;
		Made->FinishSpawning(Transform);
	}
	return Made;
}

ABCDestructible* ABCDestructible::FromHit(UPrimitiveComponent* Component, int32 Item, const FVector& Location)
{
	EBCBreakKind NewKind = EBCBreakKind::Window;
	UStaticMeshComponent* Static = Cast<UStaticMeshComponent>(Component);
	if (!Static || !BCBreakTag(Component, NewKind) || !Static->GetStaticMesh())
	{
		return nullptr;
	}
	UWorld* World = Component->GetWorld();
	FTransform At = Static->GetComponentTransform();
	if (UInstancedStaticMeshComponent* Instanced = Cast<UInstancedStaticMeshComponent>(Component))
	{
		if (!Instanced->GetInstanceTransform(Item, At, true))
		{
			return nullptr;
		}
	}
	int32 Count = 0;
	ABCDestructible* Oldest = nullptr;
	for (TActorIterator<ABCDestructible> It(World); It; ++It)
	{
		if (It->bReplaces)
		{
			++Count;
			Oldest = Oldest ? Oldest : *It;
		}
	}
	if (Count >= GMaxReplaced && Oldest)
	{
		Oldest->Destroy();
	}
	const FBoxSphereBounds Bounds = Static->GetStaticMesh()->GetBounds();
	const FTransform Middle(At.GetRotation(), At.TransformPosition(Bounds.Origin));
	ABCDestructible* Made = World->SpawnActorDeferred<ABCDestructible>(StaticClass(), Middle, nullptr, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
	if (!Made)
	{
		return nullptr;
	}
	Made->Kind = NewKind;
	Made->HalfExtent = Bounds.BoxExtent * At.GetScale3D().GetAbs();
	Made->Surface = Static->GetMaterial(0);
	Made->bReplaces = true;
	Made->Source = Component;
	Made->SourceItem = Item;
	Made->SourceTransform = At;
	Made->FinishSpawning(Middle);
	return Made;
}

void ABCDestructible::BreakInstances(UPrimitiveComponent* Component, const FVector& Location, float Radius, AActor* By)
{
	EBCBreakKind Found = EBCBreakKind::Window;
	if (!BCBreakTag(Component, Found) || (Component->GetWorld() && Component->GetWorld()->GetNetMode() == NM_Client))
	{
		return;
	}
	const float Reach = Found == EBCBreakKind::Window ? Radius * 1.4f : Radius;
	TArray<int32> Items;
	if (const UInstancedStaticMeshComponent* Instanced = Cast<UInstancedStaticMeshComponent>(Component))
	{
		Items = Instanced->GetInstancesOverlappingSphere(Location, Reach, true);
	}
	else if (FVector::Dist(Component->Bounds.GetBox().GetClosestPointTo(Location), Location) < Reach)
	{
		Items.Add(INDEX_NONE);
	}
	for (int32 Index = 0; Index < Items.Num() && Index < 24; ++Index)
	{
		if (ABCDestructible* Thing = FromHit(Component, Items[Index], Location))
		{
			const FVector Out = (Thing->GetActorLocation() - Location).GetSafeNormal();
			Thing->Smash(Thing->GetActorLocation() - Out * 20.f, Radius, Out * 700.f, By);
		}
	}
}

FName ABCDestructible::Matter() const
{
	static const FName Glass(TEXT("glass"));
	static const FName Wood(TEXT("wood"));
	static const FName Stone(TEXT("stone"));
	return Kind == EBCBreakKind::Window ? Glass : Kind == EBCBreakKind::Wall ? Stone : Wood;
}

UMaterialInterface* ABCDestructible::InnerMaterial() const
{
	const UBCCombatFXSubsystem* FX = UBCCombatFXSubsystem::Get(this);
	const UBCCombatVisuals* Visuals = FX ? FX->GetVisuals() : nullptr;
	const TObjectPtr<UMaterialInterface>* Found = Visuals ? Visuals->BreakMaterials.Find(Matter()) : nullptr;
	return Found && *Found ? Found->Get() : Surface.Get();
}

void ABCDestructible::BeginPlay()
{
	Super::BeginPlay();
	Health = BCStartHealth(Kind);
	ApplyShape();
	ApplyBreaks();
	if (bReplaces)
	{
		FindSource();
		// The piece it replaces may stream in later than this actor, or stream out and in again.
		GetWorldTimerManager().SetTimer(SourceTimer, this, &ABCDestructible::FindSource, 2.f, true);
	}
}

void ABCDestructible::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	GetWorldTimerManager().ClearTimer(SourceTimer);
	SetSourceHidden(false);
	Super::EndPlay(EndPlayReason);
}

void ABCDestructible::OnRep_Shape()
{
	ApplyShape();
}

void ABCDestructible::OnRep_Breaks()
{
	if (HasActorBegunPlay())
	{
		ApplyBreaks();
	}
}

void ABCDestructible::ApplyShape()
{
	UStaticMesh* Shape = Mesh;
	FVector Scale = FVector::OneVector;
	FVector Offset = FVector::ZeroVector;
	if (!Shape)
	{
		Shape = LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube"));
		Scale = HalfExtent / 50.f;
	}
	else
	{
		Offset = -Shape->GetBounds().Origin;
	}
	const FName Profile(Kind == EBCBreakKind::Window ? BCCollision::Glass : BCCollision::Building);
	Whole->SetCollisionProfileName(Profile);
	Remains->SetCollisionProfileName(Profile);
	if (Breaks.Num() == 0)
	{
		Remains->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	else
	{
		Whole->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	Whole->SetStaticMesh(Shape);
	Whole->SetRelativeScale3D(Scale);
	Whole->SetRelativeLocation(Offset);
	if (Surface)
	{
		Whole->SetMaterial(0, Surface);
	}
}

void ABCDestructible::FindSource()
{
	if (Source.IsValid())
	{
		if (!bSourceHidden)
		{
			SetSourceHidden(true);
		}
		return;
	}
	bSourceHidden = false;
	if (Kind == EBCBreakKind::Window)
	{
		// Panes have bodies only near players, so a distant guest finds them through the buildings instead of an overlap.
		if (const UBCBuildingService* Buildings = UBCBuildingService::Get(this))
		{
			int32 Item = INDEX_NONE;
			UInstancedStaticMeshComponent* Pane = Buildings->FindPiece(GetActorLocation(), FName(TEXT("BCBreak.Window")), Item);
			if (Pane && Pane->GetInstanceTransform(Item, SourceTransform, true))
			{
				SourceItem = Item;
				Source = Pane;
				SetSourceHidden(true);
				return;
			}
		}
	}
	TArray<FOverlapResult> Overlaps;
	FCollisionObjectQueryParams Objects;
	Objects.AddObjectTypesToQuery(ECC_WorldStatic);
	Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
	FCollisionQueryParams Params(FName(TEXT("BCSource")), false);
	Params.AddIgnoredActor(this);
	GetWorld()->OverlapMultiByObjectType(Overlaps, GetActorLocation(), FQuat::Identity, Objects, FCollisionShape::MakeSphere(4.f), Params);
	for (const FOverlapResult& Overlap : Overlaps)
	{
		UPrimitiveComponent* Component = Overlap.GetComponent();
		EBCBreakKind Found = EBCBreakKind::Window;
		if (!BCBreakTag(Component, Found) || Found != Kind)
		{
			continue;
		}
		if (const UInstancedStaticMeshComponent* Instanced = Cast<UInstancedStaticMeshComponent>(Component))
		{
			if (!Instanced->GetInstanceTransform(Overlap.ItemIndex, SourceTransform, true))
			{
				continue;
			}
			SourceItem = Overlap.ItemIndex;
		}
		Source = Component;
		SetSourceHidden(true);
		return;
	}
}

void ABCDestructible::SetSourceHidden(bool bHide)
{
	UPrimitiveComponent* Component = Source.Get();
	if (!Component || bSourceHidden == bHide)
	{
		return;
	}
	bSourceHidden = bHide;
	if (UInstancedStaticMeshComponent* Instanced = Cast<UInstancedStaticMeshComponent>(Component))
	{
		// Removing it would renumber the others, so it goes underground.
		FTransform At = SourceTransform;
		if (bHide)
		{
			At.AddToTranslation(FVector(0.f, 0.f, -200000.f));
			At.SetScale3D(FVector(0.01f));
		}
		Instanced->UpdateInstanceTransform(SourceItem, At, true, true, true);
		return;
	}
	Component->SetVisibility(!bHide, false);
	Component->SetCollisionEnabled(bHide ? ECollisionEnabled::NoCollision : ECollisionEnabled::QueryAndPhysics);
}

float ABCDestructible::ReceiveCombatDamage(const FBCDamageInfo& Info)
{
	if (!HasAuthority() || Info.Amount <= 0.f)
	{
		return 0.f;
	}
	const bool bBullet = Info.Kind == EBCDamageKind::Bullet || Info.Kind == EBCDamageKind::Pellet;
	float Amount = Info.Amount;
	if (Info.Kind == EBCDamageKind::Fire)
	{
		Amount = Kind == EBCBreakKind::Door || Kind == EBCBreakKind::Crate ? Amount : 0.f;
	}
	if (Amount <= 0.f)
	{
		return 0.f;
	}
	Health -= Amount;
	const FVector Push = Info.Direction * (Info.Kind == EBCDamageKind::Explosion ? 800.f : bBullet ? 130.f : 260.f);
	if (Health <= 0.f)
	{
		Smash(Info.Location, 100000.f, Push, Info.Instigator);
		return Amount;
	}
	float Hole = 0.f;
	switch (Kind)
	{
	case EBCBreakKind::Window:
		Hole = bBullet ? 9.f + Amount * 0.12f : 30.f + Amount;
		break;
	case EBCBreakKind::Door:
		Hole = Info.Kind == EBCDamageKind::Pellet && Amount > 45.f ? 13.f : Info.Kind == EBCDamageKind::Explosion ? Amount * 0.8f : 0.f;
		break;
	case EBCBreakKind::Wall:
		Hole = Info.Kind == EBCDamageKind::Explosion && Amount > 60.f ? Amount * 0.6f : 0.f;
		break;
	default:
		break;
	}
	if (Hole > 0.f)
	{
		Smash(Info.Location, Hole, Push, Info.Instigator);
	}
	return Amount;
}

void ABCDestructible::Smash(const FVector& WorldPoint, float Radius, const FVector& Push, AActor* By)
{
	if (!HasAuthority() || Breaks.Num() > GMaxBlows)
	{
		return;
	}
	// Wakes it before anything changes: otherwise the change can be taken for the state everybody already has.
	FlushNetDormancy();
	const UBCCombatSubsystem* Combat = GetWorld()->GetSubsystem<UBCCombatSubsystem>();
	FBCBreak& Blow = Breaks.AddDefaulted_GetRef();
	Blow.Point = BCSnap(GetActorTransform().InverseTransformPosition(WorldPoint), HalfExtent);
	Blow.Radius = Breaks.Num() > GMaxBlows ? 100000.f : Radius;
	Blow.Push = Push;
	Blow.Time = Combat ? static_cast<float>(Combat->GetServerTime()) : 0.f;
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCDestructible, Breaks, this);
	ForceNetUpdate();
	ApplyBreaks();
	UBCCombatWorldComponent::Raise(GetWorld(), BCTags::Event_Combat_Broken, By, this, WorldPoint, Matter(), Radius);
}

void ABCDestructible::Repair()
{
	if (!HasAuthority())
	{
		return;
	}
	if (bReplaces)
	{
		Destroy();
		return;
	}
	FlushNetDormancy();
	Breaks.Reset();
	Health = BCStartHealth(Kind);
	MARK_PROPERTY_DIRTY_FROM_NAME(ABCDestructible, Breaks, this);
	ForceNetUpdate();
	ApplyBreaks();
}

void ABCDestructible::ApplyBreaks()
{
	if (Breaks.Num() < Applied)
	{
		Applied = 0;
		Shards.Reset();
		Gone.Reset();
	}
	if (Breaks.Num() == 0)
	{
		Whole->SetVisibility(true);
		Whole->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Remains->SetVisibility(false);
		Remains->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return;
	}
	if (Applied == Breaks.Num())
	{
		return;
	}
	if (Shards.Num() == 0)
	{
		const FVector First = BCSnap(Breaks[0].Point, HalfExtent);
		const int32 Seed = FMath::RoundToInt(First.X * 10.0) * 73856093 ^ FMath::RoundToInt(First.Y * 10.0) * 19349663 ^ FMath::RoundToInt(First.Z * 10.0) * 83492791;
		const int32 Count = Kind == EBCBreakKind::Window ? 56 : Kind == EBCBreakKind::Wall ? 44 : Kind == EBCBreakKind::Door ? 34 : 26;
		FBCFracture::Cut(HalfExtent, First, Seed, Count, Kind == EBCBreakKind::Window, Matter() == FName(TEXT("wood")) ? 4.f : 1.f, Shards);
		Gone.Init(false, Shards.Num());
		if (Shards.Num() == 0)
		{
			return;
		}
	}
	const UBCCombatSubsystem* Combat = GetWorld()->GetSubsystem<UBCCombatSubsystem>();
	const double Now = Combat ? Combat->GetServerTime() : 0.0;
	UBCCombatFXSubsystem* FX = UBCCombatFXSubsystem::Get(this);
	if (GetNetMode() == NM_DedicatedServer)
	{
		FX = nullptr;
	}

	for (; Applied < Breaks.Num(); ++Applied)
	{
		const FBCBreak& Blow = Breaks[Applied];
		const FVector Point = BCSnap(Blow.Point, HalfExtent);
		const bool bAll = Blow.Radius > 50000.f;
		TArray<int32> Falling;
		int32 Nearest = 0;
		for (int32 Index = 0; Index < Shards.Num(); ++Index)
		{
			if (FVector::DistSquared(Shards[Index].Center, Point) < FVector::DistSquared(Shards[Nearest].Center, Point))
			{
				Nearest = Index;
			}
			// Jagged edges stay in the frame of a shot-out window.
			const bool bStays = bAll && Kind == EBCBreakKind::Window && Shards[Index].bHeld && (Index * 7919) % 100 < 38;
			if (!Gone[Index] && !bStays && (bAll || FVector::DistSquared(Shards[Index].Center, Point) < FMath::Square(Blow.Radius)))
			{
				Gone[Index] = true;
				Falling.Add(Index);
			}
		}
		if (!Gone[Nearest])
		{
			Gone[Nearest] = true;
			Falling.Add(Nearest);
		}
		// Whatever no longer hangs together with the frame falls too.
		TArray<bool> Held;
		Held.Init(false, Shards.Num());
		TArray<int32> Open;
		for (int32 Index = 0; Index < Shards.Num(); ++Index)
		{
			if (!Gone[Index] && Shards[Index].bHeld && Kind != EBCBreakKind::Crate)
			{
				Held[Index] = true;
				Open.Add(Index);
			}
		}
		while (Open.Num() > 0)
		{
			const int32 Index = Open.Pop(EAllowShrinking::No);
			for (const int32 Next : Shards[Index].Neighbours)
			{
				if (!Gone[Next] && !Held[Next])
				{
					Held[Next] = true;
					Open.Add(Next);
				}
			}
		}
		for (int32 Index = 0; Index < Shards.Num(); ++Index)
		{
			if (!Gone[Index] && !Held[Index])
			{
				Gone[Index] = true;
				Falling.Add(Index);
			}
		}
		if (FX && Now - Blow.Time < 2.0)
		{
			const FVector At = GetActorTransform().TransformPosition(Point);
			FX->Break(At, bAll ? HalfExtent : FVector(FMath::Min(static_cast<double>(Blow.Radius), HalfExtent.GetMax())), Matter(), Blow.Push);
			for (int32 Index = 0; Index < Falling.Num() && Index < 26; ++Index)
			{
				Throw(Shards[Falling[Index]], Blow);
			}
		}
	}
	Rebuild();
}

void ABCDestructible::Rebuild()
{
	UE::Geometry::FDynamicMesh3 Built;
	Built.EnableAttributes();
	FKAggregateGeom Shapes;
	for (int32 Index = 0; Index < Shards.Num(); ++Index)
	{
		if (!Gone[Index])
		{
			BCAppend(Built, Shards[Index], FVector::ZeroVector);
			Shapes.ConvexElems.Add(BCConvex(Shards[Index], FVector::ZeroVector));
		}
	}
	Whole->SetVisibility(false);
	Whole->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	if (Built.TriangleCount() == 0)
	{
		Remains->SetVisibility(false);
		Remains->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		return;
	}
	BCFinish(Built);
	Remains->SetMesh(MoveTemp(Built));
	Remains->SetSimpleCollisionShapes(Shapes, true);
	Remains->SetMaterial(0, Surface ? Surface.Get() : InnerMaterial());
	Remains->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
	Remains->SetVisibility(true);
}

void ABCDestructible::Throw(const FBCShard& Shard, const FBCBreak& Blow)
{
	UE::Geometry::FDynamicMesh3 Built;
	Built.EnableAttributes();
	BCAppend(Built, Shard, -Shard.Center);
	BCFinish(Built);
	FKAggregateGeom Shapes;
	Shapes.ConvexElems.Add(BCConvex(Shard, -Shard.Center));

	UDynamicMeshComponent* Piece = NewObject<UDynamicMeshComponent>(this);
	Piece->CollisionType = ECollisionTraceFlag::CTF_UseSimpleAsComplex;
	Piece->SetWorldTransform(FTransform(GetActorQuat(), GetActorTransform().TransformPosition(Shard.Center)));
	Piece->RegisterComponent();
	Piece->SetMesh(MoveTemp(Built));
	Piece->SetSimpleCollisionShapes(Shapes, true);
	Piece->SetMaterial(0, InnerMaterial());
	// Only for show: people and cars pass through, so the pieces never disturb predicted movement.
	Piece->SetCollisionProfileName(FName(BCCollision::DebrisProfile));
	Piece->SetSimulatePhysics(true);
	const FVector Out = (Shard.Center - Blow.Point).GetSafeNormal();
	const float Near = static_cast<float>(FMath::Clamp(1.0 - (Shard.Center - Blow.Point).Size() / 160.0, 0.1, 1.0));
	Piece->SetPhysicsLinearVelocity(FVector(Blow.Push) * Near * FMath::FRandRange(0.5f, 1.1f) + GetActorQuat().RotateVector(Out) * 60.f);
	Piece->SetPhysicsAngularVelocityInDegrees(FMath::VRand() * FMath::FRandRange(30.f, 320.f));

	const TWeakObjectPtr<UDynamicMeshComponent> Weak = Piece;
	FTimerHandle Later;
	GetWorldTimerManager().SetTimer(Later, FTimerDelegate::CreateWeakLambda(this, [Weak]()
	{
		if (Weak.IsValid())
		{
			Weak->DestroyComponent();
		}
	}), FMath::FRandRange(14.f, 26.f), false);
}
