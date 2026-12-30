#include "BCBuildingDoors.h"

#include "BCCollision.h"
#include "BCEventSubsystem.h"
#include "BCInteractionSettings.h"
#include "BCInteractionStateComponent.h"
#include "BCInteractionSubsystem.h"
#include "BCInteractionTags.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"

namespace
{
	bool Slides(FName Kind)
	{
		return Kind == TEXT("garage") || Kind == TEXT("barn") || Kind == TEXT("dock") || Kind == TEXT("cell");
	}

	float Thickness(FName Kind)
	{
		return Kind == TEXT("vault") ? 28.f : Kind == TEXT("steel") || Kind == TEXT("cell") ? 6.f : 4.5f;
	}

	/** Fraction of the way per second. */
	float Speed(FName Kind)
	{
		return Kind == TEXT("vault") ? 0.35f : Slides(Kind) ? 0.7f : 2.2f;
	}
}

ABCBuildingDoors::ABCBuildingDoors()
{
	bReplicates = false;
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false;
	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	RootComponent = Root;
}

void ABCBuildingDoors::Setup(int32 InPlace)
{
	Place = InPlace;
	const UBCInteractionSubsystem* Service = GetWorld()->GetSubsystem<UBCInteractionSubsystem>();
	if (!Service || !Service->GetPlaces().IsValidIndex(Place))
	{
		return;
	}
	const FBCPlace& Building = Service->GetPlaces()[Place];
	for (int32 Index = 0; Index < Building.Doors.Num(); ++Index)
	{
		if (Building.Doors[Index].bOutside)
		{
			Build(Index);
		}
	}
}

void ABCBuildingDoors::SetInner(bool bOn)
{
	const UBCInteractionSubsystem* Service = GetWorld()->GetSubsystem<UBCInteractionSubsystem>();
	if (bOn == bInner || !Service || !Service->GetPlaces().IsValidIndex(Place))
	{
		return;
	}
	bInner = bOn;
	const FBCPlace& Building = Service->GetPlaces()[Place];
	if (bOn)
	{
		for (int32 Index = 0; Index < Building.Doors.Num(); ++Index)
		{
			if (!Building.Doors[Index].bOutside)
			{
				Build(Index);
			}
		}
		return;
	}
	for (int32 Index = Doors.Num() - 1; Index >= 0; --Index)
	{
		if (!Building.Doors[Doors[Index].Index].bOutside)
		{
			for (const FLeaf& Leaf : Doors[Index].Leaves)
			{
				if (UStaticMeshComponent* Mesh = Leaf.Mesh.Get())
				{
					Components.Remove(Mesh);
					Mesh->DestroyComponent();
				}
			}
			Doors.RemoveAtSwap(Index);
		}
	}
}

