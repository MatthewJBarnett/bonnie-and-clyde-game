#include "BCBuildingPart.h"

#include "BCBuildingSubsystem.h"
#include "BCSignSubsystem.h"
#include "BCTestMap.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/DamageEvents.h"
#include "Engine/HitResult.h"
#include "Engine/World.h"
#include "HAL/IConsoleManager.h"
#include "Materials/MaterialInterface.h"
#include "TimerManager.h"
#include "UObject/UnrealType.h"
#if WITH_EDITOR
#include "Editor.h"
#include "WorldPartition/WorldPartition.h"
#include "WorldPartition/WorldPartitionRuntimeHash.h"
#endif

namespace
{
	const TCHAR* const GGroupPrefix = TEXT("BCGroup.");
	/** Followed by the collision profile that the pieces have while a player is near. */
	const TCHAR* const GNearPrefix = TEXT("BCNear.");
	/** Furniture that is hidden this close needs no place in ray tracing and distance fields either. Centimetres. */
	constexpr float GSmallThings = 4600.f;
	TAutoConsoleVariable<int32> CVarNoPopHouses(TEXT("bc.NoPop.Houses"), 1, TEXT("1: lamps and lit windows come up and go down in 0.8 s, and in the small town furniture, small things and lamps are drawn at any distance. 0: as before. The distances are read when a map opens."), ECVF_Default);
	/** Custom primitive data of the master materials, see docs/unreal/core.md. */
	constexpr int32 GDataSheltered = 0;
	constexpr int32 GDataDirt = 1;
	constexpr int32 GDataLight = 3;

	FName BCGroupOf(const UActorComponent* Component)
	{
		for (const FName& Tag : Component->ComponentTags)
		{
			const FString Text = Tag.ToString();
			if (Text.StartsWith(GGroupPrefix))
			{
				return FName(*Text.RightChop(FCString::Strlen(GGroupPrefix)));
			}
		}
		return NAME_None;
	}

	/** True between two hours, also across midnight. */
	bool BCBetween(float Hour, float From, float To)
	{
		From = FMath::Fmod(From + 48.f, 24.f);
		To = FMath::Fmod(To + 48.f, 24.f);
		return From <= To ? Hour >= From && Hour < To : Hour >= From || Hour < To;
	}
}

ABCBuildingPart::ABCBuildingPart()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	SetCanBeDamaged(true);
	USceneComponent* Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	Root->SetMobility(EComponentMobility::Static);
	SetRootComponent(Root);
}

