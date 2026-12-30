#include "BCMaterialWeather.h"

#include "BCLog.h"
#include "Camera/PlayerCameraManager.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "Interfaces/BCEnvironmentInterface.h"
#include "Materials/MaterialParameterCollection.h"
#include "Materials/MaterialParameterCollectionInstance.h"
#include "Misc/App.h"
#include "Stats/Stats.h"

bool UBCMaterialWeatherSubsystem::ShouldCreateSubsystem(UObject* Outer) const
{
	return FApp::CanEverRender() && Super::ShouldCreateSubsystem(Outer);
}

bool UBCMaterialWeatherSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

TStatId UBCMaterialWeatherSubsystem::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(UBCMaterialWeatherSubsystem, STATGROUP_Tickables);
}

void UBCMaterialWeatherSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	Collection = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Generated/Materials/MPC_BC_World.MPC_BC_World"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	EnvironmentCollection = LoadObject<UMaterialParameterCollection>(nullptr, TEXT("/Game/Generated/Environment/MPC_Environment.MPC_Environment"), nullptr, LOAD_NoWarn | LOAD_Quiet);
	if (!Collection)
	{
		UE_LOG(LogBC, Warning, TEXT("No MPC_BC_World: surfaces will ignore the weather. Has build_all.py run?"));
	}
}

void UBCMaterialWeatherSubsystem::Tick(float DeltaTime)
{
	Super::Tick(DeltaTime);

	UWorld* World = GetWorld();
	const IBCEnvironmentInterface* Environment = IBCEnvironmentInterface::Get(World);
	const APlayerController* Player = World ? World->GetFirstPlayerController() : nullptr;
	if (!Collection || !Environment || !Player || !Player->IsLocalController() || !Player->PlayerCameraManager)
	{
		return;
	}
	UMaterialParameterCollectionInstance* Materials = World->GetParameterCollectionInstance(Collection);
	if (!Materials)
	{
		return;
	}

	// Wetness, puddles, dust, wind, night and season are written by ABCEnvironmentRig, once a frame. Writing them here as well, with other numbers, made
	// the result depend on which of the two came last. Only the map of roofs has to be handed on.
	FLinearColor Shelter(0.f, 0.f, 0.f, 0.f);
	if (UMaterialParameterCollectionInstance* Roofs = EnvironmentCollection ? World->GetParameterCollectionInstance(EnvironmentCollection) : nullptr)
	{
		Roofs->GetVectorParameterValue(TEXT("Shelter"), Shelter);
	}
	Materials->SetVectorParameterValue(TEXT("Shelter"), Shelter);
}
