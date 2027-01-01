#include "BCVehicleVisualsComponent.h"

#include "BCCollision.h"
#include "BCEventSubsystem.h"
#include "BCGameFramework.h"
#include "BCLog.h"
#include "BCModelAsset.h"
#include "BCTeamComponent.h"
#include "BCVehicle.h"
#include "BCVehicleEffects.h"
#include "BCVehicleEffectsAsset.h"
#include "BCVehicleHullComponent.h"
#include "BCVehicleMovementComponent.h"
#include "BCVehicleSubsystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/DecalComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/TextRenderComponent.h"
#include "Engine/AssetManager.h"
#include "Engine/CollisionProfile.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/StaticMeshActor.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "HAL/PlatformTime.h"
#include "Interfaces/BCLawInterface.h"
#include "Interfaces/BCSignInterface.h"
#include "MaterialDomain.h"
#include "Materials/Material.h"
#include "Materials/MaterialInterface.h"
#include "Misc/PackageName.h"

namespace
{
	TAutoConsoleVariable<float> CVarCarLevels(TEXT("bc.NoPop.Cars"), 1.5f, TEXT("The distances of 80, 160 and 300 m from which the cars that can be driven are drawn with lighter models, times this. 1: as before."), ECVF_Default);
	TAutoConsoleVariable<float> CVarBeamDust(TEXT("bc.BeamDust"), 1.f, TEXT("How plainly the beams of headlights show in the dust that wheels throw up. 0: only in fog."), ECVF_Default);
	TAutoConsoleVariable<float> CVarDashLight(TEXT("bc.DashLight"), 1.f, TEXT("The small lamp over the dials, which shows the driver's face at night. 0: off."), ECVF_Scalability);

	/** Custom primitive data. 0 to 9 are shared by all master materials (CPD in bc/materials.py); the dents are read by the bent masters of bc/vehicles.py. */
	namespace Slot
	{
		constexpr int32 Dirt = 1;
		constexpr int32 Damage = 2;
		constexpr int32 Light = 3;
		constexpr int32 Paint = 4;
		constexpr int32 UsePaint = 7;
		constexpr int32 Dents = 10;
		/** Which mud: 0 red Texas, 1 white dust, 2 bayou, 3 winter road. bc/vehicles.py. */
		constexpr int32 DirtPlace = 34;
	}

	constexpr int32 GlassGone = 2;

	/** From here on the lighter models, in cm. The third one shows cracks when seen closer than 250 m. */
	constexpr float FarFrom[] = { 8000.f, 16000.f, 30000.f };
	constexpr float NearTo = 7000.f;
	constexpr uint8 PaintedHole = 255;
	constexpr uint8 FixedParts = 255;

	struct FHoleSet { const TCHAR* Names[4]; int32 Count; };
	/** By EBCHoleKind; the letters of assets-src/vehicles/bullets.py. */
	const FHoleSet HoleSets[] = {
		{ { TEXT("hole_entry_a"), TEXT("hole_entry_b"), TEXT("hole_entry_c"), TEXT("hole_entry_d") }, 4 },
		{ { TEXT("hole_pellet_a"), TEXT("hole_pellet_b"), nullptr, nullptr }, 2 },
		{ { TEXT("hole_graze_a"), TEXT("hole_graze_b"), nullptr, nullptr }, 2 },
		{ { TEXT("hole_exit_a"), TEXT("hole_exit_b"), TEXT("hole_exit_c"), nullptr }, 3 },
		{ { TEXT("hole_wood_a"), TEXT("hole_wood_b"), nullptr, nullptr }, 2 },
		{ { TEXT("hole_tyre_a"), TEXT("hole_tyre_b"), nullptr, nullptr }, 2 },
		{ { TEXT("hole_glass_a"), TEXT("hole_glass_b"), TEXT("hole_glass_c"), nullptr }, 3 } };

	/** A car nearer than this to the camera has its model in the same frame, even when that costs a hitch. Ten metres more than the sixty that count. */
	constexpr float TakeNowWithin = 7000.f;

	/** door_fl_glass, glass_front, windscreen... to one of the four panes. */
	int32 PaneFromName(const FString& Name)
	{
		const EBCPart Part = BCVehicles::PartFromName(Name.Replace(TEXT("_glass"), TEXT("")));
		if (BCVehicles::IsGlass(Part))
		{
			return static_cast<int32>(Part) - static_cast<int32>(EBCPart::GlassFront);
		}
		if (!Name.Contains(TEXT("glass")))
		{
			return INDEX_NONE;
		}
		if (Part == EBCPart::DoorFL || Part == EBCPart::DoorRL)
		{
			return 2;
		}
		if (Part == EBCPart::DoorFR || Part == EBCPart::DoorRR)
		{
			return 3;
		}
		return Part == EBCPart::Trunk ? 1 : INDEX_NONE;
	}

	UStaticMesh* EngineMesh(const TCHAR* Path)
	{
		return LoadObject<UStaticMesh>(nullptr, Path);
	}
}

UBCVehicleVisualsComponent::UBCVehicleVisualsComponent()
{
	// Ticked by the vehicle, after it has moved.
	PrimaryComponentTick.bCanEverTick = false;
	SetIsReplicatedByDefault(false);
}

ABCVehicle* UBCVehicleVisualsComponent::GetVehicle() const
{
	return CastChecked<ABCVehicle>(GetOwner());
}

ABCVehicleEffects* UBCVehicleVisualsComponent::GetEffects() const
{
	UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this);
	return Service ? Service->GetEffects() : nullptr;
}

void UBCVehicleVisualsComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (Loading.IsValid())
	{
		Loading->CancelHandle();
		Loading.Reset();
	}
	for (const TSharedPtr<FStreamableHandle>& Handle : Fetching)
	{
		if (Handle.IsValid())
		{
			Handle->CancelHandle();
		}
	}
	Fetching.Reset();
	Super::EndPlay(EndPlayReason);
}

// ---------------------------------------------------------------------------------------------------------------- parts

void UBCVehicleVisualsComponent::ClearParts()
{
	for (TPair<uint16, TObjectPtr<UInstancedStaticMeshComponent>>& Pair : HoleMeshes)
	{
		if (Pair.Value)
		{
			Pair.Value->DestroyComponent();
		}
	}
	HoleMeshes.Reset();
	for (const FLetter& Letter : Letters)
	{
		if (UInstancedStaticMeshComponent* Paint = Letter.Paint.Get())
		{
			Paint->DestroyComponent();
		}
	}
	Letters.Reset();
	if (PlateText)
	{
		PlateText->DestroyComponent();
		PlateText = nullptr;
	}
	for (int32 i = Meshes.Num() - 1; i >= 0; --i)
	{
		if (Meshes[i])
		{
			Meshes[i]->DestroyComponent();
		}
	}
	Meshes.Reset();
	Pieces.Reset();
	Stains.Reset();
}

void UBCVehicleVisualsComponent::Build()
{
	ABCVehicle* Vehicle = GetVehicle();
	const FName Model = Vehicle->GetLook().Model;
	bLive = false;
	LoadedModel = Model;
	if (Loading.IsValid())
	{
		Loading->CancelHandle();
		Loading.Reset();
	}
	for (const TSharedPtr<FStreamableHandle>& Handle : Fetching)
	{
		if (Handle.IsValid())
		{
			Handle->CancelHandle();
		}
	}
	Fetching.Reset();
	for (const TObjectPtr<UStaticMeshComponent>& Far : FarMeshes)
	{
		if (Far)
		{
			Far->DestroyComponent();
		}
	}
	ClearSoot();
	FarMeshes.Reset();
	FarArt.Reset();
	FarArt.SetNum(FarLevels);
	Art = nullptr;
	DamageArt = nullptr;
	BurntArt = nullptr;
	FarLevel = 0;
	bNear = true;
	bFarAsked = bDamageAsked = bBurntAsked = bBurnt = bBoiled = false;
	DirtPlace = INDEX_NONE;
	WreckLift = 0.f;
	for (float& Height : FlatHeight)
	{
		Height = 0.f;
	}
	BuildTeam();

	Ask(Model);
}

/** The lighter car of the game, or the full one of the photographs when nobody has made a lighter one. Null: neither is there. */
static FSoftObjectPath PathOfCar(FName Car)
{
	FSoftObjectPath Path = UBCModelAsset::MakePath(TEXT("vehicles"), Car.ToString() + TEXT("_lite"));
	if (FPackageName::DoesPackageExist(Path.GetLongPackageName()))
	{
		return Path;
	}
	Path = UBCModelAsset::MakePath(TEXT("vehicles"), Car.ToString());
	return FPackageName::DoesPackageExist(Path.GetLongPackageName()) ? Path : FSoftObjectPath();
}

/** What a car lacks to be shown: a mesh, or the material of one. Empty when it is whole. */
static FString WhatIsMissing(const UBCModelAsset& Car)
{
	const UMaterialInterface* Default = UMaterial::GetDefaultMaterial(MD_Surface);
	const FBCModelPart* Body = Car.FindPart(TEXT("body"));
	if (!Body || !Body->Mesh)
	{
		return TEXT("the mesh of its body");
	}
	for (const FBCModelPart& Part : Car.Parts)
	{
		if (!Part.Mesh)
		{
			// A part without a mesh that carries others is only a hinge.
			if (!Car.Parts.ContainsByPredicate([&Part](const FBCModelPart& Other) { return Other.Parent == Part.Name; }))
			{
				return FString::Printf(TEXT("the mesh of %s"), *Part.Name.ToString());
			}
			continue;
		}
		const TArray<FStaticMaterial>& Slots = Part.Mesh->GetStaticMaterials();
		for (const FStaticMaterial& Slot : Slots)
		{
			if (!Slot.MaterialInterface || Slot.MaterialInterface == Default)
			{
				return FString::Printf(TEXT("the material %s of %s"), *Slot.MaterialSlotName.ToString(), *Part.Name.ToString());
			}
		}
	}
	return FString();
}

/** Models that turned out to be broken. Said once each, and never tried again. */
static TSet<FName>& BrokenCars()
{
	static TSet<FName> Set;
	return Set;
}

static bool IsGoodCar(FName Car, const UBCModelAsset* Model)
{
	const FString Missing = Model ? WhatIsMissing(*Model) : FString(TEXT("everything: it could not be loaded"));
	if (Missing.IsEmpty())
	{
		return true;
	}
	if (!BrokenCars().Contains(Car))
	{
		BrokenCars().Add(Car);
		UE_LOG(LogBC, Error, TEXT("Vehicles: %s lacks %s. Another car is shown in its place. Run build_all.py: import_art, vehicles"), *Car.ToString(), *Missing);
	}
	return false;
}

/** The whole car that is most like this one in size. */
static FName FindOtherCar(const FBCVehicleSpec& Spec)
{
	FName Best;
	double Least = UE_DOUBLE_BIG_NUMBER;
	for (const FBCVehicleSpec& Other : FBCVehicleSpec::All())
	{
		if (Other.Id == Spec.Id || Other.bBike != Spec.bBike || Other.bHorse != Spec.bHorse || Other.bTractor != Spec.bTractor || BrokenCars().Contains(Other.Id) || PathOfCar(Other.Id).IsNull())
		{
			continue;
		}
		const double Off = FMath::Abs(Other.Wheelbase() - Spec.Wheelbase()) * 2.0 + (Other.Chassis.GetSize() - Spec.Chassis.GetSize()).GetAbs().X + (Other.Class == Spec.Class ? 0.0 : 25.0) + (Other.bOpenTop == Spec.bOpenTop ? 0.0 : 40.0);
		if (Off < Least)
		{
			Least = Off;
			Best = Other.Id;
		}
	}
	return Best;
}

void UBCVehicleVisualsComponent::Ask(FName Car)
{
	Drawn = Car;
	const FSoftObjectPath Path = BrokenCars().Contains(Car) ? FSoftObjectPath() : PathOfCar(Car);
	if (Path.IsNull())
	{
		if (!BrokenCars().Contains(Car))
		{
			IsGoodCar(Car, nullptr);
		}
		const FName Other = FindOtherCar(GetVehicle()->GetSpec());
		if (!Other.IsNone())
		{
			Ask(Other);
			return;
		}
		// Nothing whole of its kind: rather this one as it is.
		const UBCModelAsset* Broken = Cast<UBCModelAsset>(PathOfCar(Car).TryLoad());
		const FBCModelPart* Body = Broken ? Broken->FindPart(TEXT("body")) : nullptr;
		if (Body && Body->Mesh)
		{
			BuildFromArt(*Broken);
			Refresh();
			return;
		}
		// Boxes are only for a project that has no car at all.
		BuildStandIn();
		Refresh();
		return;
	}
	if (const UBCModelAsset* Ready = Cast<UBCModelAsset>(Path.ResolveObject()))
	{
		if (IsGoodCar(Car, Ready))
		{
			BuildFromArt(*Ready);
			Refresh();
		}
		else
		{
			Ask(Car);
		}
		return;
	}
	// Until the model is there the boxes give the car a shape for bullets and hands. Nobody sees them.
	BuildStandIn();
	HideStandIn(true);
	bUnseen = true;
	Refresh();
	TWeakObjectPtr<UBCVehicleVisualsComponent> Weak(this);
	const FName Model = LoadedModel;
	Loading = UAssetManager::GetStreamableManager().RequestAsyncLoad(Path, FStreamableDelegate::CreateLambda([Weak, Model, Car]()
	{
		UBCVehicleVisualsComponent* This = Weak.Get();
		if (This && !This->Art && This->LoadedModel == Model && This->Drawn == Car && This->IsRegistered())
		{
			This->Arrived();
		}
	}), FStreamableManager::AsyncLoadHighPriority);
	const UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this);
	if (Service && Service->GetViewDistance(GetOwner()->GetActorLocation()) < TakeNowWithin)
	{
		TakeNow();
	}
}