UInstancedStaticMeshComponent* ABCBuildingPart::AddPieces(UStaticMesh* Mesh, const TArray<FTransform>& Transforms, const FBCPieceOptions& Options, const TArray<UMaterialInterface*>& Materials)
{
	if (!Mesh || Transforms.Num() == 0)
	{
		return nullptr;
	}
	Modify();
	UInstancedStaticMeshComponent* Component = NewObject<UInstancedStaticMeshComponent>(this, NAME_None, RF_Transactional);
	// Boards appear and panes go down during play, so their instances must be able to change.
	const bool bChanges = !Options.Group.IsNone() || Options.Tags.Num() > 0;
	Component->SetMobility(bChanges ? EComponentMobility::Movable : EComponentMobility::Static);
	Component->SetupAttachment(GetRootComponent());
	Component->SetStaticMesh(Mesh);
	for (int32 Slot = 0; Slot < Materials.Num(); ++Slot)
	{
		if (Materials[Slot])
		{
			Component->SetMaterial(Slot, Materials[Slot]);
		}
	}
	if (Options.Collision.IsNone() || Options.bNearOnly)
	{
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	else
	{
		Component->SetCollisionProfileName(Options.Collision);
	}
	// Paths must not change when bodies come and go: they go round the plain body of a closed house.
	Component->SetCanEverAffectNavigation(!Options.Collision.IsNone() && !bChanges && !Options.bNearOnly);
	Component->SetCastShadow(Options.bCastShadow && !Options.bHull);
	if (Options.bHull)
	{
		Component->SetVisibility(false);
		Component->SetHiddenInGame(true);
		Component->SetVisibleInRayTracing(false);
		Component->bAffectDistanceFieldLighting = false;
	}
	if (Options.CullDistance > 0.f)
	{
		Component->SetCullDistances(FMath::RoundToInt32(Options.CullDistance * 0.85f), FMath::RoundToInt32(Options.CullDistance));
	}
	if (Options.CullDistance > 0.f && Options.CullDistance < GSmallThings)
	{
		Component->SetVisibleInRayTracing(false);
		Component->bAffectDistanceFieldLighting = false;
	}
	if (Layer == EBCBuildingLayer::Interior)
	{
		Component->SetDefaultCustomPrimitiveDataFloat(GDataSheltered, 1.f);
	}
	Component->ComponentTags = Options.Tags;
	if (!Options.Group.IsNone())
	{
		Component->ComponentTags.Add(FName(*(FString(GGroupPrefix) + Options.Group.ToString())));
	}
	if (Options.bNearOnly && !Options.Collision.IsNone())
	{
		Component->ComponentTags.Add(FName(*(FString(GNearPrefix) + Options.Collision.ToString())));
	}
	const int32 Floats = Options.PieceFloats;
	const bool bData = Floats > 0 && Options.PieceData.Num() == Floats * Transforms.Num();
	if (bData)
	{
		Component->SetNumCustomDataFloats(Floats);
	}
	AddInstanceComponent(Component);
	Component->RegisterComponent();
	Component->AddInstances(Transforms, false, false);
	for (int32 Piece = 0; bData && Piece < Transforms.Num(); ++Piece)
	{
		Component->SetCustomData(Piece, MakeArrayView(Options.PieceData.GetData() + Piece * Floats, Floats), Piece == Transforms.Num() - 1);
	}
	return Component;
}

void ABCBuildingPart::AddLamp(FVector Location, float Lumens, float Kelvin, float Reach, EBCLampHabit LampHabit, bool bDark, float Shift)
{
	Modify();
	UPointLightComponent* Light = NewObject<UPointLightComponent>(this, NAME_None, RF_Transactional);
	Light->SetMobility(EComponentMobility::Movable);
	Light->SetupAttachment(GetRootComponent());
	Light->SetRelativeLocation(Location);
	Light->SetIntensityUnits(ELightUnits::Lumens);
	Light->SetIntensity(Lumens);
	Light->SetUseTemperature(true);
	Light->SetTemperature(Kelvin);
	Light->SetAttenuationRadius(Reach);
	// A bare bulb is small, a shade a hand wide, the globe of a street lamp a head: the stronger a lamp of this time, the larger what stands round its thread.
	Light->SetSourceRadius(FMath::Clamp(Lumens / 300.f, 3.f, 14.f));
	// A lamp in a room is lost in its window long before it could be seen from further away than this.
	// Rooms without a window, and cellars, can only be seen from inside. Upstairs one sees a ceiling and no more.
	const bool bUnseen = bDark || Location.Z < 0.0;
	Light->MaxDrawDistance = Layer == EBCBuildingLayer::Yard ? 16000.f : bUnseen ? 2500.f : Location.Z > 360.0 ? 4000.f : 7000.f;
	Light->MaxDistanceFadeRange = bUnseen ? 500.f : 1500.f;
	AddInstanceComponent(Light);
	Light->RegisterComponent();

	FBCBuildingLamp& Lamp = Lamps.AddDefaulted_GetRef();
	Lamp.Light = Light;
	Lamp.Habit = LampHabit;
	Lamp.bDark = bDark;
	Lamp.Shift = FMath::Clamp(Shift, 0.f, 1.f);
}

bool ABCBuildingPart::IsLampOn(EBCLampHabit Habit, float Hour, float OpenHour, float CloseHour, bool bDark, float Shift)
{
	const bool bNight = Hour < 6.4f || Hour > 18.3f;
	const bool bDim = bNight || bDark;
	const bool bHasHours = OpenHour >= 0.f && OpenHour != CloseHour;
	switch (Habit)
	{
	case EBCLampHabit::Home:
		// Supper to bedtime, a few early risers, and one window in twelve where somebody cannot sleep.
		return bDim && (BCBetween(Hour, 17.8f, 20.6f + Shift * 3.2f) || BCBetween(Hour, 4.6f + Shift * 1.6f, 6.6f) || Shift > 0.92f);
	case EBCLampHabit::Shop:
		// Shop windows stay lit for people out walking until ten, and here and there one lamp burns all night against thieves.
		if (bDim && (Shift < 0.35f && BCBetween(Hour, 17.5f, 22.f) || Shift < 0.05f))
		{
			return true;
		}
		return bHasHours ? BCBetween(Hour, OpenHour - 0.3f, CloseHour + Shift * 0.6f) : bDim && Hour > 7.f && Hour < 20.f;
	case EBCLampHabit::Bar:
		return bHasHours ? BCBetween(Hour, OpenHour, CloseHour) : BCBetween(Hour, 16.f, 3.f);
	case EBCLampHabit::Bank:
		// One lamp stays on at night so that the policeman on his round can look in.
		return (bHasHours && BCBetween(Hour, OpenHour - 0.5f, CloseHour + 1.5f)) || (bNight && Shift < 0.2f);
	case EBCLampHabit::Church:
		return BCBetween(Hour, 18.f, 20.5f) || (bDark && Hour > 7.f && Hour < 20.f);
	case EBCLampHabit::Work:
		return BCBetween(Hour, 6.f, 18.5f + Shift) ? bDim || Shift < 0.5f : Shift < 0.12f;
	case EBCLampHabit::Always:
		return true;
	case EBCLampHabit::Street:
		return Hour < 6.1f || Hour > 18.6f;
	default:
		return false;
	}
}

void ABCBuildingPart::BeginPlay()
{
	Super::BeginPlay();
	TInlineComponentArray<UInstancedStaticMeshComponent*> Components(this);
	for (UInstancedStaticMeshComponent* Component : Components)
	{
		const FName Group = BCGroupOf(Component);
		if (!Group.IsNone())
		{
			Grouped.Add(Component);
			GroupNames.Add(Group);
			const FString Text = Group.ToString();
			GroupRooms.Add(Text.StartsWith(TEXT("lit")) ? static_cast<int8>(FMath::Clamp(FCString::Atoi(*Text.RightChop(3)), 0, 3)) : static_cast<int8>(-1));
		}
	}
	GroupLit.Init(false, Grouped.Num());
	GroupGlow.Init(0.f, Grouped.Num());
	LampWanted.Init(false, Lamps.Num());
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		const UPointLightComponent* Light = Lamps[Index].Light;
		LampFull.Add(Light ? Light->Intensity : 0.f);
		LampGlow.Add(Light && Light->GetVisibleFlag() ? 1.f : 0.f);
		LampWanted[Index] = Light && Light->GetVisibleFlag();
	}
	SeeFurther();
	if (UBCBuildingSubsystem* Buildings = GetWorld()->GetSubsystem<UBCBuildingSubsystem>())
	{
		Buildings->AddPart(this);
	}
	if (UBCSignSubsystem* Signs = GetWorld()->GetSubsystem<UBCSignSubsystem>())
	{
		Signs->AddPart(this);
	}
}

