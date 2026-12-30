#include "BCBuildingPart.h"

#include "BCBuildingSubsystem.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"

namespace
{
	const TCHAR* const GGroupPrefix = TEXT("BCGroup.");
	/** Scalar parameter of the materials that can shine, 0 or 1. Custom primitive data carries the same: 0 = lit, 1 = burnt. */
	const FName GLitParameter(TEXT("Lit"));
	const FName GBurntParameter(TEXT("Burnt"));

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
	if (Options.Collision.IsNone())
	{
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	}
	else
	{
		Component->SetCollisionProfileName(Options.Collision);
	}
	Component->SetCanEverAffectNavigation(!Options.Collision.IsNone() && !bChanges);
	Component->SetCastShadow(Options.bCastShadow);
	if (Options.CullDistance > 0.f)
	{
		Component->SetCullDistances(FMath::RoundToInt32(Options.CullDistance * 0.85f), FMath::RoundToInt32(Options.CullDistance));
	}
	Component->ComponentTags = Options.Tags;
	if (!Options.Group.IsNone())
	{
		Component->ComponentTags.Add(FName(*(FString(GGroupPrefix) + Options.Group.ToString())));
	}
	AddInstanceComponent(Component);
	Component->RegisterComponent();
	Component->AddInstances(Transforms, false, false);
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
	Light->SetSourceRadius(3.f);
	// A lamp in a room is lost in its window long before it could be seen from further away than this.
	Light->MaxDrawDistance = Layer == EBCBuildingLayer::Yard ? 16000.f : 7000.f;
	Light->MaxDistanceFadeRange = 1500.f;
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
		return bHasHours ? BCBetween(Hour, OpenHour - 0.3f, CloseHour + Shift * 0.6f) && (bDim || Shift < 0.45f) : bDim && Hour > 7.f && Hour < 20.f;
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
		return bDim || Shift < 0.3f;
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
		}
	}
	GroupLit.Init(false, Grouped.Num());
	if (UBCBuildingSubsystem* Buildings = GetWorld()->GetSubsystem<UBCBuildingSubsystem>())
	{
		Buildings->AddPart(this);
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

void ABCBuildingPart::SetGroupLight(UInstancedStaticMeshComponent* Component, bool bLit) const
{
	const float Value = bLit ? 1.f : 0.f;
	Component->SetCustomPrimitiveDataFloat(0, Value);
	Component->SetScalarParameterValueOnMaterials(GLitParameter, Value);
}

void ABCBuildingPart::ApplyHour(float Hour, float OpenHour, float CloseHour, bool bForce)
{
	const bool bDead = bPlaceBurnt || bPlaceBoarded;
	for (const FBCBuildingLamp& Lamp : Lamps)
	{
		if (!Lamp.Light)
		{
			continue;
		}
		const bool bShutNow = bPlaceShut && (Lamp.Habit == EBCLampHabit::Shop || Lamp.Habit == EBCLampHabit::Bar);
		const bool bOn = !bDead && !bShutNow && IsLampOn(Lamp.Habit, Hour, OpenHour, CloseHour, Lamp.bDark, Lamp.Shift);
		if (Lamp.Light->GetVisibleFlag() != bOn)
		{
			Lamp.Light->SetVisibility(bOn);
		}
	}
	for (int32 Index = 0; Index < Grouped.Num(); ++Index)
	{
		UInstancedStaticMeshComponent* Component = Grouped[Index];
		if (!Component)
		{
			continue;
		}
		const FString Group = GroupNames[Index].ToString();
		bool bOn = false;
		if (Group.StartsWith(TEXT("lit")))
		{
			const float Shift = (FCString::Atoi(*Group.RightChop(3)) + 0.5f) / 4.f;
			// Fake rooms: at most about half of the windows of a house at any time.
			bOn = Shift < 0.9f && IsLampOn(Habit, Hour, OpenHour, CloseHour, false, Shift);
		}
		else if (Group == TEXT("glow"))
		{
			bOn = IsLampOn(Habit, Hour, OpenHour, CloseHour, false, 0.1f);
		}
		else if (Group == TEXT("neon"))
		{
			bOn = (Hour > 17.f || Hour < 6.f) && (OpenHour < 0.f || BCBetween(Hour, OpenHour, CloseHour + 0.5f));
		}
		else
		{
			continue;
		}
		bOn = bOn && !bDead;
		if (bForce || GroupLit[Index] != bOn)
		{
			GroupLit[Index] = bOn;
			SetGroupLight(Component, bOn);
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
			Component->SetCustomPrimitiveDataFloat(1, bBurnt ? 1.f : 0.f);
			Component->SetScalarParameterValueOnMaterials(GBurntParameter, bBurnt ? 1.f : 0.f);
		}
	}
}
