#include "BCMaterialWeather.h"

#include "BCGameFramework.h"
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

	const FBCWeatherSample Weather = Environment->SampleWeather(Player->PlayerCameraManager->GetCameraLocation());
	const auto Smooth = [](float From, float To, float Value)
	{
		const float Share = FMath::Clamp((Value - From) / (To - From), 0.f, 1.f);
		return Share * Share * (3.f - 2.f * Share);
	};

	// Trees answer slowly. The direction is blended as a vector, so that it never swings the long way round.
	Wind = bStarted ? FMath::VInterpTo(Wind, Weather.Wind, DeltaTime, 0.5f) : Weather.Wind;
	bStarted = true;
	const float Speed = static_cast<float>(Wind.Size2D());
	const FVector Direction = Speed > 1.f ? Wind.GetSafeNormal2D() : FVector::ForwardVector;

	Materials->SetScalarParameterValue(TEXT("Wetness"), Weather.Wetness);
	Materials->SetScalarParameterValue(TEXT("Puddles"), Smooth(0.35f, 0.95f, Weather.Wetness) * 0.55f);
	Materials->SetScalarParameterValue(TEXT("Rain"), Weather.Rain);
	Materials->SetScalarParameterValue(TEXT("Dust"), FMath::Max(0.08f, Weather.SettledDust));
	// 1 is a gale of 20 m/s.
	Materials->SetScalarParameterValue(TEXT("Wind"), FMath::Clamp(Speed / 2000.f, 0.03f, 1.f));
	Materials->SetScalarParameterValue(TEXT("WindGust"), FMath::Clamp(Speed / 2500.f + 0.5f * Weather.Storm, 0.05f, 1.f));
	Materials->SetScalarParameterValue(TEXT("Night"), Smooth(0.5f, -4.f, Environment->GetSunAltitude()));
	Materials->SetVectorParameterValue(TEXT("WindDirection"), FLinearColor(static_cast<float>(Direction.X), static_cast<float>(Direction.Y), 0.f, 0.f));

	if (const ABCGameState* State = World->GetGameState<ABCGameState>())
	{
		// Quarters of a year since 1 March: 0 spring, 1 summer, 2 autumn, 3 winter.
		Materials->SetScalarParameterValue(TEXT("Season"), static_cast<float>(FMath::Fmod(State->GetTotalHours() / 24.0, 365.25) / 91.3125));
	}

	FLinearColor Shelter(0.f, 0.f, 0.f, 0.f);
	if (UMaterialParameterCollectionInstance* Roofs = EnvironmentCollection ? World->GetParameterCollectionInstance(EnvironmentCollection) : nullptr)
	{
		Roofs->GetVectorParameterValue(TEXT("Shelter"), Shelter);
	}
	Materials->SetVectorParameterValue(TEXT("Shelter"), Shelter);
}