void ABCBuildingPart::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UBCBuildingSubsystem* Buildings = GetWorld() ? GetWorld()->GetSubsystem<UBCBuildingSubsystem>() : nullptr)
	{
		Buildings->RemovePart(this);
	}
	Super::EndPlay(EndPlayReason);
}

bool ABCBuildingPart::IsGroupLit(const UInstancedStaticMeshComponent* Component) const
{
	const int32 Index = Grouped.IndexOfByPredicate([Component](const TObjectPtr<UInstancedStaticMeshComponent>& Other) { return Other == Component; });
	return GroupLit.IsValidIndex(Index) && GroupLit[Index];
}

bool ABCBuildingPart::IsGlassBurning(bool bIfNone) const
{
	bool bAny = false;
	for (int32 Index = 0; Index < GroupNames.Num(); ++Index)
	{
		if (GroupNames[Index] == FName(TEXT("glow")))
		{
			bAny = true;
			if (GroupLit.IsValidIndex(Index) && GroupLit[Index])
			{
				return true;
			}
		}
	}
	return !bAny && bIfNone;
}

void ABCBuildingPart::SetGroupLight(UInstancedStaticMeshComponent* Component, float Glow) const
{
	Component->SetCustomPrimitiveDataFloat(GDataLight, Glow);
}

