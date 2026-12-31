#include "BCPlaceDressing.h"

#include "BCCsv.h"
#include "BCLifeSettings.h"
#include "BCLifeStateComponent.h"
#include "CollisionQueryParams.h"
#include "Components/PointLightComponent.h"
#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/HitResult.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/GameStateBase.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Interfaces/BCInteractionInterface.h"
#include "Stats/Stats.h"

ABCPlaceDressing::ABCPlaceDressing()
{
	PrimaryActorTick.bCanEverTick = false;
	bReplicates = false;
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	const auto Piece = [this](const TCHAR* Name, const FVector& Where)
	{
		UStaticMeshComponent* Component = CreateDefaultSubobject<UStaticMeshComponent>(Name);
		Component->SetupAttachment(RootComponent);
		Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
		Component->SetRelativeLocation(Where);
		Component->SetVisibility(false);
		return Component;
	};
	// X points away from the wall, Z up from the pavement; the door is in the middle.
	Wreath = Piece(TEXT("Wreath"), FVector(1.0, 0.0, 165.0));
	Notice = Piece(TEXT("Notice"), FVector(0.6, 74.0, 158.0));
	Lamp = Piece(TEXT("Lamp"), FVector(14.0, -78.0, 0.0));
	Flame = CreateDefaultSubobject<UPointLightComponent>(TEXT("Flame"));
	Flame->SetupAttachment(Lamp);
	Flame->SetRelativeLocation(FVector(0.0, 0.0, 21.0));
	Flame->SetIntensityUnits(ELightUnits::Candelas);
	// A flat-wick kerosene lamp gives about eight candles.
	Flame->SetIntensity(8.f);
	Flame->SetUseTemperature(true);
	Flame->SetTemperature(1900.f);
	Flame->SetAttenuationRadius(900.f);
	Flame->SetSourceRadius(1.2f);
	Flame->SetVisibility(false);
}

void ABCPlaceDressing::Show(const FBCPlaceState& Place)
{
	const UBCLifeSettings& Settings = UBCLifeSettings::Get();
	const auto Put = [](UStaticMeshComponent* Component, const TSoftObjectPtr<UStaticMesh>& Mesh, bool bOn)
	{
		if (bOn && !Component->GetStaticMesh())
		{
			Component->SetStaticMesh(Mesh.LoadSynchronous());
		}
		Component->SetVisibility(bOn && Component->GetStaticMesh() != nullptr);
	};
	Put(Wreath, Settings.WreathMesh, Place.bMourning && !Place.bBurnt);
	Put(Notice, Settings.NoticeMesh, Place.RobbedTimes > 0 && !Place.bBurnt);
	bLampOut = Place.bGrateful && !Place.bBurnt;
	Put(Lamp, Settings.LampMesh, bLampOut);
}

void ABCPlaceDressing::SetLampLit(bool bLit)
{
	Flame->SetVisibility(bLit && bLampOut);
}

bool UBCPlaceDressingSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCPlaceDressingSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCPlaceDressingSubsystem, STATGROUP_Tickables);
}

bool UBCPlaceDressingSubsystem::FindFront(FName Place, FTransform& Out) const
{
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);
	const FBCPlace* Building = Buildings ? Buildings->FindPlace(Place) : nullptr;
	const FBCDoorInfo* Door = Building ? Building->MainDoor() : nullptr;
	if (!Door)
	{
		return false;
	}
	// The wall beside the door frame, as it really is: found by looking at it from the street.
	const FVector Outward = Building->Transform.GetUnitAxis(EAxis::X);
	const FVector Along = Building->Transform.GetUnitAxis(EAxis::Y);
	const FVector From = Door->Location + Outward * 180.0 + Along * (Door->Width * 0.5 + 25.0) + FVector(0.0, 0.0, 150.0);
	FHitResult Hit;
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(BCPlaceFront), false);
	if (!GetWorld()->LineTraceSingleByChannel(Hit, From, From - Outward * 260.0, ECC_WorldStatic, Query) || FVector::DotProduct(Hit.ImpactNormal, Outward) < 0.7)
	{
		// Not loaded yet, or something stands in front of it.
		return false;
	}
	const double Depth = FVector::DotProduct(Hit.ImpactPoint - Door->Location, Outward);
	Out = FTransform(FRotator(0.0, Outward.Rotation().Yaw, 0.0), Door->Location + Outward * Depth);
	return true;
}

void UBCPlaceDressingSubsystem::Tick(float DeltaTime)
{
	CSV_SCOPED_TIMING_STAT(BC, Dressing);
	Super::Tick(DeltaTime);
	UWorld* World = GetWorld();
	if (!World || World->GetNetMode() == NM_DedicatedServer || (LookIn -= DeltaTime) > 0.f)
	{
		return;
	}
	LookIn = 1.f;
	const AGameStateBase* GameState = World->GetGameState();
	const UBCLifeStateComponent* Life = GameState ? GameState->FindComponentByClass<UBCLifeStateComponent>() : nullptr;
	const APlayerController* Controller = World->GetFirstPlayerController();
	if (!Life || !Controller)
	{
		return;
	}
	FVector Eye;
	FRotator View;
	Controller->GetPlayerViewPoint(Eye, View);
	const IBCEnvironmentInterface* Sky = IBCEnvironmentInterface::Get(World);
	const bool bNight = Sky && Sky->IsNight();
	const UBCInteractionServiceBase* Buildings = UBCInteractionServiceBase::Get(this);

	TSet<FName> Wanted;
	for (const FBCPlaceState& Place : Life->GetPlaces())
	{
		const FBCPlace* Building = Buildings ? Buildings->FindPlace(Place.Id) : nullptr;
		if (!Building || !(Place.bMourning || Place.bGrateful || Place.RobbedTimes > 0) || FVector::DistSquared(Building->Transform.GetLocation(), Eye) > FMath::Square(11000.0))
		{
			continue;
		}
		TObjectPtr<ABCPlaceDressing>* Existing = Shown.Find(Place.Id);
		ABCPlaceDressing* Dressing = Existing ? Existing->Get() : nullptr;
		if (!IsValid(Dressing))
		{
			FTransform Front;
			if (!FindFront(Place.Id, Front))
			{
				continue;
			}
			FActorSpawnParameters Parameters;
			Parameters.ObjectFlags |= RF_Transient;
			Parameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
			Dressing = World->SpawnActor<ABCPlaceDressing>(ABCPlaceDressing::StaticClass(), Front, Parameters);
			if (!Dressing)
			{
				continue;
			}
			Shown.Add(Place.Id, Dressing);
		}
		Dressing->Show(Place);
		Dressing->SetLampLit(bNight);
		Wanted.Add(Place.Id);
	}
	for (auto It = Shown.CreateIterator(); It; ++It)
	{
		if (!Wanted.Contains(It.Key()))
		{
			if (IsValid(It.Value()))
			{
				It.Value()->Destroy();
			}
			It.RemoveCurrent();
		}
	}
}