void ABCBuildingDoors::Build(int32 DoorIndex)
{
	const UBCInteractionSubsystem* Service = GetWorld()->GetSubsystem<UBCInteractionSubsystem>();
	const FBCDoorInfo& Info = Service->GetPlaces()[Place].Doors[DoorIndex];
	if (Info.Kind == TEXT("arch") || Info.Kind == TEXT("wide"))
	{
		return; // an opening without a door
	}
	FDoor& Door = Doors.AddDefaulted_GetRef();
	Door.Index = DoorIndex;

	const int32 Count = Info.Kind == TEXT("double") ? 2 : 1;
	const float LeafWidth = Info.Width / Count;
	const FVector Along = Info.bAlongY ? FVector(0.f, 1.f, 0.f) : FVector(1.f, 0.f, 0.f);
	for (int32 Index = 0; Index < Count; ++Index)
	{
		FLeaf& Leaf = Door.Leaves.AddDefaulted_GetRef();
		Leaf.Side = Index == 0 ? 1.f : -1.f;
		// The hinge is at the end of the opening; X of the hinge frame points along the closed leaf.
		const FVector Pivot = Info.Local - Along * Leaf.Side * Info.Width * 0.5f;
		Leaf.Hinge = FTransform((Along * Leaf.Side).Rotation(), Pivot);

		UStaticMeshComponent* Mesh = NewObject<UStaticMeshComponent>(this);
		Mesh->SetMobility(EComponentMobility::Movable);
		Mesh->SetupAttachment(Root);
		Mesh->SetCollisionProfileName(BCCollision::Building);
		Mesh->SetCanEverAffectNavigation(false); // people open doors, so paths go through them
		Mesh->SetReceivesDecals(true);
		Service->ApplyDoorArt(Mesh, Info.Kind);
		Mesh->RegisterComponent();
		Components.Add(Mesh);
		Leaf.Mesh = Mesh;

		// Whatever the model's own axes are: its longer side becomes the width, its corner goes to the hinge.
		const FVector Size(LeafWidth, Thickness(Info.Kind), Info.Height);
		if (const UStaticMesh* Model = Mesh->GetStaticMesh())
		{
			const FBox Box = Model->GetBoundingBox();
			const FVector Own = Box.GetSize().ComponentMax(FVector(0.1));
			const bool bTurn = Own.Y > Own.X;
			const FVector Scale(Size.X / (bTurn ? Own.Y : Own.X), 1.0, Size.Z / Own.Z);
			// A stand-in cube also takes its thickness from here; a real door keeps its own.
			const double Depth = Service->IsStandIn(Model) ? Size.Y / (bTurn ? Own.X : Own.Y) : 1.0;
			const FVector MeshScale = bTurn ? FVector(Depth, Scale.X, Scale.Z) : FVector(Scale.X, Depth, Scale.Z);
			const FQuat Turn = bTurn ? FQuat(FVector::UpVector, -UE_DOUBLE_HALF_PI) : FQuat::Identity;
			const FBox Fitted = Box.TransformBy(FTransform(Turn, FVector::ZeroVector, MeshScale));
			Leaf.Fit = FTransform(Turn, FVector(-Fitted.Min.X, -Fitted.GetCenter().Y, -Fitted.Min.Z), MeshScale);
		}
	}
	Refresh(DoorIndex, false);
}

void ABCBuildingDoors::Refresh(int32 DoorIndex, bool bAnimate)
{
	const UBCInteractionSubsystem* Service = GetWorld()->GetSubsystem<UBCInteractionSubsystem>();
	FDoor* Door = Doors.FindByPredicate([DoorIndex](const FDoor& D) { return D.Index == DoorIndex; });
	if (!Service || !Door)
	{
		return;
	}
	const FBCDoorInfo& Info = Service->GetPlaces()[Place].Doors[DoorIndex];
	const uint8 Bits = Service->GetMarkBits(Info.Id);
	const bool bOpen = (Bits & BCDoorBits::Open) != 0;
	const float Goal = !bOpen ? 0.f : (Bits & BCDoorBits::Reverse) != 0 ? -1.f : 1.f;
	if (Goal == Door->Goal && Goal == Door->Now)
	{
		return;
	}
	Door->Goal = Goal;
	if (bAnimate)
	{
		// Out of the way at once: nobody is stopped by a door that another machine already sees open.
		SetSolid(*Door, false);
		Door->SolidIn = 0.35f;
		SetActorTickEnabled(true);
		if (UBCEventSubsystem* Events = UBCEventSubsystem::Get(this))
		{
			Events->Broadcast(BCInteractionTags::FXDoor, nullptr, this, Info.Location + FVector(0.f, 0.f, 100.f), Info.Kind, bOpen ? 1.f : 0.f);
		}
	}
	else
	{
		Door->Now = Goal;
		SetSolid(*Door, Goal == 0.f);
	}
	Pose(*Door);
}

void ABCBuildingDoors::Pose(const FDoor& Door)
{
	const UBCInteractionSubsystem* Service = GetWorld()->GetSubsystem<UBCInteractionSubsystem>();
	const FBCDoorInfo& Info = Service->GetPlaces()[Place].Doors[Door.Index];
	const float Eased = FMath::InterpEaseInOut(0.f, 1.f, FMath::Abs(Door.Now), 2.f) * FMath::Sign(Door.Now);
	for (const FLeaf& Leaf : Door.Leaves)
	{
		UStaticMeshComponent* Mesh = Leaf.Mesh.Get();
		if (!Mesh)
		{
			continue;
		}
		FTransform Swing;
		if (Slides(Info.Kind))
		{
			Swing = FTransform(FVector(-Info.Width * 0.94f * FMath::Abs(Eased), Info.Kind == TEXT("cell") ? 8.f : 14.f, 0.f));
		}
		else
		{
			// Both halves of a double door swing to the same side of the wall.
			const float Way = Info.bAlongY ? -1.f : 1.f;
			Swing = FTransform(FRotator(0.f, 100.f * Eased * Leaf.Side * Way, 0.f));
		}
		Mesh->SetRelativeTransform(Leaf.Fit * Swing * Leaf.Hinge);
	}
}