void ABCBuildingPart::SeeFurther()
{
	if (CVarNoPopHouses.GetValueOnGameThread() == 0 || !BCTestMap::IsTownGame(GetWorld()) || GetNetMode() == NM_DedicatedServer)
	{
		return;
	}
	TInlineComponentArray<UInstancedStaticMeshComponent*> Components(this);
	for (UInstancedStaticMeshComponent* Component : Components)
	{
		// Panes are drawn one by one and keep their 180 m. Everything else is Nanite: what is hidden by a wall costs next to nothing.
		if (Component->InstanceEndCullDistance > 0 && Component->InstanceEndCullDistance < 16000)
		{
			const bool bNanite = Component->GetStaticMesh() && Component->GetStaticMesh()->HasValidNaniteData();
			Component->SetCullDistances(bNanite ? 0 : 13600, bNanite ? 0 : 16000);
		}
	}
	for (const FBCBuildingLamp& Lamp : Lamps)
	{
		if (Lamp.Light && Lamp.Light->MaxDrawDistance > 0.f && Lamp.Light->MaxDrawDistance < 16000.f)
		{
			// Without a window it shows only through an open door.
			const float Reach = Lamp.Light->MaxDrawDistance < 3000.f ? 7000.f : 16000.f;
			Lamp.Light->MaxDrawDistance = Reach;
			Lamp.Light->MaxDistanceFadeRange = Reach * 0.3f;
			Lamp.Light->MarkRenderStateDirty();
		}
	}
}

void ABCBuildingPart::SetLamp(int32 Index, bool bOn, bool bAtOnce)
{
	UPointLightComponent* Light = Lamps.IsValidIndex(Index) ? Lamps[Index].Light.Get() : nullptr;
	if (!Light)
	{
		return;
	}
	if (!LampGlow.IsValidIndex(Index) || bAtOnce || CVarNoPopHouses.GetValueOnGameThread() == 0)
	{
		if (LampGlow.IsValidIndex(Index))
		{
			LampWanted[Index] = bOn;
			LampGlow[Index] = bOn ? 1.f : 0.f;
			Light->SetIntensity(LampFull[Index]);
		}
		if (Light->GetVisibleFlag() != bOn)
		{
			Light->SetVisibility(bOn);
		}
		return;
	}
	if (LampWanted[Index] != bOn)
	{
		LampWanted[Index] = bOn;
		if (bOn && !Light->GetVisibleFlag())
		{
			Light->SetIntensity(0.f);
			Light->SetVisibility(true);
		}
		GetWorldTimerManager().SetTimer(FadeTimer, this, &ABCBuildingPart::StepFades, 1.f / 30.f, true);
	}
}

