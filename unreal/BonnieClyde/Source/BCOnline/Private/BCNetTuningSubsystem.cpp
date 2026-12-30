#include "BCNetTuningSubsystem.h"

#include "BCOnlineSettings.h"
#include "Engine/World.h"
#include "EngineUtils.h"
#include "GameFramework/Character.h"
#include "GameFramework/CharacterMovementComponent.h"

bool UBCNetTuningSubsystem::DoesSupportWorldType(const EWorldType::Type WorldType) const
{
	return WorldType == EWorldType::Game || WorldType == EWorldType::PIE;
}

void UBCNetTuningSubsystem::OnWorldBeginPlay(UWorld& InWorld)
{
	Super::OnWorldBeginPlay(InWorld);
	for (TActorIterator<ACharacter> It(&InWorld); It; ++It)
	{
		Tune(*It);
	}
	SpawnHandle = InWorld.AddOnActorSpawnedHandler(FOnActorSpawned::FDelegate::CreateUObject(this, &UBCNetTuningSubsystem::Tune));
}

void UBCNetTuningSubsystem::Deinitialize()
{
	if (UWorld* World = GetWorld())
	{
		World->RemoveOnActorSpawnedHandler(SpawnHandle);
	}
	Super::Deinitialize();
}

void UBCNetTuningSubsystem::Tune(AActor* Actor)
{
	const ACharacter* Character = Cast<ACharacter>(Actor);
	UCharacterMovementComponent* Movement = Character ? Character->GetCharacterMovement() : nullptr;
	if (!Movement)
	{
		return;
	}
	const UBCOnlineSettings& Settings = UBCOnlineSettings::Get();
	Movement->NetworkSmoothingMode = ENetworkSmoothingMode::Exponential;
	Movement->NetworkSimulatedSmoothLocationTime = Settings.SmoothLocationTime;
	Movement->NetworkSimulatedSmoothRotationTime = Settings.SmoothRotationTime;
	Movement->NetworkMaxSmoothUpdateDistance = Settings.SmoothMaxDistance;
	Movement->NetworkNoSmoothUpdateDistance = Settings.SmoothTeleportDistance;
}