void ABCBuildingDoors::SetSolid(FDoor& Door, bool bSolid)
{
	Door.bSolid = bSolid;
	for (const FLeaf& Leaf : Door.Leaves)
	{
		if (UStaticMeshComponent* Mesh = Leaf.Mesh.Get())
		{
			Mesh->SetCollisionResponseToChannel(ECC_Pawn, bSolid ? ECR_Block : ECR_Ignore);
			Mesh->SetCollisionResponseToChannel(ECC_Vehicle, bSolid ? ECR_Block : ECR_Ignore);
			Mesh->SetCollisionResponseToChannel(ECC_Camera, bSolid ? ECR_Block : ECR_Ignore);
		}
	}
}

bool ABCBuildingDoors::IsSomebodyIn(const FDoor& Door) const
{
	const UBCInteractionSubsystem* Service = GetWorld()->GetSubsystem<UBCInteractionSubsystem>();
	const FBCDoorInfo& Info = Service->GetPlaces()[Place].Doors[Door.Index];
	const FVector Half = Info.bAlongY ? FVector(22.f, Info.Width * 0.45f, 80.f) : FVector(Info.Width * 0.45f, 22.f, 80.f);
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCDoorway), false, this);
	return GetWorld()->OverlapAnyTestByObjectType(Info.Location + FVector(0.f, 0.f, 100.f), GetActorQuat(), FCollisionObjectQueryParams(ECC_Pawn), FCollisionShape::MakeBox(Half), Params);
}

void ABCBuildingDoors::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);
	const UBCInteractionSubsystem* Service = GetWorld()->GetSubsystem<UBCInteractionSubsystem>();
	if (!Service)
	{
		return;
	}
	bool bBusy = false;
	for (FDoor& Door : Doors)
	{
		if (Door.Now != Door.Goal)
		{
			const FBCDoorInfo& Info = Service->GetPlaces()[Place].Doors[Door.Index];
			Door.Now = FMath::FInterpConstantTo(Door.Now, Door.Goal, DeltaSeconds, Speed(Info.Kind));
			Pose(Door);
			bBusy = true;
		}
		else if (Door.Goal == 0.f && !Door.bSolid)
		{
			bBusy = true;
			if ((Door.SolidIn -= DeltaSeconds) <= 0.f)
			{
				if (IsSomebodyIn(Door))
				{
					Door.SolidIn = 0.25f;
				}
				else
				{
					SetSolid(Door, true);
				}
			}
		}
	}
	if (!bBusy)
	{
		SetActorTickEnabled(false);
	}
}

float ABCBuildingDoors::ReceiveCombatDamage(const FBCDamageInfo& Info)
{
	UBCInteractionSubsystem* Service = GetWorld()->GetSubsystem<UBCInteractionSubsystem>();
	if (GetNetMode() == NM_Client || !Service)
	{
		return 0.f;
	}
	const bool bBlast = Info.Kind == EBCDamageKind::Explosion;
	for (FDoor& Door : Doors)
	{
		const FBCDoorInfo& Data = Service->GetPlaces()[Place].Doors[Door.Index];
		const bool bThis = Info.Component && Door.Leaves.ContainsByPredicate([&Info](const FLeaf& Leaf) { return Leaf.Mesh.Get() == Info.Component; });
		if (!bThis && !(bBlast && FVector::Dist(Data.Location + FVector(0.f, 0.f, 100.f), Info.Location) < 260.f))
		{
			continue;
		}
		if (Data.Kind == TEXT("cell") || Data.Kind == TEXT("vault") || (Data.Kind == TEXT("steel") && !bBlast))
		{
			continue; // vaults are the business of the robbery
		}
		Door.Damage += Info.Amount;
		if (Door.Damage >= UBCInteractionSettings::Get().LockHealth && Service->IsDoorLocked(Data.Id))
		{
			Service->BreakDoor(Data.Id, Info.Instigator);
		}
		if (bThis)
		{
			return Info.Amount;
		}
	}
	return 0.f;
}