void ABCBuildingPart::StepFades()
{
	constexpr float Step = 1.f / 30.f / 0.8f;
	bool bBusy = false;
	for (int32 Index = 0; Index < LampGlow.Num(); ++Index)
	{
		const float Goal = LampWanted[Index] ? 1.f : 0.f;
		UPointLightComponent* Light = Lamps[Index].Light;
		if (!Light || LampGlow[Index] == Goal)
		{
			continue;
		}
		LampGlow[Index] = FMath::FInterpConstantTo(LampGlow[Index], Goal, Step, 1.f);
		// The eye takes equal shares and not equal steps for even.
		Light->SetIntensity(LampFull[Index] * FMath::Square(LampGlow[Index]));
		if (LampGlow[Index] <= 0.f)
		{
			Light->SetVisibility(false);
		}
		bBusy = true;
	}
	for (int32 Index = 0; Index < GroupGlow.Num(); ++Index)
	{
		const float Goal = GroupLit[Index] ? 1.f : 0.f;
		if (GroupGlow[Index] != Goal && Grouped[Index])
		{
			GroupGlow[Index] = FMath::FInterpConstantTo(GroupGlow[Index], Goal, Step, 1.f);
			SetGroupLight(Grouped[Index], FMath::Square(GroupGlow[Index]));
			bBusy = true;
		}
	}
	if (!bBusy)
	{
		GetWorldTimerManager().ClearTimer(FadeTimer);
	}
}

void ABCBuildingPart::ApplyHour(float Hour, float OpenHour, float CloseHour, bool bForce)
{
	static const FName Glow(TEXT("glow"));
	static const FName Neon(TEXT("neon"));
	const bool bDead = bPlaceBurnt || bPlaceBoarded;
	const double Now = GetWorld() ? GetWorld()->GetTimeSeconds() : 0.0;
	// One rule for a house: its lamps go on and off together, the glass of the fixtures with them, and all its parts agree because they ask the name of the house.
	// Before, every lamp had hours of its own and the glass had others: a house could glow and be dark inside.
	const float HouseShift = BuildingId.IsNone() ? 0.1f : static_cast<float>(FCrc::StrCrc32(*BuildingId.ToString()) % 1000u) * 0.001f;
	const bool bShutHouse = bPlaceShut && (Habit == EBCLampHabit::Shop || Habit == EBCLampHabit::Bar);
	const bool bHours = !bDead && !bShutHouse && IsLampOn(Habit, Hour, OpenHour, CloseHour, false, HouseShift);
	// As long as somebody is in the house nothing that burns goes out, whatever the clock says.
	const bool bHeld = Now < HeldUntil;
	bool bBurns = bHours;
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		const FBCBuildingLamp& Lamp = Lamps[Index];
		if (!Lamp.Light)
		{
			continue;
		}
		const bool bShutNow = bPlaceShut && (Lamp.Habit == EBCLampHabit::Shop || Lamp.Habit == EBCLampHabit::Bar);
		const bool bGuest = (GuestUntil.IsValidIndex(Index) && Now < GuestUntil[Index]) || (bHeld && LampWanted.IsValidIndex(Index) && LampWanted[Index]);
		bBurns |= bGuest;
		// The lamp over the goods in the shop window keeps its own hours, and so do rooms without a window: nobody sees their fixtures from the street.
		const bool bOwn = (Lamp.bDark || Lamp.Habit == EBCLampHabit::Shop) && Lamp.Habit != EBCLampHabit::Home && !bDead && !bShutNow && IsLampOn(Lamp.Habit, Hour, OpenHour, CloseHour, Lamp.bDark, Lamp.Shift);
		const bool bOn = bGuest || bOwn || (bHours && Lamp.Habit == Habit) || (Lamp.Habit != Habit && !bDead && !bShutNow && IsLampOn(Lamp.Habit, Hour, OpenHour, CloseHour, Lamp.bDark, Lamp.Shift));
		SetLamp(Index, bOn, bForce);
	}
	for (int32 Index = 0; Index < Grouped.Num(); ++Index)
	{
		UInstancedStaticMeshComponent* Component = Grouped[Index];
		if (!Component)
		{
			continue;
		}
		const FName Group = GroupNames[Index];
		bool bOn = false;
		if (GroupRooms[Index] >= 0)
		{
			const float Shift = (GroupRooms[Index] + 0.5f) / 4.f;
			// Fake rooms: at most about half of the windows of a house at any time.
			bOn = Shift < 0.9f && IsLampOn(Habit, Hour, OpenHour, CloseHour, false, Shift);
		}
		else if (Group == Glow)
		{
			bOn = bBurns;
		}
		else if (Group == Neon)
		{
			bOn = (Hour > 17.f || Hour < 6.f) && (OpenHour < 0.f || BCBetween(Hour, OpenHour, CloseHour + 0.5f));
		}
		else
		{
			continue;
		}
		bOn = bOn && (!bDead || Group == Glow);
		if (bForce || GroupLit[Index] != bOn)
		{
			GroupLit[Index] = bOn;
			if (bForce || CVarNoPopHouses.GetValueOnGameThread() == 0)
			{
				GroupGlow[Index] = bOn ? 1.f : 0.f;
				SetGroupLight(Component, GroupGlow[Index]);
			}
			else
			{
				GetWorldTimerManager().SetTimer(FadeTimer, this, &ABCBuildingPart::StepFades, 1.f / 30.f, true);
			}
		}
	}
}