void UBCVehicleVisualsComponent::Arrived()
{
	const UBCModelAsset* Loaded = Cast<UBCModelAsset>(PathOfCar(Drawn).ResolveObject());
	bLive = false;
	if (IsGoodCar(Drawn, Loaded))
	{
		BuildFromArt(*Loaded);
		Refresh();
	}
	else
	{
		Ask(Drawn);
	}
}

void UBCVehicleVisualsComponent::TakeNow()
{
	const TSharedPtr<FStreamableHandle> Handle = Loading;
	if (Art || !Handle.IsValid() || Handle->HasLoadCompleted() || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const double Began = FPlatformTime::Seconds();
	const FName Car = Drawn;
	Handle->WaitUntilComplete();
	if (!Art && Drawn == Car)
	{
		Arrived();
	}
	UE_LOG(LogBC, Log, TEXT("Vehicles: waited %.0f ms for the model of %s, close to the camera"), (FPlatformTime::Seconds() - Began) * 1000.0, *Car.ToString());
}

void UBCVehicleVisualsComponent::BuildFromArt(const UBCModelAsset& Model)
{
	bUnseen = false;
	ClearParts();
	Art = &Model;
	ABCVehicle* Vehicle = GetVehicle();
	const TMap<FName, UStaticMeshComponent*> Made = Model.CreateComponents(Vehicle, Vehicle->GetVisualRoot(), UCollisionProfile::NoCollision_ProfileName);
	for (const FBCModelPart& Part : Model.Parts)
	{
		if (UStaticMeshComponent* const* Mesh = Made.Find(Part.Name))
		{
			AddPiece(*Mesh, Part.Name);
		}
	}
}

void UBCVehicleVisualsComponent::BuildTeam()
{
	const bool bWants = GetVehicle()->GetSpec().bHorse && GetNetMode() != NM_DedicatedServer;
	if (Team && !bWants)
	{
		Team->DestroyComponent();
		Team = nullptr;
	}
	else if (!Team && bWants)
	{
		Team = NewObject<UBCTeamComponent>(GetOwner(), NAME_None, RF_Transient);
		Team->RegisterComponent();
	}
}

void UBCVehicleVisualsComponent::HideStandIn(bool bHide)
{
	for (const FPiece& Piece : Pieces)
	{
		if (UStaticMeshComponent* Mesh = Piece.Mesh.Get())
		{
			Mesh->SetHiddenInGame(bHide);
		}
	}
}

void UBCVehicleVisualsComponent::BuildStandIn()
{
	ClearParts();
	ABCVehicle* Vehicle = GetVehicle();
	const FBCVehicleSpec& Spec = Vehicle->GetSpec();
	UStaticMesh* Cube = EngineMesh(TEXT("/Engine/BasicShapes/Cube.Cube"));
	UStaticMesh* Cylinder = EngineMesh(TEXT("/Engine/BasicShapes/Cylinder.Cylinder"));
	const ABCVehicleEffects* Effects = GetEffects();
	UMaterialInterface* Surface = Effects && Effects->GetAsset() ? Effects->GetAsset()->StandIn.Get() : nullptr;

	auto Add = [&](FName Name, UStaticMesh* Mesh, const FTransform& Pose)
	{
		UStaticMeshComponent* Component = NewObject<UStaticMeshComponent>(Vehicle, MakeUniqueObjectName(Vehicle, UStaticMeshComponent::StaticClass(), Name));
		Component->SetStaticMesh(Mesh);
		Component->SetMobility(EComponentMobility::Movable);
		Component->SetCollisionProfileName(UCollisionProfile::NoCollision_ProfileName);
		Component->SetRelativeTransform(Pose);
		if (Surface)
		{
			Component->SetMaterial(0, Surface);
		}
		Component->SetupAttachment(Vehicle->GetVisualRoot());
		Component->RegisterComponent();
		AddPiece(Component, Name);
	};
	auto AddBox = [&](FName Name, const FBox& Box)
	{
		Add(Name, Cube, FTransform(FQuat::Identity, Box.GetCenter(), Box.GetSize() / 100.0));
	};
	const double Bonnet = Spec.Cabin.Max.X;
	AddBox(TEXT("body"), FBox(FVector(Spec.Chassis.Min.X, Spec.Chassis.Min.Y + 14.0, Spec.Chassis.Min.Z), FVector(Bonnet, Spec.Chassis.Max.Y - 14.0, Spec.Chassis.Max.Z)));
	AddBox(TEXT("roof"), Spec.Cabin);
	AddBox(TEXT("hood"), FBox(FVector(Bonnet, -32.0, Spec.Chassis.Min.Z + 12.0), FVector(Spec.LampOffset.X - 6.0, 32.0, Spec.Chassis.Max.Z - 4.0)));
	for (int32 i = 0; i < Spec.NumWheels(); ++i)
	{
		const EBCPart Part = static_cast<EBCPart>(static_cast<int32>(EBCPart::WheelFL) + (Spec.bBike && i == 1 ? 2 : i));
		const double Size = Spec.Radius(i) / 50.0;
		Add(BCVehicles::PartName(Part), Cylinder, FTransform(FQuat(FVector::ForwardVector, UE_HALF_PI), Spec.Wheels[i], FVector(Size, Size, Spec.WheelWidth / 100.0)));
	}
	if (!Spec.bBike)
	{
		for (int32 Side = -1; Side <= 1; Side += 2)
		{
			AddBox(Side < 0 ? TEXT("lamp_l") : TEXT("lamp_r"), FBox::BuildAABB(FVector(Spec.LampOffset.X, Spec.LampOffset.Y * Side, Spec.LampOffset.Z), FVector(9.0, 11.0, 11.0)));
		}
	}
}

void UBCVehicleVisualsComponent::AddPiece(UStaticMeshComponent* Mesh, FName Name)
{
	if (!Mesh)
	{
		return;
	}
	const FString Text = Name.ToString();
	FPiece Piece;
	Piece.Mesh = Mesh;
	Piece.Part = BCVehicles::PartFromName(Text);
	Piece.Pane = PaneFromName(Text);
	Piece.Rest = Mesh->GetRelativeTransform();
	Piece.InCar = Mesh->GetComponentTransform().GetRelativeTransform(GetVehicle()->GetVisualRoot()->GetComponentTransform());
	Piece.Name = Text.ToLower();
	Piece.Whole = Mesh->GetStaticMesh();
	if (Mesh->GetStaticMesh())
	{
		Piece.Box = Mesh->GetStaticMesh()->GetBoundingBox().TransformBy(Piece.InCar);
	}

	// The origin of a door is its hinge. The body of the door lies behind a front hinge and before a rear one.
	const FVector Centre = Mesh->GetStaticMesh() ? Mesh->GetStaticMesh()->GetBounds().Origin : FVector::ZeroVector;
	if (BCVehicles::IsDoor(Piece.Part))
	{
		const bool bLeft = Piece.Part == EBCPart::DoorFL || Piece.Part == EBCPart::DoorRL;
		Piece.Swing = (bLeft ? 66.f : -66.f) * (Centre.X < 0.0 ? 1.f : -1.f);
	}
	else if (Piece.Part == EBCPart::Hood)
	{
		Piece.Swing = Centre.X >= 0.0 ? 42.f : -42.f;
	}
	else if (Piece.Part == EBCPart::Trunk)
	{
		Piece.Swing = Centre.X <= 0.0 ? -55.f : 55.f;
	}
	SetCollision(*Mesh);
	Mesh->SetReceivesDecals(false);
	Meshes.Add(Mesh);
	Pieces.Add(Piece);
}

void UBCVehicleVisualsComponent::SetCollision(UStaticMeshComponent& Mesh) const
{
	// Bullets, eyes, prompts and thrown things meet the real shape. Physics and walking people meet the simple boxes instead.
	Mesh.SetCollisionEnabled(Mesh.GetStaticMesh() ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
	Mesh.SetCollisionObjectType(ECC_Vehicle);
	Mesh.SetCollisionResponseToAllChannels(ECR_Ignore);
	Mesh.SetCollisionResponseToChannel(ECC_Visibility, ECR_Block);
	Mesh.SetCollisionResponseToChannel(BCCollision::Weapon, ECR_Block);
	Mesh.SetCollisionResponseToChannel(BCCollision::Interaction, ECR_Block);
	Mesh.SetCollisionResponseToChannel(BCCollision::Sight, ECR_Block);
	Mesh.SetCollisionResponseToChannel(BCCollision::Projectile, ECR_Block);
	Mesh.SetGenerateOverlapEvents(false);
	Mesh.SetCanEverAffectNavigation(false);
}

const UBCVehicleVisualsComponent::FPiece* UBCVehicleVisualsComponent::FindMain(EBCPart Part) const
{
	return Pieces.FindByPredicate([Part](const FPiece& Piece) { return Piece.Part == Part && Piece.Mesh.IsValid(); });
}

EBCPart UBCVehicleVisualsComponent::FindPart(const UActorComponent* Component) const
{
	const FPiece* Piece = Component ? Pieces.FindByPredicate([Component](const FPiece& Item) { return Item.Mesh.Get() == Component; }) : nullptr;
	if (!Piece)
	{
		return EBCPart::Other;
	}
	return Piece->Pane != INDEX_NONE ? static_cast<EBCPart>(static_cast<int32>(EBCPart::GlassFront) + Piece->Pane) : Piece->Part;
}

bool UBCVehicleVisualsComponent::HasPart(EBCPart Part) const
{
	return FindMain(Part) != nullptr;
}

UStaticMeshComponent* UBCVehicleVisualsComponent::FindNamedPart(const TCHAR* Name) const
{
	const FPiece* Piece = Art ? Pieces.FindByPredicate([Name](const FPiece& Item) { return Item.Name == Name; }) : nullptr;
	return Piece ? Piece->Mesh.Get() : nullptr;
}

bool UBCVehicleVisualsComponent::GetMark(FName Name, FTransform& OutPose) const
{
	return Art && Art->GetSocketTransform(Name, OutPose);
}

FTransform UBCVehicleVisualsComponent::GetPartTransform(EBCPart Part) const
{
	const FPiece* Piece = FindMain(Part);
	FTransform Pose = Piece ? Piece->Mesh->GetComponentTransform() : GetOwner()->GetActorTransform();
	// Sizes stay in centimetres whatever the scale of a stand-in.
	Pose.SetScale3D(FVector::OneVector);
	return Pose;
}

bool UBCVehicleVisualsComponent::GetPointOnPart(EBCPart Part, const FVector& AtRest, FVector& OutWorld) const
{
	const FPiece* Piece = Art ? FindMain(Part) : nullptr;
	if (!Piece || !Piece->bShown || !Piece->Mesh.IsValid())
	{
		return false;
	}
	OutWorld = Piece->Mesh->GetComponentTransform().TransformPosition(Piece->InCar.InverseTransformPosition(AtRest));
	return true;
}

FBox UBCVehicleVisualsComponent::GetPartBox(EBCPart Part) const
{
	FBox Out(ForceInit);
	for (const FPiece& Piece : Pieces)
	{
		const EBCPart Mine = Piece.Pane != INDEX_NONE ? static_cast<EBCPart>(static_cast<int32>(EBCPart::GlassFront) + Piece.Pane) : Piece.Part;
		if (Mine == Part && Piece.Mesh.IsValid() && Piece.Box.IsValid)
		{
			Out += Piece.Box;
		}
	}
	return Out;
}

bool UBCVehicleVisualsComponent::TraceBack(const FVector& From, const FVector& To, FHitResult& OutHit, EBCPart& OutPart) const
{
	FCollisionQueryParams Params(SCENE_QUERY_STAT(BCBulletExit), true);
	bool bFound = false;
	for (const FPiece& Piece : Pieces)
	{
		UStaticMeshComponent* Mesh = Piece.Mesh.Get();
		FHitResult Hit;
		if (Mesh && Piece.bShown && Mesh->LineTraceComponent(Hit, From, To, Params) && !Hit.bStartPenetrating && (!bFound || Hit.Distance < OutHit.Distance))
		{
			OutHit = Hit;
			OutPart = Piece.Pane != INDEX_NONE ? static_cast<EBCPart>(static_cast<int32>(EBCPart::GlassFront) + Piece.Pane) : Piece.Part;
			bFound = true;
		}
	}
	return bFound;
}

// ---------------------------------------------------------------------------------------------------------------- state

void UBCVehicleVisualsComponent::Refresh()
{
	bLive = false;
	ConditionChanged();
	PushPaint();
	RefreshDents();
	RefreshHoles();

	const ABCVehicle* Vehicle = GetVehicle();
	const FPiece* Plate = FindMain(EBCPart::Plate);
	if (Plate && !bBurnt && GetNetMode() != NM_DedicatedServer)
	{
		if (!PlateText)
		{
			PlateText = NewObject<UTextRenderComponent>(GetOwner(), NAME_None, RF_Transient);
			PlateText->SetMobility(EComponentMobility::Movable);
			PlateText->SetupAttachment(Plate->Mesh.Get());
			PlateText->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			PlateText->SetHorizontalAlignment(EHTA_Center);
			PlateText->SetVerticalAlignment(EVRTA_TextCenter);
			PlateText->SetWorldSize(9.5f);
			PlateText->SetCastShadow(false);
			// The plate looks backwards when it hangs at the tail, as the law asks.
			const FBox Box = Plate->Mesh->GetStaticMesh() ? Plate->Mesh->GetStaticMesh()->GetBoundingBox() : FBox(FVector(-1), FVector(1));
			const bool bRear = Plate->InCar.GetLocation().X + Box.GetCenter().X < 0.0;
			PlateText->SetRelativeLocation(FVector(bRear ? Box.Min.X - 0.15 : Box.Max.X + 0.15, Box.GetCenter().Y, Box.GetCenter().Z));
			PlateText->SetRelativeRotation(FRotator(0.0, bRear ? 180.0 : 0.0, 0.0));
			PlateText->RegisterComponent();
		}
		PlateText->SetText(FText::FromString(Vehicle->GetLook().Plate));
		PlateText->SetTextRenderColor(FColor(226, 214, 170));
	}
	RefreshLetters();
	bLive = true;
}

void UBCVehicleVisualsComponent::PushPaint()
{
	// Dirt is of the place where it was picked up.
	const uint8 Now = GetVehicle()->GetCondition().Dirt;
	if (DirtPlace == INDEX_NONE || Now > DirtThen)
	{
		DirtPlace = PlaceOfDirt();
	}
	DirtThen = Now;
	for (const TObjectPtr<UStaticMeshComponent>& Far : FarMeshes)
	{
		if (Far)
		{
			PaintMesh(*Far, EBCPart::Body);
		}
	}
	for (const FPiece& Piece : Pieces)
	{
		if (UStaticMeshComponent* Mesh = Piece.Mesh.Get())
		{
			PaintMesh(*Mesh, Piece.Part);
		}
		if (UStaticMeshComponent* Cracks = Piece.Cracks.Get())
		{
			PaintMesh(*Cracks, Piece.Part);
		}
	}
}

int32 UBCVehicleVisualsComponent::PlaceOfDirt() const
{
	const ABCVehicle* Vehicle = GetVehicle();
	const ABCGameState* State = GetWorld()->GetGameState<ABCGameState>();
	const int32 Month = (FDateTime(1932, 3, 1) + FTimespan::FromDays(State ? State->GetDateDay() : 60)).GetMonth();
	if (Month == 12 || Month <= 2)
	{
		return 3;
	}
	const IBCLawInterface* Law = IBCLawInterface::Get(this);
	const FName Region = Law ? Law->GetRegion(Vehicle->GetActorLocation()) : NAME_None;
	if (Region == TEXT("louisiana") || Region == TEXT("arkansas"))
	{
		return 2;
	}
	return Vehicle->GetWetness() > 0.3f ? 0 : 1;
}

void UBCVehicleVisualsComponent::PaintMesh(UStaticMeshComponent& Mesh, EBCPart Part) const
{
	const ABCVehicle* Vehicle = GetVehicle();
	const FBCVehicleCondition& State = Vehicle->GetCondition();
	const bool bFender = Part >= EBCPart::FenderFL && Part <= EBCPart::FenderRR;
	// The fire goes from the hood backwards: at first only hood and front fenders blacken, the back last. A burnt-out car is black all over.
	const float Late = Part == EBCPart::Hood || Part == EBCPart::LampL || Part == EBCPart::LampR || Part == EBCPart::BumperF ? 0.f : Part == EBCPart::FenderFL || Part == EBCPart::FenderFR ? 0.12f
		: Part == EBCPart::DoorFL || Part == EBCPart::DoorFR ? 0.3f : Part == EBCPart::DoorRL || Part == EBCPart::DoorRR ? 0.42f : Part == EBCPart::FenderRL || Part == EBCPart::FenderRR || Part == EBCPart::Trunk || Part == EBCPart::BumperR ? 0.5f : 0.34f;
	const float Burn = FMath::Clamp((State.Burn / 255.f * 1.25f - Late) / (1.25f - Late), 0.f, 1.f);
	// Paint blisters and turns to soot; what is left of it is rust.
	const FLinearColor Colour = FMath::Lerp(FLinearColor(bFender ? Vehicle->GetLook().Fender : Vehicle->GetLook().Paint), FLinearColor(0.012f, 0.0105f, 0.0095f), FMath::Min(1.f, Burn * 1.15f));
	// The burnt model is painted as it is: no more soot on top of it. The far one is the sound car, and needs it.
	const bool bPainted = bBurnt && !FarMeshes.Contains(&Mesh);
	// Dry dust never hides the paint: on Main Street every car had become the same brown thing. Mud may. BCTrafficVisual does the same.
	const float Shows = DirtPlace == 0 || DirtPlace == 2 ? 0.9f : 0.55f;
	Mesh.SetCustomPrimitiveDataFloat(Slot::Dirt, FMath::Min(1.f, Shows * State.Dirt / 255.f + (bPainted ? 0.f : Burn * 0.4f)));
	Mesh.SetCustomPrimitiveDataFloat(Slot::Damage, bPainted ? 0.f : FMath::Clamp((1.f - State.Health / 255.f) * 0.55f + Burn, 0.f, 1.f));
	Mesh.SetCustomPrimitiveDataFloat(Slot::DirtPlace, static_cast<float>(FMath::Max(DirtPlace, 0)));
	Mesh.SetCustomPrimitiveDataVector3(Slot::Paint, FVector(Colour.R, Colour.G, Colour.B));
	Mesh.SetCustomPrimitiveDataFloat(Slot::UsePaint, 1.f);
}

void UBCVehicleVisualsComponent::RefreshDents()
{
	PushDents();
	RefreshSteps();
}

void UBCVehicleVisualsComponent::PushDents()
{
	if (bBurnt)
	{
		return;
	}
	const TArray<FBCDent>& Dents = GetVehicle()->GetDents();
	const FBox& Chassis = GetVehicle()->GetSpec().Chassis;
	const FVector Middle = Chassis.GetCenter();
	const FVector Half = Chassis.GetExtent().ComponentMax(FVector(1.0));
	// Where the metal goes: from the end or the side that was hit straight in, from a corner across.
	const auto Inward = [&Middle, &Half](const FVector& At)
	{
		const FVector Out = (At - Middle) / Half;
		const auto Steep = [](double Value) { return -FMath::Sign(Value) * FMath::Pow(FMath::Min(FMath::Abs(Value), 1.5), 4.0); };
		return FVector(Steep(Out.X), Steep(Out.Y), Steep(Out.Z) * 0.4).GetSafeNormal(1.e-6, FVector(0.0, 0.0, -1.0));
	};
	// The place in whole centimetres, and behind the point one part of the way, from -1 to 1. DENT_OFFSET in bc/vehicles.py takes it apart again.
	const auto Pack = [](double Place, double Way) { return static_cast<float>(FMath::RoundToDouble(Place) + 0.5 + FMath::Clamp(Way, -1.0, 1.0) * 0.49); };
	TArray<float> Data;
	for (const FPiece& Piece : Pieces)
	{
		UStaticMeshComponent* Mesh = Piece.Mesh.Get();
		if (!Mesh || BCVehicles::IsWheel(Piece.Part))
		{
			continue;
		}
		Data.Init(0.f, BCVehicles::MaxDents * 4);
		for (int32 i = 0; i < FMath::Min(Dents.Num(), BCVehicles::MaxDents); ++i)
		{
			// Each part bends in its own space: a dented door stays dented when it opens.
			const FVector Local = Piece.InCar.InverseTransformPosition(FVector(Dents[i].X, Dents[i].Y, Dents[i].Z));
			const FVector Way = Piece.InCar.InverseTransformVectorNoScale(Inward(FVector(Dents[i].X, Dents[i].Y, Dents[i].Z)));
			Data[i * 4] = Pack(Local.X, Way.X);
			Data[i * 4 + 1] = Pack(Local.Y, Way.Y);
			Data[i * 4 + 2] = Pack(Local.Z, Way.Z);
			// Radius in whole centimetres, depth behind the point: 20 cm deep is 0.40.
			// A ruined mesh is bent already: the same blow must not count twice.
			Data[i * 4 + 3] = Dents[i].Radius + FMath::Min(Dents[i].Depth, static_cast<uint8>(45)) / (Piece.Broken == TEXT("d2") ? 100.f : 50.f);
		}
		Mesh->SetCustomPrimitiveDataFloatArray(Slot::Dents, Data);
	}
}

void UBCVehicleVisualsComponent::RefreshHoles()
{
	bHolesDirty = true;
}

void UBCVehicleVisualsComponent::RebuildHoles()
{
	bHolesDirty = false;
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	for (const TPair<uint16, TObjectPtr<UInstancedStaticMeshComponent>>& Pair : HoleMeshes)
	{
		if (Pair.Value)
		{
			Pair.Value->ClearInstances();
		}
	}
	const ABCVehicleEffects* Effects = GetEffects();
	const UBCModelAsset* HoleModel = Effects ? Effects->GetHoleArt() : nullptr;
	UMaterialInterface* Painted = Effects && Effects->GetAsset() ? Effects->GetAsset()->BulletHole.Get() : nullptr;
	for (const FBCBulletHole& Hole : GetVehicle()->GetHoles())
	{
		const EBCPart Part = static_cast<EBCPart>(FMath::Min<int32>(Hole.GetPart(), BCVehicles::NumParts - 1));
		const bool bGlass = BCVehicles::IsGlass(Part);
		if (bGlass && GetVehicle()->GetCondition().GlassState(static_cast<int32>(Part) - static_cast<int32>(EBCPart::GlassFront)) == GlassGone)
		{
			continue;
		}
		if (Part != EBCPart::Body && (Shown.Missing & BCVehicles::Bit(Part)) != 0)
		{
			continue;
		}
		const FPiece* Piece = FindMain(Part);
		UStaticMeshComponent* Sheet = Piece ? Piece->Mesh.Get() : nullptr;
		// Everything that is bolted on shares its components; doors, lids and wheels have their own.
		const bool bFixed = !Sheet || (Piece->Swing == 0.f && !BCVehicles::IsWheel(Part) && Part != EBCPart::SteeringWheel && Sheet->GetAttachParent() == GetVehicle()->GetVisualRoot());
		// Same choice on every machine. A part of its own has one letter, which halves the number of components.
		const int32 Sum = bFixed ? FMath::Abs(Hole.X * 7 + Hole.Y * 13 + Hole.Z * 29) : static_cast<int32>(Part);
		const int32 Kind = FMath::Clamp(static_cast<int32>(Hole.GetKind()), 0, static_cast<int32>(UE_ARRAY_COUNT(HoleSets)) - 1);
		const int32 Letter = Sum % HoleSets[Kind].Count;
		const FBCModelPart* Shape = HoleModel ? HoleModel->FindPart(FName(HoleSets[Kind].Names[Letter])) : nullptr;
		UStaticMesh* Mesh = Shape ? Shape->Mesh.Get() : nullptr;
		if (!Mesh && (!Painted || Kind == static_cast<int32>(EBCHoleKind::Tyre)))
		{
			continue;
		}
		const uint8 MeshId = Mesh ? static_cast<uint8>(Kind * 4 + Letter) : PaintedHole;
		TObjectPtr<UInstancedStaticMeshComponent>& Holes = HoleMeshes.FindOrAdd(static_cast<uint16>((bFixed ? FixedParts : static_cast<uint8>(Part)) | (MeshId << 8)));
		if (!Holes)
		{
			USceneComponent* Parent = bFixed ? GetVehicle()->GetVisualRoot() : static_cast<USceneComponent*>(Sheet);
			Holes = NewObject<UInstancedStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
			Holes->SetStaticMesh(Mesh ? Mesh : EngineMesh(TEXT("/Engine/BasicShapes/Plane.Plane")));
			Holes->SetMobility(EComponentMobility::Movable);
			Holes->SetupAttachment(Parent);
			// The hole keeps its size on scaled stand-ins.
			Holes->SetUsingAbsoluteScale(true);
			Holes->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Holes->SetCanEverAffectNavigation(false);
			Holes->SetCastShadow(false);
			if (!Mesh)
			{
				Holes->SetNumCustomDataFloats(2);
				Holes->SetMaterial(0, Painted);
			}
			Holes->RegisterComponent();
		}
		FVector Normal = FVector(Hole.NX, Hole.NY, Hole.NZ).GetSafeNormal(UE_SMALL_NUMBER, FVector::UpVector);
		FVector At = FVector(Hole.X, Hole.Y, Hole.Z) / BCVehicles::HoleScale;
		FQuat Rotation = FRotationMatrix::MakeFromZ(Normal).ToQuat() * FQuat(FVector::UpVector, Hole.Turn / 256.0 * UE_DOUBLE_TWO_PI);
		if (Sheet && !bGlass && !Piece->Broken.IsEmpty())
		{
			// The part has another mesh than when it was hit, up to 12 cm away: look for the sheet along the old normal.
			const FTransform Space = GetPartTransform(Part);
			FHitResult Hit;
			const FCollisionQueryParams Params(SCENE_QUERY_STAT(BCHoleOnSheet), true);
			if (Sheet->LineTraceComponent(Hit, Space.TransformPosition(At + Normal * 14.0), Space.TransformPosition(At - Normal * 16.0), Params) && !Hit.bStartPenetrating)
			{
				At = Space.InverseTransformPosition(Hit.ImpactPoint);
				const FVector Now = Space.InverseTransformVectorNoScale(Hit.ImpactNormal).GetSafeNormal();
				if (FVector::DotProduct(Now, Normal) > 0.3)
				{
					Rotation = FQuat::FindBetweenNormals(Normal, Now) * Rotation;
					Normal = Now;
				}
			}
			else if (Piece->Broken == TEXT("d2") || BCVehicles::IsWheel(Part))
			{
				// Torn away there: better no hole than one in the air.
				continue;
			}
		}
		At += Normal * (Mesh ? 0.05 : 0.15);
		if (bFixed && Piece)
		{
			FTransform InCar = Piece->InCar;
			InCar.SetScale3D(FVector::OneVector);
			At = InCar.TransformPosition(At);
			Rotation = InCar.GetRotation() * Rotation;
		}
		if (Mesh)
		{
			// True size: only the calibre makes a difference.
			Holes->AddInstance(FTransform(Rotation, At, FVector(FMath::Clamp(Hole.Size / 19.0, 0.8, 1.4))), false);
			continue;
		}
		// Chipped paint reaches about three times as far as the bullet is wide; cracks in glass much further.
		const int32 Index = Holes->AddInstance(FTransform(Rotation, At, FVector(Hole.Size * 0.1 * (bGlass ? 13.0 : 3.2) / 100.0)), false);
		const float Data[2] = { bGlass ? 1.f : 0.f, Hole.Turn / 256.f };
		Holes->SetCustomData(Index, MakeArrayView(Data, 2), true);
	}
	ApplyVisibility();
}

void UBCVehicleVisualsComponent::ConditionChanged()
{
	ABCVehicle* Vehicle = GetVehicle();
	const FBCVehicleCondition Old = Shown;
	Shown = Vehicle->GetCondition();
	ABCVehicleEffects* Effects = bLive && GetNetMode() != NM_DedicatedServer ? GetEffects() : nullptr;
	UBCEventSubsystem* Events = Effects ? GetWorld()->GetSubsystem<UBCEventSubsystem>() : nullptr;
	const FVector Velocity = Vehicle->GetVelocity();
	auto Sound = [&](const TCHAR* Tag, FName Name, const FVector& At, float Amount)
	{
		if (!Events)
		{
			return;
		}
		FBCEvent Event;
		Event.Id = FGameplayTag::RequestGameplayTag(FName(Tag), false);
		Event.Target = Vehicle;
		Event.Position = At;
		Event.Name = Name;
		Event.Amount = Amount;
		if (Event.Id.IsValid())
		{
			Events->Broadcast(Event);
		}
	};

	for (FPiece& Piece : Pieces)
	{
		UStaticMeshComponent* Mesh = Piece.Mesh.Get();
		if (!Mesh)
		{
			continue;
		}
		const uint32 Bit = BCVehicles::Bit(Piece.Part);
		const bool bMissing = Piece.Part != EBCPart::Other && Piece.Part != EBCPart::Body && (Shown.Missing & Bit) != 0;
		const bool bPaneGone = Piece.Pane != INDEX_NONE && Shown.GlassState(Piece.Pane) == GlassGone;
		if (bMissing && (Old.Missing & Bit) == 0 && Effects)
		{
			ThrowPart(Piece);
			Sound(TEXT("BC.Event.VehicleFX.Part"), BCVehicles::PartName(Piece.Part), Mesh->GetComponentLocation(), 1.f);
		}
		if (bPaneGone && Old.GlassState(Piece.Pane) != GlassGone && Effects)
		{
			const FVector At = Mesh->Bounds.Origin;
			Effects->Bits(At, Velocity * 0.6, 170.f, FLinearColor(0.35f, 0.42f, 0.4f), 1.6f, 26, 1.1f, 0.f);
			Sound(TEXT("BC.Event.VehicleFX.Impact"), TEXT("glass"), At, 1.f);
		}
		// Glass that belongs to a lost door goes with it.
		const USceneComponent* Parent = Mesh->GetAttachParent();
		const bool bParentLost = Pieces.ContainsByPredicate([&](const FPiece& Item) { return Item.Mesh.Get() == Parent && Item.Part != EBCPart::Body && Item.Part != EBCPart::Other && (Shown.Missing & BCVehicles::Bit(Item.Part)) != 0; });
		const bool bShow = !bMissing && !bPaneGone && !bParentLost;
		if (Piece.bShown != bShow)
		{
			Piece.bShown = bShow;
			Mesh->SetCollisionEnabled(bShow && Mesh->GetStaticMesh() ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		}
	}
	// 240 is 0.94: the water has come out. The stain stays until somebody washes the car.
	bBoiled = Shown.Heat >= 240 || (bBoiled && Shown.Dirt > 3);
	if (GetNetMode() != NM_DedicatedServer && !bBurntAsked && (Shown.Has(BCVehicleFlag::Burning) || (Shown.Has(BCVehicleFlag::Wrecked) && Shown.Burn == 255)))
	{
		// Asked for while it still burns, so that nothing hitches when it goes up. TickVisuals puts it on show.
		bBurntAsked = true;
		Fetch(Drawn.ToString() + TEXT("_burnt"), [](UBCVehicleVisualsComponent& Me, const UBCModelAsset& Model) { Me.BurntArt = &Model; });
	}
	bHolesDirty |= Shown.Missing != Old.Missing || Shown.Glass != Old.Glass;
	RefreshSteps();
	ApplyVisibility();

	if (Effects)
	{
		const uint8 Popped = static_cast<uint8>(Shown.Flat & ~Old.Flat);
		for (int32 i = 0; i < Vehicle->GetSpec().NumWheels(); ++i)
		{
			if ((Popped >> i) & 1)
			{
				const FVector At = Vehicle->GetActorTransform().TransformPosition(Vehicle->GetSpec().Wheels[i]);
				Effects->Smoke(At, FVector(0, 0, 60), FLinearColor(0.3f, 0.26f, 0.2f), 0.4f, 25.f, 110.f, 0.8f, 20.f);
				Effects->Bits(At, Velocity * 0.5, 260.f, FLinearColor(0.015f, 0.015f, 0.015f), 2.5f, 8, 0.9f, 0.f);
				Sound(TEXT("BC.Event.VehicleFX.Impact"), TEXT("tyre"), At, 1.f);
			}
		}
		for (const EBCPart Door : { EBCPart::DoorFL, EBCPart::DoorFR, EBCPart::DoorRL, EBCPart::DoorRR })
		{
			const uint32 Bit = BCVehicles::Bit(Door);
			if (((Shown.Open ^ Old.Open) & Bit) != 0)
			{
				Sound(TEXT("BC.Event.VehicleFX.Door"), BCVehicles::PartName(Door), GetPartTransform(Door).GetLocation(), (Shown.Open & Bit) != 0 ? 1.f : 0.f);
			}
		}
		if (Shown.Has(BCVehicleFlag::Wrecked) && !Old.Has(BCVehicleFlag::Wrecked))
		{
			BurntSeconds = 0.01f;
			// A fire that has come to its end leaves a wreck without a blast, see ABCVehicle::TickFire.
			if (!Old.Has(BCVehicleFlag::Burning) || Old.Burn < 235)
			{
				Effects->Explosion(Vehicle->GetActorLocation() + FVector(0, 0, 70), Vehicle->GetSpec().bFuelCargo ? 1.7f : 1.f);
				Sound(TEXT("BC.Event.VehicleFX.Explosion"), Vehicle->GetSpec().Id, Vehicle->GetActorLocation(), 1.f);
			}
		}
		if (Shown.Has(BCVehicleFlag::Horn) && !Old.Has(BCVehicleFlag::Horn))
		{
			// For the heads of the people in the street: Vehicle.Horn is raised on the server alone, so a guest's town did not hear it.
			Sound(TEXT("BC.Event.VehicleFX.Horn"), Vehicle->GetSpec().Id, Vehicle->GetActorLocation(), 1.f);
		}
		if (Shown.Health + 6 < Old.Health)
		{
			Sound(TEXT("BC.Event.VehicleFX.Impact"), TEXT("metal"), Vehicle->GetActorLocation(), FMath::Clamp((Old.Health - Shown.Health) / 60.f, 0.1f, 1.f));
		}
	}
	if (Shown.Dirt != Old.Dirt || Shown.Burn != Old.Burn || Shown.Health != Old.Health)
	{
		PushPaint();
	}
}

// ---------------------------------------------------------------------------------------------------------------- broken parts and distance

bool UBCVehicleVisualsComponent::Fetch(const FString& Model, TFunction<void(UBCVehicleVisualsComponent&, const UBCModelAsset&)> Then)
{
	const FSoftObjectPath Path = UBCModelAsset::MakePath(TEXT("vehicles"), Model);
	if (const UBCModelAsset* Ready = Cast<UBCModelAsset>(Path.ResolveObject()))
	{
		Then(*this, *Ready);
		return true;
	}
	if (!FPackageName::DoesPackageExist(Path.GetLongPackageName()))
	{
		return false;
	}
	TWeakObjectPtr<UBCVehicleVisualsComponent> Weak(this);
	const FName Car = LoadedModel;
	Fetching.Add(UAssetManager::GetStreamableManager().RequestAsyncLoad(Path, FStreamableDelegate::CreateLambda([Weak, Path, Car, Then]()
	{
		UBCVehicleVisualsComponent* This = Weak.Get();
		const UBCModelAsset* Loaded = Cast<UBCModelAsset>(Path.ResolveObject());
		if (This && Loaded && This->LoadedModel == Car && This->IsRegistered())
		{
			Then(*This, *Loaded);
		}
	})));
	return true;
}

UStaticMeshComponent* UBCVehicleVisualsComponent::AddExtra(UStaticMesh* Mesh, USceneComponent* Parent, const FTransform& Pose, EBCPart Paint)
{
	UStaticMeshComponent* Extra = NewObject<UStaticMeshComponent>(GetOwner(), NAME_None, RF_Transient);
	Extra->SetStaticMesh(Mesh);
	Extra->SetMobility(EComponentMobility::Movable);
	Extra->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Extra->SetCanEverAffectNavigation(false);
	Extra->SetReceivesDecals(false);
	Extra->SetupAttachment(Parent);
	Extra->SetRelativeTransform(Pose);
	Extra->RegisterComponent();
	PaintMesh(*Extra, Paint);
	return Extra;
}

const FBCModelPart* UBCVehicleVisualsComponent::FindBroken(const FPiece& Piece, const FString& Suffix) const
{
	if (!DamageArt || Suffix.IsEmpty())
	{
		return nullptr;
	}
	// The importer takes the panes out of a part and calls them <part>_glass: door_fl_d1_glass goes with door_fl_d1.
	const bool bPaneOfPart = Piece.Name.EndsWith(TEXT("_glass"));
	const bool bPane = Piece.Name.StartsWith(TEXT("glass"));
	const FString Stem = bPaneOfPart ? Piece.Name.LeftChop(6) : Piece.Name;
	return DamageArt->FindPart(FName(*(Stem + TEXT("_") + Suffix + (bPaneOfPart || bPane ? TEXT("_glass") : TEXT("")))));
}

void UBCVehicleVisualsComponent::RefreshSteps()
{
	const ABCVehicle* Vehicle = GetVehicle();
	const TArray<FBCDent>& Dents = Vehicle->GetDents();
	if (bBurnt || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	if (!DamageArt)
	{
		const bool bHurt = Dents.Num() > 0 || Shown.Glass != 0 || Shown.Flat != 0 || Shown.LampsOut != 0 || bBoiled;
		if (bHurt && !bDamageAsked)
		{
			bDamageAsked = true;
			Fetch(Drawn.ToString() + TEXT("_damage"), [](UBCVehicleVisualsComponent& Me, const UBCModelAsset& Model)
			{
				Me.DamageArt = &Model;
				Me.RefreshSteps();
				Me.ApplyVisibility();
			});
		}
		return;
	}

	// How much the dents have done to each part. Vehicle space, the sound part.
	int32 Hood = 0;
	int32 Body = 0;
	for (FPiece& Piece : Pieces)
	{
		float Hurt = 0.f;
		if (Piece.Box.IsValid)
		{
			for (const FBCDent& Dent : Dents)
			{
				const double Gap = FMath::Sqrt(Piece.Box.ComputeSquaredDistanceToPoint(FVector(Dent.X, Dent.Y, Dent.Z)));
				Hurt += static_cast<float>(Dent.Depth * FMath::Clamp(1.0 - Gap / FMath::Max<double>(Dent.Radius, 25.0), 0.0, 1.0));
			}
		}
		const int32 Now = Hurt >= 22.f ? 2 : Hurt >= 9.f ? 1 : 0;
		// Never better until it is repaired, which takes all dents away.
		Piece.Step = Dents.IsEmpty() ? 0 : FMath::Max(Piece.Step, Now);
		Hood = Piece.Name.StartsWith(TEXT("hood")) ? FMath::Max(Hood, Piece.Step) : Hood;
		Body = Piece.Name == TEXT("body") ? Piece.Step : Body;
	}
	const FBCDent* Deepest = nullptr;
	for (const FBCDent& Dent : Dents)
	{
		Deepest = !Deepest || Dent.Depth > Deepest->Depth ? &Dent : Deepest;
	}
	// On the trucks the buckets of the lamps and the fenders are part of the body.
	const bool bFenders = DamageArt->FindPart(TEXT("fender_fl_d1")) != nullptr;

	bool bChanged = false;
	for (FPiece& Piece : Pieces)
	{
		UStaticMeshComponent* Mesh = Piece.Mesh.Get();
		if (!Mesh)
		{
			continue;
		}
		const FString Stem = Piece.Name.EndsWith(TEXT("_glass")) ? Piece.Name.LeftChop(6) : Piece.Name;
		const bool bPane = Piece.Name.StartsWith(TEXT("glass"));
		int32 Step = Stem.StartsWith(TEXT("hood")) ? Hood : Piece.Step;
		if (Piece.Pane != INDEX_NONE)
		{
			Step = FMath::Min(Shown.GlassState(Piece.Pane), 2);
		}
		FString Suffix = Step >= 2 ? TEXT("d2") : Step == 1 ? TEXT("d1") : TEXT("");

		if (BCVehicles::IsWheel(Piece.Part))
		{
			const int32 Corner = static_cast<int32>(Piece.Part) - static_cast<int32>(EBCPart::WheelFL);
			const int32 Wheel = Vehicle->GetSpec().bBike ? Corner / 2 : Corner;
			Suffix.Reset();
			if (((Shown.Flat >> Wheel) & 1) != 0)
			{
				static const TCHAR* const Fenders[] = { TEXT("fender_fl"), TEXT("fender_fr"), TEXT("fender_rl"), TEXT("fender_rr") };
				const FPiece* Fender = bFenders ? Pieces.FindByPredicate([Corner](const FPiece& Item) { return Item.Name == Fenders[Corner]; }) : nullptr;
				const bool bBent = Fender && Fender->Step >= 2;
				Suffix = bBent ? TEXT("d2") : bRolling[Wheel] ? TEXT("d1r") : TEXT("d1");
			}
		}
		else if (Piece.Part >= EBCPart::LampL && Piece.Part <= EBCPart::TailR)
		{
			const bool bOut = ((Shown.LampsOut >> (static_cast<int32>(Piece.Part) - static_cast<int32>(EBCPart::LampL))) & 1) != 0;
			const bool bCrushed = bFenders ? Piece.Step >= 2 : Body >= 2 && Piece.Part <= EBCPart::LampR;
			Suffix = bCrushed ? TEXT("d2") : bOut ? TEXT("d1") : TEXT("");
		}
		else if ((Piece.Part == EBCPart::BumperF || Piece.Part == EBCPart::BumperR) && Step == 1 && Deepest && Deepest->Y > 0)
		{
			Suffix = TEXT("d1r");
		}
		if (Stem != Piece.Name)
		{
			// The pane in a door or a lamp goes with what it sits in, and that comes first in the list.
			const FPiece* Host = Pieces.FindByPredicate([&Stem](const FPiece& Item) { return Item.Name == Stem; });
			Suffix = Host ? Host->Broken : FString();
		}

		const FBCModelPart* Found = FindBroken(Piece, Suffix);
		if (!Found && Suffix == TEXT("d1r"))
		{
			Suffix = TEXT("d1");
			Found = FindBroken(Piece, Suffix);
		}
		if (!Found && Suffix == TEXT("d2") && !bPane && Stem == Piece.Name)
		{
			Suffix = TEXT("d1");
			Found = FindBroken(Piece, Suffix);
		}
		// No pane left in a ruined door: then nothing hangs in the air either.
		const bool bPaneLost = !Found && !Suffix.IsEmpty() && Stem != Piece.Name && DamageArt->FindPart(FName(*(Stem + TEXT("_") + Suffix)));
		if (!Found && !bPaneLost)
		{
			Suffix.Reset();
		}
		if (Suffix == Piece.Broken)
		{
			continue;
		}
		Piece.Broken = Suffix;
		bChanged = true;
		bHolesDirty |= GetVehicle()->GetHoles().Num() > 0;
		UStaticMesh* Wanted = bPaneLost ? nullptr : Found ? Found->Mesh.Get() : Piece.Whole.Get();
		Mesh->SetStaticMesh(Wanted);
		Mesh->SetCollisionEnabled(Piece.bShown && Wanted ? ECollisionEnabled::QueryOnly : ECollisionEnabled::NoCollision);
		if (BCVehicles::IsWheel(Piece.Part))
		{
			const int32 Corner = static_cast<int32>(Piece.Part) - static_cast<int32>(EBCPart::WheelFL);
			const int32 Wheel = Vehicle->GetSpec().bBike ? Corner / 2 : Corner;
			FlatHeight[Wheel] = Found && Wanted ? static_cast<float>(-Wanted->GetBoundingBox().Min.Z) : 0.f;
			WheelContact[0] = FVector::ZeroVector;
		}
		if (UStaticMeshComponent* Old = Piece.Cracks.Get())
		{
			Meshes.Remove(Old);
			Old->DestroyComponent();
			Piece.Cracks.Reset();
		}
		if (bPane && !Suffix.IsEmpty())
		{
			// The stars and splinters are solid; they hang on the pane.
			const FBCModelPart* Solid = DamageArt->FindPart(FName(*(Piece.Name + TEXT("_") + Suffix)));
			if (Solid && Solid->Mesh)
			{
				UStaticMeshComponent* Cracks = AddExtra(Solid->Mesh, Mesh, FTransform::Identity, Piece.Part);
				Meshes.Add(Cracks);
				Piece.Cracks = Cracks;
			}
		}
	}
	if (bChanged)
	{
		PushDents();
	}
	RefreshStains();
}

void UBCVehicleVisualsComponent::RefreshStains()
{
	if (!bBoiled || !DamageArt)
	{
		for (const FStain& Stain : Stains)
		{
			if (UStaticMeshComponent* Mesh = Stain.Mesh.Get())
			{
				Meshes.Remove(Mesh);
				Mesh->DestroyComponent();
			}
		}
		Stains.Reset();
		return;
	}
	if (Stains.Num() > 0)
	{
		return;
	}
	const TPair<const TCHAR*, const TCHAR*> Rows[] = { TPair<const TCHAR*, const TCHAR*>(TEXT("stain_boil"), TEXT("body")), TPair<const TCHAR*, const TCHAR*>(TEXT("hood_boil"), TEXT("hood")), TPair<const TCHAR*, const TCHAR*>(TEXT("hood_l_boil"), TEXT("hood_l")), TPair<const TCHAR*, const TCHAR*>(TEXT("hood_r_boil"), TEXT("hood_r")) };
	for (const TPair<const TCHAR*, const TCHAR*>& Row : Rows)
	{
		const FBCModelPart* Part = DamageArt->FindPart(FName(Row.Key));
		const int32 Host = Pieces.IndexOfByPredicate([&Row](const FPiece& Item) { return Item.Name == Row.Value && Item.Mesh.IsValid(); });
		if (Part && Part->Mesh && Host != INDEX_NONE)
		{
			FStain& Stain = Stains.AddDefaulted_GetRef();
			Stain.Host = Host;
			Stain.Mesh = AddExtra(Part->Mesh, Pieces[Host].Mesh.Get(), DamageArt->GetPartTransform(Part->Name).GetRelativeTransform(Pieces[Host].InCar), Pieces[Host].Part);
			Meshes.Add(Stain.Mesh.Get());
		}
	}
}

void UBCVehicleVisualsComponent::RefreshLetters()
{
	// The other vans and trucks have a name in their model. The whiskey truck has the best reason of all to look like somebody's delivery van.
	const ABCVehicle* Vehicle = GetVehicle();
	UBCSignServiceBase* Signs = GetNetMode() == NM_DedicatedServer || !Art || bBurnt || Letters.Num() > 0 || Drawn != TEXT("truck_moonshine") ? nullptr : UBCSignServiceBase::Get(this);
	if (!Signs)
	{
		return;
	}
	const int32 Seed = static_cast<int32>(FCrc::StrCrc32(*Vehicle->GetLook().Plate));
	for (int32 Host = 0; Host < Pieces.Num(); ++Host)
	{
		const FPiece& Piece = Pieces[Host];
		if (!Piece.Mesh.IsValid() || (Piece.Name != TEXT("door_fl") && Piece.Name != TEXT("door_fr")))
		{
			continue;
		}
		// The flat of the door below its window, in the space of the car: measured in the model.
		const double Side = Piece.Box.GetCenter().Y < 0.0 ? -1.0 : 1.0;
		const FTransform Middle(FRotator(0.0, 90.0 * Side, 0.0), FVector(20.0, 70.2 * Side, 104.0));
		FLetter Letter;
		Letter.Host = Host;
		Letter.Paint = Signs->AddLettering(*Piece.Mesh, Middle.GetRelativeTransform(Piece.InCar), FVector2D(42.0, 30.0), EBCLettering::VanDoor, Seed);
		Letters.Add(Letter);
	}
	ApplyVisibility();
}

void UBCVehicleVisualsComponent::UpdateDetail(float Distance)
{
	if (!bFarAsked && Distance > 6000.f)
	{
		bFarAsked = true;
		for (int32 Level = 0; Level < FarLevels; ++Level)
		{
			Fetch(FString::Printf(TEXT("%s_far%d"), *Drawn.ToString(), Level + 1), [Level](UBCVehicleVisualsComponent& Me, const UBCModelAsset& Model) { Me.FarArt[Level] = &Model; });
		}
	}
	// A tenth of slack, so that nothing flickers on the line.
	const float Further = FMath::Clamp(CVarCarLevels.GetValueOnGameThread(), 0.5f, 4.f);
	int32 Want = 0;
	for (int32 Level = 0; Level < FarLevels; ++Level)
	{
		Want = Distance > FarFrom[Level] * Further * (FarLevel > Level ? 0.9f : 1.f) ? Level + 1 : Want;
	}
	const bool bSpecial = bBurnt || Shown.Open != 0 || Shown.Missing != 0 || Shown.Burn > 0 || Shown.Has(BCVehicleFlag::Burning) || Pieces.ContainsByPredicate([](const FPiece& Piece) { return Piece.Step >= 2; });
	Want = bSpecial && Want == 1 ? 0 : Want;
	while (Want > 0 && !(FarArt.IsValidIndex(Want - 1) && FarArt[Want - 1]))
	{
		--Want;
	}
	const bool bClose = Distance < NearTo * (bNear ? 1.1f : 1.f);
	if (Want == FarLevel && bClose == bNear)
	{
		return;
	}
	bNear = bClose;
	if (Want != FarLevel)
	{
		ShowFar(Want);
	}
	ApplyVisibility();
}

void UBCVehicleVisualsComponent::ShowFar(int32 Level)
{
	FarLevel = Level;
	// The wheels that were hidden have not turned: let them find the ground again.
	WheelContact[0] = FVector::ZeroVector;
	if (Level == 0)
	{
		return;
	}
	static const TCHAR* const Names[] = { TEXT("body"), TEXT("wheel_fl"), TEXT("wheel_fr"), TEXT("wheel_rl"), TEXT("wheel_rr") };
	static const TCHAR* const BikeNames[] = { TEXT("body"), TEXT("wheel_f"), TEXT("wheel_r"), TEXT(""), TEXT("") };
	const bool bBike = GetVehicle()->GetSpec().bBike;
	const UBCModelAsset* Model = FarArt[Level - 1];
	const bool bFresh = FarMeshes.IsEmpty();
	for (int32 Index = 0; Index < 5; ++Index)
	{
		const FBCModelPart* Part = Model->FindPart(FName(bBike ? BikeNames[Index] : Names[Index]));
		UStaticMesh* Mesh = Part ? Part->Mesh.Get() : nullptr;
		FarRest[Index] = Part ? Model->GetPartTransform(Part->Name) : FTransform::Identity;
		if (bFresh)
		{
			UStaticMeshComponent* Far = AddExtra(Mesh, GetVehicle()->GetVisualRoot(), FarRest[Index], EBCPart::Body);
			FarMeshes.Add(Far);
			PaintMesh(*Far, EBCPart::Body);
		}
		else if (FarMeshes[Index])
		{
			FarMeshes[Index]->SetStaticMesh(Mesh);
			FarMeshes[Index]->SetRelativeTransform(FarRest[Index]);
		}
	}
}

void UBCVehicleVisualsComponent::ApplyVisibility()
{
	const auto Show = [](UStaticMeshComponent* Mesh, bool bShow)
	{
		if (Mesh && Mesh->GetVisibleFlag() != bShow)
		{
			Mesh->SetVisibility(bShow, false);
		}
	};
	const bool bParts = FarLevel == 0;
	const bool bOpen = GetVehicle()->GetSpec().bOpenTop;
	for (const FPiece& Piece : Pieces)
	{
		// In an open car everybody sees the seats from afar.
		const bool bInside = Piece.Name == TEXT("engine") || (!bOpen && (Piece.Part == EBCPart::SteeringWheel || Piece.Part == EBCPart::Interior));
		const bool bSeen = bParts && (bNear || !bInside);
		// A pane that is shot out leaves its splinters, when there are any.
		const bool bSplinters = Piece.Pane != INDEX_NONE && Piece.Name.StartsWith(TEXT("glass")) && Piece.Broken == TEXT("d2") && (Shown.Missing & BCVehicles::Bit(Piece.Part)) == 0;
		const USceneComponent* Parent = Piece.Mesh.IsValid() ? Piece.Mesh->GetAttachParent() : nullptr;
		const FPiece* Host = bSplinters ? Pieces.FindByPredicate([Parent](const FPiece& Item) { return Item.Mesh.Get() == Parent; }) : nullptr;
		const bool bShow = bSeen && (Piece.bShown || (bSplinters && (!Host || Host->bShown)));
		Show(Piece.Mesh.Get(), bShow);
		Show(Piece.Cracks.Get(), bShow);
	}
	for (const FStain& Stain : Stains)
	{
		Show(Stain.Mesh.Get(), bParts && Pieces.IsValidIndex(Stain.Host) && Pieces[Stain.Host].bShown && Pieces[Stain.Host].Broken != TEXT("d2"));
	}
	for (const FLetter& Letter : Letters)
	{
		// A door that is badly bent has lost its flat, and the paint on it.
		Show(Letter.Paint.Get(), bParts && Pieces.IsValidIndex(Letter.Host) && Pieces[Letter.Host].bShown && Pieces[Letter.Host].Step == 0);
	}
	for (const TObjectPtr<UStaticMeshComponent>& Far : FarMeshes)
	{
		Show(Far.Get(), !bParts);
	}
	for (const TPair<uint16, TObjectPtr<UInstancedStaticMeshComponent>>& Pair : HoleMeshes)
	{
		const EBCPart Part = static_cast<EBCPart>(Pair.Key & 0xFF);
		// The shared ones leave out what is lost when they are built.
		const bool bGone = static_cast<uint8>(Part) == FixedParts ? false : (Part != EBCPart::Body && (Shown.Missing & BCVehicles::Bit(Part)) != 0) || (BCVehicles::IsGlass(Part) && Shown.GlassState(static_cast<int32>(Part) - static_cast<int32>(EBCPart::GlassFront)) == GlassGone);
		Show(Pair.Value.Get(), bParts && bNear && !bGone);
	}
	if (PlateText)
	{
		PlateText->SetVisibility(bParts && bNear && (Shown.Missing & BCVehicles::Bit(EBCPart::Plate)) == 0);
	}
}

void UBCVehicleVisualsComponent::ThrowPart(const FPiece& Piece)
{
	// Scenery for this machine alone; that the part is missing is what everybody agrees on.
	UStaticMeshComponent* From = Piece.Mesh.Get();
	const ABCVehicle* Vehicle = GetVehicle();
	if (!From || !From->GetStaticMesh() || Piece.Pane != INDEX_NONE)
	{
		return;
	}
	FActorSpawnParameters Params;
	Params.ObjectFlags = RF_Transient;
	Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
	const FTransform Pose = From->GetComponentTransform();
	AStaticMeshActor* Part = GetWorld()->SpawnActor<AStaticMeshActor>(Pose.GetLocation(), Pose.Rotator(), Params);
	if (!Part)
	{
		return;
	}
	Part->SetReplicates(false);
	Part->SetMobility(EComponentMobility::Movable);
	Part->SetLifeSpan(60.f);
	UStaticMeshComponent* Mesh = Part->GetStaticMeshComponent();
	Mesh->SetStaticMesh(From->GetStaticMesh());
	Mesh->SetWorldScale3D(Pose.GetScale3D());
	for (int32 i = 0; i < From->GetNumMaterials(); ++i)
	{
		Mesh->SetMaterial(i, From->GetMaterial(i));
	}
	PaintMesh(*Mesh, Piece.Part);
	Mesh->SetCollisionProfileName(BCCollision::DebrisProfile);
	Mesh->SetSimulatePhysics(true);
	const FVector Away = (Mesh->Bounds.Origin - Vehicle->GetActorLocation()).GetSafeNormal();
	Mesh->SetPhysicsLinearVelocity(Vehicle->GetVelocity() * 0.8 + Away * 160.0 + FVector(0, 0, 220.0));
	Mesh->SetPhysicsAngularVelocityInRadians(FMath::VRand() * 5.0);
}

// ---------------------------------------------------------------------------------------------------------------- every frame

void UBCVehicleVisualsComponent::TickVisuals(float DeltaSeconds)
{
	TickLids(DeltaSeconds);
	if (GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	const UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this);
	const float Distance = Service ? Service->GetViewDistance(GetOwner()->GetActorLocation()) : 0.f;
	if (bUnseen && !Art && (!Loading.IsValid() || Loading->HasLoadCompleted() || Loading->WasCanceled()))
	{
		// Its model came while nobody was there to take it, or never will. An unseen car that is solid must not last.
		bUnseen = false;
		Arrived();
	}
	else if (!Art && Loading.IsValid() && Distance < TakeNowWithin)
	{
		// Made far away, and here before its model: no car without a body within sixty metres.
		TakeNow();
	}
	UpdateDetail(Distance);
	if (bBurnt && !Shown.Has(BCVehicleFlag::Wrecked))
	{
		// Somebody has repaired what nobody can repair: a test, or a new game with the same car.
		Build();
	}
	if (BurntArt && !bBurnt && Shown.Has(BCVehicleFlag::Wrecked) && Shown.Burn == 255 && (BurntSeconds <= 0.f || BurntSeconds > 0.25f || Distance > 16000.f))
	{
		// The fireball hides the change. Whoever comes later finds the wreck as it is.
		bBurnt = true;
		BuildFromArt(*BurntArt);
		Refresh();
	}
	if (bHolesDirty && bNear && FarLevel == 0)
	{
		RebuildHoles();
	}
	if (Distance > 40000.f)
	{
		return;
	}
	TickWheels(DeltaSeconds, Distance);
	TickLamps(DeltaSeconds, Distance);
	if (Distance < 16000.f)
	{
		TickEffects(DeltaSeconds, Distance);
	}
}

void UBCVehicleVisualsComponent::TickWheels(float DeltaSeconds, float Distance)
{
	const ABCVehicle* Vehicle = GetVehicle();
	const FBCVehicleSpec& Spec = Vehicle->GetSpec();
	const float Speed = Vehicle->GetForwardSpeed();
	const bool bStill = Vehicle->GetMode() == EBCVehicleMode::Frozen;
	const FTransform Pose = Vehicle->GetActorTransform();
	const float Skid = Vehicle->GetShownSkid();
	const bool bLocked = (Vehicle->GetNetState().Bits & 1) != 0 && Skid > 0.25f;
	const bool bTrace = Distance < 7000.f && (!bStill || WheelContact[0].IsZero());

	for (int32 i = 0; i < FMath::Min(Spec.NumWheels(), 4); ++i)
	{
		const bool bFlat = ((Shown.Flat >> i) & 1) != 0;
		const float Radius = bFlat ? (FlatHeight[i] > 0.f ? FlatHeight[i] : Spec.Radius(i) * 0.82f) : Spec.Radius(i);
		const FVector Rest = Spec.Wheels[i];
		const bool bRolls = FMath::Abs(Speed) > (bRolling[i] ? 30.f : 60.f);
		if (bRolls != bRolling[i])
		{
			bRolling[i] = bRolls;
			if (bFlat && DamageArt)
			{
				RefreshSteps();
			}
		}
		if (bTrace)
		{
			// Every machine finds the ground under its own wheels, so other people's cars ride the bumps as well.
			FHitResult Hit;
			FCollisionQueryParams Params(SCENE_QUERY_STAT(BCWheel), false, Vehicle);
			const FVector Top = Pose.TransformPosition(Rest + FVector(0, 0, 22));
			const FVector Bottom = Pose.TransformPosition(Rest - FVector(0, 0, Spec.Radius(i) + 20.0));
			bWheelGround[i] = GetWorld()->LineTraceSingleByObjectType(Hit, Top, Bottom, FCollisionObjectQueryParams(ECC_WorldStatic), Params);
			float Wanted = -9.f;
			if (bWheelGround[i])
			{
				WheelContact[i] = Hit.ImpactPoint;
				WheelNormal[i] = Hit.ImpactNormal;
				Wanted = static_cast<float>(Pose.InverseTransformPosition(Hit.ImpactPoint).Z) + Radius - static_cast<float>(Rest.Z);
			}
			WheelLift[i] = FMath::FInterpTo(WheelLift[i], FMath::Clamp(Wanted, -12.f, 11.f), DeltaSeconds, 26.f);
		}
		else if (Distance >= 7000.f)
		{
			bWheelGround[i] = false;
			WheelLift[i] = bFlat ? -Spec.Radius(i) * 0.18f : 0.f;
		}

		const bool bRear = !Spec.IsFront(i);
		float Turning = Speed / Radius;
		if (bRear && bLocked)
		{
			Turning = 0.f;
		}
		else if (bRear && Skid > 0.3f && Vehicle->GetShownThrottle() > 0.6f)
		{
			Turning += Skid * 22.f;
		}
		if (bFlat && !bRolls && FlatHeight[i] > 0.f)
		{
			// The flat side of the standing tyre is at the bottom.
			WheelSpin[i] = 0.f;
			Turning = 0.f;
		}
		WheelSpin[i] = FMath::Fmod(WheelSpin[i] + Turning * DeltaSeconds, UE_TWO_PI);

		const EBCPart Part = static_cast<EBCPart>(static_cast<int32>(EBCPart::WheelFL) + (Spec.bBike && i == 1 ? 2 : i));
		const FPiece* Piece = FindMain(Part);
		if (!Piece || bBurnt || (bStill && !bTrace))
		{
			continue;
		}
		const float Steer = Spec.IsFront(i) ? Vehicle->GetShownSteer() * Spec.SteerDegrees : 0.f;
		const FQuat Rotation = FQuat(FVector::UpVector, FMath::DegreesToRadians(Steer)) * FQuat(FVector::RightVector, WheelSpin[i]) * Piece->Rest.GetRotation();
		if (FarLevel > 0 && FarMeshes.IsValidIndex(i + 1) && FarMeshes[i + 1])
		{
			FarMeshes[i + 1]->SetRelativeLocationAndRotation(FarRest[i + 1].GetLocation() + FVector(0, 0, WheelLift[i]), Rotation);
			continue;
		}
		Piece->Mesh->SetRelativeLocationAndRotation(Piece->Rest.GetLocation() + FVector(0, 0, WheelLift[i]), Rotation);
	}
	if (bBurnt && bTrace)
	{
		// The wreck is made to stand on its rims on level ground; the body of the simulation lies a little lower.
		double Ground = 0.0;
		int32 Count = 0;
		for (int32 i = 0; i < FMath::Min(Spec.NumWheels(), 4); ++i)
		{
			if (bWheelGround[i])
			{
				Ground += Pose.InverseTransformPosition(WheelContact[i]).Z;
				++Count;
			}
		}
		WreckLift = FMath::FInterpTo(WreckLift, Count > 1 ? static_cast<float>(FMath::Clamp(Ground / Count, -5.0, 16.0)) : 0.f, DeltaSeconds, bStill ? 0.f : 12.f);
		for (const FPiece& Piece : Pieces)
		{
			if (Piece.Mesh.IsValid() && Piece.Mesh->GetAttachParent() == Vehicle->GetVisualRoot())
			{
				Piece.Mesh->SetRelativeLocation(Piece.Rest.GetLocation() + FVector(0, 0, WreckLift));
			}
		}
		for (const TPair<uint16, TObjectPtr<UInstancedStaticMeshComponent>>& Pair : HoleMeshes)
		{
			if (Pair.Value && (Pair.Key & 0xFF) == FixedParts)
			{
				Pair.Value->SetRelativeLocation(FVector(0, 0, WreckLift));
			}
		}
	}

	if (const FPiece* Wheel = FindMain(EBCPart::SteeringWheel))
	{
		// The column leans towards the driver.
		const FVector Column = Spec.bBike ? FVector(-0.36, 0, 0.93) : FVector(-FMath::Sin(FMath::DegreesToRadians(Spec.SteerTilt)), 0, FMath::Cos(FMath::DegreesToRadians(Spec.SteerTilt)));
		const float Turns = Spec.bBike ? Spec.SteerDegrees : ABCVehicle::WheelTurns;
		Wheel->Mesh->SetRelativeRotation(FQuat(Column.GetSafeNormal(), FMath::DegreesToRadians(Vehicle->GetShownSteer() * Turns)) * Wheel->Rest.GetRotation());
	}
}

void UBCVehicleVisualsComponent::TickLids(float DeltaSeconds)
{
	for (FPiece& Piece : Pieces)
	{
		if (Piece.Swing == 0.f || !Piece.Mesh.IsValid())
		{
			continue;
		}
		const float Wanted = (Shown.Open & BCVehicles::Bit(Piece.Part)) != 0 ? 1.f : 0.f;
		if (FMath::IsNearlyEqual(Piece.Open, Wanted, 0.002f))
		{
			continue;
		}
		// A hand moves a door (BCCarClips.h): 0.4 s open, 0.3 s shut, slow at both ends. Lids as before.
		const bool bDoor = BCVehicles::IsDoor(Piece.Part);
		Piece.Open = bDoor ? FMath::FInterpConstantTo(Piece.Open, Wanted, DeltaSeconds, Wanted > 0.f ? 2.5f : 3.3f) : FMath::FInterpTo(Piece.Open, Wanted, DeltaSeconds, 7.f);
		const float Angle = FMath::DegreesToRadians(Piece.Swing * (bDoor ? FMath::SmoothStep(0.f, 1.f, Piece.Open) : Piece.Open));
		// Doors turn about the upright hinge; a positive swing of a lid lifts its front.
		const FQuat Turn = bDoor ? FQuat(FVector::UpVector, Angle) : FQuat(FVector::RightVector, -Angle);
		Piece.Mesh->SetRelativeRotation(Turn * Piece.Rest.GetRotation());
	}
}

void UBCVehicleVisualsComponent::TickLamps(float DeltaSeconds, float Distance)
{
	const ABCVehicle* Vehicle = GetVehicle();
	const FBCVehicleSpec& Spec = Vehicle->GetSpec();
	const bool bOn = Shown.Has(BCVehicleFlag::Lights) && !Shown.Has(BCVehicleFlag::Wrecked);
	// Six-volt lamps on a generator: they brighten and dim with the engine.
	const float Volts = Shown.Has(BCVehicleFlag::Engine) ? FMath::Clamp(0.72f + Vehicle->GetShownRpm01() * 0.5f, 0.7f, 1.05f) : 0.62f;
	// A car that has just taken the place of its picture has lamps that burn already. 0: at once.
	Glow = FMath::FInterpTo(Glow, bOn ? Volts : 0.f, DeltaSeconds, GetOwner()->GetGameTimeSinceCreation() < 0.2f ? 0.f : 11.f);
	const bool bBraking = Vehicle->HasOccupants() && Vehicle->GetNetState().Brake > 60 && !Shown.Has(BCVehicleFlag::Wrecked);
	TailGlow = FMath::FInterpTo(TailGlow, (bOn ? 0.35f : 0.f) + (bBraking ? 0.65f : 0.f), DeltaSeconds, 16.f);

	for (const FPiece& Piece : Pieces)
	{
		int32 Lamp = INDEX_NONE;
		switch (Piece.Part)
		{
		case EBCPart::LampL: Lamp = 0; break;
		case EBCPart::LampR: Lamp = 1; break;
		case EBCPart::TailL: Lamp = 2; break;
		case EBCPart::TailR: Lamp = 3; break;
		default: break;
		}
		if (Lamp == INDEX_NONE || !Piece.Mesh.IsValid())
		{
			// Lenses modelled into the body light up as one.
			if (Piece.Part == EBCPart::Body && Piece.Mesh.IsValid())
			{
				Piece.Mesh->SetCustomPrimitiveDataFloat(Slot::Light, (Shown.LampsOut & 3) == 3 ? 0.f : Glow);
			}
			continue;
		}
		const bool bOut = ((Shown.LampsOut >> Lamp) & 1) != 0;
		Piece.Mesh->SetCustomPrimitiveDataFloat(Slot::Light, bOut ? 0.f : Lamp < 2 ? Glow : TailGlow);
	}
	if (FarLevel > 0 && FarMeshes.Num() > 0 && FarMeshes[0])
	{
		FarMeshes[0]->SetCustomPrimitiveDataFloat(Slot::Light, (Shown.LampsOut & 3) == 3 ? 0.f : Glow);
	}

	const UBCVehicleSubsystem* Service = UBCVehicleSubsystem::Get(this);
	const bool bWantLights = Glow > 0.02f && Distance < 15000.f;
	if (bWantLights && HeadLights.IsEmpty())
	{
		const int32 Count = Spec.bBike ? 1 : 2;
		for (int32 i = 0; i < Count; ++i)
		{
			USpotLightComponent* Light = NewObject<USpotLightComponent>(GetOwner(), NAME_None, RF_Transient);
			Light->SetMobility(EComponentMobility::Movable);
			Light->SetupAttachment(Vehicle->GetVisualRoot());
			const float Side = Spec.bBike ? 0.f : i == 0 ? -1.f : 1.f;
			// Just before the glass, aimed a little down and outwards, as badly as they were in 1932.
			Light->SetRelativeLocationAndRotation(FVector(Spec.LampOffset.X + 14.0, Spec.LampOffset.Y * Side, Spec.LampOffset.Z), FRotator(-3.2, Side * 1.6, 0.0));
			Light->SetIntensityUnits(ELightUnits::Candelas);
			Light->SetIntensity(0.f);
			Light->SetAttenuationRadius(7500.f);
			Light->MaxDrawDistance = 14500.f;
			Light->MaxDistanceFadeRange = 4000.f;
			Light->SetInnerConeAngle(7.f);
			Light->SetOuterConeAngle(27.f);
			Light->SetSourceRadius(9.f);
			Light->SetUseTemperature(true);
			Light->SetTemperature(2650.f);
			Light->SetCastShadows(false);
			Light->VolumetricScatteringIntensity = 1.6f;
			Light->RegisterComponent();
			HeadLights.Add(Light);
		}
	}
	for (int32 i = 0; i < HeadLights.Num(); ++i)
	{
		if (USpotLightComponent* Light = HeadLights[i])
		{
			const bool bOut = ((Shown.LampsOut >> i) & 1) != 0;
			const bool bShow = bWantLights && !bOut;
			if (Light->GetVisibleFlag() != bShow)
			{
				Light->SetVisibility(bShow);
			}
			if (bShow)
			{
				Light->SetIntensity(9000.f * Glow * Glow);
				// Standing still in clean air a beam is hardly seen; on a dry road at speed it is a white cone.
				const float Stirred = FMath::Clamp(static_cast<float>(Vehicle->GetVelocity().Size()) / 1400.f, 0.f, 1.f) * (1.f - FMath::Clamp(Vehicle->GetWetness(), 0.f, 1.f));
				const float Beam = 1.6f + (3.f + 13.f * Stirred) * FMath::Max(0.f, CVarBeamDust.GetValueOnGameThread());
				if (FMath::Abs(Light->VolumetricScatteringIntensity - Beam) > 0.4f)
				{
					Light->SetVolumetricScatteringIntensity(Beam);
				}
				const bool bShadow = Service && Service->MayCastLampShadows(Vehicle);
				if (Light->CastShadows != bShadow)
				{
					Light->SetCastShadows(bShadow);
				}
			}
		}
	}

	// A bulb of three candle power under a tin hood above the dials: from below and in front it finds chin, cheekbones and the brim of a hat.
	const float Dash = 1.3f * Glow * FMath::Max(0.f, CVarDashLight.GetValueOnGameThread());
	const bool bDash = Dash > 0.02f && Distance < 2600.f && !Spec.bBike && !Spec.SteerHub.IsZero() && Vehicle->HasOccupants();
	if (bDash && !DashLight)
	{
		DashLight = NewObject<UPointLightComponent>(GetOwner(), NAME_None, RF_Transient);
		DashLight->SetMobility(EComponentMobility::Movable);
		DashLight->SetupAttachment(Vehicle->GetVisualRoot());
		DashLight->SetRelativeLocation(FVector(Spec.SteerHub.X + 14.0, Spec.SteerHub.Y * 0.45, Spec.SteerHub.Z - 4.0));
		DashLight->SetIntensityUnits(ELightUnits::Candelas);
		DashLight->SetAttenuationRadius(170.f);
		DashLight->MaxDrawDistance = 2500.f;
		DashLight->MaxDistanceFadeRange = 900.f;
		DashLight->SetSourceRadius(2.f);
		DashLight->SetUseTemperature(true);
		DashLight->SetTemperature(2150.f);
		DashLight->SetCastShadows(false);
		DashLight->VolumetricScatteringIntensity = 0.f;
		DashLight->RegisterComponent();
	}
	if (DashLight)
	{
		if (DashLight->GetVisibleFlag() != bDash)
		{
			DashLight->SetVisibility(bDash);
		}
		if (bDash)
		{
			DashLight->SetIntensity(Dash);
		}
	}

	const bool bTail = TailGlow > 0.02f && Distance < 9000.f && (Shown.LampsOut & 12) != 12;
	if (bTail && !TailLight)
	{
		TailLight = NewObject<UPointLightComponent>(GetOwner(), NAME_None, RF_Transient);
		TailLight->SetMobility(EComponentMobility::Movable);
		TailLight->SetupAttachment(Vehicle->GetVisualRoot());
		TailLight->SetRelativeLocation(FVector(Spec.Chassis.Min.X - 14.0, 0.0, 78.0));
		TailLight->SetIntensityUnits(ELightUnits::Candelas);
		TailLight->SetAttenuationRadius(420.f);
		TailLight->MaxDrawDistance = 8500.f;
		TailLight->MaxDistanceFadeRange = 3000.f;
		TailLight->SetLightColor(FLinearColor(1.f, 0.05f, 0.015f));
		TailLight->SetCastShadows(false);
		TailLight->RegisterComponent();
	}
	if (TailLight)
	{
		TailLight->SetVisibility(bTail);
		TailLight->SetIntensity(7.f * TailGlow);
	}
}

void UBCVehicleVisualsComponent::ClearSoot()
{
	for (UDecalComponent* Mark : Soot)
	{
		if (Mark)
		{
			Mark->DestroyComponent();
		}
	}
	Soot.Reset();
}

void UBCVehicleVisualsComponent::TickSoot(const FVector& Bay, double HoodTop, double Wide)
{
	// The paint blackens round the gaps the fire comes out of, before the whole part does: on the hood from above, on its sides from outside.
	if (Soot.IsEmpty() && !bBurnt)
	{
		UMaterialInterface* Material = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/Generated/Combat/Decals/M_Decal_scorch.M_Decal_scorch"), nullptr, LOAD_NoWarn | LOAD_Quiet);
		const FVector At[] = { FVector(Bay.X - 50.0, 0.0, HoodTop), FVector(Bay.X - 15.0, Wide * 0.5, Bay.Z), FVector(Bay.X - 15.0, Wide * -0.5, Bay.Z), FVector(Bay.X - 85.0, Wide * 0.95, Bay.Z), FVector(Bay.X - 85.0, Wide * -0.95, Bay.Z) };
		const FRotator Way[] = { FRotator(-90.0, 0.0, 0.0), FRotator(0.0, -90.0, 0.0), FRotator(0.0, 90.0, 0.0), FRotator(0.0, -90.0, 0.0), FRotator(0.0, 90.0, 0.0) };
		for (int32 Index = 0; Index < UE_ARRAY_COUNT(At); ++Index)
		{
			UDecalComponent* Mark = NewObject<UDecalComponent>(GetOwner(), NAME_None, RF_Transient);
			Mark->SetupAttachment(GetVehicle()->GetVisualRoot());
			Mark->SetRelativeLocationAndRotation(At[Index], Way[Index]);
			Mark->SetDecalMaterial(Material);
			Mark->DecalSize = FVector(22.0, 10.0, 10.0);
			Mark->SetFadeScreenSize(0.004f);
			Mark->RegisterComponent();
			Soot.Add(Mark);
		}
		// Cars take no decals otherwise, because what lies on the ground would climb up on them.
		for (const FPiece& Piece : Pieces)
		{
			if (UStaticMeshComponent* Mesh = Piece.Mesh.Get())
			{
				Mesh->SetReceivesDecals(true);
			}
		}
	}
	static const float From[] = { 0.f, 0.08f, 0.2f, 0.5f, 0.55f };
	for (int32 Index = 0; Index < Soot.Num(); ++Index)
	{
		UDecalComponent* Mark = Soot[Index];
		if (!Mark)
		{
			continue;
		}
		// Soot stays when the fire goes out: it only grows. The burnt model has its own.
		const float Grown = FMath::Clamp((FireNow - From[Index]) / 0.5f, 0.f, 1.f);
		const FVector Size(22.0, 12.0 + 40.0 * Grown, 12.0 + 40.0 * Grown);
		if (Size.Y > Mark->DecalSize.Y + 1.0)
		{
			Mark->DecalSize = Size;
			Mark->MarkRenderStateDirty();
		}
		const bool bShow = !bBurnt && FarLevel == 0 && Mark->DecalSize.Y > 13.0;
		if (Mark->GetVisibleFlag() != bShow)
		{
			Mark->SetVisibility(bShow);
		}
	}
}

void UBCVehicleVisualsComponent::TickFire(ABCVehicleEffects& Effects, float DeltaSeconds, float Distance)
{
	const ABCVehicle* Vehicle = GetVehicle();
	const FBCVehicleSpec& Spec = Vehicle->GetSpec();
	const bool bBurning = Shown.Has(BCVehicleFlag::Burning);
	if (BurntSeconds > 0.f)
	{
		BurntSeconds += DeltaSeconds;
	}
	// How far it has got: Burn goes from 0 when it catches to 140 before it goes up, and to 255 in a wreck, which burns down by itself.
	const float Wanted = bBurning ? FMath::Clamp(Shown.Burn / 140.f, 0.06f, 1.f) : BurntSeconds > 0.f && BurntSeconds < 60.f ? FMath::Clamp(1.25f - BurntSeconds / 48.f, 0.f, 1.f) : 0.f;
	FireNow = FMath::FInterpConstantTo(FireNow, Wanted, DeltaSeconds, bBurning ? 0.35f : BurntSeconds > 0.f && BurntSeconds < 3.f ? 3.f : 0.25f);
	if (FireNow <= 0.01f || Distance > 40000.f)
	{
		if (Shown.Burn == 0 && Soot.Num() > 0)
		{
			// Somebody has put it right again.
			ClearSoot();
		}
		if (FireLight && FireLight->GetVisibleFlag())
		{
			FireLight->SetVisibility(false);
		}
		return;
	}
	const FTransform Pose = Vehicle->GetActorTransform();
	const FVector Velocity = Vehicle->GetVelocity();
	const FVector Bay = Spec.Engine3D;
	const double Wide = Spec.Chassis.Max.Y;
	const double Front = Spec.Chassis.Max.X;
	const double Back = Spec.Chassis.Min.X;
	// Lower edge of the windows.
	const double Sill = Bay.Z + 30.0;

	// Where fire comes out, and how far the car has burnt when it does: the seam between hood and cowl, louvers, grille, the arches of the front wheels, from under the car, the foot of the
	// windshield, windows, the back. Each place lies a little inside the metal, so that only what has got out is seen. Out: away from the gap.
	const double HoodTop = Spec.Chassis.Max.Z;
	const double Axle = Spec.Wheels.Num() > 0 ? Spec.Wheels[0].X : Bay.X * 1.18;
	const double Seam = Bay.X - 62.0;
	struct FTongue
	{
		FVector At;
		float From;
		float Width;
		FVector Out;
	};
	const FTongue Tongues[] = {
		{ FVector(Seam, 20.0, HoodTop - 3.0), 0.f, 38.f, FVector::ZeroVector }, { FVector(Bay.X - 15.0, Wide * 0.45, Bay.Z - 2.0), 0.08f, 34.f, FVector(0.0, 0.8, 0.0) },
		{ FVector(Seam, -24.0, HoodTop - 3.0), 0.12f, 42.f, FVector::ZeroVector }, { FVector(Bay.X - 15.0, Wide * -0.45, Bay.Z - 2.0), 0.2f, 34.f, FVector(0.0, -0.8, 0.0) },
		{ FVector(Axle + 14.0, 0.0, Bay.Z - 22.0), 0.34f, 38.f, FVector(0.7, 0.0, 0.0) }, { FVector(Axle, Wide * 0.8, 54.0), 0.44f, 40.f, FVector(0.0, 0.5, 0.0) },
		{ FVector(Axle, Wide * -0.8, 54.0), 0.48f, 40.f, FVector(0.0, -0.5, 0.0) }, { FVector(Bay.X - 28.0, Wide * 0.5, 24.0), 0.5f, 46.f, FVector(0.0, 0.9, 0.0) },
		{ FVector(Bay.X - 28.0, Wide * -0.5, 24.0), 0.54f, 46.f, FVector(0.0, -0.9, 0.0) }, { FVector(Seam - 12.0, 22.0, HoodTop + 6.0), 0.6f, 58.f, FVector::ZeroVector },
		{ FVector(Seam - 12.0, -26.0, HoodTop + 6.0), 0.62f, 58.f, FVector::ZeroVector }, { FVector(Bay.X - 105.0, Wide * 0.74, Sill), 0.74f, 54.f, FVector(0.0, 0.5, 0.0) },
		{ FVector(Bay.X - 105.0, Wide * -0.74, Sill), 0.76f, 54.f, FVector(0.0, -0.5, 0.0) }, { FVector(Back * 0.42, Wide * 0.74, Sill), 0.86f, 56.f, FVector(0.0, 0.5, 0.0) },
		{ FVector(Back * 0.42, Wide * -0.74, Sill), 0.88f, 56.f, FVector(0.0, -0.5, 0.0) }, { FVector(Back * 0.7, 0.0, 30.0), 0.92f, 60.f, FVector(-0.8, 0.0, 0.0) }
	};
	TickSoot(Bay, HoodTop, Wide);
	const float Detail = Distance < 6000.f ? 1.f : 0.5f;
	int32 Alight = 0;
	for (const FTongue& Tongue : Tongues)
	{
		const float Here = FMath::Clamp((FireNow - Tongue.From) / 0.22f, 0.f, 1.f) + (Tongue.From <= 0.f ? 0.12f : 0.f);
		if (Here <= 0.01f)
		{
			continue;
		}
		++Alight;
		// Three cards lie over each other at each place; by chance and not in turn, so that it never pulses.
		if (FMath::FRand() < 2.4f * Detail * DeltaSeconds * FMath::Lerp(0.7f, 1.2f, Here))
		{
			const FVector At = Tongue.At + FVector(FMath::FRandRange(-14.f, 14.f), FMath::FRandRange(-7.f, 7.f), FMath::FRandRange(-5.f, 3.f));
			const float Width = Tongue.Width * FMath::Lerp(0.55f, 1.45f, Here) * FMath::Lerp(0.8f, 1.25f, FireNow) * FMath::FRandRange(0.75f, 1.3f) / FMath::Sqrt(Detail);
			Effects.Flame(Pose.TransformPosition(At), Velocity, Width, FMath::FRandRange(0.8f, 1.6f), FMath::Lerp(0.75f, 1.f, Here), Pose.TransformVectorNoScale(Tongue.Out));
		}
	}

	auto Due = [&](int32 Kind, float PerSecond)
	{
		EffectDebt[Kind] = FMath::Min(EffectDebt[Kind] + PerSecond * Detail * DeltaSeconds, 4.f);
		const int32 Count = FMath::FloorToInt32(EffectDebt[Kind]);
		EffectDebt[Kind] -= Count;
		return Count;
	};
	// Petrol, oil and rubber burn black. At first it is hardly more than smoke; later the smoke is lit red from below.
	for (int32 i = Due(3, FMath::Lerp(9.f, 28.f, FireNow)); i > 0; --i)
	{
		const FTongue& Tongue = Tongues[FMath::RandRange(0, FMath::Max(1, Alight) - 1)];
		// It begins thin in the upper half of the flame.
		const FVector At = Pose.TransformPosition(Tongue.At + Tongue.Out * 30.0 + FVector(0.0, 0.0, 25.0 + 50.0 * FireNow));
		Effects.Smoke(At, Velocity * 0.35 + FVector(FMath::FRandRange(-25.f, 25.f), FMath::FRandRange(-25.f, 25.f), 200.0 + 90.0 * FireNow), FLinearColor(0.02f, 0.018f, 0.017f), FMath::Lerp(0.4f, 0.95f, FireNow), 34.f + 26.f * FireNow, FMath::Lerp(190.f, 450.f, FireNow), FMath::Lerp(2.4f, 4.6f, FireNow), 38.f, FMath::Max(0.02f, 0.5f * FireNow));
	}
	if (Distance < 5000.f)
	{
		for (int32 i = Due(6, 16.f * FireNow); i > 0; --i)
		{
			const FTongue& Tongue = Tongues[FMath::RandRange(0, FMath::Max(1, Alight) - 1)];
			Effects.Ember(Pose.TransformPosition(Tongue.At + FVector(0.0, 0.0, 30.0)), Velocity * 0.5 + FVector(FMath::FRandRange(-70.f, 70.f), FMath::FRandRange(-70.f, 70.f), FMath::FRandRange(140.f, 420.f)), FMath::FRandRange(0.5f, 1.2f), FMath::FRandRange(0.7f, 2.2f));
		}
	}

	if (!FireLight)
	{
		FireLight = NewObject<UPointLightComponent>(GetOwner(), NAME_None, RF_Transient);
		FireLight->SetMobility(EComponentMobility::Movable);
		FireLight->SetupAttachment(Vehicle->GetVisualRoot());
		FireLight->SetIntensityUnits(ELightUnits::Candelas);
		FireLight->SetIntensity(0.f);
		FireLight->SetUseTemperature(true);
		FireLight->SetTemperature(1850.f);
		// A fire is large: shadows with soft edges, and no hard spot on the hood.
		FireLight->SetSourceRadius(45.f);
		FireLight->SetAttenuationRadius(2600.f);
		FireLight->MaxDrawDistance = 20000.f;
		FireLight->MaxDistanceFadeRange = 6000.f;
		FireLight->VolumetricScatteringIntensity = 1.5f;
		FireLight->RegisterComponent();
	}
	const float Time = static_cast<float>(GetWorld()->GetTimeSeconds()) + static_cast<float>(GetUniqueID() % 61);
	const float Flicker = 1.f + 0.2f * FMath::PerlinNoise1D(Time * 2.3f + 7.f) + 0.2f * FMath::PerlinNoise1D(Time * 6.1f) * (1.f + FMath::PerlinNoise1D(Time * 0.7f + 50.f)) + 0.08f * FMath::PerlinNoise1D(Time * 14.3f + 31.f);
	// It stands above the hood at first and moves back with the fire. A petrol fire of a whole car gives some thousand candela.
	FireLight->SetRelativeLocation(FVector(FMath::Lerp(Bay.X, Bay.X * 0.3, static_cast<double>(FireNow)) + 14.0 * FMath::PerlinNoise1D(Time * 3.1f), 18.0 * FMath::PerlinNoise1D(Time * 3.7f + 9.f), Bay.Z + 70.0 + 60.0 * FireNow));
	FireLight->SetIntensity(3200.f * FMath::Square(0.12f + 0.88f * FireNow) * Flicker);
	const bool bShadow = Distance < 4500.f;
	if (FireLight->CastShadows != bShadow)
	{
		FireLight->SetCastShadows(bShadow);
	}
	if (!FireLight->GetVisibleFlag())
	{
		FireLight->SetVisibility(true);
	}
}

void UBCVehicleVisualsComponent::TickEffects(float DeltaSeconds, float Distance)
{
	ABCVehicleEffects* Effects = GetEffects();
	if (!Effects)
	{
		return;
	}
	const ABCVehicle* Vehicle = GetVehicle();
	const FBCVehicleSpec& Spec = Vehicle->GetSpec();
	const FTransform Pose = Vehicle->GetActorTransform();
	const FVector Velocity = Vehicle->GetVelocity();
	const float Speed = static_cast<float>(Velocity.Size());
	const float Detail = Distance < 5000.f ? 1.f : 0.45f;
	const float Wet = Vehicle->GetWetness();

	// Collects fractions of a puff over frames; returns how many are due.
	auto Due = [&](int32 Kind, float PerSecond)
	{
		EffectDebt[Kind] = FMath::Min(EffectDebt[Kind] + PerSecond * Detail * DeltaSeconds, 5.f);
		const int32 Count = FMath::FloorToInt32(EffectDebt[Kind]);
		EffectDebt[Kind] -= Count;
		return Count;
	};

	const FVector Bay = Pose.TransformPosition(Spec.Engine3D);
	const bool bEngine = Shown.Has(BCVehicleFlag::Engine);
	if (!Spec.bHorse && (bEngine || Shown.Has(BCVehicleFlag::Cranking)))
	{
		const float Load = FMath::Abs(Vehicle->GetShownThrottle());
		const float Worn = 1.f - Shown.Engine / 255.f;
		const FVector Pipe = Pose.TransformPosition(Spec.Exhaust);
		const FVector Back = Spec.bTractor ? FVector::UpVector : -Pose.GetUnitAxis(EAxis::X);
		for (int32 i = Due(0, 3.f + 9.f * Load + 7.f * Worn); i > 0; --i)
		{
			// Blue-grey oil smoke: more of it when the engine is tired.
			Effects->Smoke(Pipe, Velocity * 0.3 + Back * (110.f + 160.f * Load) + FMath::VRand() * 14.0, FMath::Lerp(FLinearColor(0.3f, 0.31f, 0.34f), FLinearColor(0.07f, 0.07f, 0.075f), Worn), 0.06f + 0.12f * Load * (0.4f + Worn) + 0.2f * Worn, 7.f, 70.f + 60.f * Worn, 1.1f, 24.f);
		}
	}

	const float Heat = Shown.Heat / 255.f;
	if (Heat > 0.82f || (Shown.Has(BCVehicleFlag::WaterLeak) && bEngine))
	{
		for (int32 i = Due(1, 8.f + 26.f * FMath::Max(0.f, Heat - 0.8f)); i > 0; --i)
		{
			Effects->Smoke(Bay + FMath::VRand() * 24.0 + FVector(20, 0, 14), Velocity * 0.62 + FVector(0, 0, 130), FLinearColor(0.8f, 0.82f, 0.84f), 0.3f, 22.f, 150.f, 1.5f, 60.f);
		}
	}
	if (!Shown.Has(BCVehicleFlag::Wrecked) && Shown.Engine < 95 && bEngine)
	{
		const float Bad = 1.f - Shown.Engine / 95.f;
		for (int32 i = Due(2, 5.f + 14.f * Bad); i > 0; --i)
		{
			Effects->Smoke(Bay + FMath::VRand() * 18.0, Velocity * 0.6 + FVector(0, 0, 95), Bad < 0.5f ? FMath::Lerp(FLinearColor(0.7f, 0.71f, 0.72f), FLinearColor(0.2f, 0.2f, 0.2f), Bad * 2.f) : FMath::Lerp(FLinearColor(0.2f, 0.2f, 0.2f), FLinearColor(0.02f, 0.02f, 0.02f), Bad * 2.f - 1.f), 0.25f + 0.4f * Bad, 26.f, 190.f, 2.2f, 45.f);
		}
	}

	TickFire(*Effects, DeltaSeconds, Distance);

	// Wheels: dust behind a car on a dry road, mud thrown up on a wet one, and what they leave behind.
	const BCVehicles::FSurface& Surface = Vehicle->GetShownSurface();
	const float Skid = Vehicle->GetShownSkid();
	const float Dry = 1.f - Wet;
	const float Mud = FMath::Clamp(Surface.Mud * (0.35f + Wet) * 1.4f, 0.f, 1.f);
	const float Pace = FMath::Clamp((Speed - 180.f) / 1500.f, 0.f, 1.3f);
	if (Pace > 0.f && Vehicle->GetMode() != EBCVehicleMode::Frozen)
	{
		const float Dust = Surface.Dust * Dry * (Pace + Skid * 0.8f);
		if (Dust > 0.02f)
		{
			for (int32 i = Due(4, 34.f * Dust); i > 0; --i)
			{
				const int32 Wheel = FMath::RandRange(Spec.NumWheels() / 2, Spec.NumWheels() - 1);
				const FVector At = Pose.TransformPosition(Spec.Wheels[Wheel] - FVector(30.0, 0.0, Spec.Radius(Wheel) - 8.0));
				const FLinearColor Color = Surface.Name == TEXT("sand") ? FLinearColor(0.42f, 0.29f, 0.17f) : Surface.Name == TEXT("gravel") ? FLinearColor(0.34f, 0.31f, 0.27f) : FLinearColor(0.31f, 0.22f, 0.14f);
				Effects->Smoke(At, Velocity * 0.22 + FMath::VRand() * 60.0 + FVector(0, 0, 45), Color, FMath::Clamp(0.12f + 0.3f * Dust, 0.f, 0.5f), 45.f, 230.f + 260.f * Pace, 2.2f + 1.6f * Pace, 9.f);
			}
		}
		else if (Mud > 0.1f || Wet > 0.5f)
		{
			for (int32 i = Due(5, 16.f * Pace); i > 0; --i)
			{
				const int32 Wheel = FMath::RandRange(Spec.NumWheels() / 2, Spec.NumWheels() - 1);
				const FVector At = Pose.TransformPosition(Spec.Wheels[Wheel] - FVector(Spec.Radius(Wheel) * 0.8, 0.0, 10.0));
				if (Mud > 0.1f)
				{
					Effects->Bits(At, Velocity * 0.35 - Pose.GetUnitAxis(EAxis::X) * 180.0 + FVector(0, 0, 190), 130.f, FLinearColor(0.055f, 0.036f, 0.022f), 2.2f, 2 + FMath::RoundToInt32(4.f * Mud), 0.7f, 0.f);
				}
				else
				{
					Effects->Smoke(At, Velocity * 0.35 + FVector(0, 0, 70), FLinearColor(0.55f, 0.57f, 0.6f), 0.13f, 24.f, 150.f, 0.7f, -30.f);
				}
			}
		}
		if (Skid > 0.45f && Surface.Dust < 0.05f && Wet < 0.4f && Speed > 400.f)
		{
			// Rubber smoke on a hard road.
			for (int32 i = Due(4, 16.f * Skid); i > 0; --i)
			{
				const int32 Wheel = FMath::RandRange(Spec.NumWheels() / 2, Spec.NumWheels() - 1);
				Effects->Smoke(Pose.TransformPosition(Spec.Wheels[Wheel] - FVector(0, 0, Spec.Radius(Wheel) - 5.0)), Velocity * 0.2 + FVector(0, 0, 40), FLinearColor(0.5f, 0.5f, 0.5f), 0.16f * Skid, 25.f, 170.f, 1.3f, 22.f);
			}
		}
	}

	if (Distance > 7000.f)
	{
		return;
	}
	for (int32 i = 0; i < FMath::Min(Spec.NumWheels(), 4); ++i)
	{
		const bool bFlat = ((Shown.Flat >> i) & 1) != 0;
		const float Rubber = FMath::Max(Skid > 0.3f ? Skid : 0.f, bFlat ? 0.4f : 0.f) * (Surface.Dust < 0.05f ? 1.f : 0.5f);
		const float Strength = FMath::Max(Rubber, FMath::Max(Mud, Surface.Dust * 0.35f));
		if (!bWheelGround[i] || Strength < 0.12f || Speed < 60.f)
		{
			bMarking[i] = false;
			continue;
		}
		if (!bMarking[i])
		{
			bMarking[i] = true;
			LastMark[i] = WheelContact[i];
			continue;
		}
		const double Length = FVector::Dist(LastMark[i], WheelContact[i]);
		// Longer pieces at speed keep the count down.
		if (Length > 34.0 + Speed * 0.03)
		{
			Effects->Mark(LastMark[i], WheelContact[i], WheelNormal[i], Spec.WheelWidth * (bFlat ? 1.25f : 1.f), Strength, Rubber > Mud && Surface.Dust < 0.05f ? 0.f : 1.f);
			LastMark[i] = WheelContact[i];
		}
	}
	if ((Shown.Flat != 0) && Speed > 500.f && Surface.Dust < 0.05f && FMath::FRand() < DeltaSeconds * 12.f)
	{
		// The rim on the road.
		for (int32 i = 0; i < FMath::Min(Spec.NumWheels(), 4); ++i)
		{
			if (((Shown.Flat >> i) & 1) != 0 && bWheelGround[i])
			{
				Effects->Bits(WheelContact[i] + FVector(0, 0, 3), Velocity * 0.4 + FVector(0, 0, 70), 150.f, FLinearColor(1.f, 0.5f, 0.12f), 0.9f, 4, 0.4f, 18.f);
			}
		}
	}
}