void ABCBuildingPart::LightFor(const FVector& Guest)
{
	GuestUntil.SetNumZeroed(Lamps.Num());
	const double Now = GetWorld()->GetTimeSeconds();
	HeldUntil = Now + 25.0;
	for (int32 Index = 0; Index < Lamps.Num(); ++Index)
	{
		UPointLightComponent* Light = Lamps[Index].Light;
		if (!Light)
		{
			continue;
		}
		// The whole storey, so that no open door leads into the dark. A lamp hangs above the head or stands on a table.
		const FVector To = Light->GetComponentLocation() - Guest;
		if (To.Z > -150.0 && To.Z < 420.0)
		{
			GuestUntil[Index] = Now + 25.0;
			SetLamp(Index, true, false);
		}
	}
}

void ABCBuildingPart::ApplyPlace(bool bNowBoarded, bool bShut, bool bBurnt)
{
	const bool bBoards = bNowBoarded || bBoarded;
	bPlaceShut = bShut;
	if (bPlaceKnown && bPlaceBoarded == bBoards && bPlaceBurnt == bBurnt)
	{
		return;
	}
	const bool bBurntChanged = bPlaceBurnt != bBurnt;
	bPlaceKnown = true;
	bPlaceBoarded = bBoards;
	bPlaceBurnt = bBurnt;
	for (int32 Index = 0; Index < Grouped.Num(); ++Index)
	{
		UInstancedStaticMeshComponent* Component = Grouped[Index];
		if (Component && GroupNames[Index] == FName(TEXT("boards")))
		{
			Component->SetVisibility(bBoards);
			Component->SetCollisionEnabled(bBoards ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
		}
	}
	if (bBurntChanged)
	{
		TInlineComponentArray<UInstancedStaticMeshComponent*> Components(this);
		for (UInstancedStaticMeshComponent* Component : Components)
		{
			// Soot: the same dirt as on the road, all of it.
			Component->SetCustomPrimitiveDataFloat(GDataDirt, bBurnt ? 1.f : 0.f);
		}
	}
}

FName ABCBuildingPart::GetNearProfile(const UActorComponent* Component)
{
	for (const FName& Tag : Component->ComponentTags)
	{
		const FString Text = Tag.ToString();
		if (Text.StartsWith(GNearPrefix))
		{
			return FName(*Text.RightChop(FCString::Strlen(GNearPrefix)));
		}
	}
	return NAME_None;
}

float ABCBuildingPart::TakeDamage(float DamageAmount, const FDamageEvent& DamageEvent, AController* EventInstigator, AActor* DamageCauser)
{
	if (DamageEvent.IsOfType(FPointDamageEvent::ClassID))
	{
		if (UBCBuildingSubsystem* Buildings = GetWorld() ? GetWorld()->GetSubsystem<UBCBuildingSubsystem>() : nullptr)
		{
			Buildings->WakeAt(static_cast<const FPointDamageEvent&>(DamageEvent).HitInfo.ImpactPoint);
		}
	}
	return Super::TakeDamage(DamageAmount, DamageEvent, EventInstigator, DamageCauser);
}

// ---------------------------------------------------------------- the grid of the interiors, editor only
bool ABCBuildingPart::MakeInteriorGrid(FName GridName, int32 CellSize, int32 LoadingRange)
{
#if WITH_EDITOR
	UWorld* World = GEditor ? GEditor->GetEditorWorldContext().World() : nullptr;
	UWorldPartition* Partition = World ? World->GetWorldPartition() : nullptr;
	UObject* Hash = Partition ? Partition->RuntimeHash.Get() : nullptr;
	// Everything by name: the list is there in the runtime hash set, which new maps use, and not in the older spatial hash.
	const FArrayProperty* List = Hash ? FindFProperty<FArrayProperty>(Hash->GetClass(), TEXT("RuntimePartitions")) : nullptr;
	const FStructProperty* Row = List ? CastField<FStructProperty>(List->Inner) : nullptr;
	const FNameProperty* RowName = Row ? FindFProperty<FNameProperty>(Row->Struct, TEXT("Name")) : nullptr;
	const FObjectPropertyBase* RowLayer = Row ? FindFProperty<FObjectPropertyBase>(Row->Struct, TEXT("MainLayer")) : nullptr;
	const FObjectPropertyBase* RowClass = Row ? FindFProperty<FObjectPropertyBase>(Row->Struct, TEXT("Class")) : nullptr;
	UClass* GridClass = FindObject<UClass>(nullptr, TEXT("/Script/Engine.RuntimePartitionLHGrid"));
	if (!RowName || !RowLayer || !RowClass || !GridClass)
	{
		return false;
	}
	Hash->Modify();
	FScriptArrayHelper Rows(List, List->ContainerPtrToValuePtr<void>(Hash));
	int32 Found = INDEX_NONE;
	for (int32 Index = 0; Index < Rows.Num(); ++Index)
	{
		if (RowName->GetPropertyValue_InContainer(Rows.GetRawPtr(Index)) == GridName)
		{
			Found = Index;
		}
	}
	if (Found == INDEX_NONE)
	{
		Found = Rows.AddValue();
		RowName->SetPropertyValue_InContainer(Rows.GetRawPtr(Found), GridName);
	}
	void* Data = Rows.GetRawPtr(Found);
	UObject* Grid = RowLayer->GetObjectPropertyValue_InContainer(Data);
	if (!Grid)
	{
		Grid = NewObject<UObject>(Hash, GridClass, NAME_None, RF_Transactional);
		RowClass->SetObjectPropertyValue_InContainer(Data, GridClass);
		RowLayer->SetObjectPropertyValue_InContainer(Data, Grid);
	}
	bool bSized = false;
	bool bRanged = false;
	if (const FNameProperty* Name = FindFProperty<FNameProperty>(Grid->GetClass(), TEXT("Name")))
	{
		Name->SetPropertyValue_InContainer(Grid, GridName);
	}
	if (const FNumericProperty* Size = FindFProperty<FNumericProperty>(Grid->GetClass(), TEXT("CellSize")))
	{
		Size->SetIntPropertyValue(Size->ContainerPtrToValuePtr<void>(Grid), static_cast<int64>(CellSize));
		bSized = true;
	}
	if (const FNumericProperty* Range = FindFProperty<FNumericProperty>(Grid->GetClass(), TEXT("LoadingRange")))
	{
		Range->SetIntPropertyValue(Range->ContainerPtrToValuePtr<void>(Grid), static_cast<int64>(LoadingRange));
		bRanged = true;
	}
	Partition->MarkPackageDirty();
	return bSized && bRanged;
#else
	return false;
#endif
}
